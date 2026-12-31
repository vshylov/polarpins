#!/usr/bin/env python3
r"""The hooks of Claude Code: .claude/settings.json has it run this script.

A rule in AGENTS.md is kept as long as an agent remembers it. Claude Code asks this script before
it runs a command or writes a file, at every prompt, and when it is about to end its turn, so
these are kept always:

- cmake: CMake is not run in the Bash tool, nor handed word by word to another shell there. Git
  Bash turns `/m` into a path, the build fails, and the tests then run the old program
  (docs/lessons.md, "Git Bash and PowerShell"). The PowerShell tool runs it.
- profile: PolarPins.exe is not started without a profile of its own, a folder after `--profile=`
  that is not the real profile. No file is written into the profile of the user,
  `%APPDATA%\PolarPins` or that of the copy from the Store. A command that names that profile is
  put before the person at the computer: an agent may copy it, to work on the copy, and this
  script cannot tell a copy from a change.
- tests: `ctest`, `tools/coverage.ps1`, a workflow of CMake, its build with the target that runs
  the tests, and the integration tests and the smoke tests without `--filter` are put before the
  person as well. They open hundreds of windows on the desktop, and every program there stops
  answering meanwhile (docs/decisions/0079). `tools/tests_in_sandbox.ps1` runs them where they
  disturb nobody.
- checks: at every prompt and when a turn ends, `tools/check_repo.py` and `tools/format.py
  --check` run, if the repository is not as they last saw it. What they find at the end of a turn
  and had not found when it began goes to Claude Code, which goes on once to put it right. If that
  is still there then, the person is told, and the turn ends. What was there before the turn is
  not for the agent to put right: the person is told about it, once.

This is a net and not a wall. The script reads a command as far as these rules need it: it does not
know what a variable holds, or what a script starts that the command runs. The rules themselves are
in AGENTS.md and CLAUDE.md, for every agent, and docs/decisions/0124 says why these are here.

Python's standard library is all this needs.

    python tools/claude_hooks.py              answers the event that the standard input describes
    python tools/claude_hooks.py --self-test  checks the rules, with made-up commands and files
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import subprocess
import sys
import tempfile
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from itertools import dropwhile
from pathlib import Path
from typing import Iterator

ROOT = Path(__file__).resolve().parent.parent

BASH, POWERSHELL = "Bash", "PowerShell"
# Not a tool of Claude Code, but a shell that a command of either tool can start.
CMD = "cmd.exe"
# The tools that write a file, and where each names it.
FILE_TOOLS = {"Edit": "file_path", "Write": "file_path", "NotebookEdit": "notebook_path"}


@dataclass(frozen=True)
class Verdict:
    """What Claude Code is told about a command or a file.

    "deny" refuses it, and the agent reads the reason. "ask" puts it before the person at the
    computer, who reads the reason and decides.
    """

    rule: str
    decision: str
    reason: str


CMAKE = Verdict(
    "cmake", "deny",
    "CMake is not run in the Bash tool: Git Bash turns /m into a path, the build fails, and the"
    " tests then run the old program. Run the same command with the PowerShell tool (CLAUDE.md).")
START = Verdict(
    "profile", "deny",
    "PolarPins.exe without a folder after --profile= uses the profile of the person at the"
    " computer. Start it with --profile= and a temporary folder, on a hidden desktop (AGENTS.md,"
    " \"Do not disturb the person at the computer\").")
WRITE = Verdict(
    "profile", "deny",
    "This file is in the profile of the user, which an agent never changes. Copy the profile to a"
    " temporary folder and work on the copy (AGENTS.md, \"Do not disturb the person at the"
    " computer\").")
REAL_START = Verdict(
    "profile", "deny",
    "This starts PolarPins.exe on the real profile of the person at the computer. Copy the"
    " profile to a temporary folder and name the copy after --profile= (AGENTS.md, \"Do not"
    " disturb the person at the computer\").")
NAMED = Verdict(
    "profile", "ask",
    "This command names the real profile of Polar Pins. An agent may copy it, to work on the"
    " copy, and must not change it. Allow the command only if it writes nothing there.")
TESTS = Verdict(
    "tests", "ask",
    "This runs tests that open hundreds of windows on this desktop. Nobody sees them, but every"
    " program here stops answering the mouse and the keyboard for seconds at a time meanwhile."
    " tools\\tests_in_sandbox.ps1 runs the same tests in Windows Sandbox and disturbs nobody.")

# The test programs that open windows. polarpins_tests opens none.
WINDOW_TESTS = ("polarpins_integration_tests", "polarpins_smoke_tests")
# Programs that only talk about what they are given: a message of a commit, a text to look for.
TALKERS = ("git", "gh", "grep", "rg", "echo", "findstr", "select-string", "write-host",
           "write-output")
# The profile of the user: that of the installed program, and that of the copy from the Store,
# which Windows keeps with the package. The folders of other programs begin with the same letters.
REAL_PROFILE = re.compile(
    r"(?:%APPDATA%|\$env:APPDATA|\$\{?APPDATA\}?|\bAppData[\\/]+Roaming"
    r"|\bPackages[\\/]+[^\\/\s]+[\\/]+LocalState)[\\/\s]+PolarPins(?![\w.-])",
    re.IGNORECASE)


# --- Reading a command -----------------------------------------------------------------------

# What takes the meaning of the next letter away, and what ends a command, besides a line break.
ESCAPES = {BASH: "\\", POWERSHELL: "`", CMD: "^"}
BREAKS = {BASH: ";|&\n(){}`", POWERSHELL: ";|&\n(){}", CMD: "|&\n"}
# What keeps a text together. For cmd.exe an apostrophe is a letter like any other.
QUOTES = {BASH: "\"'", POWERSHELL: "\"'", CMD: '"'}
# Words that stand before the program of a command, and programs that start the one after them.
BEFORE_A_PROGRAM = ("then", "do", "else", "elif", "if", "while", "until", "!", ".", "time",
                    "exec", "nohup", "winpty", "env")
ASSIGNMENT = re.compile(r"[A-Za-z_]\w*=.*")
# These start a program that is named anywhere after them, among their own options.
STARTERS = ("start", "start-process", "saps")
# A shell in a command, and how the text that it is given is read.
SHELLS = {"bash": BASH, "sh": BASH, "pwsh": POWERSHELL, "powershell": POWERSHELL, "cmd": CMD}
SHELL_TEXT_FOLLOWS = re.compile(r"-c|-lc|-ic|-command|-file|-f|//?[ck]", re.IGNORECASE)
HERE_DOCUMENT = re.compile(r"<<-?[ \t]*(['\"]?)(\w+)\1")
HERE_STRING = re.compile(r"@(['\"])\s*$")
# The option that gives the program a profile, with its folder: up to the next option, where one
# word holds several, as after -ArgumentList.
PROFILE_OPTION = re.compile(r"--profile=((?:(?! --).)*)")
# The targets that run every test, among the targets of a build by CMake.
ALL_TESTS = re.compile(r"(?:^| )(?:--target|-t)[ =](?:[^- ]\S* )*(?i:RUN_TESTS|test)(?: |$)")


@dataclass(frozen=True)
class Start:
    """A program that a command starts: the shell that starts it, its name and the other words."""

    shell: str
    name: str
    words: tuple[str, ...]


# What stands in a word for what a command inside the command prints.
PRINTED = "$(...)"


@dataclass
class Outer:
    """What goes on when a command inside a command ends: the letter that ends the inner one, and
    the command, the word and the quote of the outer one. A bracket that only groups has only
    the letter."""

    closer: str
    command: list[str] | None = None
    word: str | None = None
    quote: str = ""


class Words:
    """Splits a command line into its commands, and each command into its words.

    Quotes keep a text together, so that the message of a commit which names a program is not
    taken for a start of that program. A command inside the command, as in "$(...)", is a
    command of its own, also between double quotes, and the command around it goes on after it.
    A comment is not read. Nor is the text of a here-document of Bash, which a command hands to a
    program on lines of their own: it can name any program without starting it. Only the
    commands inside such a text are read, where Bash runs them.
    """

    def __init__(self, shell: str, quote: str = "") -> None:
        self.shell = shell
        self.command: list[str] = []
        self.commands = [self.command]
        self.word: str | None = None
        self.quote = quote
        # The commands that go on when the commands inside them end, and the brackets in those.
        self.outer: list[Outer] = []
        # The here-documents that begin on the line which is being read: the word that ends
        # each, and whether that word has quotes.
        self.ends: list[tuple[str, bool]] = []
        # Between (( and )), two signs for "less than" move the bits of a number.
        self.arithmetic = False

    def split(self, line: str) -> list[list[str]]:
        position = 0
        while position < len(line):
            position += self.take(line, position)
        self.end_word()
        return [command for command in self.commands if command]

    def take(self, line: str, position: int) -> int:
        """Takes the letter at a position, or more where they belong together: says how many."""
        letter, following = line[position], line[position + 1:position + 2]
        if letter == ESCAPES[self.shell] and self.escapes(following):
            if following != "\n":  # A line that goes on in the next one.
                self.add(following)
            return 2
        opener = self.opener(line, position)
        if opener:
            return self.open(opener)
        if self.quote:
            self.take_quoted(letter)
            return 1
        return self.take_outside_quotes(line, position)

    def escapes(self, following: str) -> bool:
        if not following or self.quote == "'":
            return False
        # In the double quotes of Bash a backslash stays, but before these: so those of a path do.
        return not (self.shell == BASH and self.quote == '"') or following in '$`"\\\n'

    def opener(self, line: str, position: int) -> str:
        """The sign at a position that begins a command inside the command, or nothing.

        "$(" does in Bash and in PowerShell, also between double quotes, and a backtick does in
        Bash. "$((" of Bash begins arithmetic, and between single quotes nothing begins anything.
        """
        if self.quote == "'" or self.shell == CMD:
            return ""
        if line.startswith("$(", position):
            return "" if self.shell == BASH and line.startswith("$((", position) else "$("
        closes = not self.quote and bool(self.outer) and self.outer[-1].closer == "`"
        return "`" if self.shell == BASH and line[position] == "`" and not closes else ""

    def open(self, opener: str) -> int:
        """Begins a command inside the command, which goes on when that one ends."""
        closer = ")" if opener == "$(" else "`"
        self.outer.append(Outer(closer, self.command, self.word, self.quote))
        self.word, self.quote = None, ""
        self.command = []
        self.commands.append(self.command)
        return len(opener)

    def take_quoted(self, letter: str) -> None:
        if letter == self.quote:
            self.quote = ""
        else:
            self.add(letter)

    def take_outside_quotes(self, line: str, position: int) -> int:
        taken = self.comment(line, position)
        if not taken and self.shell == BASH:
            taken = self.take_of_bash(line, position)
        if not taken:
            self.take_plain(line[position])
        return taken or 1

    def comment(self, line: str, position: int) -> int:
        """How long the comment is that begins at a position: 0 for none.

        Whatever stands in a comment, it ends with its line, and the one that PowerShell has
        between <# and #> ends there. cmd.exe has neither.
        """
        if self.shell == POWERSHELL and line.startswith("<#", position):
            end = line.find("#>", position + 2)
            return (len(line) if end < 0 else end + 2) - position
        before = line[position - 1:position]
        begins = self.word is None and (not before or before in " \t\n;&|(")
        if self.shell == CMD or line[position] != "#" or not begins:
            return 0
        end = line.find("\n", position)
        return (len(line) if end < 0 else end) - position

    def take_of_bash(self, line: str, position: int) -> int:
        """Takes what only Bash has, outside quotes, and says how many letters: 0 for none."""
        if line.startswith(("((", "))"), position):
            self.arithmetic = line[position] == "("
        elif line.startswith("<<<", position):  # A text on the same line.
            self.end_word()
            return 3
        elif line.startswith("<<", position) and not self.arithmetic:
            return self.take_here_document(line, position)
        elif line[position] == "\n" and self.ends:
            return self.skip_here_documents(line, position)
        return 0

    def take_here_document(self, line: str, position: int) -> int:
        match = HERE_DOCUMENT.match(line, position)
        if not match:
            return 0
        self.ends.append((match.group(2), bool(match.group(1))))
        self.end_word()
        return match.end() - position

    def skip_here_documents(self, line: str, position: int) -> int:
        """Goes past the texts of the here-documents that began on the line which ends here.

        Bash reads the text of one whose end word has no quotes as a text between double quotes:
        it runs the commands inside it.
        """
        end = position
        for word, quoted in self.ends:
            start, end = end, end_of_here_document(line, end, word)
            if not quoted:
                self.commands += commands_in_text(line[start:end])
        self.ends = []
        self.new_command()
        return min(end + 1, len(line)) - position

    def take_plain(self, letter: str) -> None:
        if self.outer and self.closes(letter):
            return
        if letter in QUOTES[self.shell]:
            self.quote = letter
            self.add("")
        elif letter in BREAKS[self.shell]:
            self.new_command()
        elif letter.isspace():
            self.end_word()
        else:
            self.add(letter)

    def closes(self, letter: str) -> bool:
        """Follows the brackets in a command inside a command, and says whether this letter has
        ended it. The outer command then goes on, with a sign in its word for what was printed."""
        if letter == "(":
            self.outer.append(Outer(")"))
            return False
        if letter != self.outer[-1].closer:
            return False
        ended = self.outer.pop()
        if ended.command is None:  # A bracket that only groups: it ends a command, as always.
            return False
        self.end_word()
        self.command, self.quote = ended.command, ended.quote
        self.word = (ended.word or "") + PRINTED
        return True

    def add(self, text: str) -> None:
        self.word = (self.word or "") + text

    def end_word(self) -> None:
        if self.word is not None:
            self.command.append(self.word)
        self.word = None

    def new_command(self) -> None:
        self.end_word()
        self.command = []
        self.commands.append(self.command)


def commands_in_text(text: str) -> list[list[str]]:
    """The commands that Bash runs inside a text which it reads as one between double quotes.

    A double quote in such a text is a letter like any other, so it is taken out.
    """
    reader = Words(BASH, '"')
    reader.split(text.replace('"', " "))
    return reader.commands[1:]


def end_of_here_document(line: str, position: int, word: str) -> int:
    """Where the line that ends a here-document ends: `position` is the line break before the
    text, and the answer is the line break after the word, or the end of everything."""
    while position < len(line):
        following = line.find("\n", position + 1)
        following = len(line) if following < 0 else following
        if line[position + 1:following].strip() == word:
            return following
        position = following
    return len(line)


def without_here_strings(line: str) -> str:
    """A command line of PowerShell without the texts that it hands to a program on lines of
    their own: such a text begins after @' or @" and ends at '@ or "@."""
    kept: list[str] = []
    end = None
    for text in line.split("\n"):
        if end is not None:
            if text.startswith(end):
                kept.append(text[len(end):])
                end = None
            continue
        match = HERE_STRING.search(text)
        kept.append(text[:match.start()] + "''" if match else text)
        end = match.group(1) + "@" if match else None
    return "\n".join(kept)


def name_of(word: str) -> str:
    """The name of a program as the rules have it: no folder, no .exe, in small letters.

    For cmd.exe a bracket is a letter, but for one before a command, which begins a group.
    """
    return re.split(r"[\\/]", word.lstrip("("))[-1].lower().removesuffix(".exe")


def from_the_program(words: list[str]) -> list[str]:
    """The words of a command from its program on."""
    if "=" in words[1:2]:  # $result = program ...
        words = words[2:]
    return list(dropwhile(
        lambda word: word.lower() in BEFORE_A_PROGRAM or ASSIGNMENT.fullmatch(word), words))


def words_given(arguments: list[str]) -> list[str]:
    """What a shell is told to run: the words after its own options."""
    for position, word in enumerate(arguments):
        if SHELL_TEXT_FOLLOWS.fullmatch(word):
            return arguments[position + 1:]
    return list(dropwhile(lambda word: word.startswith("-"), arguments))


def starts(line: str, shell: str, through_bash: bool = False) -> Iterator[Start]:
    """Every program that a command line starts, as far as the words of the line show it.

    `through_bash` says that Git Bash has changed the arguments already, whichever shell reads
    them next: it does so for every word of `pwsh -c cmake --build build -- /m`. A command that
    is handed over as one quoted text is left as it is.
    """
    by = BASH if through_bash else shell
    for command in Words(shell).split(without_here_strings(line) if shell == POWERSHELL else line):
        words = from_the_program(command)
        if not words:
            continue
        name = name_of(words[0])
        if name in STARTERS:
            yield from (Start(by, name_of(word), tuple(words)) for word in words[1:])
        elif name in SHELLS:
            given = words_given(words[1:])
            if shell == CMD:
                # cmd.exe hands the apostrophes over, and the shell that it starts takes them
                # for quotes around its text.
                given = [word.strip("'") for word in given]
            yield from starts(" ".join(given), SHELLS[name], by == BASH and len(given) > 1)
        else:
            yield Start(by, name, tuple(words[1:]))


# --- The rules -------------------------------------------------------------------------------

def verdict_on_the_program(words: tuple[str, ...]) -> Verdict | None:
    """On a start of PolarPins.exe: it needs a profile of its own.

    The program takes the last folder that it is given, and the real profile for an empty one.
    """
    folders = [folder for word in words for folder in PROFILE_OPTION.findall(word)]
    if not folders or not folders[-1].strip():
        return START
    return REAL_START if REAL_PROFILE.search(folders[-1]) else None


def runs_all_tests(said: str) -> bool:
    """Whether the words of a start of CMake have it run ctest: a workflow of CMakePresets.json
    ends with the tests, and the build by Visual Studio has a target for them."""
    workflow = "--workflow" in said and "--list-presets" not in said
    return workflow or bool(ALL_TESTS.search(said))


def verdict_on_start(start: Start) -> Verdict | None:
    said = " ".join(start.words)
    if start.name == "cmake" and start.shell == BASH:
        return CMAKE
    if start.name == "polarpins" and verdict_on_the_program(start.words):
        return verdict_on_the_program(start.words)
    if start.name in ("ctest", "coverage.ps1") or (start.name == "cmake" and runs_all_tests(said)):
        return TESTS
    if start.name in WINDOW_TESTS and "--filter" not in said and "--list" not in said:
        return TESTS
    if start.name not in TALKERS and REAL_PROFILE.search(said):
        return NAMED
    return None


def verdict_on_command(shell: str, line: str) -> Verdict | None:
    """The hardest verdict on what a command line starts: a refusal before a question."""
    verdicts = [verdict for verdict in map(verdict_on_start, starts(line, shell)) if verdict]
    refused = [verdict for verdict in verdicts if verdict.decision == "deny"]
    return (refused or verdicts or [None])[0]


def verdict_on_file(path: str) -> Verdict | None:
    return WRITE if REAL_PROFILE.search(path) else None


def before_a_tool(event: dict) -> int:
    tool = event.get("tool_name", "")
    given = event.get("tool_input") or {}
    if tool in (BASH, POWERSHELL):
        verdict = verdict_on_command(tool, str(given.get("command", "")))
    elif tool in FILE_TOOLS:
        verdict = verdict_on_file(str(given.get(FILE_TOOLS[tool], "")))
    else:
        verdict = None
    if verdict:
        print(json.dumps({"hookSpecificOutput": {
            "hookEventName": "PreToolUse",
            "permissionDecision": verdict.decision,
            "permissionDecisionReason": verdict.reason,
        }}))
    return 0


# --- The checks at the end of a turn ---------------------------------------------------------

# Where the script keeps what it knows from one event to the next, in the folder that Git keeps
# for a worktree: every worktree has one of its own, and nothing there is ever committed.
KEPT = "polarpins-hooks.json"
# Its parts: what the checks last found and in which state of the repository, what the person was
# last told, and what the checks had found when the turn of each session began.
KEPT_PARTS = {"checked": dict, "told": list, "turns": dict}
# For how many sessions the start of their turn is kept.
KEPT_SESSIONS = 20
# The line of tools/check_repo.py that counts what one of its checks found.
COUNT = re.compile(r"\w+: \d+ problem\(s\)")
# The line that stands before what tools/check_repo.py found.
CHECK_REPO_FOUND = "python tools/check_repo.py:"
# The number of a line in what a check says. It changes when lines are added above, and the
# problem is the same.
LINE_NUMBER = re.compile(r":\d+")
# The tasks of a session that work on the repository for it, as the event at the end of a turn
# names them. A command that runs on, such as a server, is not one.
WORKERS = ("subagent", "workflow", "teammate")
# What tools/format.py returns when it finds no clang-format.
NO_CLANG_FORMAT = 2
# How many lines of what the checks found the agent is given.
SHOWN_LINES = 60
BLOCK = 2


def git(folder: Path, *arguments: str) -> str:
    """What Git prints, and nothing where it fails, as in a folder without a repository."""
    result = subprocess.run(["git", *arguments], cwd=folder, capture_output=True, check=False)
    return result.stdout.decode("utf-8", "replace") if result.returncode == 0 else ""


def repository_of(folder: str | None) -> Path:
    """The copy of the repository that the agent works in: a worktree is checked by its own
    checks, and anything else by those beside this script."""
    if folder and Path(folder).is_dir():
        top = git(Path(folder), "rev-parse", "--show-toplevel").strip()
        if top and Path(top, "tools", "check_repo.py").is_file():
            return Path(top)
    return ROOT


def state_of(root: Path) -> str:
    """A number that changes whenever a commit is made or a file that Git would list changes."""
    status = git(root, "status", "--porcelain=v1", "--untracked-files=all", "-z")
    state = hashlib.sha256((git(root, "rev-parse", "HEAD") + status).encode("utf-8"))
    for entry in status.split("\0"):
        path = root / entry[3:]
        if entry and path.is_file():
            details = path.stat()
            state.update(f"{details.st_size} {details.st_mtime_ns}".encode("utf-8"))
    return state.hexdigest()


def kept_file(root: Path) -> Path | None:
    path = git(root, "rev-parse", "--git-path", KEPT).strip()
    return (root / path).resolve() if path else None


def read_kept(path: Path | None) -> dict:
    """What was kept, and nothing if the file is missing or is not what this script writes."""
    try:
        kept = json.loads(path.read_text(encoding="utf-8")) if path else {}
    except (OSError, ValueError):
        return {}
    whole = isinstance(kept, dict) and all(
        isinstance(kept.get(name, kind()), kind) for name, kind in KEPT_PARTS.items())
    return kept if whole else {}


def write_kept(path: Path | None, kept: dict) -> None:
    if path:
        path.write_text(json.dumps(kept), encoding="utf-8")


def turn_of(kept: dict, session: str) -> dict:
    """What is kept of the turn of a session: what the checks found when it began, and whether
    it is going on."""
    turn = kept.get("turns", {}).get(session)
    return turn if isinstance(turn, dict) and isinstance(turn.get("before"), list) else {}


def keep_turn(kept: dict, session: str, before: list[str], going: bool) -> None:
    """Writes down what the checks found when a turn began, for the newest sessions."""
    turns = kept.setdefault("turns", {})
    turns.pop(session, None)
    turns[session] = {"before": before, "going": going}
    for old in list(turns)[:-KEPT_SESSIONS]:
        del turns[old]


def run_check(root: Path, script: str, *options: str) -> tuple[int, str]:
    result = subprocess.run([sys.executable, str(root / script), *options], cwd=root,
                            capture_output=True, check=False)
    return result.returncode, (result.stdout + result.stderr).decode("utf-8", "replace")


def found_by_check_repo(code: int, output: str) -> list[str]:
    """The checks that found something, each with what it found."""
    if code == 0:
        return []
    return [CHECK_REPO_FOUND,
            *(line for line in output.splitlines() if not line.endswith(": ok"))]


def found_by_format(code: int, output: str) -> list[str]:
    """The sources that are not formatted, or what the script said when it could not tell."""
    if code in (0, NO_CLANG_FORMAT):
        return []
    names = [line for line in output.splitlines() if line.startswith("not formatted: ")]
    return ["python tools/format.py --check:", *(names or output.splitlines()),
            "`python tools/format.py` formats them."]


def shortened(lines: list[str]) -> str:
    left = len(lines) - SHOWN_LINES
    return "\n".join(lines[:SHOWN_LINES] + ([f"... and {left} more lines"] if left > 0 else []))


def run_checks(root: Path) -> tuple[list[str], list[str]]:
    """What the checks of the repository find, and the notes on a check that did not run."""
    with ThreadPoolExecutor() as pool:
        checked = pool.submit(run_check, root, "tools/check_repo.py")
        formatted = pool.submit(run_check, root, "tools/format.py", "--check")
    problems = found_by_check_repo(*checked.result()) + found_by_format(*formatted.result())
    notes = (["tools/format.py found no clang-format, so the format of the sources was not"
              " checked."] if formatted.result()[0] == NO_CLANG_FORMAT else [])
    return problems, notes


def found_in(root: Path, state: str, path: Path | None, checks) -> tuple[list[str], list[str]]:
    """What the checks find in the repository as it is, and the notes on a check that did not
    run. A state that was checked is not checked again."""
    last = read_kept(path).get("checked", {})
    if last.get("state") == state and isinstance(last.get("problems"), list):
        return last["problems"], []
    problems, notes = checks(root)
    # Read again: the checks take seconds, and another session may have written meanwhile.
    kept = read_kept(path)
    kept["checked"] = {"state": state, "problems": problems}
    write_kept(path, kept)
    return problems, notes


def at_a_prompt(event: dict, checks=run_checks) -> None:
    """Before a turn: writes down what the checks find in the repository, so that the end of the
    turn can tell what the turn has made worse. It prints nothing, as the agent would be given
    that.

    A prompt changes nothing while a turn is going on, and nothing after a turn that was stopped
    before its end: what the agent has changed in such a turn is still its own. Claude Code calls
    it a prompt as well when a subagent reports, or when another session sends a message.
    """
    root = repository_of(event.get("cwd"))
    path = kept_file(root)
    session = str(event.get("session_id", ""))
    if turn_of(read_kept(path), session).get("going"):
        return
    problems, _ = found_in(root, state_of(root), path, checks)
    kept = read_kept(path)
    keep_turn(kept, session, problems, True)
    write_kept(path, kept)


def new_among(problems: list[str], before: list[str] | None) -> list[str]:
    """What the checks find that they had not found when the turn began.

    The line that counts the problems of a check changes with every one of them, so it says
    nothing. And without what was found when the turn began, nothing says that the turn has made
    anything worse.
    """
    if before is None:
        return []
    # Counted, since a second problem can have the words of the first, in another line.
    known = Counter(LINE_NUMBER.sub(":", line) for line in before)
    new = []
    for line in problems:
        same = LINE_NUMBER.sub(":", line)
        if known[same]:
            known[same] -= 1
        elif not COUNT.fullmatch(line):
            new.append(line)
    return new


def at_work(event: dict) -> bool:
    """Whether a subagent of the session, or the like, is still at work when its turn ends."""
    tasks = event.get("background_tasks")
    return isinstance(tasks, list) and any(
        isinstance(task, dict) and task.get("type") in WORKERS for task in tasks)


def answer_at_the_end(problems: list[str], new: list[str], notes: list[str], *, again: bool,
                      told: bool) -> tuple[int, str, str]:
    """The exit code, and what goes to the standard output and to the standard error.

    What the checks find that they had not found when the turn began, `new`, goes to the agent,
    which then does not stop. What was there before the turn, such as unfinished work of the
    owner, is not for the agent to put right: the person is told, once for what the checks find,
    `told`. The person is told as well if the agent has gone on because of this once already,
    `again`, and the turn ends: an agent that cannot put something right must not go round in
    circles.

    The person is told with "systemMessage", which the agent does not get. With
    "additionalContext" the agent got it, and went on again and again, up to the limit of
    Claude Code.
    """
    if new and not again:
        return BLOCK, "", (
            "Before this turn ends, the checks of the repository have to pass (AGENTS.md, \"A"
            " task is done when\"). They did not find this when the turn began, so put it"
            " right:\n" + shortened(new) + "\nWhat they found before the turn began is not"
            " yours to put right: leave those files as they are.")
    said = list(notes)
    if new:
        said = ["The checks of the repository still fail:", *problems, *notes]
    elif problems and not told:
        said = ["The checks of the repository fail, on what was there before this turn:",
                *problems, *notes]
    if not said:
        return 0, "", ""
    return 0, json.dumps({"systemMessage": shortened(said)}), ""


def end_of_turn(event: dict, checks=run_checks) -> tuple[int, str, str]:
    """Checks the repository, if it is not as the checks last saw it, and answers the event."""
    root = repository_of(event.get("cwd"))
    path = kept_file(root)
    session = str(event.get("session_id", ""))
    before = turn_of(read_kept(path), session).get("before")
    if at_work(event):
        return wait_for_the_end(root, path, session, before, checks)
    problems, notes = found_in(root, state_of(root), path, checks)
    kept = read_kept(path)
    answer = answer_at_the_end(problems, new_among(problems, before), notes,
                               again=bool(event.get("stop_hook_active")),
                               told=kept.get("told") == problems)
    kept_going = answer[0] == BLOCK
    if answer[1] or not problems:
        kept["told"] = problems
    # A turn that is kept going is still measured from its beginning. After any other end the
    # next turn begins here, also one that no prompt begins.
    keep_turn(kept, session, before if kept_going else problems, kept_going)
    write_kept(path, kept)
    return answer


def wait_for_the_end(root: Path, path: Path | None, session: str, before: list[str] | None,
                     checks) -> tuple[int, str, str]:
    """Answers the end of a turn that only waits for a subagent of the session: nothing yet.

    The turn goes on, measured from its beginning, and it ends after the subagent has reported,
    which is a prompt for Claude Code. What the subagent has made worse by then is the
    session's to put right, and what it has only half done now is nobody's yet.
    """
    if before is None:
        before, _ = found_in(root, state_of(root), path, checks)
    kept = read_kept(path)
    keep_turn(kept, session, before, True)
    write_kept(path, kept)
    return 0, "", ""


def at_the_end(event: dict) -> int:
    code, output, errors = end_of_turn(event)
    if output:
        print(output)
    if errors:
        print(errors, file=sys.stderr)
    return code


# --- The self-test ---------------------------------------------------------------------------

COMMIT_WITH_A_HERE_DOCUMENT = """git commit -m "$(cat <<'EOF'
Ask before ctest runs on the desktop

cmake --build is for PowerShell; PolarPins.exe needs a profile
EOF
)\""""
# The apostrophe would end the text, if the text were read as a part of the command.
COMMIT_WITH_A_HERE_STRING = """git commit -m @'
Don't run all the tests on the desktop

ctest --preset release
'@; git status"""
NOTES_IN_A_HERE_DOCUMENT = """cat > out/notes.txt <<'EOF'
cmake --build --preset release
ctest --preset release
EOF"""

# Each command with the tool that runs it, and the verdict that it has to meet.
SELF_TEST_COMMANDS = (
    (BASH, "cmake --build --preset release", CMAKE),
    (BASH, "cd build && cmake ..", CMAKE),
    (BASH, 'VERBOSE=1 "C:/Program Files/CMake/bin/cmake.exe" --version', CMAKE),
    (BASH, "if [ -d build ]; then cmake --build build; fi", CMAKE),
    (BASH, "version=$(cmake --version)", CMAKE),
    (BASH, "time cmake --build build \\\n  --target polarpins_tests", CMAKE),
    (POWERSHELL, "bash -c 'cmake --preset default'", CMAKE),
    (POWERSHELL, "cmake --build --preset release -- /m", None),
    (BASH, 'pwsh -NoProfile -Command "cmake --build --preset release"', None),
    (BASH, "grep -rn cmake docs && which cmake", None),
    (BASH, 'git commit -m "Run cmake; ctest comes later"', None),
    (BASH, COMMIT_WITH_A_HERE_DOCUMENT, None),
    (BASH, NOTES_IN_A_HERE_DOCUMENT, None),
    (BASH, NOTES_IN_A_HERE_DOCUMENT + "\ncmake --version", CMAKE),
    (POWERSHELL, COMMIT_WITH_A_HERE_STRING, None),
    # What Bash runs inside double quotes is a command as well, and what follows it is not.
    (BASH, 'out="$(cmake --build build -- /m 2>&1)"; echo "$out"', CMAKE),
    (BASH, 'echo "`cmake --version`"', CMAKE),
    (BASH, 'echo "built on $(date)cmake" "$(basename "$(pwd)")" cmake', None),
    (BASH, 'echo "$(basename "$(pwd)")"; cmake --version', CMAKE),
    (BASH, 'echo "$(date) ; cmake --version"', None),
    (BASH, "echo '$(cmake --version)'", None),
    (BASH, 'echo "`date`"; cmake --version', CMAKE),
    (POWERSHELL, '$version = "$(ctest --preset release)"', TESTS),
    # The command around such a command keeps its program and all its words.
    (BASH, '"$(pwd)/build/Release/PolarPins.exe" --no-welcome', START),
    (BASH, 'PATH="$(pwd)/build/Release:$PATH" PolarPins.exe', START),
    (BASH, 'CC="$(which cl)" cmake -S . -B build', CMAKE),
    (BASH, 'LOG="$(mktemp)" ctest --preset release', TESTS),
    (BASH, 'pwsh -File "$(pwd -W)/tools/coverage.ps1"', TESTS),
    (BASH, 'bash -c "cd $(pwd)/build && cmake .."', CMAKE),
    (BASH, 'pwsh -c "Set-Location $(pwd -W); ctest --preset release"', TESTS),
    (BASH, 'build/Release/PolarPins.exe "--theme=$(cat theme.txt)" --profile=/tmp/pins', None),
    (BASH, 'build/Release/PolarPins.exe --profile="$(mktemp -d)" --no-welcome', None),
    (BASH, 'build/Release/polarpins_smoke_tests.exe "--log=$(pwd)/log.txt" --filter=Backup',
     None),
    (BASH, r'git commit -m "Fix ($(date +%F)): never touch %APPDATA%\PolarPins"', None),
    # A comment ends with its line, whatever stands in it.
    (BASH, "# don't forget the build\ncmake --build build", CMAKE),
    (BASH, "echo ${#names[@]} # shift left: a << b\ncmake --build build", CMAKE),
    (BASH, "echo ${#names[@]}; cmake --version", CMAKE),
    (BASH, "echo issue#1; cmake --version", CMAKE),
    (BASH, "echo two\\ #words; cmake --version", CMAKE),
    (BASH, "git log --grep '#1' # cmake --build build", None),
    (POWERSHELL, "# don't forget the tests\nctest --preset release", TESTS),
    (POWERSHELL, "Write-Host one <# two #>; ctest --preset release", TESTS),
    (POWERSHELL, "Write-Host one <# two; ctest --preset release #>", None),
    # cmd.exe has no such comments, and one kind of quotes.
    (BASH, 'cmd //c "echo one #two & ctest --preset release"', TESTS),
    (POWERSHELL, 'cmd /c "echo it\'s done & ctest --preset release"', TESTS),
    (POWERSHELL, 'cmd /c "echo one; ctest --preset release"', None),
    (POWERSHELL, "cmd /c 'echo $(ctest --preset release)'", None),
    (POWERSHELL, 'cmd /c "(ctest --preset release)"', TESTS),
    (POWERSHELL, "cmd /c 'echo one`ctest --preset release'", None),
    (POWERSHELL, "cmd /c \"bash -c 'cmake --build build'\"", CMAKE),
    (BASH, "cat <#1; cmake --version #>", CMAKE),
    # Bash runs the commands in a here-document whose end word has no quotes.
    (BASH, "cat <<EOF\nversion: $(cmake --version)\nEOF", CMAKE),
    (BASH, "cat <<'EOF'\nversion: $(cmake --version)\nEOF", None),
    (BASH, 'cat <<EOF\nsay "it\'s $(cmake --version)"\nEOF', CMAKE),
    (BASH, "echo $((1 << 2))\ncat <<EOF\ncmake --build build\nEOF\nctest --preset release", TESTS),
    # Two signs for "less than" are a here-document only outside quotes and outside arithmetic.
    (BASH, 'python -c "print(1 << 3)"\ncmake --build build', CMAKE),
    (BASH, "echo $((1 << count))\ncmake --build build", CMAKE),
    (BASH, 'cat <<< "cmake --version"\ncmake --build build', CMAKE),
    (BASH, "cat <<<EOF\ncmake --build build", CMAKE),
    (BASH, 'echo "$((1 << count))"\ncmake --build build', CMAKE),
    (BASH, 'echo "$( (cd build) ; cmake --version)"', CMAKE),
    (BASH, "cat <<ONE <<'TWO'\ncmake\nONE\ncmake\nTWO\nctest --preset release", TESTS),
    # Git Bash changes the arguments before another shell reads them, unless they are one text.
    (BASH, "pwsh -c cmake --build build -- /m", CMAKE),
    (BASH, "pwsh -c cmake --version", CMAKE),
    (BASH, "cmd //c cmake --build build -- /m", CMAKE),
    (BASH, r'pwsh -File "tools\coverage.ps1" -Files', TESTS),
    (POWERSHELL, "cmake --build --preset release --target RUN_TESTS", TESTS),
    (POWERSHELL, "cmake --build build --config Release -t polarpins_tests test", TESTS),
    (POWERSHELL, "cmake --build --preset release --target=run_tests", TESTS),
    (POWERSHELL, "cmake --workflow --preset release", TESTS),
    (POWERSHELL, "cmake --build --preset release --target polarpins_tests", None),
    (POWERSHELL, "cmake --build --preset release --target polarpins_tests --config test", None),
    (POWERSHELL, "cmake --build test", None),
    (POWERSHELL, "cmake --build out/build-t test", None),
    (POWERSHELL, "cmake --workflow --list-presets", None),
    (POWERSHELL, "cmake -S test -B out/build-test -T test", None),
    (POWERSHELL, "ctest --preset release", TESTS),
    (POWERSHELL, "$log = ctest --preset release", TESTS),
    (BASH, "cd build && ctest -C Release", TESTS),
    (POWERSHELL, r".\tools\coverage.ps1 -Files", TESTS),
    (BASH, "pwsh -File tools/coverage.ps1", TESTS),
    (POWERSHELL, r"build\Release\polarpins_smoke_tests.exe", TESTS),
    (POWERSHELL, r"& 'build\Release\polarpins_integration_tests.exe' --no-sounds", TESTS),
    (POWERSHELL, r"build\Release\polarpins_smoke_tests.exe --filter=Backup", None),
    (POWERSHELL, r"build\Release\polarpins_integration_tests.exe --list", None),
    (POWERSHELL, r"build\Release\polarpins_tests.exe", None),
    (POWERSHELL, r".\tools\tests_in_sandbox.ps1 -Filter CropBoard", None),
    (POWERSHELL, r"Get-Content tools\coverage.ps1 | Select-Object -First 20", None),
    (BASH, "git log --oneline -- tools/coverage.ps1", None),
    (POWERSHELL, r"& build\Release\PolarPins.exe", START),
    (POWERSHELL, r"Start-Process build\Release\PolarPins.exe -ArgumentList '--no-welcome'",
     START),
    (BASH, "./build/Release/PolarPins.exe --quit", START),
    (POWERSHELL, r"& build\Release\PolarPins.exe --profile=$env:TEMP\pins --no-welcome", None),
    (POWERSHELL, r'Start-Process build\Release\PolarPins.exe -ArgumentList "--theme=dark'
                 r' --profile=$folder"', None),
    (POWERSHELL, r"Get-Item build\Release\PolarPins.exe", None),
    # A profile of its own is not the real one.
    (POWERSHELL, r"build\Release\PolarPins.exe --profile=$env:APPDATA\PolarPins", REAL_START),
    (POWERSHELL, r'& build\Release\PolarPins.exe "--profile=C:\Users\some one\AppData\Roaming'
                 r'\PolarPins" --no-welcome', REAL_START),
    (BASH, 'build/Release/PolarPins.exe --no-welcome --profile="$APPDATA/PolarPins"',
     REAL_START),
    (POWERSHELL, r"build\Release\PolarPins.exe --profile=$env:TEMP\pins"
                 r" --restore=$env:APPDATA\PolarPins\backup.zip", NAMED),
    (POWERSHELL, r"build\Release\PolarPins.exe --profile=$env:TEMP\pins"
                 r" $env:APPDATA\PolarPins\photo.jpg", NAMED),
    (POWERSHELL, r'Start-Process build\Release\PolarPins.exe -ArgumentList "--profile=$folder'
                 r' --restore=$env:APPDATA\PolarPins\backup.zip"', NAMED),
    # The program takes the last folder that it is given, and the real profile for an empty one.
    (POWERSHELL, r"build\Release\PolarPins.exe --profile=$env:TEMP\pins"
                 r" --profile=$env:APPDATA\PolarPins", REAL_START),
    (POWERSHELL, r"& build\Release\PolarPins.exe --profile=(Join-Path $env:TEMP pins)", START),
    (POWERSHELL, r"build\Release\PolarPins.exe --profile= --no-welcome", START),
    (POWERSHELL, r'build\Release\PolarPins.exe "--profile=  "', START),
    (POWERSHELL, r"build\Release\PolarPins.exe --profile= --profile=$env:TEMP\pins", None),
    (POWERSHELL, r"& build\Release\PolarPins.exe --profile=$(Join-Path $env:TEMP pins)", None),
    (POWERSHELL, r"Copy-Item $env:APPDATA\PolarPins $copy -Recurse", NAMED),
    (POWERSHELL, "Get-ChildItem (Join-Path $env:APPDATA PolarPins)", NAMED),
    (BASH, 'ls "$APPDATA/PolarPins"', NAMED),
    (BASH, "ls ~/AppData/Local/Packages/Someone.PolarPins_1a2b/LocalState/PolarPins",
     NAMED),
    # A start without a profile is refused, whatever else the command does.
    (POWERSHELL, r"Copy-Item $env:APPDATA\PolarPins $copy -Recurse; build\Release\PolarPins.exe",
     START),
    (BASH, "git log --grep 'AppData/Roaming/PolarPins'", None),
    (POWERSHELL, r"Remove-Item $env:APPDATA\PolarPins-trial -Recurse", None),
    (POWERSHELL, r"Remove-Item $env:TEMP\PolarPins -Recurse", None),
)

SELF_TEST_FILES = (
    (r"C:\Users\someone\AppData\Roaming\PolarPins\photos.ini", WRITE),
    ("C:/Users/someone/AppData/Roaming/PolarPins/languages/german.ini", WRITE),
    (r"C:\Users\someone\AppData\Local\Packages\Someone.PolarPins_1a2b\LocalState\PolarPins"
     r"\photos.ini", WRITE),
    (r"C:\Users\someone\AppData\Roaming\PolarPins.old\photos.ini", None),
    (r"C:\Users\someone\AppData\Local\Temp\copy\PolarPins\photos.ini", None),
    (r"D:\Projects\PolarPins\src\app\main.cpp", None),
)


# By these words the person knows that the checks fail on what a turn has not made.
WAS_THERE = "before this turn"


def self_test_of_the_end(check) -> None:
    problem = "build: 1 problem(s)"
    check("check_repo.py: what it found, without the checks that passed",
          found_by_check_repo(1, f"links: ok\n{problem}\n  a.cpp is not built\n")
          == [CHECK_REPO_FOUND, problem, "  a.cpp is not built"])
    check("check_repo.py: nothing when it passed", not found_by_check_repo(0, "links: ok\n"))
    check("format.py: the sources that are not formatted",
          found_by_format(1, "clang-format 22\nnot formatted: src/a.cpp\n  -x\n1 sources\n")[1:2]
          == ["not formatted: src/a.cpp"])
    check("format.py: nothing without clang-format", not found_by_format(NO_CLANG_FORMAT, "no"))
    check("format.py: what it said when it broke",
          "Traceback" in found_by_format(1, "Traceback\n")[1])

    code, output, errors = answer_at_the_end([problem, "  b"], ["  b"], [], again=False,
                                             told=False)
    check("what a turn has made worse keeps the agent going, and nothing else is named",
          code == BLOCK and not output and "  b\n" in errors and problem not in errors)
    code, output, errors = answer_at_the_end([problem, "  b"], ["  b"], [], again=True, told=True)
    check("the second time the person is told all of it, and the agent is not",
          code == 0 and not errors and list(json.loads(output)) == ["systemMessage"]
          and "still fail" in output and problem in output)
    code, output, errors = answer_at_the_end([problem], [], [], again=False, told=False)
    check("what was there before the turn is for the person", code == 0 and not errors
          and list(json.loads(output)) == ["systemMessage"] and WAS_THERE in output)
    check("and the person is told once",
          answer_at_the_end([problem], [], [], again=False, told=True) == (0, "", ""))
    code, output, errors = answer_at_the_end([], [], ["no clang-format"], again=False, told=False)
    check("a check that did not run is named", code == 0 and "no clang-format" in output)
    check("nothing is said when all is well",
          answer_at_the_end([], [], [], again=False, told=False) == (0, "", ""))
    check("the line that counts the problems of a check is not a problem",
          not new_among([problem, "  a"], ["build: 2 problem(s)", "  a", "  b"])
          and new_among(["  a", "  c"], ["  a"]) == ["  c"] and not new_among(["  a"], None))
    check("a problem is the same in another line of its file",
          not new_among(["  docs/a.md:14: b.md is missing"], ["  docs/a.md:12: b.md is missing"])
          and new_among(["  docs/a.md:14: c.md is missing"], ["  docs/a.md:14: b.md is missing"]))
    twice = ["  docs/a.md:12: b.md is missing", "  docs/a.md:40: b.md is missing"]
    check("but not a second problem with the words of the first, nor one in another file",
          new_among(twice, twice[:1]) == twice[1:]
          and new_among(["  docs/a2.md: b.md is missing"], ["  docs/a1.md: b.md is missing"]))
    check("a subagent at work is told from a command that runs on",
          all(at_work({"background_tasks": [{"type": "shell"}, {"type": kind}]})
              for kind in ("subagent", "workflow", "teammate"))
          and not at_work({"background_tasks": [{"type": "shell"}, "odd"]})
          and not at_work({}) and not at_work({"background_tasks": "odd"}))
    many = shortened([str(number) for number in range(SHOWN_LINES + 5)])
    check("a long list is cut", many.endswith("... and 5 more lines")
          and len(many.splitlines()) == SHOWN_LINES + 1)

    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        subprocess.run(["git", "init", "--quiet"], cwd=root, check=True, capture_output=True)
        empty = state_of(root)
        (root / "a.txt").write_text("one", encoding="utf-8")
        one = state_of(root)
        (root / "a.txt").write_text("three", encoding="utf-8")
        check("the state changes with a new file and with a changed one",
              len({empty, one, state_of(root)}) == 3)
        check("the state stays while nothing changes", state_of(root) == state_of(root))
        check("what is kept is in the folder of Git",
              kept_file(root) == (root / ".git" / KEPT).resolve())
        check("a folder of this repository is checked by its own checks",
              repository_of(str(ROOT / "tools")) == Path(git(ROOT, "rev-parse",
                                                           "--show-toplevel").strip()))
        check("another folder is checked by the checks beside this script",
              repository_of(folder) == ROOT and repository_of(None) == ROOT)
        self_test_of_the_turns(check, root)
        self_test_of_what_is_kept(check, root)
        self_test_of_the_script(check, root)


def self_test_of_the_turns(check, root: Path) -> None:
    """Turns of sessions in a made-up repository, whose checks find what `found` says."""
    # With its own check script, the folder counts as a copy of the repository.
    (root / "tools").mkdir()
    (root / "tools" / "check_repo.py").write_text("", encoding="utf-8")
    found: list[str] = []
    runs: list[Path] = []

    def checks(folder: Path) -> tuple[list[str], list[str]]:
        runs.append(folder)
        counted = [CHECK_REPO_FOUND, f"build: {len(found)} problem(s)", *found]
        return (counted if found else []), []

    def prompt(session: str) -> None:
        at_a_prompt({"cwd": str(root), "session_id": session}, checks)

    def end(session: str, again: bool = False, task: str = "") -> tuple[int, str, str]:
        return end_of_turn({"cwd": str(root), "session_id": session, "stop_hook_active": again,
                            "background_tasks": [{"type": task}] if task else []}, checks)

    def leave(source: str) -> str:
        """Somebody leaves a source that the checks refuse: the line that they have about it."""
        found.append(f"  {source}: not in CMakeLists.txt")
        (root / source).write_text(source, encoding="utf-8")
        return found[-1]

    owners = leave("owner.cpp")
    prompt("one")
    code, output, errors = end("one")
    check("a turn is not kept going by what was there before it",
          code == 0 and not errors and WAS_THERE in output and owners in output)
    prompt("one")
    check("the person is told once, and a state is checked once",
          end("one") == (0, "", "") and len(runs) == 1)

    prompt("one")
    agents = leave("agent.cpp")
    code, output, errors = end("one")
    check("a turn is kept going by what it has made worse, and is told only that",
          code == BLOCK and agents in errors and owners not in errors)
    prompt("one")
    code, output, errors = end("one", again=True)
    check("a prompt in a turn that is going on changes nothing: the person is told then",
          code == 0 and "still fail" in output and agents in output)
    check("a turn that no prompt begins, and that changes nothing, says nothing",
          end("one") == (0, "", ""))
    leave("second.cpp")
    check("what such a turn makes worse counts from the end of the turn before",
          end("one")[0] == BLOCK)
    end("one", again=True)

    third = leave("third.cpp")
    prompt("one")
    code, output, errors = end("one")
    check("what changes between two turns was there before the next one",
          code == 0 and WAS_THERE in output and third in output)

    prompt("two")
    fourth = leave("fourth.cpp")
    end("one")
    code, output, errors = end("two")
    check("the end of a turn of one session is not the start of a turn of another",
          code == BLOCK and fourth in errors)
    end("one", again=True)
    end("two", again=True)
    fifth = leave("fifth.cpp")
    code, output, errors = end("three")
    check("without what the checks found when a turn began, nobody is kept going",
          code == 0 and fifth in output)

    prompt("one")
    found.remove(owners)
    (root / "owner.cpp").unlink()
    check("a turn that puts right what was there before is not kept going", end("one")[0] == 0)
    prompt("one")
    sixth = leave("sixth.cpp")
    prompt("one")
    check("a prompt before the first end of a turn does not begin it anew",
          end("one")[0] == BLOCK and sixth in end("one", again=True)[1])

    prompt("one")
    mine = leave("mine.cpp")
    check("a turn that waits for a subagent is not at its end yet",
          end("one", task="subagent") == (0, "", "") and end("one", task="teammate") == (0, "", ""))
    theirs = leave("subagent.cpp")
    prompt("one")
    code, output, errors = end("one")
    check("what a session and its subagent have left is the session's to put right",
          code == BLOCK and mine in errors and theirs in errors)
    end("one", again=True)
    check("a session that is not known and waits for a subagent begins its turn there",
          end("five", task="subagent") == (0, "", "") and not end("five")[2])
    later = leave("later.cpp")
    check("and is kept going by what comes after that", later in end("five")[2])
    end("five", again=True)
    prompt("one")
    end("one", task="shell")
    leave("meanwhile.cpp")
    prompt("one")
    check("what is left while only a command runs on was there before the next turn",
          end("one")[0] == 0)

    def alone() -> tuple[int, str, str]:
        """A turn after which one source that the checks refuse lies there, left by another."""
        found.clear()
        leave("alone.cpp")
        prompt("one")
        return end("one")

    check("the person is told", WAS_THERE in alone()[1])
    prompt("one")
    found.clear()
    (root / "alone.cpp").write_text("put right", encoding="utf-8")
    check("checks that pass say nothing", end("one") == (0, "", ""))
    check("what comes back after it was put right is told again",
          WAS_THERE in alone()[1])


def self_test_of_what_is_kept(check, root: Path) -> None:
    """The file that the script keeps in the made-up repository, and what may stand in it."""

    def meanwhile(_: Path) -> tuple[list[str], list[str]]:
        """Checks during which another session begins a turn."""
        late = read_kept(kept_file(root))
        keep_turn(late, "late", [], True)
        write_kept(kept_file(root), late)
        return [], []

    found_in(root, "a state that was not checked", kept_file(root), meanwhile)
    check("what another session writes down while the checks run is kept",
          turn_of(read_kept(kept_file(root)), "late").get("going"))

    kept: dict = {}
    for number in range(KEPT_SESSIONS + 5):
        keep_turn(kept, str(number), [], False)
    keep_turn(kept, "7", [], True)
    check("the newest sessions are kept", next(iter(kept["turns"])) == "5"
          and list(kept["turns"])[-1] == "7" and len(kept["turns"]) == KEPT_SESSIONS)

    def reads(text: str) -> dict:
        (root / "kept.json").write_text(text, encoding="utf-8")
        return read_kept(root / "kept.json")

    odd = ("[1]", '{"turns": null}', '{"checked": []}', '{"told": 1}', "no JSON")
    check("a file that this script did not write keeps nothing",
          not any(reads(text) for text in odd) and not read_kept(root / "missing"))
    kept = reads('{"turns": {"one": 5, "two": {"before": 1}}}')
    check("nor is a turn kept that is not one",
          not turn_of(kept, "one") and not turn_of(kept, "two"))


def self_test_of_the_script(check, root: Path) -> None:
    """The script as Claude Code starts it, with an event on its standard input."""

    def answer(event: dict) -> tuple[int, str]:
        """What the script answers when Claude Code starts it with an event."""
        result = subprocess.run([sys.executable, __file__], input=json.dumps(event).encode(),
                                capture_output=True, check=False)
        return result.returncode, result.stdout.decode("utf-8")

    code, output = answer({"hook_event_name": "PreToolUse", "tool_name": BASH,
                           "tool_input": {"command": "cmake --version"}})
    check("the script refuses a tool on its standard output", code == 0
          and json.loads(output)["hookSpecificOutput"]["permissionDecision"] == "deny")
    code, output = answer({"hook_event_name": "UserPromptSubmit", "cwd": str(root),
                           "session_id": "four"})
    check("at a prompt it says nothing, and writes down what the checks find",
          (code, output) == (0, "") and turn_of(read_kept(kept_file(root)), "four").get("going"))
    check("an event that it does not know is none of its business",
          answer({"hook_event_name": "Notification"}) == (0, ""))


def self_test() -> int:
    failed = False

    def check(name: str, passed: bool) -> None:
        nonlocal failed
        failed = failed or not passed
        print(f"{'ok    ' if passed else 'FAIL  '} {name}")

    def named(verdict: Verdict | None) -> str:
        return f"{verdict.rule} {verdict.decision}" if verdict else "nothing"

    for shell, line, expected in SELF_TEST_COMMANDS:
        check(f"{named(expected):13} {shell}: {line.splitlines()[0]}",
              verdict_on_command(shell, line) == expected)
    for path, expected in SELF_TEST_FILES:
        check(f"{named(expected):13} {path}", verdict_on_file(path) == expected)
    self_test_of_the_end(check)
    return 1 if failed else 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--self-test", action="store_true",
                        help="check the rules, with made-up commands and files")
    if parser.parse_args().self_test:
        return self_test()
    event = json.loads(sys.stdin.buffer.read().decode("utf-8", "replace"))
    handlers = {"PreToolUse": before_a_tool, "UserPromptSubmit": at_a_prompt, "Stop": at_the_end}
    handler = handlers.get(event.get("hook_event_name"))
    # The exit code of the event: a handler that has nothing to say about it returns none.
    return (handler(event) or 0) if handler else 0


if __name__ == "__main__":
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    try:
        sys.exit(main())
    except Exception as error:  # A hook that breaks must not stop every tool of the agent.
        print(f"tools/claude_hooks.py broke: {error!r}", file=sys.stderr)
        sys.exit(1)

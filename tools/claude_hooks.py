#!/usr/bin/env python3
r"""The hooks of Claude Code: .claude/settings.json has it run this script.

A rule in AGENTS.md is kept as long as an agent remembers it. Claude Code asks this script before
it runs a command or writes a file, and when it is about to end its turn, so these are kept always:

- cmake: CMake is not run in the Bash tool. Git Bash turns `/m` into a path, the build fails, and
  the tests then run the old program (docs/lessons.md, "Git Bash and PowerShell"). The PowerShell
  tool runs it.
- profile: PolarPins.exe is not started without `--profile=`, and no file is written into the
  profile of the user, `%APPDATA%\PolarPins` or that of the copy from the Store. A command that
  names that profile is put before the person at the computer: an agent may copy it, to work on
  the copy, and this script cannot tell a copy from a change.
- tests: `ctest`, `tools/coverage.ps1`, and the integration tests and the smoke tests without
  `--filter` are put before the person as well. They open hundreds of windows on the desktop, and
  every program there stops answering meanwhile (docs/decisions/0079).
  `tools/tests_in_sandbox.ps1` runs them where they disturb nobody.
- checks: when a turn ends and the repository is not as the checks last saw it,
  `tools/check_repo.py` and `tools/format.py --check` run. If the turn has changed the repository,
  Claude Code is told what they found, and goes on once to put it right. If they still fail then,
  or if they fail on what was there before the turn, the person is told, and the turn ends. To
  know what a turn has changed, the script writes down the state of the repository at every
  prompt.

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
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from itertools import dropwhile
from pathlib import Path
from typing import Iterator

ROOT = Path(__file__).resolve().parent.parent

BASH, POWERSHELL = "Bash", "PowerShell"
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
    "PolarPins.exe without --profile= uses the profile of the person at the computer. Start it"
    " with --profile= and a temporary folder, on a hidden desktop (AGENTS.md, \"Do not disturb"
    " the person at the computer\").")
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
ESCAPES = {BASH: "\\", POWERSHELL: "`"}
BREAKS = {BASH: ";|&\n(){}`", POWERSHELL: ";|&\n(){}"}
# Words that stand before the program of a command, and programs that start the one after them.
BEFORE_A_PROGRAM = ("then", "do", "else", "elif", "if", "while", "until", "!", ".", "time",
                    "exec", "nohup", "winpty", "env")
ASSIGNMENT = re.compile(r"[A-Za-z_]\w*=.*")
# These start a program that is named anywhere after them, among their own options.
STARTERS = ("start", "start-process", "saps")
# A shell in a command, and how the text that it is given is read. cmd.exe changes no argument, so
# what it starts is read as PowerShell would start it.
SHELLS = {"bash": BASH, "sh": BASH, "pwsh": POWERSHELL, "powershell": POWERSHELL,
          "cmd": POWERSHELL}
SHELL_TEXT_FOLLOWS = re.compile(r"-c|-lc|-ic|-command|-file|-f|//?[ck]", re.IGNORECASE)
HERE_DOCUMENT = re.compile(r"<<-?[ \t]*(['\"]?)(\w+)\1")
HERE_STRING = re.compile(r"@(['\"])\s*$")
# The option that gives the program a profile, with its folder: up to the next option.
PROFILE_OPTION = re.compile(r"--profile=(.*?)(?= --|$)")
# The targets that run every test, among the words of a build by CMake.
ALL_TESTS = re.compile(r"(?:^| )(?:RUN_TESTS|test)(?: |$)", re.IGNORECASE)


@dataclass(frozen=True)
class Start:
    """A program that a command starts: the shell that starts it, its name and the other words."""

    shell: str
    name: str
    words: tuple[str, ...]


class Words:
    """Splits a command line into its commands, and each command into its words.

    Quotes keep a text together, so that the message of a commit which names a program is not
    taken for a start of that program. Two things of Bash are read as Bash reads them. A command
    inside double quotes, as in "$(...)", is a command. And the text of a here-document, which a
    command hands to a program on lines of their own, is not read: it can name any program
    without starting it.
    """

    def __init__(self, shell: str) -> None:
        self.shell = shell
        self.commands: list[list[str]] = [[]]
        self.word: str | None = None
        self.quote = ""
        # The brackets that are open in a command inside double quotes: the letter that closes
        # each, and whether the quoted text goes on after it.
        self.inside: list[tuple[str, bool]] = []
        # The words that end the here-documents which begin on the line that is being read.
        self.ends: list[str] = []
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
        if self.quote:
            return self.take_quoted(line, position)
        taken = self.take_of_bash(line, position) if self.shell == BASH else 0
        if not taken:
            self.take_plain(letter)
        return taken or 1

    def escapes(self, following: str) -> bool:
        if not following or self.quote == "'":
            return False
        # In the double quotes of Bash a backslash stays, but before these: so those of a path do.
        return not (self.shell == BASH and self.quote == '"') or following in '$`"\\\n'

    def take_quoted(self, line: str, position: int) -> int:
        letter = line[position]
        if letter == self.quote:
            self.quote = ""
            return 1
        command = line.startswith("$(", position) and not line.startswith("$((", position)
        if not ((command or letter == "`") and self.shell == BASH and self.quote == '"'):
            self.add(letter)
            return 1
        # Bash runs what follows as a command, and the quoted text goes on after it.
        self.inside.append((")" if command else "`", True))
        self.quote = ""
        self.new_command()
        return 2 if command else 1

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
        self.ends.append(match.group(2))
        self.end_word()
        return match.end() - position

    def skip_here_documents(self, line: str, position: int) -> int:
        """Goes past the texts of the here-documents that began on the line which ends here."""
        end = position
        for word in self.ends:
            end = end_of_here_document(line, end, word)
        self.ends = []
        self.new_command()
        return min(end + 1, len(line)) - position

    def take_plain(self, letter: str) -> None:
        goes_on = self.closes(letter)
        if letter in "\"'":
            self.quote = letter
            self.add("")
        elif letter in BREAKS[self.shell]:
            # The text that goes on after a command inside double quotes is not a program: the
            # empty word stands where the program of a command would.
            self.new_command(*[""] * goes_on)
        elif letter.isspace():
            self.end_word()
        else:
            self.add(letter)

    def closes(self, letter: str) -> bool:
        """Follows the brackets of a command inside double quotes, and says whether this letter
        ends that command, so that the quoted text goes on."""
        if not self.inside:
            return False
        if letter == "(":
            self.inside.append((")", False))
        elif letter == self.inside[-1][0] and self.inside.pop()[1]:
            self.quote = '"'
            return True
        return False

    def add(self, text: str) -> None:
        self.word = (self.word or "") + text

    def end_word(self) -> None:
        if self.word is not None:
            self.commands[-1].append(self.word)
        self.word = None

    def new_command(self, *words: str) -> None:
        self.end_word()
        self.commands.append(list(words))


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
    """The name of a program as the rules have it: no folder, no .exe, in small letters."""
    return re.split(r"[\\/]", word)[-1].lower().removesuffix(".exe")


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
            yield from starts(" ".join(given), SHELLS[name], by == BASH and len(given) > 1)
        else:
            yield Start(by, name, tuple(words[1:]))


# --- The rules -------------------------------------------------------------------------------

def verdict_on_the_program(said: str) -> Verdict | None:
    """On a start of PolarPins.exe: it needs a profile of its own, which is not the real one."""
    profile = PROFILE_OPTION.search(said)
    if not profile:
        return START
    return REAL_START if REAL_PROFILE.search(profile.group(1)) else None


def verdict_on_start(start: Start) -> Verdict | None:
    said = " ".join(start.words)
    if start.name == "cmake" and start.shell == BASH:
        return CMAKE
    if start.name == "polarpins" and verdict_on_the_program(said):
        return verdict_on_the_program(said)
    if start.name in ("ctest", "coverage.ps1"):
        return TESTS
    # The build by Visual Studio has a target that runs ctest.
    if start.name == "cmake" and "--build" in said and ALL_TESTS.search(said):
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
    if tool in ESCAPES:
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
# For how many sessions the state at the start of their turn is kept.
KEPT_SESSIONS = 20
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
    """What was kept, and nothing if the file is missing or is not what this script wrote."""
    try:
        kept = json.loads(path.read_text(encoding="utf-8")) if path else {}
    except (OSError, ValueError):
        return {}
    return kept if isinstance(kept, dict) else {}


def write_kept(path: Path | None, kept: dict) -> None:
    if path:
        path.write_text(json.dumps(kept), encoding="utf-8")


def begin_turn(kept: dict, session: str, state: str) -> None:
    """Writes down the state that a turn of a session begins with, for the newest sessions."""
    turns = kept.setdefault("turns", {})
    turns.pop(session, None)
    turns[session] = state
    for old in list(turns)[:-KEPT_SESSIONS]:
        del turns[old]


def at_a_prompt(event: dict) -> int:
    """Before a turn: writes down what the repository is like, so that the end of the turn can
    tell what the turn has changed. It prints nothing, as the agent would be given that."""
    root = repository_of(event.get("cwd"))
    path = kept_file(root)
    kept = read_kept(path)
    begin_turn(kept, str(event.get("session_id", "")), state_of(root))
    write_kept(path, kept)
    return 0


def run_check(root: Path, script: str, *options: str) -> tuple[int, str]:
    result = subprocess.run([sys.executable, str(root / script), *options], cwd=root,
                            capture_output=True, check=False)
    return result.returncode, (result.stdout + result.stderr).decode("utf-8", "replace")


def found_by_check_repo(code: int, output: str) -> list[str]:
    """The checks that found something, each with what it found."""
    if code == 0:
        return []
    return ["python tools/check_repo.py:",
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


def answer_at_the_end(problems: list[str], notes: list[str], *, touched: bool, again: bool,
                      told: bool) -> tuple[int, str, str]:
    """The exit code, and what goes to the standard output and to the standard error.

    What the checks found goes to the agent, which then does not stop, if the turn has changed
    the repository: `touched`. What was there before the turn, such as unfinished work of the
    owner, is not for the agent to put right, so the person is told instead, once: `told`. The
    person is told as well if the agent has gone on because of this once already, `again`, and
    the turn ends: an agent that cannot put something right must not go round in circles.

    The person is told with "systemMessage", which the agent does not get. With
    "additionalContext" the agent got it, and went on again and again, up to the limit of
    Claude Code.
    """
    if problems and touched and not again:
        return BLOCK, "", (
            "Before this turn ends, the checks of the repository have to pass (AGENTS.md, \"A"
            " task is done when\"). Put right what you have changed in this turn. Where a check"
            " is about a file that you have not changed, leave the file as it is, and say so:\n"
            + shortened(problems))
    said = list(notes)
    if problems and again:
        said = ["The checks of the repository still fail:", *problems, *notes]
    elif problems and not told:
        said = ["The checks of the repository fail, on what this turn has not changed:",
                *problems, *notes]
    if not said:
        return 0, "", ""
    return 0, json.dumps({"systemMessage": shortened(said)}), ""


def end_of_turn(event: dict, checks=run_checks) -> tuple[int, str, str]:
    """Checks the repository if it is not as the checks last saw it, and answers the event."""
    root = repository_of(event.get("cwd"))
    state = state_of(root)
    path = kept_file(root)
    kept = read_kept(path)
    session = str(event.get("session_id", ""))
    # Without a state from the start of the turn, nothing says that the turn changed anything.
    touched = kept.get("turns", {}).get(session, state) != state
    last = kept.get("checked", {})
    if last.get("state") == state:
        problems, notes, told = last.get("problems", []), [], bool(last.get("told"))
    else:
        (problems, notes), told = checks(root), False
    answer = answer_at_the_end(problems, notes, touched=touched,
                               again=bool(event.get("stop_hook_active")), told=told)
    kept["checked"] = {"state": state, "problems": problems,
                       "told": told or bool(problems and answer[1])}
    # What the agent does after it was kept going counts from here.
    begin_turn(kept, session, state)
    write_kept(path, kept)
    return answer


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
    (BASH, "cmd //c cmake --build build -- /m", CMAKE),
    (BASH, r'pwsh -File "tools\coverage.ps1" -Files', TESTS),
    (POWERSHELL, "cmake --build --preset release --target RUN_TESTS", TESTS),
    (POWERSHELL, "cmake --build build --config Release -t polarpins_tests test", TESTS),
    (POWERSHELL, "cmake --build --preset release --target polarpins_tests", None),
    (POWERSHELL, "cmake -S test -B out/build-test", None),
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


def self_test_of_the_end(check) -> None:
    problem = "build: 1 problem(s)"
    check("check_repo.py: what it found, without the checks that passed",
          found_by_check_repo(1, f"links: ok\n{problem}\n  a.cpp is not built\n")
          == ["python tools/check_repo.py:", problem, "  a.cpp is not built"])
    check("check_repo.py: nothing when it passed", not found_by_check_repo(0, "links: ok\n"))
    check("format.py: the sources that are not formatted",
          found_by_format(1, "clang-format 22\nnot formatted: src/a.cpp\n  -x\n1 sources\n")[1:2]
          == ["not formatted: src/a.cpp"])
    check("format.py: nothing without clang-format", not found_by_format(NO_CLANG_FORMAT, "no"))
    check("format.py: what it said when it broke",
          "Traceback" in found_by_format(1, "Traceback\n")[1])

    code, output, errors = answer_at_the_end([problem], [], touched=True, again=False, told=False)
    check("problems of a turn that changed something keep the agent going",
          code == BLOCK and not output and problem in errors)
    code, output, errors = answer_at_the_end([problem], [], touched=True, again=True, told=False)
    check("the second time the person is told, and the agent is not", code == 0 and not errors
          and list(json.loads(output)) == ["systemMessage"] and "still fail" in output)
    code, output, errors = answer_at_the_end([problem], [], touched=False, again=False, told=False)
    check("problems that the turn did not make are for the person", code == 0 and not errors
          and list(json.loads(output)) == ["systemMessage"] and "has not changed" in output)
    check("and the person is told once", answer_at_the_end(
        [problem], [], touched=False, again=False, told=True) == (0, "", ""))
    code, output, errors = answer_at_the_end([], ["no clang-format"], touched=True, again=False,
                                             told=False)
    check("a check that did not run is named", code == 0 and "no clang-format" in output)
    check("nothing is said when all is well", answer_at_the_end(
        [], [], touched=True, again=False, told=False) == (0, "", ""))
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


def self_test_of_the_turns(check, root: Path) -> None:
    """Turns of two sessions in a made-up repository, whose checks find what `found` says."""
    # With its own check script, the folder counts as a copy of the repository.
    (root / "tools").mkdir()
    (root / "tools" / "check_repo.py").write_text("", encoding="utf-8")
    found: list[str] = ["unfinished work of the owner"]
    runs: list[Path] = []

    def checks(folder: Path) -> tuple[list[str], list[str]]:
        runs.append(folder)
        return list(found), []

    def prompt(session: str) -> None:
        at_a_prompt({"cwd": str(root), "session_id": session})

    def end(session: str, again: bool = False) -> tuple[int, str, str]:
        return end_of_turn({"cwd": str(root), "session_id": session, "stop_hook_active": again},
                           checks)

    def change(text: str) -> None:
        (root / "a.txt").write_text(text, encoding="utf-8")

    prompt("one")
    code, output, errors = end("one")
    check("a turn that changed nothing is not kept going by what was there before",
          code == 0 and not errors and "has not changed" in output)
    prompt("one")
    check("the person is told once about a state, and it is checked once",
          end("one") == (0, "", "") and len(runs) == 1)
    prompt("one")
    change("changed by the agent")
    code, output, errors = end("one")
    check("a turn that changed something is kept going", code == BLOCK and found[0] in errors)
    code, output, errors = end("one", again=True)
    check("an agent that changed nothing more is not kept going again",
          code == 0 and "still fail" in output and len(runs) == 2)
    check("nor is a turn that no prompt began, and that changed nothing",
          end("one") == (0, "", ""))
    change("changed again, in a turn that no prompt began")
    check("what the agent changes after its last stop counts as its own",
          end("one")[0] == BLOCK and len(runs) == 3)
    change("changed by a session that is not known")
    code, output, errors = end("two")
    check("without a state from the start of a turn, nobody is kept going",
          code == 0 and "has not changed" in output)
    found.clear()
    prompt("one")
    change("put right")
    check("checks that pass say nothing", end("one") == (0, "", ""))

    kept: dict = {}
    for number in range(KEPT_SESSIONS + 5):
        begin_turn(kept, str(number), "state")
    begin_turn(kept, "7", "state")
    check("the newest sessions are kept", list(kept["turns"])[0] == "5"
          and list(kept["turns"])[-1] == "7" and len(kept["turns"]) == KEPT_SESSIONS)
    (root / "list.json").write_text("[1]", encoding="utf-8")
    check("a file that this script did not write keeps nothing", not read_kept(root / "a.txt")
          and not read_kept(root / "list.json") and not read_kept(root / "missing"))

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
                           "session_id": "three"})
    check("at a prompt it says nothing, and writes the state down",
          (code, output) == (0, "") and "three" in read_kept(kept_file(root))["turns"])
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
    return handler(event) if handler else 0


if __name__ == "__main__":
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    try:
        sys.exit(main())
    except Exception as error:  # A hook that breaks must not stop every tool of the agent.
        print(f"tools/claude_hooks.py broke: {error!r}", file=sys.stderr)
        sys.exit(1)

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
  `tools/check_repo.py` and `tools/format.py --check` run. Claude Code is told what they found,
  and goes on once to put it right. If they still fail then, the person is told, and the turn ends.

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
HERE_DOCUMENT = re.compile(r"(?<!<)<<(?!<)-?\s*(['\"]?)(\w+)\1")
HERE_STRING = re.compile(r"@(['\"])\s*$")


@dataclass(frozen=True)
class Start:
    """A program that a command starts: the shell that starts it, its name and the other words."""

    shell: str
    name: str
    words: tuple[str, ...]


class Words:
    """Splits a command line into its commands, and each command into its words.

    Quotes keep a text together, so that the message of a commit which names a program is not
    taken for a start of that program.
    """

    def __init__(self, shell: str) -> None:
        self.shell = shell
        self.commands: list[list[str]] = [[]]
        self.word: str | None = None
        self.quote = ""

    def split(self, line: str) -> list[list[str]]:
        position = 0
        while position < len(line):
            position += self.take(line[position], line[position + 1:position + 2])
        self.end_word()
        return [command for command in self.commands if command]

    def take(self, letter: str, following: str) -> int:
        """Takes a letter, or two for an escaped one, and says how many."""
        if letter == ESCAPES[self.shell] and self.escapes(following):
            if following != "\n":  # A line that goes on in the next one.
                self.add(following)
            return 2
        if self.quote:
            self.take_quoted(letter)
        else:
            self.take_plain(letter)
        return 1

    def escapes(self, following: str) -> bool:
        if not following or self.quote == "'":
            return False
        # In the double quotes of Bash a backslash stays, but before these: so those of a path do.
        return not (self.shell == BASH and self.quote == '"') or following in '$`"\\\n'

    def take_quoted(self, letter: str) -> None:
        if letter == self.quote:
            self.quote = ""
        else:
            self.add(letter)

    def take_plain(self, letter: str) -> None:
        if letter in "\"'":
            self.quote = letter
            self.add("")
        elif letter in BREAKS[self.shell]:
            self.end_word()
            self.commands.append([])
        elif letter.isspace():
            self.end_word()
        else:
            self.add(letter)

    def add(self, text: str) -> None:
        self.word = (self.word or "") + text

    def end_word(self) -> None:
        if self.word is not None:
            self.commands[-1].append(self.word)
        self.word = None


def without_here_documents(line: str) -> str:
    """A command line of Bash without the texts that it hands to a program on lines of their own.

    Such a text can name any program without starting it.
    """
    kept: list[str] = []
    end = None
    for text in line.split("\n"):
        if end is None:
            kept.append(text)
            match = HERE_DOCUMENT.search(text)
            end = match.group(2) if match else None
        elif text.strip() == end:
            end = None
    return "\n".join(kept)


def without_here_strings(line: str) -> str:
    """The same for PowerShell, whose text begins after @' or @" and ends at '@ or "@."""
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


def text_given(arguments: list[str]) -> str:
    """What a shell is told to run: the words after its own options."""
    for position, word in enumerate(arguments):
        if SHELL_TEXT_FOLLOWS.fullmatch(word):
            return " ".join(arguments[position + 1:])
    return " ".join(dropwhile(lambda word: word.startswith("-"), arguments))


def starts(line: str, shell: str) -> Iterator[Start]:
    """Every program that a command line starts, as far as the words of the line show it."""
    line = without_here_documents(line) if shell == BASH else without_here_strings(line)
    for command in Words(shell).split(line):
        words = from_the_program(command)
        if not words:
            continue
        name = name_of(words[0])
        if name in STARTERS:
            yield from (Start(shell, name_of(word), tuple(words)) for word in words[1:])
        elif name in SHELLS:
            yield from starts(text_given(words[1:]), SHELLS[name])
        else:
            yield Start(shell, name, tuple(words[1:]))


# --- The rules -------------------------------------------------------------------------------

def verdict_on_start(start: Start) -> Verdict | None:
    said = " ".join(start.words)
    if start.name == "cmake" and start.shell == BASH:
        return CMAKE
    if start.name == "polarpins" and "--profile=" not in said:
        return START
    if start.name in ("ctest", "coverage.ps1"):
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

# Where the state that the checks last passed is written down, in the folder that Git keeps for
# a worktree: every worktree has one of its own, and nothing there is ever committed.
SEEN = "polarpins-checks-passed"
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


def seen_file(root: Path) -> Path | None:
    path = git(root, "rev-parse", "--git-path", SEEN).strip()
    return (root / path).resolve() if path else None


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


def answer_at_the_end(problems: list[str], notes: list[str], again: bool) -> tuple[int, str, str]:
    """The exit code, and what goes to the standard output and to the standard error.

    What the checks found goes to the agent, which then does not stop. If it has gone on because
    of this once already, the person is told instead, and the turn ends: an agent that cannot
    put something right must not go round in circles. The person is told with "systemMessage",
    which the agent does not get. With "additionalContext" the agent got it, and went on again
    and again, up to the limit of Claude Code.
    """
    if problems and not again:
        return BLOCK, "", ("Before this turn ends, the checks of the repository have to pass"
                           " (AGENTS.md, \"A task is done when\"):\n" + shortened(problems))
    said = (["The checks of the repository still fail:", *problems] if problems else []) + notes
    if not said:
        return 0, "", ""
    return 0, json.dumps({"systemMessage": shortened(said)}), ""


def at_the_end(event: dict) -> int:
    root = repository_of(event.get("cwd"))
    state = state_of(root)
    seen = seen_file(root)
    if seen and seen.is_file() and seen.read_text(encoding="utf-8") == state:
        return 0
    with ThreadPoolExecutor() as pool:
        checked = pool.submit(run_check, root, "tools/check_repo.py")
        formatted = pool.submit(run_check, root, "tools/format.py", "--check")
    problems = found_by_check_repo(*checked.result()) + found_by_format(*formatted.result())
    notes = (["tools/format.py found no clang-format, so the format of the sources was not"
              " checked."] if formatted.result()[0] == NO_CLANG_FORMAT else [])
    if seen and not problems:
        seen.write_text(state, encoding="utf-8")
    code, output, errors = answer_at_the_end(problems, notes, bool(event.get("stop_hook_active")))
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

# Each command with the tool that runs it, and the rule and the decision that it has to meet.
SELF_TEST_COMMANDS = (
    (BASH, "cmake --build --preset release", "cmake deny"),
    (BASH, "cd build && cmake ..", "cmake deny"),
    (BASH, 'VERBOSE=1 "C:/Program Files/CMake/bin/cmake.exe" --version', "cmake deny"),
    (BASH, "if [ -d build ]; then cmake --build build; fi", "cmake deny"),
    (BASH, "version=$(cmake --version)", "cmake deny"),
    (BASH, "time cmake --build build \\\n  --target polarpins_tests", "cmake deny"),
    (POWERSHELL, "bash -c 'cmake --preset default'", "cmake deny"),
    (POWERSHELL, "cmake --build --preset release -- /m", None),
    (BASH, 'pwsh -NoProfile -Command "cmake --build --preset release"', None),
    (BASH, "grep -rn cmake docs && which cmake", None),
    (BASH, 'git commit -m "Run cmake; ctest comes later"', None),
    (BASH, COMMIT_WITH_A_HERE_DOCUMENT, None),
    (BASH, NOTES_IN_A_HERE_DOCUMENT, None),
    (BASH, NOTES_IN_A_HERE_DOCUMENT + "\ncmake --version", "cmake deny"),
    (POWERSHELL, COMMIT_WITH_A_HERE_STRING, None),
    (POWERSHELL, "ctest --preset release", "tests ask"),
    (POWERSHELL, "$log = ctest --preset release", "tests ask"),
    (BASH, "cd build && ctest -C Release", "tests ask"),
    (POWERSHELL, r".\tools\coverage.ps1 -Files", "tests ask"),
    (BASH, "pwsh -File tools/coverage.ps1", "tests ask"),
    (POWERSHELL, r"build\Release\polarpins_smoke_tests.exe", "tests ask"),
    (POWERSHELL, r"& 'build\Release\polarpins_integration_tests.exe' --no-sounds", "tests ask"),
    (POWERSHELL, r"build\Release\polarpins_smoke_tests.exe --filter=Backup", None),
    (POWERSHELL, r"build\Release\polarpins_integration_tests.exe --list", None),
    (POWERSHELL, r"build\Release\polarpins_tests.exe", None),
    (POWERSHELL, r".\tools\tests_in_sandbox.ps1 -Filter CropBoard", None),
    (POWERSHELL, r"Get-Content tools\coverage.ps1 | Select-Object -First 20", None),
    (BASH, "git log --oneline -- tools/coverage.ps1", None),
    (POWERSHELL, r"& build\Release\PolarPins.exe", "profile deny"),
    (POWERSHELL, r"Start-Process build\Release\PolarPins.exe -ArgumentList '--no-welcome'",
     "profile deny"),
    (BASH, "./build/Release/PolarPins.exe --quit", "profile deny"),
    (POWERSHELL, r"& build\Release\PolarPins.exe --profile=$env:TEMP\pins --no-welcome", None),
    (POWERSHELL, r'Start-Process build\Release\PolarPins.exe -ArgumentList "--theme=dark'
                 r' --profile=$folder"', None),
    (POWERSHELL, r"Get-Item build\Release\PolarPins.exe", None),
    (POWERSHELL, r"Copy-Item $env:APPDATA\PolarPins $copy -Recurse", "profile ask"),
    (POWERSHELL, "Get-ChildItem (Join-Path $env:APPDATA PolarPins)", "profile ask"),
    (BASH, 'ls "$APPDATA/PolarPins"', "profile ask"),
    (BASH, "ls ~/AppData/Local/Packages/Someone.PolarPins_1a2b/LocalState/PolarPins",
     "profile ask"),
    # A start without a profile is refused, whatever else the command does.
    (POWERSHELL, r"Copy-Item $env:APPDATA\PolarPins $copy -Recurse; build\Release\PolarPins.exe",
     "profile deny"),
    (BASH, "git log --grep 'AppData/Roaming/PolarPins'", None),
    (POWERSHELL, r"Remove-Item $env:APPDATA\PolarPins-trial -Recurse", None),
    (POWERSHELL, r"Remove-Item $env:TEMP\PolarPins -Recurse", None),
)

SELF_TEST_FILES = (
    (r"C:\Users\someone\AppData\Roaming\PolarPins\photos.ini", "profile deny"),
    ("C:/Users/someone/AppData/Roaming/PolarPins/languages/german.ini", "profile deny"),
    (r"C:\Users\someone\AppData\Local\Packages\Someone.PolarPins_1a2b\LocalState\PolarPins"
     r"\photos.ini", "profile deny"),
    (r"C:\Users\someone\AppData\Roaming\PolarPins.old\photos.ini", None),
    (r"C:\Users\someone\AppData\Local\Temp\copy\PolarPins\photos.ini", None),
    (r"D:\Projects\PolarPins\src\app\main.cpp", None),
)


def self_test_of_the_end(check) -> None:
    check("check_repo.py: what it found, without the checks that passed",
          found_by_check_repo(1, "links: ok\nbuild: 1 problem(s)\n  a.cpp is not built\n")
          == ["python tools/check_repo.py:", "build: 1 problem(s)", "  a.cpp is not built"])
    check("check_repo.py: nothing when it passed", not found_by_check_repo(0, "links: ok\n"))
    check("format.py: the sources that are not formatted",
          found_by_format(1, "clang-format 22\nnot formatted: src/a.cpp\n  -x\n1 sources\n")[1:2]
          == ["not formatted: src/a.cpp"])
    check("format.py: nothing without clang-format", not found_by_format(NO_CLANG_FORMAT, "no"))
    check("format.py: what it said when it broke",
          "Traceback" in found_by_format(1, "Traceback\n")[1])

    code, output, errors = answer_at_the_end(["build: 1 problem(s)"], [], again=False)
    check("problems keep the agent going", code == BLOCK and not output
          and "build: 1 problem(s)" in errors)
    code, output, errors = answer_at_the_end(["build: 1 problem(s)"], [], again=True)
    check("the second time the person is told, and the agent is not", code == 0 and not errors
          and list(json.loads(output)) == ["systemMessage"] and "still fail" in output)
    code, output, errors = answer_at_the_end([], ["no clang-format"], again=False)
    check("a check that did not run is named", code == 0 and "no clang-format" in output)
    check("nothing is said when all is well", answer_at_the_end([], [], False) == (0, "", ""))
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
        check("the state is written down in the folder of Git",
              seen_file(root) == (root / ".git" / SEEN).resolve())
        check("a folder of this repository is checked by its own checks",
              repository_of(str(ROOT / "tools")) == Path(git(ROOT, "rev-parse",
                                                           "--show-toplevel").strip()))
        check("another folder is checked by the checks beside this script",
              repository_of(folder) == ROOT and repository_of(None) == ROOT)


def self_test() -> int:
    failed = False

    def check(name: str, passed: bool) -> None:
        nonlocal failed
        failed = failed or not passed
        print(f"{'ok    ' if passed else 'FAIL  '} {name}")

    def named(verdict: Verdict | None) -> str | None:
        return f"{verdict.rule} {verdict.decision}" if verdict else None

    for shell, line, expected in SELF_TEST_COMMANDS:
        check(f"{expected or 'nothing':13} {shell}: {line.splitlines()[0]}",
              named(verdict_on_command(shell, line)) == expected)
    for path, expected in SELF_TEST_FILES:
        check(f"{expected or 'nothing':13} {path}", named(verdict_on_file(path)) == expected)
    self_test_of_the_end(check)
    return 1 if failed else 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--self-test", action="store_true",
                        help="check the rules, with made-up commands and files")
    if parser.parse_args().self_test:
        return self_test()
    event = json.loads(sys.stdin.buffer.read().decode("utf-8", "replace"))
    if event.get("hook_event_name") == "PreToolUse":
        return before_a_tool(event)
    if event.get("hook_event_name") == "Stop":
        return at_the_end(event)
    return 0


if __name__ == "__main__":
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    try:
        sys.exit(main())
    except Exception as error:  # A hook that breaks must not stop every tool of the agent.
        print(f"tools/claude_hooks.py broke: {error!r}", file=sys.stderr)
        sys.exit(1)

# 0124. Hooks of Claude Code keep three rules and check the repository when a turn ends

Accepted, 2026-12. The owner asked for the hooks on 2026-12-31, after a review of how the project
is set up for AI agents: three rules that are kept always, and the checks after the changes. Where
a hook refuses and where it asks the person was chosen by the model that wrote them.

## Context

The rules for agents are texts, in `AGENTS.md` and `CLAUDE.md`. An agent keeps such a rule as long
as it remembers it, and a long task makes it forget. Three of the rules cost the person at the
computer something when they are broken:

- **CMake in Git Bash.** `/m` becomes a path, the build fails, and the tests then run the old
  program and say that all is well.
- **The real profile.** `PolarPins.exe` without `--profile=` opens the photos of the owner, and
  an agent that writes into `%APPDATA%\PolarPins` changes them.
- **All the tests on the desktop.** Every program of the session stops answering while they run
  ([decision 0079](0079-agents-run-the-tests-in-windows-sandbox.md)).

`tools/check_repo.py` and `tools/format.py --check` belong to "A task is done when", take less than
two seconds each, and were run when the agent thought of them.

Claude Code can run a command before it uses a tool and when it is about to end its turn. Such a
hook can refuse the tool, put it before the person, or keep the agent from stopping. On Windows
Claude Code has no sandbox for its Bash tool, so hooks and Windows Sandbox are what there is.

## Decision

`.claude/settings.json` has Claude Code run `tools/claude_hooks.py` before the tools Bash,
PowerShell, Edit, Write and NotebookEdit, and at the end of a turn.

- **Refused:** `cmake` in the Bash tool, `PolarPins.exe` without `--profile=`, and a file that Edit
  or Write would put into the profile of the user, that of the installed program or that of the
  copy from the Store. The agent is told why, and what to do instead.
- **Put before the person:** `ctest`, `tools/coverage.ps1`, the integration tests and the smoke
  tests without `--filter`, and a command that names the real profile. The person reads why, and
  allows it or not.
- **Checked at the end of a turn:** `tools/check_repo.py` and `tools/format.py --check`, if a
  commit was made or a file has changed since they last ran. If the turn has changed the
  repository, what they found goes to the agent, which goes on once to put it right. If they still
  fail then, or if they fail on what was there before the turn, the person is told, and the turn
  ends. To know what a turn has changed, the script writes down the state of the repository at
  every prompt. The first version held the agent to everything in the folder, also to unfinished
  work of the owner: a review found that on the day it was merged.
- **The script has a self-test,** and CI runs it with those of the other checks.
- **The rules stay in `AGENTS.md` and `CLAUDE.md`.** The hooks act for Claude Code only, and see
  only what the words of a command show.

## Why not the alternatives

- **Refusing the tests on the desktop as well.** Decision 0079 has the agent ask first, and the
  owner sometimes agrees: a test with two monitors has to run on the computer, since the sandbox
  has one. After a refusal only the owner could run them. The question reached him in the
  automatic mode of the desktop app, too, where Claude Code otherwise decides without asking.
- **Refusing every command that names the real profile.** An agent may copy the profile, to work on
  the copy, and the script cannot tell a copy from a change.
- **Formatting a source after every change of it.** The file would change behind the agent, which
  then has to read it again, and `check_repo.py` would still be left to its memory. At the end of
  a turn nothing changes behind it: the agent is told, and runs `tools/format.py` itself.
- **Keeping the agent going until the checks pass.** An agent that cannot put something right goes
  round in circles. A trial showed it: a source that was in nobody's build list, an agent without
  the tools to change that, and a hook that told it again each time. It answered until the limit
  of turns that the trial gave it.
- **Hooks in the settings of the user,** outside the repository. They would not come with a clone
  or a worktree, would not change with the rules, and no CI would check them.
- **A shell script for each rule.** The rules need the words of a command, with its quotes and the
  texts that it hands to a program. That is one reader, which Python has on every computer that can
  run `check_repo.py`, and it can be tested with made-up commands.

## Consequences

- An agent that forgets one of the three rules is stopped before anything happens, and reads the
  rule again. An agent that ends a turn with a source that is not built or not formatted is told.
- The hooks are a net and not a wall. The script does not know what a variable holds, or what a
  script starts that the command runs. `--quit`, which closes a copy that the agent did not start,
  the startup entry, and the terminals of other tools are not looked at.
- Every command and every change of a file waits for the script: 0.15 seconds, measured in a
  session. The end of a turn takes 2.6 seconds when something has changed, and 0.3 otherwise, as
  does every prompt.
- A turn that no prompt begins, as after an event of the desktop app, is measured from the end of
  the turn before it. What the owner changes in between then counts as changed by the agent. So
  the agent is told to leave alone what it has not changed, and to say so.
- The script needs `python` in the path of the shell that Claude Code runs hooks in. What happens
  without it was not tried.
- What the checks last found, and the state at the start of the turn of each session, are in the
  file `polarpins-hooks.json`, in the folder that Git keeps for the worktree. Deleting it makes the
  checks run again.
- A command that only mentions a program can be taken for a start of it: the words after
  `Start-Process`, or a text in quotes that the reader splits wrongly. The answer then says what the
  rule is about, and the command can be written in another way.
- [tried.md](../tried.md#the-hooks-of-claude-code) says what was tried, and what was not.

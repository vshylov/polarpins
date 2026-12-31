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
PowerShell, Edit, Write and NotebookEdit, at every prompt, and at the end of a turn.

- **Refused:** `cmake` in the Bash tool, also where Bash hands it word by word to another shell.
  `PolarPins.exe` without a profile of its own: without `--profile=`, with nothing after it, or
  with the real profile there. And a file that Edit or Write would put into the profile of the
  user, that of the installed program or that of the copy from the Store. The agent is told why,
  and what to do instead.
- **Put before the person:** `ctest`, `tools/coverage.ps1`, `cmake --workflow`, `cmake --build`
  with the target that runs the tests, the integration tests and the smoke tests without
  `--filter`, and a command that names the real profile. The person reads why, and allows it or
  not.
- **Checked at the end of a turn:** `tools/check_repo.py` and `tools/format.py --check`, if a
  commit was made or a file has changed since they last ran. They run at every prompt as well, so
  that the script knows what they found when the turn began. What they find at its end and had
  not found then goes to the agent, which goes on once to put it right. If that is still there
  then, the person is told, and the turn ends. What was there before the turn is not for the agent
  to put right: the person is told about it, once. The first version held the agent to everything
  in the folder, also to unfinished work of the owner: a review found that on the day it was
  merged.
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
  session. A prompt and the end of a turn take 2.6 seconds each when something has changed since
  the checks last ran, and 0.3 otherwise.
- The script cannot tell who changed a file. What the owner, or another session, makes worse while
  a turn is going on counts as made worse by that turn. So does what changes between two turns
  when no prompt begins the second, as after an event of the desktop app, or when the first was
  stopped before its end. So the agent is told only what the checks had not found before, and to
  leave the rest alone. `tools/format.py` formats every source, though, also one of the owner
  that the agent was not told about.
- A turn that ends while a subagent of the session is at work only waits: the script says nothing
  then, and the turn goes on, measured from its beginning. The report of the subagent is a prompt
  for Claude Code, and at the end after it, what the session and the subagent have made worse is
  the session's to put right. A command that runs on, such as a server, does not keep a turn
  going.
- The script needs `python` in the path of the shell that Claude Code runs hooks in. What happens
  without it was not tried.
- What the checks last found, what the person was last told, and what the checks had found when
  the turn of each session began, are in the file `polarpins-hooks.json`, in the folder that Git
  keeps for the worktree. Deleting it makes the checks run again.
- A command that only mentions a program can be taken for a start of it: the words after
  `Start-Process`, or a text in quotes that the reader splits wrongly. The answer then says what the
  rule is about, and the command can be written in another way.
- The reader of commands knows quotes, comments, here-documents, and a command inside a command,
  as in `"$(...)"`. It was written twice in a day: a second review found that the first way of
  reading a command inside double quotes took the program away from the command around it.
- What the reader still does not see, besides variables: a script that a here-document hands to a
  shell, as after `bash <<'EOF'`. A path that a command inside the command puts together, as in
  `"$(cygpath -u "$APPDATA")/PolarPins"`. And a `case` inside `$(...)`, whose bracket it takes for
  the end.
- [tried.md](../tried.md#the-hooks-of-claude-code) says what was tried, and what was not.

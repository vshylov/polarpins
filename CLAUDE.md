# Polar Pins

The rules for every agent, with the map of the documents and the commands, are imported here. Keep
them in that file, and only what is about Claude Code in this one.

@AGENTS.md

## Only for Claude Code

- **Files with backslashes** are written with Write and Edit, not with a Bash heredoc. There, `\n`
  and `\x` in C++ or Python code can turn into other characters without a warning. Unicode escapes
  can turn into the letters themselves, also in Write. Search changed sources for
  unexpected characters.
- **Hooks.** `.claude/settings.json` has `tools/claude_hooks.py` refuse CMake in the Bash tool, a
  start of `PolarPins.exe` without a profile of its own and a file written into the real profile.
  It puts tests that open windows on this desktop, and a command that names the real profile,
  before the person. When a turn ends, it tells the agent what `tools/check_repo.py` and
  `tools/format.py --check` find that they had not found when the turn began. The hooks are a net:
  the rules hold where they see nothing
  ([decision 0124](docs/decisions/0124-hooks-of-claude-code-keep-three-rules.md)).
- **The review before a pull request** is a subagent with a context of its own, which is given
  the command for the diff and `AGENTS.md`, or `/code-review` in a new session. In the session
  that wrote the change, `/code-review` reads with what the author already believes.
- **Run CMake from PowerShell.** Git Bash turns `/m` into a path, the build fails, and the tests
  then run the old program.
- **`%APPDATA%` may not be the real one.** In the Claude desktop app, the programs that tools start
  can get a private copy of it. Use `--profile=` with a folder of your own, as always. If the owner
  wants to try the program, let them start it themselves.
- **Screenshots** of the real desktop leave out the photo windows. Take pictures of windows on a
  hidden desktop instead: `docs/lessons.md` says how, under "DWM, themes and contrast" and
  "Looking at the real help window".
- **The site** can be previewed with the `site` configuration of `.claude/launch.json`, after
  `python tools/site_assets.py`.
- **SonarQube Cloud**: the project key is `vshylov_polarpins`. Do not change the status of an issue
  unless the owner asks for it, and check an issue against the code before you change the code.

# 0079. Agents run the tests in Windows Sandbox

Accepted, 2026-12. The owner chose it on 2026-12-17, after a report on why his computer stopped
answering while the tests ran.

## Context

Agents run all the tests several times for one task, while the owner works at the same computer. The
tests keep their windows on hidden desktops, so he saw none of them. But whenever the integration
tests or the smoke tests ran, every program stopped reacting to the mouse and the keyboard.

Measured on 2026-12-17, on Windows 11 build 26300 in a session of Remote Desktop, by a program that
only watched:

- DWM, which draws the desktop for all the programs of a session, had 3 to 5 ms of work with every
  window that a program made, and every button and field is one. Windows that were never shown took
  two thirds of that, on the usual desktop as well.
- It does that work after the program has gone on. The tests open one dialog after another, some of
  them in every language, so the work piles up. DWM needed more than one processor then, and went
  on for seconds after the end of the tests.
- Other programs wait behind that work whenever they ask DWM about a window of their own. The window
  in the foreground did not answer for 38 of the 61 seconds that the integration tests took.
- A build from 2026-12-10 did the same, so no recent change had brought it.

Whether a window costs as much in a session at the computer itself, right after signing in, or on
another build of Windows was not tried.

## Decision

- **An agent runs the test programs as a whole in Windows Sandbox,** with
  `tools/tests_in_sandbox.ps1`. The sandbox has a DWM of its own.
- **On the desktop an agent may run `polarpins_tests`,** which opens no window, and a test or two of
  the others with `--filter=`. For more than that it asks first, also for `ctest --preset release`
  and `tools/coverage.ps1`. The coverage is measured by CI for every pull request.
- **The script is the one that tried a session that nobody is connected to,**
  `tools/tests_in_disconnected_session.ps1` until then. It runs the tests once, only some of them
  with `-Filter`, and that second run comes with `-Disconnected`.

## Why not the alternatives

- **Waiting for DWM after each window of a test.** The longest wait of another program fell from
  1.3 to 0.5 seconds, which is still noticed, and the tests took two to four times as long.
- **A window station of its own for the tests.** DWM had next to nothing to do then. But what a
  window has painted cannot be read back there, and `IsWindowVisible` says no for every window. 101
  of the first 358 integration tests failed, and the next one hung.
- **Fewer windows in the tests.** Many tests are about the windows: whether the texts have room in
  every language, whether anything is left behind by a dragged slider.
- **Leaving all the tests to CI.** An agent would learn after ten minutes or more what it can know
  after three, and CI has no Windows 11.

## Consequences

- DWM answered a question about a window within 0.44 seconds at the worst while all the tests ran in
  the sandbox, and took longer than 0.1 seconds 7 times in three minutes. The 14 tests of the
  Settings window alone, run on the desktop, kept such a question waiting for 6.7 seconds.
- A run takes about three minutes besides the build. That is longer than `ctest`, which runs the two
  slow programs side by side and has no sandbox to start.
- The smoke tests are not skipped when Polar Pins runs on the computer.
- The sandbox has another build of Windows (26100 in 2026-12) and one monitor. A test that depends on
  the Windows or the monitors of the computer has to run there.
- People run the tests as they like. `ctest --preset release` runs all of them, as before, and so
  does CI.

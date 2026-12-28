# 0052. The log is written on a thread of its own

Accepted, 2026-12. The owner chose it on 2026-12-12 among three ways that he was shown, after the
review of 2026-12-11.
[Decision 0100](0100-the-log-is-in-the-folder-of-the-profile.md) replaces what it says about the
place of the log: it is in the folder of the profile, not beside the program. The rest of this
record holds.

## Context

`PolarPins.log` lies beside the program
([0008](0008-one-statically-linked-program-file.md)), and the program runs from any folder: that
can be a network drive, a memory stick, or a disk that Windows has put to sleep. Almost every
line is asked for on the UI thread, in about forty places of `Application`, `PhotoDesk` and
`BackupCoordinator`. A run writes a handful of them. `Logger::Write` wrote the line to the file
and flushed it, on the thread that asked.

The UI thread must not wait for the disk
([0002](0002-nothing-slow-on-the-ui-thread.md)), because the photo windows share their input
queue with Explorer. Every other write of the program had left that thread. The log was the last
one.

Measured on 2026-12-12 on an SSD, with 200 lines 5 ms apart: a line kept the thread that asked
for it for 18 to 43 microseconds (the medians of ten runs), and the slowest line of a run for
0.1 to 1.8 ms. Through a network share of the same computer it was 61 to 66 microseconds, and up
to 1.5 ms. Nobody notices that. What could not be measured here is a disk that takes seconds to
answer, and that is the case the rule is for.

## Decision

**`Logger` has a thread of its own, which opens the file and writes the lines.** `Write` gives
the line its time, puts it with the lines that wait, and returns. The thread takes all that wait
at once, writes them and flushes the file.

Three things wait for that thread, and the desktop waits for none of them while it has photos,
except after an exception:

- **The destructor** writes what is left, however long the disk takes. The photo windows are
  gone by then.
- **`win::FailWithException`** waits for its line before it ends the program, since
  `TerminateProcess` waits for no thread. It waits for at most 2 seconds (`Logger::Flush`).
- **The answer to `WM_ENDSESSION`** waits for the lines so far, after `Shutdown` and for at most
  2 seconds. Windows may end the program as soon as that message returns.

## Why not the alternatives

- **Leaving it as it was,** with the measurement written down as a known exception to 0002. It
  needs no code and no thread. But the one case that matters could not be measured, and 0002
  says of the files of the profile why a write that is usually quick is not a safe one.
- **Giving the lines to `AsyncFileWriter`,** which the profile has anyway. It replaces whole
  files, and it tries a file of the profile that cannot be written again and again. The log
  would wait behind it, and would say nothing at the very time when someone looks at it. The
  writer also belongs to `Profile`, which is made after the log.
- **Writing without flushing each line.** There would be fewer writes, but still on the UI
  thread, and the last lines of a program that is ended would lie in its memory.
- **A lower priority for the thread of the log,** so that it never takes the processor from the
  UI thread. Under load it could then wait for seconds, and the line of an exception has two.

## Consequences

- **On a disk that answers, nothing is quicker.** A line keeps the thread that asks for it as
  long as before, within what the runs differ by: 15 to 50 microseconds in the same measurement,
  with the old and the new program in turns. The thread itself ran for 7 to 12 of them, and
  making the text takes 1. Many lines without a pause take 0.4 microseconds each in place of
  2.2. Making the log takes 30 microseconds in place of 230 to 490, since the thread opens the
  file.
- **A line that is asked for a moment before the program is ended from outside may not be in
  the file,** nor before a fault that is no C++ exception, such as an access violation. It was
  still waiting. Before, a line was in the cache of Windows when `Write` returned.
- **A program that an exception ends may take two seconds longer to end,** if the disk of the
  log does not answer. If the exception came on the UI thread, the desktop stands still for
  that time. The line is what turns such an end into something that can be looked into
  ([0049](0049-an-exception-that-cannot-go-on-ends-the-program-with-a-line-in-the-log.md)).
- **At the end of the program the destructor waits for the disk without a limit,** as "Exit"
  did on the UI thread before. A program whose disk never answers then stays in memory, without
  windows.
- **Lines wait in memory while the disk does not answer,** without a limit. The program writes
  no line again and again: the most are one for each photo that cannot be loaded.
- **The time of a line is the time when it was asked for.** A line never comes before an
  earlier line of the same thread.
- **The tests hold the disk.** `test::HeldWrites` stands in for `WriteFile` in the test program
  and keeps what is written to the file of the log waiting, or makes it slow
  (`test_logger.cpp`). The program that an exception ends has a slow disk in its test, and one
  that never answers in another (`test_window.cpp`). No test shows the wait at
  `WM_ENDSESSION`: the smoke tests run the real program, whose disk they cannot hold.

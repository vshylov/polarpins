# 0049. An exception that cannot go on ends the program with a line in the log, and one that a task throws only fails the task

Accepted, 2026-12. The owner chose it on 2026-12-11 among three ways that he was shown, after the
review of that day.
[Decision 0100](0100-the-log-is-in-the-folder-of-the-profile.md) replaces what it says about the
place of the log: it is in the folder of the profile. Since [decision
0085](0085-the-help-shows-its-page-without-a-browser.md) the help has no handlers of WebView2.

## Context

The program throws nothing itself, but the standard library does: most of all `std::bad_alloc`,
when memory is refused. A picture can be too large for the memory of the computer, and a picture
is a file from elsewhere. On 2026-12-11 the whole program had one `catch`, around the first
piece of memory that `ImageCodec::Decode` asks for. Everything else that was thrown went to
where it could not go on:

- **The end of a thread.** `std::thread` then calls `std::terminate`. The tests showed it: with
  the memory refused for a picture that was being turned (`core::ApplyTransform`, on a thread of
  the loader), and with a background task whose work threw, the program of the tests ended with
  0xC0000409 and not a line of output. For the user the photos would be gone from the desktop
  without a word, and nothing in `PolarPins.log` would say why.
- **The end of a window procedure.** Windows does not promise to pass an exception on to whoever
  sent the message. In a test, an exception thrown in a window procedure came back to the
  thread that had sent the message with `SendMessage`, through the code of Windows. A program
  whose `main` it then left ended with 0xC0000409, again with nothing in its log. What becomes
  of one that is thrown while Windows calls the procedure from the kernel was not tried.

Either way the handler of a message, or the work of a thread, is left half done.

## Decision

**Where the program asks for the memory of a whole picture, being refused is an error of that
action**, the same as a file that cannot be read: `ImageCodec::Decode`, `DecodeBytes`, `SaveJpeg`
and `SavePng`, and `ui::BitmapPixels` for a bitmap of the clipboard. Sizes that WIC and GDI take
in 32 bits are counted in 64 (`core::BytesOfRows`), and a picture that takes more is refused
before any memory is asked for.

**What a task throws ends that task and nothing else.** `PhotoLoader::Run` catches whatever
a task throws. The result is the one of a picture that cannot be read
(`ImageError::Unreadable`), it carries what was thrown, and the application writes that to the
log. `SaveBackup` and `UnpackBackup` catch what their work throws and clear away as after any of
their errors, and `BackgroundTask` keeps what its work threw (`failure`), which
`BackupCoordinator` writes to the log. The next task depends on nothing that a failed one has
left.

Since 2026-12-12 a refusal of memory has an error of its own, `ImageError::TooLarge`, whether
the codec made the error of it or the task threw `std::bad_alloc`, and the user reads that
there is not enough memory for a picture this large. Until then the message spoke of a file
that is unreadable, and the file was in order.

**Anything else that is thrown ends the program at once, with one line in the log.**
`win::FailWithException` writes `Exception, the program ends:` with the text and the type of the
exception, and calls `TerminateProcess` with the exit code 70 (`win::kFailureExitCode`). It is
called in a `catch (...)` at the end of everything that Windows calls for a window or that a
thread starts with:

- `win::Window::WindowProc`, which is the window procedure of every window of the program, and
  the seven procedures that the program hangs on controls with `SetWindowSubclass`
  (`win::FailInWindowProcedure`);
- `Application::Run`, for what runs outside any window procedure, such as opening the profile;
- every thread, which starts with `win::StartThread`: those of the loader, for what is thrown
  between its tasks, the file writer, the backup task and the help.

Nothing is saved at that moment, and no window is shown.

## Why not the alternatives

- **Catching in the window procedure and going on.** The program would stay, but the handler of
  the message was left at the place of the exception: a photo may be half added, a window half
  made, a list out of step with its windows. The next save would put that into the profile. The
  profile is worth more than the session: its files are replaced whole
  ([decision 0004](0004-ini-profile-and-zip-backups.md)), so ending loses only what was changed
  in the last moments before it.
- **No barrier, only the known places.** Less code, but the next exception that nobody has
  thought of would again end the program without a trace. The line in the log is what turns a
  report of "the photos vanished" into something that can be found.
- **`std::terminate` or `abort` in place of `TerminateProcess`.** In a Debug build `abort` opens
  a message box, which a test on a hidden desktop would wait for, and in any build it calls the
  error reporting of Windows, which on a computer with a debugger may ask the person at the
  computer what to do. The exit code and the log say as much, and the end is the same in every
  build.
- **Saving the profile first.** The state is the very thing that cannot be trusted.
- **A message for the user.** It needs windows and memory, of which one or the other has just
  failed, and a new text in every language. The owner may still want one.
- **`std::set_terminate`.** The C runtime of MSVC keeps it for each thread apart, and an
  exception that leaves a procedure called from the kernel does not get there.

## Consequences

- **A new thread is started with `win::StartThread`,** not with `std::thread`. **A procedure
  that Windows calls for a window is `noexcept` and ends in `catch (...)` with
  `return win::FailInWindowProcedure();`**, which a function `try` block does without moving
  the body. A new window of `win::Window` needs nothing: its body is `OnMessage`.
- **A function that nothing may leave says so with `noexcept`:** the procedures above,
  `Application::Run`, and those that make an error of what is thrown, such as
  `PhotoLoader::Run`. SonarQube Cloud takes a general `catch` only there, or where the handler
  never returns.
- **Work that may fail without harm to the rest catches its own exceptions** and reports an
  error, as a task of the loader does. It must leave nothing half done that others use.
- **The tests have another reaction** (`win::SetFailureReaction`), which returns and must not
  throw: the program of the integration tests counts a failed check and goes on, since ending
  would hide every test after it. Started with `--fail-in-a-window`, the same program is the one that ends, and
  `ExceptionAtTheEndOfAWindowProcedureEndsTheProgramWithALineInItsLog` looks at its exit code
  and its log. The disk of that program is slow, and with `--fail-without-a-disk` it never
  answers (`ExceptionEndsTheProgramThoughTheDiskOfItsLogNeverAnswers`).
- **The log says what was thrown, but never the name of a file.** Of a `std::system_error`,
  which is what the file system throws, only the number is written.
- **Not covered:** what is thrown before `Application::Run`, where there is no log yet; the
  handlers that WebView2 calls in the help; and the functions that Windows calls back while it
  lists windows, monitors or fonts, when it does so from the kernel. There the program ends as
  before. Nor is a refusal of memory an error everywhere: turning, copying or applying a picture
  that was pasted into the Crop Board asks for the memory of the whole picture on the thread of
  the windows, and being refused there ends the program by this rule.
- The log lies beside the program. Where it cannot be written, there is only the exit code.
- **The program waits for the line, for at most two seconds.** Since 2026-12 the log writes on
  a thread of its own
  ([decision 0052](0052-the-log-is-written-on-a-thread-of-its-own.md)), and `TerminateProcess`
  waits for no thread. Without the wait the line was missing whenever the disk was not quick.
  With a disk that never answers the program ends after those two seconds, without the line.

# 0114. A message of the program can wait for its answer

Accepted, 2026-12. The owner asked on 2026-12-25 for the two message boxes of Windows to be
replaced. How they are replaced was chosen by the model that wrote the code.
It changes what [decision 0010](0010-a-profile-that-cannot-be-read-or-saved.md) says of a message
box at exit, and ends the list of what [decision
0112](0112-a-dark-palette-in-the-tones-of-windows-11.md) left light.

## Context

Two messages of the program were boxes of Windows (`MessageBoxIndirectW`): that the folder of the
profile cannot be made, and the question whether to try again when the profile cannot be saved
as the program closes ([decision 0010](0010-a-profile-that-cannot-be-read-or-saved.md)). Windows
draws its message box light also while its applications are dark
([what has been tried](../tried.md#the-dark-palette)), so the two were the last light windows of
a dark program ([decision 0112](0112-a-dark-palette-in-the-tones-of-windows-11.md)). Their
buttons were in the language of Windows, under a text in the language of the program.

The first could have been a message of the program at any time: a profile of a newer version
has one, after which the program ends. The second is asked inside `Application::Shutdown`, when
the photos are off the desk and the main window is not yet destroyed, and `Shutdown` goes on by
its answer. The messages of the program are modeless: `Open` returns at once, and the answer
comes later, to a handler.

## Decision

- **A folder that cannot be made gets a message of `Alerts`,** as a profile of a newer version
  does: the name of the program for a title, the icon of an error and OK. The program ends with
  exit code 1 once it is closed. Its text is in English, as before: without a profile no
  language is known (decision 0010).
- **A `MessageWindow` can wait for its answer: `OpenAndWait`** opens it and hands out the
  messages of the thread until it has closed, as a message box does. Every other top-level
  window of the thread that could be used is disabled before the message shows and enabled
  again after it, as Windows does for a box without an owner (`MB_TASKMODAL`). When the thread
  is told to end, the wait ends and tells it again (`PostQuitMessage`), for the loop of the
  program.
- **The question at exit is `Alerts::AskToSaveAgain`,** a message that waits, with the buttons
  "Try again" and "Cancel" (`MessageButtons::TryAgainCancel`). "Try again" is the filled one,
  and closing the window is "Cancel", as in the box. The window that says the program keeps
  trying to save goes when the question comes: it no longer does.
- **The buttons of a message are as wide as the longer caption needs,** and 75 logical pixels
  at least (`ButtonWidth` of
  [decision 0028](0028-windows-take-their-widths-from-their-texts.md)). "Yes", "No" and "OK"
  fit 75 in every language, and "Erneut versuchen" does not.

## Why not the alternatives

- **Closing in two steps,** with a modeless question whose answer destroys the main window.
  `Shutdown` would have to be left in the middle and entered again, with a state of "asked and
  not answered" for every way in which the program closes: `WM_CLOSE`, `WM_ENDSESSION` and
  `WM_DESTROY`. The box waited inside `Shutdown` as well, so what happens around the question
  is what the tests of closing already try: a second `--quit`, a command of the menu, an open
  menu.
- **Leaving the other windows as they are.** The Photo Manager and the Settings window stay
  open while the question is there, when the photos are off the desk and the loader has
  stopped. `shutDown_` keeps the main window from starting anything, but not every command of
  a window asks it.
- **"Yes" and "No",** for which every language had its text. The message would have to end in
  a question in each of them, and "No" would stand for "close and lose the changes".

## Consequences

- The two messages follow the palette, the font and the language of the program, and make the
  sound of their icon themselves, or none with `--no-sounds`. The program shows no message box
  of Windows anymore.
- While the question waits, its own loop hands out the messages, not that of
  `Application::Run`: the shortcuts of the windows with bars are not looked for, and those
  windows cannot be used then anyway.
- A window of the thread that is made while the question waits is not disabled. Nothing makes
  one then (`shutDown_`).
- Disabling the windows is also what takes an open menu of the program off the screen when
  the program closes inside it: `EndMenu` in `Shutdown` works only once the loop of the menu
  runs again, and the question waits before that. With the windows left enabled, the menu
  stayed beside the question (`ProgramClosesWhileOneOfItsMenusIsOpen`).
- If the main window is destroyed while the question waits, as when Windows needs the files of
  the program, the question stays unanswered and counts as "Cancel": `Shutdown` goes on, and
  the program ends.
- The tests: `MessageThatWaitsKeepsTheOtherWindowsFromBeingUsedUntilItIsAnswered`,
  `MessageThatWaitsIsAnsweredFromTheKeyboard`,
  `MessageThatWaitsStopsWaitingWhenTheProgramIsToldToEnd` and
  `QuestionAboutSavingWaitsForItsAnswerInPlaceOfTheSaveTrouble` answer from inside the wait
  (`test::DuringTheWait`). The smoke tests answer the program from outside:
  `ProgramSaysThatItCannotSaveUntilItCan`, `ProgramCanBeClosedWithoutSaving`,
  `ProgramThatAsksAboutSavingEndsWhenWindowsNeedsItsFiles` and
  `ProgramEndsIfItCannotMakeItsFolders`.
- What was tried, and what a person still has to look at, is in
  [tried.md](../tried.md#the-messages-that-were-boxes-of-windows).

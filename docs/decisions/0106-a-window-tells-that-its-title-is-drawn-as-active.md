# 0106. A window tells the program to look at the foreground also when only its title becomes active

Accepted, 2026-12. It adds to
[decision 0066](0066-a-window-told-that-it-is-not-active-is-not-the-foreground-window.md), which
took it that every way to the foreground comes with `WM_ACTIVATE`.

## Context

While a window that works on photos is in the foreground, the other photos are dimmed.
`Application::UpdateShading` asks Windows which window it is, and it is asked itself only when one
of these windows has news: `WM_ACTIVATE`, or being minimized or back from it.

Windows does not let every program take the foreground. A Crop Board that opens while the user is
busy elsewhere, as in the Start menu, stays in the background, and its button on the taskbar
turns red. It is the active window of its thread all the same, and it is told `WM_ACTIVATE` then,
as it opens. `UpdateShading` finds another program in the foreground and rightly dims nothing. When
the user then brings the window forward, the active window of its thread does not change, so there
is no second `WM_ACTIVATE`. Nobody asked again, and the other photos stayed bright until the
window had lost the foreground once and had it again.

It was seen on 2026-12-23, while the pictures for the Store were made. The first guess was a race:
that `GetForegroundWindow` still named the old window when the posted message asked. A build that
wrote down the messages of the window, with the foreground at each of them, showed otherwise in
Windows Sandbox: 370 ms lay between the only question and the click, and all that the click
brought was `WM_NCACTIVATE`, with the window already in the foreground.
[What has been tried](../tried.md#an-editor-that-opens-in-the-background) has the numbers.

## Decision

**A top-level window that is the active one already runs its activation handler also when
`WM_NCACTIVATE` tells it that its title is that of the active window now, 60 ms later**
(`TopLevelWindow::OnMessage`). The handler only posts the question, as before, and `UpdateShading`
answers it as before, by decision 0066.

It is later because the same message comes with a click on the desktop. The desktop shares the
input queue of the program, so Windows gives the foreground to the queue, and with it to the window
that is active there, and only then the desktop takes over. That took 3 to 42 ms in 16 cases. Asked
at once, the photos were dimmed for 4 ms, twice of two times. Nothing waits meanwhile: it is a timer
of the window. If the time is too short once, there is that flash, and the desktop taking over
brings the next question, so the answer is right in the end. A usual activation asks at once.

## Why not the alternatives

- **`SetWinEventHook` with `EVENT_SYSTEM_FOREGROUND`.** Decision 0066 left it out because no change
  of the foreground was known that no window of the program hears of. This one is heard of too, only
  with another message. The hook would come for every change of the foreground in the session, and a
  test on a hidden desktop cannot have it.
- **`WM_ACTIVATEAPP`.** It came when the window opened in the background, and not with the click.
- **Asking again for a while after a window has opened.** The user may bring it forward a minute
  later.
- **Not opening the window in the background.** That is for Windows to decide, and it is right: a
  window that takes the keyboard from somebody who is typing elsewhere is worse.

## Consequences

- **The handler can run though the foreground is the same:** Windows sent the message a second time
  now and then. The desk does nothing when the answer is the same (`PhotoDesk::SetAttended`).
- **The shade does not flash with a menu.** The question is still not answered while a menu of a
  photo or of the icon is open, and the window that gets the foreground back hears `WM_ACTIVATE`.
- **`EveryEditorTellsWhenItComesToTheForegroundThoughItWasActiveBefore` and
  `ManagerSaysWhenItComesToTheForegroundThoughItWasActiveBefore`** send the message instead of
  Windows, because no window of a hidden desktop comes to the foreground. They fail when nothing
  is asked, and when it is asked at once. That Windows sends this message, and nothing else, was
  seen with a real desktop only.

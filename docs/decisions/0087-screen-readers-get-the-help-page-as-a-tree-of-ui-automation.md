# 0087. Screen readers get the page of the help as a tree of UI Automation

Accepted, 2026-12. The owner chose it on 2026-12-19. It is the first of two steps: the second
gives screen readers the text of the page itself, and the page is a document since
([decision 0088](0088-screen-readers-read-the-help-page-as-text.md)).

## Context

Since [decision 0085](0085-the-help-shows-its-page-without-a-browser.md) the program draws the
page of its help in a window of its own, `ui::HelpPane`. A browser read the page to screen
readers, and the owner left that for a step of its own. A window that draws everything itself is
an empty pane to a screen reader. The contents, the toolbar and the search box of the help
window are standard controls, which screen readers already read.

The owner was shown three ways on 2026-12-19:

1. **A tree of UI Automation**: the page as a document, and in it its headings with their
   levels, texts, lists, pictures and links. A screen reader goes from part to part and from
   heading to heading, reads a picture by what it shows, and follows a link. A part is read as a
   whole, not line by line or word by word.
2. **The same, and the text of the page** (`ITextProvider`): read by letters, words, lines and
   paragraphs, and all of it in one go, as from a browser. Twice the code of the first, and the
   part whose result only a person who listens can judge.
3. **MSAA** (`IAccessible`): a flat list without levels of headings or reading by lines, which
   Narrator reads through a layer of its own. Less code, and less than the first way.

He chose the second, in two steps, the tree first, so that he could try it with a screen reader
before the text is done.

## Decision

- **`core::HelpAccessTree` says what the parts of a page are**: the page itself, named as the
  program; the name of the program as a heading of level 1, a topic as one of
  level 2, a part of a topic as one of level 3; paragraphs, notes and the line above the name of
  the program as texts; a list around its items, each item with its place in the list and how
  many the list has; a picture named by what it shows, as the page says it for whoever cannot see
  it; and the links of a block in the block, named by their words. It needs no Windows, and
  unit tests have it.
- **`ui::HelpPaneAccess` gives that tree to UI Automation**, from the window of the pane
  (`WM_GETOBJECT`). The page is a pane that takes the keyboard, not yet a document: a document
  has to give its text as well, and Narrator went past a page that called itself one without it,
  to the windows under the help. It becomes a document in the second step. Each part has its kind of control, its name, the level of a heading, the
  anchor of a topic as its id, where it is on the screen and whether it is in the pane. A link
  can be clicked and takes the keyboard. Any part can be brought into the pane, as a screen
  reader asks when it reads on. When Tab takes the keyboard to another link, screen readers are
  told. A page of another language takes the place of the parts of the old one, which answer
  nothing from then on, and so do the parts of a pane that is gone.
- **UI Automation calls the parts on the thread of the help** (`UseComThreading`), which has
  COM, as it did for the browser: a screen reader that asks never waits for the thread of the
  photo windows ([decision 0002](0002-nothing-slow-on-the-ui-thread.md)).
- **No text of the program is added.** The kinds of the parts are named by the screen reader, in
  its language, and the rest comes from the page.

## Why not the alternatives

- **MSAA.** See above. Microsoft has UI Automation for new controls, and Narrator works with it
  directly.
- **Standard controls under the page with its text,** such as read-only edit fields. A screen
  reader would read them where they are, not where the page shows its parts, and the page would
  be in two copies that have to agree.
- **The text of the page in this step.** The owner chose to try the tree first.
- **The tree in `ui` alone.** What the parts of a page are needs no Windows, so it is in `core`,
  where unit tests reach it.

## Consequences

- `polarpins_ui` links `uiautomationcore`, a part of every Windows that the program runs on, which
  the build finds in the Windows SDK. Only `src/ui/help_pane_access.cpp` uses UI Automation.
- Windows 10 before version 1803 knows no levels of headings: a heading is a text there. The
  place of an item in its list came with version 1709.
- The tests ask the parts as UI Automation does, on a hidden desktop, with the real pages: every
  part in the order of the page, where it is, a link clicked and given the keyboard, the part
  under a point of the screen, the page of another language, and a pane that is gone. One test
  is a client of UI Automation itself, on another thread, through the window of the pane, and a
  smoke test reads the help of the program from another process, as a screen reader does.
- **The owner tried it with Narrator** on 2026-12-19, when the page still called itself a
  document. Narrator went to the windows under the help, a menu and the Photo Manager, and he
  found it too erratic to try more. A client of UI Automation in another process got all 252
  parts of the page, each in its place, so it was not the tree that was missing: the rules of
  UI Automation have a document give its text. The page has been a pane since.
- No test hears a screen reader. What Narrator and NVDA read of the page, and with which keys,
  is for a person to try.

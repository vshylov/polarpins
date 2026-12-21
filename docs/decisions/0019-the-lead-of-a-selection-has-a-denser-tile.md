# 0019. The photo that leads a selection has a denser tile in the Photo Manager

Accepted, 2026-12.

## Context

Some commands of the Photo Manager act on several photos and need one of them: "Make same" gives
the others its angle, width, height or style, the Crop Board and the properties open with it, and
its picture is the one that a drag shows on top. That photo, the lead, is the one with the focus
if it is selected, or else the first of the selection. The list showed all the selected tiles
alike, so nobody could tell which photo the others would follow. The help said "the photo whose
thumbnail you clicked last", which is not true after a click with Ctrl that takes a photo out of
the selection, or when the keyboard moves the focus.

The owner asked for a way to show the lead, was shown three, and chose this one.

## Decision

**While two or more photos are selected, the tile of the lead is denser than the others, and its
line is twice as thick** (`kLeadLook`, `kIdleLeadLook` and `kLeadLineWidth` in
`photo_manager.cpp`).

| State of the list | The others | The lead |
| --- | --- | --- |
| With the focus | Accent at 32 of 255, a line at 140 | Accent at 80, a solid line |
| The pointer over the tile | 48 | 96 |
| Without the focus | Black at 16 (24 under the pointer), a line at 36 | Black at 36 (44), a line at 96 |
| A contrast theme, where the list draws the items | The selection of the system | The same, with a ring of two lines around the cell of the thumbnail |

- One photo alone has no mark: it leads nothing.
- `PhotoManagerWindow::LeadId` is the only place that knows the rule. `Run` gives it to the
  delegate, `BeginDrag` uses it, and the tile is drawn from it, so what is marked is what is used.
- Photos that are added from files or pasted are an exception. They lie on the photo with the
  focus, and on none if it is not selected, as before. They do not follow the lead that falls back
  to the first of the selection.
- The list repaints an item only when its own state changes, but another item can make it the lead
  or take that away. `UpdateLeadMark` repaints the tiles that got or lost the mark, after
  `LVN_ITEMCHANGED` and after `Sync`.
- In a contrast theme the list draws the thumbnail at the top of the item and the caption at its
  bottom, higher and lower than the tile has them. The ring is the outline of the cell where the
  list has drawn it (`ManagerTileLayout::listCell`). It lies in the padding of the thumbnail and
  touches neither the picture nor the caption. Such a theme fills a selected item with its
  highlight. The thick line of the ring is the one of the theme's colors of the text and of the
  background that stands out more from the highlight (`core::ClearerInkOn`), and the hairline
  inside it is the other one.
- The help tells how to choose the lead: a right click on a selected thumbnail keeps the selection
  and moves the focus there. That is what the list of Windows does, and a test holds it.
- A frame dragged around thumbnails leaves the focus where it was. So the first photo in the frame
  leads, unless the frame holds the photo that was clicked before. The help says so, its picture
  of a frame shows the first tile as the lead, and a test holds this as well.

## Why not the alternatives

The owner was shown these and chose the decision instead:

- **A badge with a pin in the corner of the thumbnail.** It reads at once, but it covers a part of
  the picture, is hard to see at 32 pixels, and adds a drawing that needs a version for every
  scale and for the contrast themes.
- **A ring around the picture inside the tile.** It leaves the tile alone, but with a frame of the
  photo's own style close by, two lines around one picture look like a fault of the drawing.

Showing the mark for a single selected photo was not offered: it would say nothing, and every
click would flash a denser tile.

## Consequences

- A new command that needs one photo of a selection takes `LeadId`, never the focus or the first
  of the list on its own.
- The numbers were chosen by eye at 125% with the blue accent of Windows. Even a black accent at
  96 of 255 on white leaves a gray that a black caption reads well on, but the tiles were not
  looked at with another accent color.
- In a contrast theme the mark was at first the focus ring of the program's own controls around
  the tile. The owner tried it in the themes "Desert" and "Night sky" of Windows 11: the ring ran
  across the caption, and its thick line had the color of the text, which is close to the
  highlight in both. The owner tried the ring as it is now in both themes and found it good
  ([what was tried](../tried.md#the-mark-of-the-photo-that-leads-a-selection-in-the-photo-manager)).
- What a contrast theme paints under a selected item while the list has no focus is not known.
  If it is the color of the background, only the hairline of the ring shows there.
- The picture `mass_operations.webp` of the help shows the mark, and both pages describe it.

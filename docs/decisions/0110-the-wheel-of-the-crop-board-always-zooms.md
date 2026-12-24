# 0110. The wheel of the Crop Board always zooms

Accepted, 2026-12. The owner chose it on 2026-12-24.

## Context

Since the first version the Crop Board had a setting for its mouse wheel, "Mouse wheel action", in
its "Options" menu and in the Settings window: the wheel zoomed, or it scrolled the picture up and
down, or left and right.

On 2026-12-24 the owner tried version 0.6.1 on a touch screen. For a window that takes no gestures
itself, Windows makes turns of the wheel with Ctrl held from two fingers that spread or pinch. So
two fingers zoomed the picture only while the wheel was set to zoom, and did nothing for it with
one of the other two settings. He found that these two have no use left: a program that shows a
picture zooms it with the wheel, and the picture is moved by its scroll bars, or by a finger.

## Decision

- **The wheel over the picture of the Crop Board zooms, and nothing sets it to do otherwise.** The
  scroll bars move the picture.
- **The setting is gone** from the "Options" menu of the Crop Board, from the Settings window, from
  the texts of every language and from the help.
- **`MouseWheelAction` under `[CropBoard]` of `options.ini` is neither read nor written.** The
  version of the profile format stays as it is.

## Why not the alternatives

- **Keeping the setting, and having two fingers zoom whatever it says.** The gestures can be told
  from the wheel, so that was possible. The owner saw no use in a setting that nobody would look
  for, in two places and fourteen languages.
- **Scrolling with a key held, such as Shift.** Nobody asked for it. It needs no setting, so it can
  come later.

## Consequences

- **A profile of an older version keeps working.** Its line is not read, and is gone once the
  options are saved again. An older program that opens a profile of a newer one finds no such line
  and zooms, which was its default. So the format version does not change.
- **Whoever had set the wheel to scroll finds it zooming** after the update. The changelog says so.
- **Two fingers that move together on a touchpad** reach a program as turns of the wheel, so they
  zoom as well, as they did while the setting was "Zooming". This was not tried.
- The Settings window is a row shorter, and its picture in the help was made again.
- `CropWheelAction` is gone from `core/crop_view`, and the commands of the Crop Board for the grid
  have other numbers. The smoke tests take the numbers from the list of the board.

# 0023. A photo dropped from the Photo Manager moves onto the screen

Accepted, 2026-12.

## Context

A photo dragged from the Photo Manager to the desktop hangs from the point where it is dropped by
the middle of its top edge, as from a pin. A photo turned by more than 90 degrees has that edge
below the rest of it, so it hangs up from the point. On 2026-12-05 the owner dropped such a photo
near the top left corner of a monitor, and almost all of it lay beyond the edge. The help calls the drop a
handy way to get back photos that are off the screen.

The owner was offered four ways: move the photo onto the screen after the drop, hang it by its
center, hang it by whichever edge is on top on the screen, or leave it. The owner chose to move
it onto the screen.

## Decision

**After the drop, the photo moves by as little as it takes for all of it to lie in the work
areas, the screen without the taskbar (`core::ShiftOntoScreen`, the last step of
`core::PlaceTopCenterAt`).**

- Away from the edges nothing changes: the middle of the top edge is at the point.
- What has to be on the screen is the outline of the photo, the paper with its frame, but not its
  shadow.
- If the work areas hold all of the photo, it stays, also across the edge between two monitors.
  Else it moves into the work area of its own monitor along one axis if that is enough, and along
  both if not. So a photo dropped at the top of the edge between two monitors moves down and stays
  on both, and one that the shorter monitor would cut off moves wholly onto the other.
- It moves into the work area of the monitor that it has the size for, so its center stays there.
- A photo that is dragged on the desktop is not moved. It can still be put partly beyond the edge
  on purpose.

## Why not the alternatives

- **Hang it by its center.** Near a corner, three quarters of the photo could still lie beyond the
  edge, and every drop would put the photo somewhere else under the pointer than before.
- **Hang it by the edge that is on top on the screen.** The photo would always hang down from the
  point, but near the bottom and the sides of the screen part of it would still lie beyond.
- **Leave it.** A drop that is meant to bring photos back could take one away.
- **Keep the photo inside its own monitor.** Simpler, but a photo could no longer be dropped
  across the edge between two monitors, which they both show.

## Consequences

- Near the edge of the screen, the pin is no longer under the pointer.
- The work areas are read once for each drop (`win::EnumerateWorkAreas`).
- A photo moves only towards its own monitor, never further onto another one.
- A taskbar that hides itself leaves the whole monitor to the work area, so a photo can lie where
  the taskbar shows.
- With the monitors above one another, the taskbar at the bottom of the upper one lies between
  them. A photo dropped there moves wholly onto one of them, because its part under that taskbar
  would be hidden.
- The owner tried it by hand, with the taskbar at the bottom, on the left, at the top and hiding
  itself, and with the monitors side by side and above one another, and found it right in each
  case. See
  [what was tried](../tried.md#several-monitors-with-different-display-scales-and-moving-photos-between-them).

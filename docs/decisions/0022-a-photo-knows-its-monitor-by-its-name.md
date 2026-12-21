# 0022. A photo knows its monitor by the name that Windows gives it

Accepted, 2026-12.

## Context

A photo keeps the monitor that it was measured on: `ScreenBounds.*` in `photos.ini` are the place,
the size and the scale of that monitor. When the monitors change, `core::ChooseMonitor` took the one
with the same origin, else the nearest one.

On 2026-12-05 the owner made the monitor on the left the primary one. Windows puts the primary
monitor at (0, 0), so every origin moved. The photos of the old primary monitor took the new one,
which now had their origin. Those of the other monitor came to it only because it was the nearest.

The owner was offered three ways: keep the name of the monitor with each photo, know a monitor by
its resolution and scale first, or leave it as it was. The owner chose the name.

## Decision

**Each photo keeps the name that Windows gives its monitor, such as `\\.\DISPLAY1`
(`MonitorBounds::device`, `ScreenBounds.Device` in `photos.ini`). `ChooseMonitor` looks for that
name first, then for the origin, then for the nearest monitor.**

- The name is `szDevice` of `MONITORINFOEXW`, which `GetMonitorInfoW` gives with the rest.
- A name that is not there, as in a profile of an older version or when the monitor has been
  unplugged, leads to the origin as before. So the photos of an unplugged primary monitor still
  come to the monitor that takes its place.
- A monitor with the same place, size and scale and only another name, or a name where there was
  none, does not move or resize a photo (`MonitorBounds::SameArea`). Otherwise the first start
  after an update would change the sizes of some photos by a little.
- The key is written only when the name is known. The version of the profile format stays 2.

## Why not the alternatives

- **The name of the monitor itself.** `EnumDisplayDevicesW` with `EDD_GET_DEVICE_INTERFACE_NAME`
  gives a path such as `\\?\DISPLAY#SAM75C2#...`, which names the monitor and its socket. It would
  stay if Windows numbered its outputs anew. On the owner's machine it took 140 microseconds a
  call, against half a microsecond for `GetMonitorInfoW`, and a dragged photo asks for its monitor
  at every move of the mouse. It would need a cache that is renewed with the monitors.
- **Resolution and scale first.** The profile would not change, but two monitors of the same kind
  would still swap their photos.
- **The shift of all the monitors,** found from the monitors of all the photos. The profile would
  not change, but it cannot tell two monitors of the same kind apart while photos lie on only one
  of them, and it is more code.
- **A later version of the format.** An older program reads the file rightly. It leaves the names
  out when it saves, and then knows the photos by their origins, as it always did. A later version
  would keep it from opening the profile at all.

## Consequences

- A photo stays on its monitor, at the same place on it, when another monitor becomes the primary
  one, and when the monitors are arranged anew in the display settings, which moves the origin of
  one of them. The owner tried both. See
  [what was tried](../tried.md#several-monitors-with-different-display-scales-and-moving-photos-between-them).
- A photo that lies across the edge between two monitors keeps its place on its own monitor when
  the other one moves. Its part beyond that edge may then lie beyond the screen.
- If Windows gives its outputs other numbers, as it may after a new driver or with the cables
  swapped, a photo can go to the monitor that has its old name now. The path above would then be
  the better name.
- The monitor of a Remote Desktop session gets another name with every connection: on 2026-12-06
  it was `\\.\DISPLAY1`, and `\\.\DISPLAY17` after the connection had been closed and opened
  again. Its photos then find it by its origin. In between, Windows lists a monitor that is none,
  see [decision 0030](0030-photos-keep-their-monitors-while-nobody-is-connected.md).
- The integration tests check that each monitor has a name of its own, and that `MonitorBoundsAt`
  gives the same one as `EnumerateMonitors`.

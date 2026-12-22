# 0100. The log is in the folder of the profile

Accepted, 2026-12. The owner asked for it on 2026-12-22. It replaces what
[0008](0008-one-statically-linked-program-file.md),
[0049](0049-an-exception-that-cannot-go-on-ends-the-program-with-a-line-in-the-log.md) and
[0052](0052-the-log-is-written-on-a-thread-of-its-own.md) say about the place of the log.

## Context

`PolarPins.log` was beside the program. The program may lie anywhere, also where it cannot write: in
the folder of a package from the Microsoft Store, in `Program Files`, or on a share that is
read-only. It then had no log, and nobody was told. The profile is in a folder that the program has
to be able to write to anyway.

## Decision

- **The log is `PolarPins.log` in the folder of the profile**, wherever that is, also with
  `--profile=`. The thread of the log makes the folder if it is not there yet.
- **It is one of the names that a profile has** (`core::IsNameInProfile`). A folder `Data` with
  nothing else in it is still free for a portable copy.
- **A backup does not have it**, and restoring one leaves it alone.
- The installer deletes the log that version 0.6.0 has left beside the program. A portable copy
  leaves the old one where it is.

## Consequences

- The program writes nothing beside itself.
- The log stays with the profile when the program is uninstalled, and goes with it when a package
  is.
- If the folder of the profile cannot be made or written to, there is no log. The program then says
  in a window what is wrong.

# 0058. An algorithm over a whole container is called through `std::ranges`

Accepted, 2026-12. The owner chose it on 2026-12-13.

## Context

The code called the algorithms of the standard library in two ways. In `src`, 19 calls went
through `std::ranges` and took the container, and 63 went over a whole container with a pair of
iterators, as in `std::sort(names.begin(), names.end())`. The tests and the tools had 43 more of
the second kind. The inspections of CLion named nearly all of them on 2026-12-13, and nine loops
over a map that used only the values or only the keys of its pairs.

## Decision

- **An algorithm that goes over a whole container takes the container, through `std::ranges`:**
  `std::ranges::sort(names)`, `std::ranges::find(ids, id)`.
- **A loop over a map that needs only its values or only its keys goes over
  `std::views::values` or `std::views::keys`,** with the type of the value or the key written out,
  as in `for (const Operation& operation : operations_ | std::views::values)`.
- **A part of a container keeps its pair of iterators** and the name without `ranges`, as in
  `std::fill(lengths.begin(), lengths.begin() + 144, ...)`. So does a container that is gone
  through backwards.

106 calls and the nine loops were changed on that day.

## Why not the alternatives

- **Leaving both.** New code had two examples to follow. A pair of iterators can also name the
  beginning of one container and the end of another, which the compiler takes.
- **A pair of iterators everywhere.** It is the longer way to say the same, and the program is
  written in C++20.
- **`std::ranges` for a part as well.** `std::ranges::fill(first, last, value)` says nothing that
  `std::fill` does not.

## Consequences

- **`std::ranges::unique` gives the range to take away,** not an iterator:
  `const auto repeated = std::ranges::unique(faces);` and then
  `faces.erase(repeated.begin(), repeated.end());`.
- **The algorithms of `std::ranges` ask more of a type and of a comparison.** Sorting without a
  comparison needs `==` and all four of `<`, `>`, `<=` and `>=`, which a defaulted `<=>` gives. A
  comparison that is passed has to take its two arguments in either order. Where a container is
  sorted or searched by one member, a projection says so and needs no comparison:
  `std::ranges::lower_bound(places_, key, {}, &NamedPlace::key)`.
- **`std::equal` with the beginning alone of the second range has no such call.** Either both
  containers are compared whole, and `std::ranges::equal` then compares their lengths itself, or
  the call stays as it is, as in `tests/unit/test_recent_colors.cpp`.
- **The speed is the same.** With the core library before and after, in Release, a list of 2,000
  photos was written and read in 24.5 and 24.3 ms, and a section of 20,000 keys was read and
  searched in 11.2 and 11.3 ms, each the shortest of 280 runs.
- CLion names a call that could take the container, so the editor shows what does not follow
  this.

# 0097. The rule of SonarQube Cloud about pseudorandom numbers is switched off

Accepted, 2026-12. The owner chose it on 2026-12-21.

## Context

`cpp:S2245` asks of every use of a pseudorandom number generator to "make sure that using this
pseudorandom number generator is safe here", and counts it as a vulnerability. The program has one
generator, `std::mt19937` in `Application`, and passes it to what needs a random number. Until
2026-12-21 that was the place of a new photo: the four issues there were marked "False positive"
on 2026-12-03, and again when the headers were renamed.

"Randomize" ([decision 0095](0095-randomize-changes-each-photo-visibly-and-a-little.md)) brought
14 more, one for each function, parameter and distribution that the generator passes through. They
gave the new code of its pull request a security rating of C, and the quality gate failed.

## Decision

**`cpp:S2245` is switched off for all files** in `sonar-project.properties`.

The program makes no secret, key, token or name that someone must not guess. Its random numbers
only decide where a new photo lies and how "Randomize" turns, resizes and moves a photo.

## Why not the alternatives

- **Marking each issue "False positive",** as before. Every function that takes the generator
  brings another, and each needs the owner's word.
- **Another generator that the rule does not know.** It would hide the same use from the analysis,
  and the code would be no safer.

## Consequences

- If the program ever needs a random number that must not be guessed, nothing will remind of
  `BCryptGenRandom`: this record has to.
- The issues of the rule that were marked "False positive" on `main` are closed by the next
  analysis, with their marks.

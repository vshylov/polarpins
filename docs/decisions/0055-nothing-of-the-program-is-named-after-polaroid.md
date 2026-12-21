# 0055. Nothing of the program is named after Polaroid

Accepted, 2026-12. The owner decided it on 2026-12-13, before the repository is made public.

## Context

Polar Pins shows photos with a frame that is wider at the bottom, as an instant photo has it.
The code that draws a photo was named after the best-known maker of such photos: the file
`polaroid_renderer`, the function `RenderPolaroid`, five tests of it, and one comment that
called a photo on the desktop a polaroid. The names were in the first commit of the repository.

Polaroid is a trademark. No text of the program, of the help, of Setup or of the site uses the
word. But the code is to be public, and its names are read by everyone who works on it and are
quoted in documents, commits and pull requests.

## Decision

**Nothing of the program is named after Polaroid: no file, no name in the code, no test, no
text that a user sees, and no comment that calls a photo so.** What is drawn is a photo, as
everywhere else in the code: the file is `photo_renderer`, and the function is
`render::RenderPhoto`.

The word stays where it is the subject: in this record and in the history from before the
repository was opened, which stays private
([decision 0081](0081-the-public-repository-begins-with-one-commit.md)).

## Why not the alternatives

- **Leaving the names.** They are inside the program, and nobody is offered anything under
  them. But a name in the code finds its way into what others read, and the next name of that
  kind would have been easier to give. The change was about thirty lines.
- **Another word for the look,** such as "instant photo" or "print". The code calls the thing a
  photo in every other place: `PhotoWindow`, `PhotoLayout`, `PhotoStyle`. A second word for it
  would have to be explained.
- **Rewriting the history,** so that the word is in no commit. The history says what was, and
  a name of a file in an old commit names nothing that is offered now.

## Consequences

- Names of the kind are not given again. Nothing checks that. A search of the files of the
  repository for the word finds only the documents that speak of this decision.
- The descriptions of the program go on without the word, as they always have: "photos with a
  frame, a shadow and a caption".

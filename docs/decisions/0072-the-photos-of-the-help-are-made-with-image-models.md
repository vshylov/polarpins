# 0072. The photos of the help are made with image models, and lie in the repository

Accepted, 2026-12. The owner chose it on 2026-12-16, before the repository becomes public. The dog
and the houses were made again on 2026-12-19, near to the photos of Pexels: see
[decision 0089](0089-the-dog-and-the-houses-are-made-again-near-to-the-first-photos.md).
Since [Decision 0116](0116-the-program-draws-the-pictures-of-its-help.md) the program
has smaller copies of the photos built in, in `resources/help/photos`: it draws the pictures of
its help with them. The copies are only pixels, without the mark of their origin.

## Context

The pictures of the help are made from eight photos. Seven were from Pexels, and none of the eight
was in the repository: they lay in a folder on the computer of the owner, which was to be deleted.
Without them nobody could make the pictures again.

The owner is going to make the repository public. On 2026-12-16 the
[terms of Pexels](https://www.pexels.com/terms-of-service/) forbade selling or distributing its
photos by themselves, in any digital form, and counted a photo that was only cropped or made
smaller as the photo itself. They did not say that this is meant for sales alone. The short page
about the license is milder, and nothing says which of the two counts. The small copies in
`site/pictures` were such files, too.

## Decision

- **Seven photos are made with image models.** The owner made six of them with a model of Google,
  showed it the photos of Pexels as examples, chose results that are not much like them, and edited
  some of these again. The seventh, the sloth, is by GPT Image 2.6 of OpenAI, from a description
  alone. They have the same subjects as before, so what the README and the site say about them is
  still true. The Mona Lisa stayed.
- **They lie in `tools/help_shots/photos`,** and `tools/make_screenshots.ps1` takes them from there.
  `README.txt` there says which model made which.
- **We say how they were made,** in that file, in the README and on the credits page of the site.
  The [terms of OpenAI](https://openai.com/policies/row-terms-of-use/) give the rights to what the
  model makes to whoever asked for it, and forbid passing it off as the work of a person. Google
  claims no rights to what [its models](https://ai.google.dev/gemini-api/terms) make.

## Why not the alternatives

- **The photos of Pexels in the repository,** to be taken out before it becomes public. A deleted
  file stays in the history, and the branches of the pull requests on GitHub cannot be rewritten.
- **The photos of Pexels in a folder outside the repository.** Only the owner could make the
  pictures, and the copies on the site would still be in the way.
- **Photos under CC0,** from StockSnap, Flickr and Wikimedia Commons. Seven were found, and the
  pictures of the help were made with them. They were darker and flatter than those before, the dog
  looked sad and the antelope ill, and the owner did not want them. The mark of CC0 also has to be
  checked for each ([lessons](../lessons.md#build-and-tools)).
- **A whole set from descriptions written by an agent,** made with GPT Image 2.6 and tried with Nano
  Banana 3 as well. It was much better than the one under CC0, but of those photos the owner liked
  the sloth alone, and made the others anew.

## Consequences

- Nobody has to be named for the seven photos, and they are under the license of Polar Pins like the
  rest of the repository, as far as there are rights in what a model makes.
- The terms of Pexels allow its photos to be changed, and forbid sharing what is "in substantially
  the same form". On 2026-12-16 the six were laid beside the photos that they began with: the
  houses, the road, the antelope and the gourds are others, and the dog and the staircase are the
  nearest, with another pose and shore, and another wall and railing. That they are new works is
  our reading, not that of a lawyer. What a lawyer said of the six on 2026-12-20 is in
  [decision 0094](0094-only-the-owner-changes-polar-pins.md).
- The files carry the mark of their origin that the models put into them (C2PA). It is left there.
- The photos of Pexels are still in the history, as small copies in `site/pictures`. That history
  stays private: the public repository begins with one commit
  ([decision 0081](0081-the-public-repository-begins-with-one-commit.md)).
- A model makes mistakes that a camera does not. One staircase was seen from above and had a
  skylight at its top. Look at the paws, horns, windows and shadows of a new one before you take it.

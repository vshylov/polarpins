# 0033. The SonarQube Cloud rule about "photo" in the description of a picture is off for the help

Accepted, 2026-12.

## Context

The rule `Web:S6851` looks at the `alt` text of a picture for the words "image", "photo" and
"picture". A screen reader says "image" before it reads the text, so "image of a sunrise" says it
twice.

The analysis of the pull request that added the help in ten more languages
([decision 0032](0032-the-help-in-every-language-of-the-interface.md)) found twelve new issues,
all of this rule: nine on the French page, one on the Spanish one and one on each of the two
Portuguese ones. They were checked against the pages on 2026-12-07, and none is right:

- **In French, "photo" is the word for what the program shows,** as in "Quatre photos qui se
  chevauchent sur le bureau", and it is in the names of the Photo Manager and of the Crop Board.
  No description says that it is a photo of something.
- **In Spanish and Portuguese the rule found "image" inside "imagen" and "imagem",** in the name
  of a menu item: "Cambiar imagen y recortar...". A test wants that name on the page as the
  language file has it.

The English page says the same things, such as "A photo with the grip on it". One issue of the
rule there had been marked as a false positive in SonarQube Cloud before, when the picture of
the default style window was added.

## Decision

**`sonar-project.properties` ignores `Web:S6851` in `resources/help`.** The owner decided it on
2026-12-07.

## Why not the alternatives

- **Marking each issue as a false positive in SonarQube Cloud,** as was done once. There are
  twelve now, and every picture that is added to these pages, or whose line is changed, would
  bring the same issue again. The reason would not be beside the setting either
  ([decision 0012](0012-sonar-rules-that-do-not-fit.md)).
- **Other words in the descriptions.** The name of a menu item cannot be changed, and a French
  description that avoids the word for a photo would say less about a picture of photos.
- **Leaving the issues open.** The quality gate passed with them, but twelve issues that nobody
  will follow hide the next one that is right.
- **Switching the rule off in every file.** The help pages are the only HTML that is analyzed
  today. If the templates of the site are analyzed one day, the rule can be right there.

## Consequences

- Nothing tells any more when a description of a picture in the help says that it is a picture,
  as in "picture of the options window". Whoever reads a change of a page has to see it.
- The issues of the rule in the help are not counted, in new lines and in older ones. The other
  rules for HTML stay on there.
- Eleven rules are switched off now: [ci.md](../ci.md#sonarqube-cloud).

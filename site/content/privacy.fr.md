+++
title = "Confidentialité"
description = "Ce que Polar Pins conserve et ce qu’il envoie."
+++

Cette page est une traduction. Si elle diffère de la [page en anglais](@/privacy.md), c’est la
page en anglais qui fait foi.

Vladimir Shylov réalise Polar Pins et ce site, et il est l’auteur dont parle cette page. Pour
toute question sur vos données, ou pour faire supprimer ce que l’auteur détient à votre sujet,
écrivez à [support@polarpins.com](mailto:support@polarpins.com).

## Le programme

Polar Pins n’envoie rien à son auteur ni à personne d’autre. Il n’a ni compte, ni télémétrie, ni
publicité, ne recherche pas de mises à jour et ne contient aucun code qui utilise le réseau.

Le programme installé conserve ceci sur votre ordinateur, sous votre compte Windows&nbsp;:

- **Votre profil**, dans `%APPDATA%\PolarPins`&nbsp;: des copies des images que vous ajoutez,
  l’emplacement des photos sur le bureau et vos paramètres. Vos fichiers d’origine ne sont jamais
  modifiés.
- **Un journal**, `PolarPins.log`, dans le dossier de votre profil et, jusqu’à la version 0.6.0,
  dans celui du programme. Il repart de zéro à chaque démarrage de Polar Pins. Il indique ce que
  le programme a fait et ce qui s’est mal passé, avec des nombres, mais sans images, ni légendes,
  ni noms de fichiers.
- **Une entrée de démarrage** dans votre partie du registre Windows, si vous activez
  «&nbsp;Démarrer avec Windows&nbsp;».

La version portable conserve au contraire le profil dans le dossier `Data`, à côté du programme,
et ne crée pas d’entrée de démarrage. Quiconque détient ce dossier détient vos images.

La version du Microsoft Store conserve le profil, avec le journal, dans le dossier que Windows lui
attribue pour ses données, sous `%LOCALAPPDATA%\Packages`. Pour «&nbsp;Démarrer avec
Windows&nbsp;», elle ne crée pas d’entrée dans le registre. Elle active une tâche de démarrage,
que Windows affiche parmi ses applications de démarrage, dans les Paramètres et dans le
Gestionnaire des tâches, où vous pouvez aussi la désactiver.

Une sauvegarde ne va que dans le fichier que vous choisissez, et elle contient vos images.
Protégez-la aussi bien que les images elles-mêmes.

Pour tout supprimer, désinstallez Polar Pins, puis supprimez le dossier de votre profil. Pour la
version portable, supprimez le dossier dans lequel vous l’avez extraite. Lorsque vous désinstallez
la version du Microsoft Store, Windows supprime son profil avec elle, et donc les photos qu’il
contient&nbsp;: sauvegardez d’abord le profil si vous voulez les garder.

## Le Microsoft Store

La version du Microsoft Store est le même programme, et elle n’envoie rien non plus. Mais c’est
Microsoft qui la distribue, ainsi que ses mises à jour, et Windows indique à Microsoft comment les
applications du Store sont utilisées et quand elles subissent une défaillance, dans la mesure où
ses paramètres le permettent&nbsp;: voir «&nbsp;Diagnostics et commentaires&nbsp;» dans ces
paramètres. La
[déclaration de confidentialité de Microsoft](https://www.microsoft.com/privacy/privacystatement)
indique ce que l’entreprise collecte et ce qu’elle en fait.

Microsoft en montre une partie à l’auteur, comme pour toute application du Store&nbsp;:

- **Des chiffres**&nbsp;: combien de personnes ont obtenu Polar Pins, l’ont installé, l’utilisent
  et pendant combien de temps, et l’ont désinstallé. Ils sont détaillés par jour, par pays, par
  type d’appareil, par version de Windows et de Polar Pins, ainsi que selon la tranche d’âge et le
  sexe que les personnes ont indiqués à Microsoft. Aucun nom ni aucune adresse ne les accompagne.
- **Des défaillances**&nbsp;: à quel endroit du programme celui-ci s’est arrêté brutalement ou a
  cessé de répondre, avec le jour, le pays, la version de Windows et le modèle de l’ordinateur.
  Pendant 30&nbsp;jours, l’auteur peut aussi obtenir le rapport que Windows a établi sur la
  défaillance. Windows n’envoie un tel rapport que si vous avez choisi d’envoyer des données de
  diagnostic facultatives. Ce rapport peut contenir une partie de ce que le programme avait alors
  en mémoire, comme le nom d’un fichier ou une partie d’une image. L’auteur supprime un rapport
  dès que la défaillance est comprise, et au plus tard au bout de 30&nbsp;jours.
- **Des achats**&nbsp;: vous payez Microsoft, qui ne communique à l’auteur ni votre nom, ni les
  informations de votre carte ou de votre compte. Pour chaque achat et chaque remboursement,
  l’auteur voit un numéro, la date, le prix et la taxe, si le paiement a été fait par carte, par
  PayPal ou d’une autre manière, ainsi que le pays et, pour la taxe, l’État, la ville et le code
  postal.
- **Des avis**&nbsp;: ce que vous écrivez sur Polar Pins dans le Store, que tout le monde peut y
  lire, avec le nom que le Store affiche pour vous. L’auteur voit aussi votre pays, vos versions
  de Windows et de Polar Pins, et le type d’ordinateur sur lequel vous l’avez écrit.

L’auteur utilise ces informations pour trouver des défauts et pour voir où Polar Pins est utilisé,
et ne les communique à personne.

## La fenêtre d’aide

Les pages de l’aide et leurs images sont intégrées à Polar Pins, et le programme les dessine
lui-même. L’aide ne se connecte à rien. Les liens vers d’autres sites s’ouvrent dans votre
navigateur.

## Ce site

Ce site ne dépose aucun cookie, n’utilise aucun outil de mesure d’audience et ne charge rien
depuis d’autres sites. Son seul script affiche l’heure et la date de votre ordinateur dans la
barre des tâches que dessinent deux de ses pages, et n’envoie rien. Le site est hébergé chez
Amazon Web Services, qui traite votre adresse IP afin de vous envoyer les pages. Les journaux
d’accès du site sont désactivés.

## Courrier électronique

Les messages envoyés à [support@polarpins.com](mailto:support@polarpins.com) et à
[conduct@polarpins.com](mailto:conduct@polarpins.com), adresse où sont signalés les problèmes liés
au comportement d’autres personnes, sont reçus par Amazon Web Services et transférés à l’auteur.
Une copie y est conservée pendant 30&nbsp;jours, puis supprimée. L’auteur utilise votre message
pour vous répondre et pour examiner ce que vous écrivez, et pour rien d’autre.

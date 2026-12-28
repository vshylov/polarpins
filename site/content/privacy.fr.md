+++
title = "Confidentialité"
description = "Ce que Polar Pins enregistre et ce qu’il envoie."
+++

Cette page est une traduction. En cas d’écart avec la [version anglaise](@/privacy.md), cette
dernière fait foi.

Polar Pins et ce site sont développés par Vladimir Shylov (ci-après «&nbsp;l’auteur&nbsp;»). Pour
toute question relative à vos données ou pour demander la suppression d’informations vous
concernant détenues par l’auteur, écrivez à
[support@polarpins.com](mailto:support@polarpins.com).

## Le programme

Polar Pins ne transmet aucune donnée à son auteur ni à des tiers. Il fonctionne sans compte, sans
télémétrie et sans publicité, ne vérifie pas la présence de mises à jour et ne comporte aucun code
réseau.

La version installée enregistre les éléments suivants sur votre ordinateur, sous votre compte
Windows&nbsp;:

- **Votre profil**, dans `%APPDATA%\PolarPins`&nbsp;: une copie des images ajoutées, la disposition
  des photos sur le bureau, leurs légendes et leur apparence, ainsi que vos paramètres. Vos
  fichiers originaux ne sont jamais modifiés.
- **Un journal d’exécution**, `PolarPins.log`, dans le dossier du profil (et dans le dossier du
  programme jusqu’à la version 0.6.0). Réinitialisé à chaque lancement de Polar Pins, il indique
  ce que le programme a fait et ce qui s’est mal passé, avec des nombres mais sans images,
  légendes ni noms de fichiers.
- **Une entrée de démarrage automatique** dans la branche utilisateur du registre Windows, si vous
  activez l’option «&nbsp;Démarrer avec Windows&nbsp;».

La version portable stocke quant à elle le profil dans le dossier `Data`, juste à côté de
l’exécutable, et ne crée pas d’entrée de démarrage. Toute personne ayant accès à ce dossier a donc
accès à vos images.

La version du Microsoft Store place le profil et le journal dans le dossier que Windows lui
attribue pour ses données, sous `%LOCALAPPDATA%\Packages`. Pour l’option «&nbsp;Démarrer avec
Windows&nbsp;», elle n’écrit pas dans le registre mais active une tâche de démarrage visible parmi
les applications de démarrage dans les Paramètres de Windows et dans le Gestionnaire des tâches, où
vous pouvez aussi la désactiver.

Une sauvegarde n’est enregistrée que dans le fichier de votre choix et renferme une copie de vos
images&nbsp;: veillez sur elle avec le même soin que sur vos photos originales.

Pour tout supprimer, désinstallez Polar Pins puis supprimez le dossier de votre profil. Pour la
version portable, supprimez le dossier dans lequel vous l’avez extraite. Lors de la désinstallation
de la version du Microsoft Store, Windows supprime automatiquement son profil et toutes les photos
qu’il contient&nbsp;: sauvegardez d’abord le profil si vous tenez à les conserver.

## Le Microsoft Store

La version du Microsoft Store est exactement le même logiciel et n’envoie rien par elle-même. En
revanche, Microsoft assure sa distribution et ses mises à jour, et Windows indique à Microsoft
comment les applications du Store sont utilisées et quand elles subissent une défaillance, dans la
mesure où ses paramètres le permettent (rubrique «&nbsp;Diagnostics et commentaires&nbsp;»). La
[déclaration de confidentialité de Microsoft](https://www.microsoft.com/privacy/privacystatement)
détaille les données collectées et leur traitement.

Comme pour toute application publiée sur le Store, Microsoft en montre une partie à l’auteur&nbsp;:

- **Statistiques**&nbsp;: nombre d’acquisitions, d’installations, d’utilisateurs actifs (avec la
  durée d’utilisation) et de désinstallations, ventilés par jour, pays, catégorie d’appareil,
  versions de Windows et de Polar Pins, ainsi que par tranche d’âge et genre renseignés auprès de
  Microsoft. Aucun nom ni aucune coordonnée n’y figurent.
- **Défaillances**&nbsp;: emplacement du code où le programme s’est interrompu ou figé, accompagné
  de la date, du pays, de la version de Windows et du modèle d’ordinateur. Pendant 30&nbsp;jours,
  l’auteur peut également consulter le rapport d’erreur généré par Windows — envoyé uniquement si
  vous avez autorisé les données de diagnostic facultatives. Ce rapport peut contenir une partie de
  ce que le programme avait alors en mémoire, comme un nom de fichier ou une portion d’image.
  L’auteur supprime chaque rapport dès que la défaillance est comprise, et au plus tard sous
  30&nbsp;jours.
- **Achats**&nbsp;: le règlement s’effectue auprès de Microsoft, qui ne communique à l’auteur ni
  votre nom, ni les données de votre carte ou de votre compte. Pour chaque achat ou remboursement,
  l’auteur voit un numéro, la date, le prix et la taxe, le mode de paiement (carte, PayPal, etc.),
  le pays et, à des fins fiscales, la région ou l’État, la ville et le code postal.
- **Avis**&nbsp;: ce que vous écrivez sur Polar Pins dans le Store, où tout le monde peut le lire,
  sous le nom que le Store affiche pour vous. L’auteur voit aussi votre pays, vos versions de
  Windows et de Polar Pins, ainsi que le type d’ordinateur sur lequel vous l’avez écrit.

L’auteur exploite ces éléments pour repérer les anomalies et pour voir où Polar Pins est utilisé,
et ne les transmet à personne.

## La fenêtre d’aide

Les textes et illustrations de l’aide sont directement intégrés à Polar Pins et dessinés par le
programme lui-même. L’aide n’établit aucune connexion réseau&nbsp;; les liens externes s’ouvrent
dans votre navigateur habituel.

## Ce site

Ce site n’utilise aucun cookie, aucun outil de mesure d’audience et aucune ressource externe. Son
unique script affiche l’heure et la date locales de votre appareil dans la barre des tâches
illustrée sur deux pages, sans rien transmettre. L’hébergement est assuré par Amazon Web Services,
qui traite votre adresse IP afin de vous envoyer les pages. Les journaux d’accès du serveur sont
désactivés.

## Courrier électronique

Les courriels adressés à [support@polarpins.com](mailto:support@polarpins.com) ainsi qu’à
[conduct@polarpins.com](mailto:conduct@polarpins.com), adresse où sont signalés les problèmes liés
au comportement d’autres personnes, sont reçus par Amazon Web Services puis transférés à l’auteur.
Une copie est conservée sur le serveur pendant 30&nbsp;jours, puis supprimée. Vos messages servent
exclusivement à traiter votre demande et à vous répondre.

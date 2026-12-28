+++
title = "Confidentialité"
description = "Données conservées localement par Polar Pins et politique de confidentialité."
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

La version installée enregistre uniquement les éléments suivants sur votre ordinateur, au sein de
votre session Windows&nbsp;:

- **Votre profil**, dans `%APPDATA%\PolarPins`&nbsp;: une copie des images ajoutées, la disposition
  et le style des photos sur le bureau, ainsi que vos paramètres. Vos fichiers originaux ne sont
  jamais modifiés.
- **Un journal d’exécution**, `PolarPins.log`, dans le dossier du profil (et dans le dossier du
  programme jusqu’à la version 0.6.0). Réinitialisé à chaque lancement de Polar Pins, il consigne
  les opérations et codes d’erreur sous forme numérique, sans jamais inclure d’images, de légendes
  ni de noms de fichiers.
- **Une entrée de démarrage automatique** dans la branche utilisateur du registre Windows,
  uniquement si vous activez l’option «&nbsp;Démarrer avec Windows&nbsp;».

La version portable stocke quant à elle le profil dans le dossier `Data`, juste à côté de
l’exécutable, sans toucher au registre. Toute personne ayant accès à ce dossier a donc accès à vos
images.

L’édition issue du Microsoft Store place le profil et le journal dans le dossier de données isolé
que Windows lui attribue sous `%LOCALAPPDATA%\Packages`. Pour l’option «&nbsp;Démarrer avec
Windows&nbsp;», elle n’écrit pas dans le registre mais active une tâche de démarrage visible parmi
les applications de démarrage dans les Paramètres de Windows et dans le Gestionnaire des tâches, où
elle peut être désactivée à tout moment.

Une sauvegarde n’est enregistrée que dans le fichier de votre choix et renferme une copie de vos
images&nbsp;: veillez sur elle avec le même soin que sur vos photos originales.

Pour effacer toute trace de la version installée, désinstallez Polar Pins puis supprimez le dossier
de votre profil. Pour la version portable, il suffit de supprimer le dossier extrait. Lors de la
désinstallation de l’édition du Microsoft Store, Windows supprime automatiquement son profil et
toutes les photos qu’il contient&nbsp;: exportez une sauvegarde au préalable si vous tenez à les
conserver.

## Le Microsoft Store

L’édition distribuée sur le Microsoft Store est exactement le même logiciel et n’envoie rien par
elle-même. En revanche, Microsoft assure sa distribution et ses mises à jour, et Windows transmet à
Microsoft des statistiques d’utilisation et des rapports d’incident selon vos réglages système
(rubrique «&nbsp;Diagnostics et commentaires&nbsp;»). La
[déclaration de confidentialité de Microsoft](https://www.microsoft.com/privacy/privacystatement)
détaille les données collectées et leur traitement.

Comme pour toute application publiée sur le Store, Microsoft met à disposition de l’auteur des
données agrégées&nbsp;:

- **Statistiques**&nbsp;: nombre d’acquisitions, d’installations, d’utilisateurs actifs (avec la
  durée d’utilisation) et de désinstallations, ventilés par jour, pays, catégorie d’appareil,
  versions de Windows et de Polar Pins, ainsi que par tranche d’âge et genre renseignés auprès de
  Microsoft. Aucun nom ni aucune coordonnée n’y figurent.
- **Rapports de plantage**&nbsp;: emplacement du code où le programme s’est interrompu ou figé,
  accompagné de la date, du pays, de la version de Windows et du modèle d’ordinateur. Pendant
  30&nbsp;jours, l’auteur peut également consulter le rapport d’erreur généré par Windows — envoyé
  uniquement si vous avez autorisé les données de diagnostic facultatives. Ce vidage mémoire peut
  contenir des fragments présents en mémoire vive lors de l’incident, tels qu’un nom de fichier ou
  une portion d’image. L’auteur supprime chaque rapport dès que le problème est résolu, et au plus
  tard sous 30&nbsp;jours.
- **Achats**&nbsp;: le règlement s’effectue auprès de Microsoft, qui ne communique à l’auteur ni
  votre identité ni vos moyens de paiement. Pour chaque achat ou remboursement, l’auteur voit
  uniquement un identifiant de transaction, la date, le montant hors taxes et la taxe, le mode de
  paiement (carte, PayPal, etc.), le pays et, à des fins fiscales, la région ou l’État, la ville et
  le code postal.
- **Avis**&nbsp;: le commentaire public laissé sur la fiche du Store sous votre nom d’affichage,
  ainsi que le pays, les versions de Windows et de Polar Pins et le type d’appareil utilisé.

L’auteur exploite ces éléments dans le seul but de corriger les anomalies et de connaître l’usage
du logiciel, sans jamais les transmettre à quiconque.

## La fenêtre d’aide

Les textes et illustrations de l’aide sont directement intégrés à Polar Pins et dessinés par le
programme lui-même. L’aide n’établit aucune connexion réseau&nbsp;; les liens externes s’ouvrent
dans votre navigateur habituel.

## Ce site

Ce site n’utilise aucun cookie, aucun outil de mesure d’audience et aucune ressource externe. Son
unique script affiche l’heure et la date locales de votre appareil dans la barre des tâches
illustrée sur deux pages, sans rien transmettre. L’hébergement est assuré par Amazon Web Services,
qui traite techniquement votre adresse IP pour vous délivrer les pages. Les journaux d’accès du
serveur sont désactivés.

## Courrier électronique

Les courriels adressés à [support@polarpins.com](mailto:support@polarpins.com) ainsi que les
signalements envoyés à [conduct@polarpins.com](mailto:conduct@polarpins.com) sont reçus par Amazon
Web Services puis transférés à l’auteur. Une copie est conservée sur le serveur pendant
30&nbsp;jours avant suppression automatique. Vos messages servent exclusivement à traiter votre
demande et à vous répondre.

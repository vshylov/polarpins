+++
title = "Datenschutz"
description = "Welche Daten Polar Pins lokal speichert und warum nichts versendet wird."
+++

Dies ist eine Übersetzung. Im Zweifelsfall ist die [englische Fassung](@/privacy.md) maßgeblich.

Polar Pins und diese Website werden von Vladimir Shylov entwickelt (im Folgenden „der Autor“). Bei
Fragen zum Datenschutz oder wenn beim Autor vorhandene Angaben zu Ihrer Person gelöscht werden
sollen, schreiben Sie bitte an [support@polarpins.com](mailto:support@polarpins.com).

## Das Programm

Polar Pins überträgt keinerlei Daten an den Autor oder an Dritte. Es gibt weder Benutzerkonten noch
Telemetrie oder Werbung; das Programm sucht nicht nach Updates und enthält keinen Netzwerkcode.

Die installierte Version legt auf Ihrem Computer innerhalb Ihres Windows-Benutzerkontos lediglich
folgende Daten ab:

- **Ihr Profil** unter `%APPDATA%\PolarPins`: Kopien der hinzugefügten Bilder, Position und
  Gestaltung der Fotos auf dem Desktop sowie Ihre Einstellungen. Ihre Originaldateien bleiben stets
  unverändert.
- **Eine Protokolldatei**, `PolarPins.log`, im Profilordner (bis einschließlich Version 0.6.0 im
  Programmordner). Sie wird bei jedem Start von Polar Pins neu angelegt und protokolliert Abläufe
  und Fehlercodes – jedoch keine Bilder, Beschriftungen oder Dateinamen.
- **Einen Autostart-Eintrag** in Ihrem Benutzerzweig der Windows-Registrierung, sofern Sie die
  Option „Mit Windows starten“ aktivieren.

Die portable Version speichert das Profil stattdessen im Ordner `Data` direkt neben dem Programm
und trägt nichts in die Registrierung ein. Bitte beachten Sie: Wer Zugriff auf diesen Ordner hat,
hat auch Zugriff auf Ihre Bilder.

Die Version aus dem Microsoft Store legt Profil und Protokoll in ihrem isolierten Paketordner unter
`%LOCALAPPDATA%\Packages` ab. Für „Mit Windows starten“ ändert sie nicht die Registrierung, sondern
richtet eine Autostart-Aufgabe ein, die Windows in den Einstellungen und im Task-Manager unter den
Autostart-Apps aufführt und die sich dort jederzeit deaktivieren lässt.

Eine Profilsicherung wird ausschließlich in der von Ihnen gewählten Datei gespeichert und enthält
Kopien Ihrer Bilder. Bewahren Sie diese Datei ebenso sorgfältig auf wie Ihre Fotos selbst.

Um sämtliche Daten der installierten Version zu entfernen, deinstallieren Sie Polar Pins und
löschen Sie anschließend den Profilordner. Bei der portablen Version genügt es, den entpackten
Ordner zu löschen. Beim Deinstallieren der Version aus dem Microsoft Store entfernt Windows deren
Profil samt allen darin gespeicherten Fotos automatisch – erstellen Sie daher vorher eine
Sicherung, wenn Sie die Bilder behalten möchten.

## Der Microsoft Store

Die Fassung aus dem Microsoft Store ist technisch dasselbe Programm und versendet von sich aus
ebenfalls nichts. Allerdings übernimmt Microsoft die Auslieferung und Aktualisierung, und Windows
meldet Nutzungs- und Fehlerdaten von Store-Apps an Microsoft, soweit Ihre Systemeinstellungen dies
zulassen (siehe „Diagnose und Feedback“). Einzelheiten dazu erläutert die
[Datenschutzerklärung von Microsoft](https://www.microsoft.com/privacy/privacystatement).

Wie bei jeder App im Store stellt Microsoft dem Autor zusammengefasste Auswertungen bereit:

- **Statistiken**: wie oft Polar Pins bezogen, installiert, genutzt (samt Nutzungsdauer) und
  deinstalliert wurde – aufgeschlüsselt nach Tag, Land, Geräteklasse, Windows- und Programmversion
  sowie nach Altersgruppe und Geschlecht, sofern Nutzer dies bei Microsoft angegeben haben. Namen
  oder Adressen sind darin nicht enthalten.
- **Absturzberichte**: an welcher Programmstelle ein Absturz oder Hänger auftrat, zusammen mit
  Datum, Land, Windows-Version und Gerätemodell. Bis zu 30 Tage lang kann der Autor zudem einen von
  Windows erstellten Fehlerbericht abrufen – einen solchen sendet Windows nur, wenn Sie der
  Übermittlung optionaler Diagnosedaten zugestimmt haben. Der Speicherabzug kann Fragmente aus dem
  Arbeitsspeicher zum Zeitpunkt des Fehlers enthalten, etwa einen Dateinamen oder Bilddaten. Der
  Autor löscht jeden Bericht sofort nach Klärung der Ursache, spätestens jedoch nach 30 Tagen.
- **Käufe**: Die Zahlung wird über Microsoft abgewickelt; der Autor erhält weder Ihren Namen noch
  Karten- oder Kontodaten. Zu jedem Kauf oder jeder Erstattung sieht der Autor lediglich eine
  Vorgangsnummer, Datum, Preis und Steuerbetrag, die Zahlungsart (etwa Karte oder PayPal) sowie
  das Land und – für steuerliche Zwecke – Bundesland, Ort und Postleitzahl.
- **Rezensionen**: den öffentlich sichtbaren Bewertungstext im Store samt dem dort angezeigten
  Namen sowie Land, Windows- und Polar-Pins-Version und Geräteklasse.

Der Autor nutzt diese Angaben ausschließlich zur Fehlerbehebung und zur Einschätzung der
Verbreitung von Polar Pins und gibt sie an niemanden weiter.

## Das Hilfefenster

Alle Hilfeseiten und Abbildungen sind fest in Polar Pins integriert und werden vom Programm selbst
gezeichnet. Die Hilfe baut keine Netzwerkverbindungen auf; externe Links öffnen sich in Ihrem
Standardbrowser.

## Diese Website

Diese Website setzt keine Cookies, nutzt keine Analysedienste und lädt keine Inhalte von fremden
Servern nach. Das einzige Skript zeigt auf der gezeichneten Taskleiste zweier Seiten die lokale
Uhrzeit und das Datum Ihres Geräts an und überträgt keinerlei Daten. Gehostet wird die Website bei
Amazon Web Services, wobei Ihre IP-Adresse technisch zur Auslieferung der Seiten verarbeitet wird.
Server-Zugriffsprotokolle sind deaktiviert.

## E-Mail

Nachrichten an [support@polarpins.com](mailto:support@polarpins.com) sowie Meldungen über
Verhaltensverstöße an [conduct@polarpins.com](mailto:conduct@polarpins.com) werden über Amazon Web
Services empfangen und an den Autor weitergeleitet. Eine Kopie verbleibt dort für 30 Tage und wird
danach automatisch gelöscht. Ihre Nachricht wird ausschließlich zur Bearbeitung Ihres Anliegens und
zur Beantwortung verwendet.

+++
title = "Datenschutz"
description = "Was Polar Pins speichert und was es sendet."
+++

Dies ist eine Übersetzung. Wenn sie von der [englischen Seite](@/privacy.md) abweicht, gilt die
englische.

Vladimir Shylov macht Polar Pins und diese Website und ist der Autor, von dem diese Seite spricht.
Bei Fragen zu Ihren Daten, oder wenn etwas gelöscht werden soll, das der Autor von Ihnen hat,
schreiben Sie an [support@polarpins.com](mailto:support@polarpins.com).

## Das Programm

Polar Pins sendet nichts an seinen Autor oder an sonst jemanden. Es hat kein Konto, keine Telemetrie
und keine Werbung, sucht nicht nach Updates und enthält keinen Code, der das Netzwerk verwendet.

Das installierte Programm speichert Folgendes auf Ihrem Computer, unter Ihrem Windows-Konto:

- **Ihr Profil**, in `%APPDATA%\PolarPins`: Kopien der Bilder, die Sie hinzufügen, die Plätze der
  Fotos auf dem Desktop und Ihre Einstellungen. Ihre Originaldateien werden nie geändert.
- **Ein Protokoll**, `PolarPins.log`, im Ordner Ihres Profils und bis Version 0.6.0 im Ordner des
  Programms. Es wird bei jedem Start von Polar Pins neu begonnen. Es hält fest, was das Programm
  getan hat und was schiefgegangen ist, mit Zahlen, aber ohne Bilder, Beschriftungen oder
  Dateinamen.
- **Ein Autostart-Eintrag** in Ihrem Teil der Windows-Registrierung, wenn Sie „Mit Windows starten“
  einschalten.

Die portable Version bewahrt das Profil stattdessen im Ordner `Data` neben dem Programm auf und legt
keinen Autostart-Eintrag an. Wer diesen Ordner hat, hat Ihre Bilder.

Die Version aus dem Microsoft Store bewahrt das Profil mit dem Protokoll in dem Ordner auf, den
Windows ihr für ihre Daten gibt, unter `%LOCALAPPDATA%\Packages`. Für „Mit Windows starten“ legt sie
keinen Eintrag in der Registrierung an. Sie schaltet eine Autostart-Aufgabe ein, die Windows unter
seinen Autostart-Apps aufführt, in den Einstellungen und im Task-Manager, wo Sie sie ebenfalls
ausschalten können.

Eine Sicherung gelangt nur in die Datei, die Sie auswählen, und sie enthält Ihre Bilder. Bewahren
Sie sie so sicher auf wie die Bilder selbst.

Um alles zu entfernen, deinstallieren Sie Polar Pins und löschen Sie dann den Ordner Ihres Profils.
Bei der portablen Version löschen Sie den Ordner, in den Sie sie entpackt haben. Wenn Sie die
Version aus dem Microsoft Store deinstallieren, löscht Windows mit ihr auch ihr Profil und damit die
Fotos darin: Sichern Sie vorher das Profil, wenn Sie die Fotos behalten möchten.

## Der Microsoft Store

Die Version aus dem Microsoft Store ist dasselbe Programm, und auch sie sendet nichts. Aber
Microsoft liefert sie und ihre Updates aus, und Windows teilt Microsoft mit, wie Apps aus dem Store
verwendet werden und wann bei ihnen Fehler auftreten, soweit seine Einstellungen das zulassen: siehe
dort „Diagnose und Feedback“. Die
[Datenschutzerklärung von Microsoft](https://www.microsoft.com/privacy/privacystatement) sagt, was
Microsoft erfasst und was es damit tut.

Einen Teil davon zeigt Microsoft dem Autor, wie bei jeder App im Store:

- **Zahlen**: wie viele Menschen Polar Pins bezogen und installiert haben, wie viele es verwenden
  und wie lange, und wie viele es deinstalliert haben. Die Zahlen sind nach Tag, Land, Art des
  Geräts und Version von Windows und von Polar Pins aufgeschlüsselt, außerdem nach der Altersgruppe
  und dem Geschlecht, die die Menschen Microsoft mitgeteilt haben. Kein Name und keine Adresse ist
  dabei.
- **Fehler**: an welcher Stelle das Programm abgestürzt ist oder nicht mehr reagiert hat, mit dem
  Tag, dem Land, der Version von Windows und dem Modell des Computers. 30 Tage lang kann der Autor
  auch den Bericht erhalten, den Windows über den Fehler erstellt hat. Windows sendet einen solchen
  Bericht nur, wenn Sie sich dafür entschieden haben, optionale Diagnosedaten zu senden. Der Bericht
  kann etwas von dem enthalten, was das Programm in dem Moment im Arbeitsspeicher hatte, etwa den
  Namen einer Datei oder einen Teil eines Bilds. Der Autor löscht einen Bericht, sobald der Fehler
  verstanden ist, und spätestens nach 30 Tagen.
- **Käufe**: Sie bezahlen bei Microsoft, und Microsoft gibt dem Autor weder Ihren Namen noch die
  Daten Ihrer Karte oder Ihres Kontos. Zu jedem Kauf und jeder Rückerstattung sieht der Autor eine
  Nummer, das Datum, den Preis und die Steuer, ob mit Karte, mit PayPal oder auf andere Weise
  bezahlt wurde, und das Land sowie, für die Steuer, das Bundesland, die Stadt und die
  Postleitzahl.
- **Rezensionen**: was Sie im Store über Polar Pins schreiben und was dort jeder lesen kann, mit dem
  Namen, den der Store für Sie anzeigt. Der Autor sieht außerdem Ihr Land, Ihre Versionen von
  Windows und von Polar Pins und auf welcher Art von Computer Sie die Rezension geschrieben haben.

Der Autor verwendet diese Angaben, um Fehler zu finden und zu sehen, wo Polar Pins verwendet wird,
und gibt sie an niemanden weiter.

## Das Hilfefenster

Die Seiten der Hilfe und ihre Bilder sind in Polar Pins eingebaut, und das Programm zeichnet sie
selbst. Die Hilfe verbindet sich mit nichts. Links zu anderen Websites öffnen sich in Ihrem Browser.

## Diese Website

Diese Website setzt keine Cookies, verwendet keine Analysedienste und lädt nichts von anderen
Websites. Ihr einziges Skript zeigt die Uhrzeit und das Datum Ihres Computers auf der Taskleiste
an, die zwei ihrer Seiten zeichnen, und sendet nichts. Die Website wird bei Amazon Web Services
gehostet; dieser Dienst verarbeitet Ihre IP-Adresse, um Ihnen die Seiten zu senden. Die
Zugriffsprotokolle der Website sind ausgeschaltet.

## E-Mail

E-Mails an [support@polarpins.com](mailto:support@polarpins.com) und an
[conduct@polarpins.com](mailto:conduct@polarpins.com), wo Probleme mit dem Verhalten anderer
gemeldet werden, nimmt Amazon Web Services entgegen und leitet sie an den Autor weiter. Eine Kopie
wird dort 30 Tage lang aufbewahrt und dann gelöscht. Der Autor verwendet Ihre E-Mail, um Ihnen zu
antworten und dem nachzugehen, was Sie schreiben, und für nichts anderes.

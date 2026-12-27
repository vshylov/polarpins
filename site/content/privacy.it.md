+++
title = "Privacy"
description = "Che cosa conserva Polar Pins e che cosa invia."
+++

Questa è una traduzione. Se differisce dalla [pagina in inglese](@/privacy.md), fa fede quella in
inglese.

Vladimir Shylov realizza Polar Pins e questo sito, ed è l’autore di cui parla questa pagina. Chi ha
domande sui propri dati, o vuole far eliminare qualcosa che l’autore ha sul suo conto, può scrivere
a [support@polarpins.com](mailto:support@polarpins.com).

## Il programma

Polar Pins non invia nulla al suo autore né a nessun altro. Non ha account, né telemetria, né
pubblicità, non cerca aggiornamenti e non ha codice che usi la rete.

Il programma installato conserva quanto segue sul computer dell’utente, nel suo account di Windows:

- **Il profilo dell’utente**, in `%APPDATA%\PolarPins`: copie delle immagini che l’utente
  aggiunge, la posizione delle foto sul desktop e le impostazioni dell’utente. I suoi file
  originali non vengono mai modificati.
- **Un file di registro**, `PolarPins.log`, nella cartella del profilo e, fino alla versione 0.6.0,
  in quella del programma. Viene ricominciato da capo a ogni avvio di Polar Pins. Riporta che cosa
  ha fatto il programma e che cosa è andato storto, con numeri ma senza immagini, didascalie o nomi
  di file.
- **Una voce di avvio automatico** nella parte del Registro di sistema di Windows riservata
  all’utente, se si attiva “Avvia con Windows”.

La copia portatile conserva invece il profilo nella cartella `Data` accanto al programma e non crea
alcuna voce di avvio automatico. Chiunque abbia quella cartella ha le immagini dell’utente.

La copia di Microsoft Store conserva il profilo, con il file di registro, nella cartella che
Windows le assegna per i suoi dati, all’interno di `%LOCALAPPDATA%\Packages`. Per “Avvia con
Windows” non crea alcuna voce nel Registro di sistema. Abilita un’attività di avvio, che Windows
elenca tra le app di avvio, in Impostazioni e in Gestione attività, dove è anche possibile
disattivarla.

Un backup finisce solo nel file scelto dall’utente e contiene le sue immagini. Va tenuto al sicuro
quanto le immagini stesse.

Per rimuovere tutto, disinstallare Polar Pins e poi eliminare la cartella del profilo. Per la copia
portatile, eliminare la cartella in cui è stata estratta. Quando si disinstalla la copia di
Microsoft Store, Windows elimina con essa il suo profilo e quindi le foto che contiene: per
conservarle, eseguire prima il backup del profilo.

## Microsoft Store

La copia di Microsoft Store è lo stesso programma, e nemmeno essa invia nulla. Ma è Microsoft a
distribuirla, insieme ai suoi aggiornamenti, e Windows comunica a Microsoft come vengono usate le
app dello Store e quando in esse si verificano errori, nella misura in cui le sue impostazioni lo
consentono: vedere lì “Feedback e diagnostica”.
L’[informativa sulla privacy di Microsoft](https://www.microsoft.com/privacy/privacystatement)
spiega che cosa raccoglie Microsoft e che cosa ne fa.

Microsoft ne mostra una parte all’autore, come fa per ogni app dello Store:

- **Numeri**: quante persone hanno ottenuto Polar Pins, lo hanno installato, lo usano e per quanto
  tempo, e lo hanno disinstallato. Sono suddivisi per giorno, paese, tipo di dispositivo e versione
  di Windows e di Polar Pins, e per la fascia d’età e il genere che le persone hanno comunicato a
  Microsoft. Non li accompagna alcun nome né alcun indirizzo.
- **Errori**: in quale punto il programma si è arrestato in modo anomalo o ha smesso di rispondere,
  con il giorno, il paese, la versione di Windows e il modello del computer. Per 30 giorni l’autore
  può anche ottenere il rapporto che Windows ha creato sull’errore. Windows invia un rapporto di
  questo tipo solo se l’utente ha scelto di inviare i dati di diagnostica facoltativi. Il rapporto
  può contenere parte di ciò che il programma aveva in memoria in quel momento, come il nome di un
  file o una parte di un’immagine. L’autore elimina un rapporto non appena l’errore è stato
  compreso, e al più tardi dopo 30 giorni.
- **Acquisti**: l’utente paga Microsoft, che non comunica all’autore né il nome dell’utente né i
  dati della sua carta o del suo conto. Per ogni acquisto e ogni rimborso l’autore vede un numero,
  la data, il prezzo e l’imposta, se il pagamento è avvenuto con carta, con PayPal o in altro modo,
  e il paese e, per l’imposta, lo stato, la città e il codice postale.
- **Recensioni**: ciò che l’utente scrive su Polar Pins nello Store, dove chiunque può leggerlo,
  con il nome che lo Store mostra per l’utente. L’autore vede anche il paese dell’utente, le sue
  versioni di Windows e di Polar Pins e il tipo di computer da cui ha scritto.

L’autore usa queste informazioni per trovare i difetti e per vedere dove viene usato Polar Pins, e
non le dà a nessuno.

## La finestra della Guida

Le pagine della Guida e le loro immagini sono incorporate in Polar Pins, e il programma le disegna
da sé. La Guida non si connette a nulla. I collegamenti ad altri siti si aprono nel browser
dell’utente.

## Questo sito

Questo sito non imposta cookie, non usa strumenti di analisi e non carica nulla da altri siti. Il
suo unico script mostra l’ora e la data del computer dell’utente sulla barra delle applicazioni
disegnata in due delle sue pagine, e non invia nulla. Il sito è ospitato su Amazon Web Services,
che tratta l’indirizzo IP dell’utente per inviargli le pagine. I registri di accesso del sito sono
disattivati.

## Posta elettronica

La posta inviata a [support@polarpins.com](mailto:support@polarpins.com) e a
[conduct@polarpins.com](mailto:conduct@polarpins.com), dove si segnalano i problemi legati al
comportamento di altre persone, viene ricevuta da Amazon Web Services e inoltrata all’autore. Una
copia resta conservata lì per 30 giorni e poi viene eliminata. L’autore usa la posta ricevuta per
rispondere a chi scrive e per esaminare ciò che viene scritto, e per nient’altro.

+++
title = "Privacy"
description = "Che cosa conserva Polar Pins e che cosa invia."
+++

Questa pagina è una traduzione. In caso di discrepanze rispetto alla
[versione in inglese](@/privacy.md), fa fede il testo inglese.

Polar Pins e questo sito sono sviluppati da Vladimir Shylov (di seguito “l’autore”). Per qualsiasi
domanda sui tuoi dati o per richiedere la cancellazione di eventuali informazioni su di te in
possesso dell’autore, scrivi a [support@polarpins.com](mailto:support@polarpins.com).

## Il programma

Polar Pins non invia alcun dato né all’autore né a terzi. Non prevede account, telemetria o
pubblicità, non controlla la disponibilità di aggiornamenti e non contiene codice di rete.

La versione installata memorizza sul tuo computer, all’interno del tuo account Windows, quanto
segue:

- **Il tuo profilo**, in `%APPDATA%\PolarPins`: copie delle immagini aggiunte, la posizione delle
  foto sul desktop, le loro didascalie e il loro aspetto, e le impostazioni del programma. I tuoi
  file originali non vengono mai modificati.
- **Un file di registro**, `PolarPins.log`, nella cartella del profilo (fino alla versione 0.6.0
  nella cartella del programma). Viene ricreato a ogni avvio di Polar Pins. Riporta che cosa ha
  fatto il programma e che cosa è andato storto, con numeri ma senza immagini, didascalie o nomi di
  file.
- **Una voce di avvio automatico** nella sezione utente del Registro di sistema di Windows, se
  attivi l’opzione “Avvia con Windows”.

La versione portatile salva invece il profilo nella cartella `Data` accanto all’eseguibile e non
crea alcuna voce di avvio automatico. Ricorda che chiunque abbia accesso a quella cartella avrà
accesso anche alle tue immagini.

La versione di Microsoft Store conserva il profilo, con il file di registro, nella cartella che
Windows le assegna per i suoi dati, sotto `%LOCALAPPDATA%\Packages`. Quando attivi “Avvia con
Windows”, non modifica il Registro di sistema ma abilita un’attività di avvio visibile tra le app
di avvio nelle Impostazioni di Windows e in Gestione attività, da dove puoi disattivarla in ogni
momento.

I backup vengono salvati esclusivamente nel file che scegli e contengono copie delle tue immagini:
custodiscili con la stessa cura riservata alle foto originali.

Per rimuovere tutto, disinstalla Polar Pins ed elimina poi la cartella del profilo. Per la versione
portatile basta eliminare la cartella in cui l’hai estratta. Quando disinstalli la versione di
Microsoft Store, Windows cancella automaticamente anche il relativo profilo insieme alle foto
contenute: esegui prima un backup del profilo se desideri conservarle.

## Microsoft Store

La versione di Microsoft Store è lo stesso programma, e nemmeno questa invia nulla. Tuttavia
Microsoft gestisce distribuzione e aggiornamenti, e Windows invia a Microsoft dati di diagnostica
sull’uso e sugli arresti anomali delle app dello Store in base alle impostazioni del tuo sistema
(sezione “Feedback e diagnostica”). L’[informativa sulla privacy di
Microsoft](https://www.microsoft.com/privacy/privacystatement) spiega nel dettaglio quali dati
vengono raccolti e come vengono trattati.

Come per ogni app presente nello Store, Microsoft ne mostra una parte all’autore:

- **Statistiche**: numero di acquisizioni, installazioni, utenti attivi (con durata d’uso) e
  disinstallazioni, suddivisi per giorno, paese, categoria di dispositivo, versioni di Windows e di
  Polar Pins, oltre che per fascia d’età e genere forniti dagli utenti a Microsoft. Non sono
  inclusi nomi né indirizzi.
- **Segnalazioni di arresto anomalo**: il punto del programma in cui si è verificato un crash o un
  blocco, insieme a data, paese, versione di Windows e modello del PC. Per 30 giorni l’autore può
  inoltre scaricare il rapporto d’errore generato da Windows, trasmesso solo se hai scelto di
  inviare dati di diagnostica facoltativi. Il rapporto può contenere parte di ciò che il programma
  aveva in memoria in quel momento, come un nome di file o parte di un’immagine. L’autore elimina
  il rapporto non appena chiarita la causa del guasto, e comunque entro 30 giorni.
- **Acquisti**: il pagamento avviene tramite Microsoft, che non comunica all’autore il tuo nome né
  i dati della carta o del conto. Per ogni acquisto o rimborso l’autore visualizza un codice
  identificativo, data, importo e imposte, metodo di pagamento (carta, PayPal o altro), paese e, a
  fini fiscali, provincia o stato, città e codice postale.
- **Recensioni**: ciò che scrivi su Polar Pins nello Store, dove chiunque può leggerlo, con il nome
  che lo Store mostra per te. L’autore vede anche il tuo paese, le tue versioni di Windows e di
  Polar Pins e il tipo di computer da cui hai scritto.

L’autore impiega tali dati per individuare eventuali difetti e capire dove viene usato Polar Pins,
senza cederli a nessuno.

## La finestra della Guida

Le pagine della Guida e le relative illustrazioni sono integrate in Polar Pins e disegnate
direttamente dal programma. La Guida non effettua connessioni di rete; i link esterni vengono
aperti nel tuo browser predefinito.

## Questo sito

Questo sito non utilizza cookie né strumenti di analisi e non carica risorse da siti esterni. Il
suo unico script mostra l’ora e la data locali del tuo computer sulla barra delle applicazioni
disegnata in due pagine, senza trasmettere alcun dato. Il sito è ospitato su Amazon Web Services,
che tratta il tuo indirizzo IP per recapitarti le pagine. I registri di accesso del sito sono
disattivati.

## Posta elettronica

I messaggi inviati a [support@polarpins.com](mailto:support@polarpins.com) e a
[conduct@polarpins.com](mailto:conduct@polarpins.com), dove si segnalano i problemi legati al
comportamento di altre persone, vengono ricevuti da Amazon Web Services e inoltrati all’autore. Una
copia rimane archiviata sul server per 30 giorni prima della cancellazione automatica. L’autore
utilizza le tue e-mail esclusivamente per esaminare ciò che scrivi e risponderti.

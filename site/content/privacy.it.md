+++
title = "Privacy"
description = "Quali dati conserva Polar Pins sul tuo computer e informativa sulla privacy."
+++

Questa pagina è una traduzione. In caso di discrepanze rispetto alla
[versione in inglese](@/privacy.md), fa fede il testo inglese.

Polar Pins e questo sito sono sviluppati da Vladimir Shylov (di seguito “l’autore”). Per qualsiasi
domanda sui tuoi dati o per richiedere la cancellazione di eventuali informazioni in possesso
dell’autore, scrivi a [support@polarpins.com](mailto:support@polarpins.com).

## Il programma

Polar Pins non invia alcun dato né all’autore né a terzi. Non prevede account, telemetria o
pubblicità, non controlla la disponibilità di aggiornamenti e non contiene codice di rete.

La versione installata memorizza sul tuo computer, all’interno del tuo account Windows,
esclusivamente quanto segue:

- **Il tuo profilo**, in `%APPDATA%\PolarPins`: copie delle immagini aggiunte, disposizione e stile
  delle foto sul desktop e impostazioni del programma. I tuoi file originali non vengono mai
  modificati.
- **Un registro eventi**, `PolarPins.log`, nella cartella del profilo (fino alla versione 0.6.0
  nella cartella del programma). Viene ricreato a ogni avvio di Polar Pins e annota operazioni ed
  eventuali codici di errore, senza mai registrare immagini, didascalie o nomi di file.
- **Una voce di avvio automatico** nella sezione utente del Registro di sistema di Windows, solo se
  attivi l’opzione “Avvia con Windows”.

La versione portatile salva invece il profilo nella cartella `Data` accanto all’eseguibile e non
scrive nulla nel Registro di sistema. Ricorda che chiunque abbia accesso a quella cartella avrà
accesso anche alle tue immagini.

L’edizione del Microsoft Store conserva profilo e registro nella cartella dati isolata assegnata da
Windows sotto `%LOCALAPPDATA%\Packages`. Quando attivi “Avvia con Windows”, non modifica il
Registro di sistema ma registra un’attività di avvio visibile tra le app di avvio nelle
Impostazioni di Windows e in Gestione attività, da dove puoi disattivarla in ogni momento.

I backup vengono salvati esclusivamente nel file che scegli e contengono copie delle tue immagini:
custodiscili con la stessa cura riservata alle foto originali.

Per rimuovere ogni traccia della versione installata, disinstalla Polar Pins ed elimina poi la
cartella del profilo. Per la versione portatile basta eliminare la cartella estratta. Quando
disinstalli l’edizione del Microsoft Store, Windows cancella automaticamente anche il relativo
profilo insieme alle foto contenute: crea prima un backup se desideri conservarle.

## Microsoft Store

L’edizione distribuita sul Microsoft Store è lo stesso programma e non trasmette nulla di propria
iniziativa. Tuttavia Microsoft gestisce distribuzione e aggiornamenti, e Windows invia a Microsoft
dati diagnostici sull’uso e sugli arresti anomali delle app dello Store in base alle impostazioni
del tuo sistema (sezione “Feedback e diagnostica”). L’[informativa sulla privacy di
Microsoft](https://www.microsoft.com/privacy/privacystatement) spiega nel dettaglio quali dati
vengono raccolti e come vengono trattati.

Come per ogni app presente nello Store, Microsoft mette a disposizione dell’autore statistiche
aggregate:

- **Statistiche**: numero di acquisizioni, installazioni, utenti attivi (con durata d’uso) e
  disinstallazioni, suddivisi per giorno, paese, categoria di dispositivo, versioni di Windows e di
  Polar Pins, oltre che per fascia d’età e genere forniti dagli utenti a Microsoft. Non sono
  inclusi nomi né indirizzi.
- **Segnalazioni di arresto anomalo**: il punto del programma in cui si è verificato un crash o un
  blocco, insieme a data, paese, versione di Windows e modello del PC. Per 30 giorni l’autore può
  inoltre scaricare il rapporto d’errore generato da Windows, trasmesso solo se hai scelto di
  inviare dati di diagnostica facoltativi. Tale dump può contenere frammenti presenti in memoria al
  momento dell’errore, come un nome di file o parte di un’immagine. L’autore elimina il rapporto
  non appena chiarita la causa del guasto, e comunque entro 30 giorni.
- **Acquisti**: il pagamento avviene tramite Microsoft, che non comunica all’autore il tuo nome né
  i dati della carta o del conto. Per ogni acquisto o rimborso l’autore visualizza solo un codice
  identificativo, data, importo e imposte, metodo di pagamento (carta, PayPal o altro), paese e, a
  fini fiscali, provincia o stato, città e codice postale.
- **Recensioni**: il testo pubblico lasciato sullo Store con il nome visualizzato sul tuo profilo,
  accompagnato da paese, versioni di Windows e di Polar Pins e tipologia di computer utilizzato.

L’autore impiega tali dati unicamente per correggere eventuali difetti e capire dove viene usato
Polar Pins, senza cederli a nessuno.

## La finestra della Guida

Le pagine della Guida e le relative illustrazioni sono integrate in Polar Pins e disegnate
direttamente dal programma. La Guida non effettua connessioni di rete; i link esterni vengono
aperti nel tuo browser predefinito.

## Questo sito

Questo sito non utilizza cookie né strumenti di analisi e non carica risorse da siti esterni. Il
suo unico script mostra l’ora e la data locali del tuo computer sulla barra delle applicazioni
disegnata in due pagine, senza trasmettere alcun dato. Il sito è ospitato su Amazon Web Services,
che tratta tecnicamente il tuo indirizzo IP al solo scopo di recapitare le pagine. I log di accesso
del server sono disattivati.

## Posta elettronica

I messaggi inviati a [support@polarpins.com](mailto:support@polarpins.com) e le segnalazioni di
comportamento inviate a [conduct@polarpins.com](mailto:conduct@polarpins.com) vengono ricevuti da
Amazon Web Services e inoltrati all’autore. Una copia rimane archiviata sul server per 30 giorni
prima della cancellazione automatica. L’autore utilizza le tue e-mail esclusivamente per esaminare
la richiesta e risponderti.

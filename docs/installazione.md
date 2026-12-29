# Installare DarkLand

[English](installation.md) · **Italiano**

> [Scarica l'ultima ISO](https://github.com/DarkDestraction/darkland-aggiornamenti/releases/latest)

## Cosa serve
- Un PC con processore Intel dalla quarta generazione (2013) in poi, oppure AMD Ryzen. Se è troppo vecchio, te lo dice la chiavetta stessa.
- Almeno 4 GB di RAM (consigliati 8) e 40 GB di spazio, meglio su SSD.
- Internet: cavo o Wi-Fi. Si scaricano circa 2-3 GB.
- Una chiavetta da almeno 4 GB. **Tutto quello che contiene viene cancellato.**

## Preparare la chiavetta (da Windows)
1. Scarica **balenaEtcher** dal sito ufficiale (etcher.balena.io) e il file `.iso` di DarkLand.
2. In Etcher scegli il file, poi la chiavetta: **controlla nome e dimensione**, perché viene cancellata. Premi Flash.
3. Alla fine Windows può dire che la chiavetta va formattata: **rispondi no**. È normale che non la sappia leggere.

Se usi Rufus, quando lo chiede scegli **Scrivi in modalità immagine DD**.

Se usi **Ventoy**, copia il file `.iso` nella chiavetta (non cancella niente). All'avvio scegli l'ISO e poi **Boot in normal mode**: "grub2 mode" non funziona.

## Prima, su Windows (solo se vuoi tenerlo)
4. **Copia i tuoi file importanti** su un altro disco.
5. **Salva la chiave di BitLocker**: vai su account.microsoft.com/devices/recoverykey e scrivila su carta. Windows può chiederla una volta dopo aver spento Secure Boot.
6. **Fai spazio**: tasto destro su Start > Gestione disco > tasto destro su C: > Riduci volume. Lascia lo spazio "non allocato": non creare niente lì dentro.
7. **Spegni l'avvio rapido**: Pannello di controllo > Opzioni risparmio energia > Specifica comportamento pulsanti di alimentazione > togli la spunta ad "Attiva avvio rapido".

## Avviare la chiavetta
8. Entra nel BIOS (di solito Canc o F2 appena accendi) e **spegni Secure Boot**. Non toccare altro, e non cancellare il TPM.
9. Riavvia, apri il menu di avvio (F8, F11 o F12) e scegli la chiavetta nella voce che inizia con **UEFI**.
10. Scegli **DarkLand - prova o installa / try or install**. Se lo schermo resta nero, riavvia e scegli **grafica compatibile**.

## Provare senza installare
Premi **Prova senza installare**: funziona quasi tutto, anche il Negozio (aspetta un minuto dopo esserti collegato a internet).
- Quello che installi o salvi sta nella memoria e **sparisce quando spegni**. Le app grandi possono non starci.
- Non ci sono istantanee, aggiornamenti del sistema e schermata di accesso: arrivano con l'installazione.
- Se blocchi lo schermo, si entra premendo Invio.

## Installare
11. L'installazione si apre da sola. Per prima cosa propone una **lingua**: confermala o scegline un'altra, e controlla la tastiera. Per indovinare quella giusta guarda il Windows già presente sul PC (senza modificare niente) e il paese della tua connessione a internet. Finché non premi l'ultimo pulsante, il disco non viene toccato.
12. **Usa lo spazio libero** è già scelto, e lascia Windows com'è. "Cancella tutto il disco" chiede di scrivere CANCELLA.
   Se internet cade, aspetta che torni e continua da solo. Se chiudi la finestra, si riapre: per fermarlo c'è Interrompi.
13. Alla fine premi Riavvia e togli la chiavetta quando lo schermo diventa nero.

## Dopo
- All'accensione hai 5 secondi per scegliere **Windows** nel menu; altrimenti parte DarkLand.
- Se un aggiornamento crea problemi, scegli **DarkLand - Ripristino** nello stesso menu (**DarkLand - Recovery** se il sistema non è in italiano).
- Se Windows non parte più dal menu, entra nel BIOS e sceglilo nell'ordine di avvio: non è stato cancellato.

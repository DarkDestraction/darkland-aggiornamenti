<div align="center">

<img src="images/banner.png" alt="DarkLand" width="100%">

**Un desktop Linux completo, scuro e pronto per giocare, basato su Arch e Hyprland.<br>Si regola tutto da finestre e pulsanti, non da file di configurazione.**

![Versione](https://img.shields.io/badge/versione-2.4-A855F7?style=flat-square)
![Base](https://img.shields.io/badge/base-Arch%20Linux-7C3AED?style=flat-square&logo=archlinux&logoColor=white)
![Desktop](https://img.shields.io/badge/desktop-Hyprland-7C3AED?style=flat-square)
![Licenza](https://img.shields.io/badge/licenza-GPL--3.0-7C3AED?style=flat-square)
![Stato](https://img.shields.io/badge/stato-in%20sviluppo-EC4878?style=flat-square)

[English](README.md) · **Italiano**

[**Scarica**](https://github.com/DarkDestraction/darkland/releases/latest) · [**Video**](https://darkdestraction.github.io/darkland/it/#video) · [**Temi**](https://darkdestraction.github.io/darkland-temi/) · [Funzioni](#funzioni) · [Immagini](#immagini) · [Installazione](#installazione) · [Aggiornamenti](#aggiornamenti) · [Domande](#domande-frequenti) · [Novità](CHANGELOG.it.md)

<img src="images/desktop.png" alt="Il desktop di DarkLand: terminale, gestore dei file e menu delle app" width="100%">

</div>

## Cos'è DarkLand?

Hyprland è veloce e bello, ma di solito si parte da uno schermo vuoto e un file di testo. DarkLand ne fa un sistema finito: installazione guidata, due barre, un negozio di app, le Impostazioni e una serie di programmi suoi, tutti con lo stesso tema.

È basato su Arch Linux, con il kernel e i pacchetti ottimizzati di [CachyOS](https://cachyos.org).

> [!NOTE]
> DarkLand è un progetto giovane, portato avanti da una sola persona con l'aiuto dell'IA. Le prove su PC veri sono ancora poche, e gran parte delle traduzioni non è ancora stata controllata da chi parla quella lingua: le correzioni sono benvenute. [Puoi aiutare provandolo](#cerchiamo-tester).

## Funzioni

| | |
|---|---|
| 🌍 **La tua lingua** | 32 lingue. L'installazione capisce quale ti serve e ti chiede conferma; la cambi quando vuoi dalle Impostazioni. |
| 🎨 **Un tema per tutto** | 20 temi già pronti. Cambi tema e cambiano barre, finestre, icone, schermata di accesso e app di sistema. Puoi creare i tuoi, oppure [scaricarli e condividerli nella galleria](https://darkdestraction.github.io/darkland-temi/). |
| ⚙️ **Impostazioni vere** | Schermi, rete, tastiera e mouse, stampanti, dischi, riposo, app predefinite, scorciatoie e altro. |
| 🛍️ **Negozio** | Pacchetti di Arch e app di Flathub nello stesso posto. |
| 🎮 **Pronto per giocare** | Steam, Lutris, GameMode, MangoHud e Gamescope sono già installati, e il driver della scheda video lo sceglie l'installazione. |
| 💡 **Luci RGB** | Ogni dispositivo per conto suo, tutti dello stesso colore, oppure del colore del tema. Non resta niente acceso in background. |
| 🖱️ **Tasti, macro e DPI** | Cambi i tasti di mouse e tastiera, anche per singola app o gioco. DPI sui mouse supportati. |
| 📱 **Telefono sul PC** | Vedi e controlli lo schermo di Android e iPhone. |
| 🎚️ **Mixer audio** | Ingressi e uscite virtuali, per mandare ogni suono dove vuoi. |
| ⏪ **Istantanee** | Una prima di ogni aggiornamento del sistema, e si torna indietro anche dal menu di avvio. |
| 🔒 **Sicurezza** | Firewall già acceso, cifratura del disco a scelta, aggiornamenti firmati. |

Funzioni facoltative, spente finché non le accendi: tablet come secondo schermo, desktop remoto con Tailscale, controllo delle ventole.

## DarkLand e Windows a confronto

[![Fortnite affiancato su Windows e DarkLand: guarda il video](images/confronto.jpg)](https://darkdestraction.github.io/darkland/it/#windows)

[**Guarda il video affiancato**](https://darkdestraction.github.io/darkland/it/#windows) (2 minuti, senza audio). Stesso PC (i7-13700KF, RX 6600, 1080p), FPS senza limite, registrato con una scheda d'acquisizione su un secondo PC.

| FPS medi | Windows | DarkLand |
|---|---|---|
| Fortnite | 310-346 (due partite) | 390 (una partita) |
| Rocket League | 418 | 520 |

Sono poche partite online su un solo PC, non un test di laboratorio: le arene di Rocket League erano diverse. Da te i risultati possono cambiare. Per Fortnite servono [alcuni passaggi in più](guides/fortnite.it.md).

## Immagini

| Negozio | Luci |
|---|---|
| ![Negozio](images/negozio.png) | ![Luci](images/luci.png) |
| **Temi** | **Aggiornamenti e Gestione attività** |
| ![Temi](images/temi.png) | ![Aggiornamenti e Gestione attività](images/aggiornamenti.png) |
| **Accesso** | **Installazione** |
| ![Accesso](images/accesso.png) | ![Installazione](images/installazione.png) |

<details>
<summary><b>Mixer audio</b></summary>

![Mixer](images/mixer.png)

</details>

<sub>Immagini prese in una macchina virtuale col tema di partenza. I dispositivi nella pagina Luci sono di esempio.</sub>

## Installazione

### [⬇ Scarica l'ultima ISO](https://github.com/DarkDestraction/darkland/releases/latest)

> [!WARNING]
> DarkLand è ancora in sviluppo. **Copia i tuoi file prima di installarlo**, oppure provalo prima dalla chiavetta: sul disco non viene scritto niente.

| | Minimo | Consigliato |
|---|---|---|
| **Processore** | Intel Core di quarta generazione (2013) o AMD Ryzen | |
| **Memoria** | 4 GB | 8 GB |
| **Disco** | 40 GB | SSD |
| **Firmware** | UEFI, con Secure Boot spento durante l'installazione | |
| **Internet** | Necessario: si scaricano 2-3 GB | |

Puoi provare DarkLand dalla chiavetta senza toccare il disco, installarlo accanto a Windows o usare il disco intero. Tutti i passaggi sono nella [guida all'installazione](guides/installazione.md).

Vuoi giocare a Fortnite? Serve qualche passaggio in più: [guida per Fortnite](guides/fortnite.it.md).

<details>
<summary><b>Controllare il file scaricato</b></summary>

Con l'ISO e il suo file `.sha256` nella stessa cartella:

```bash
sha256sum -c darkland-*.iso.sha256
```

Su Windows, confronta il risultato di `Get-FileHash` in PowerShell con il testo del file `.sha256`. Il file `.sig` è firmato con la chiave che trovi in [Aggiornamenti](#aggiornamenti).

</details>

## Aggiornamenti

I sistemi installati con l'ISO attuale sono già collegati a questa repo. Le versioni nuove compaiono in **Impostazioni → Aggiornamenti**.

<details>
<summary><b>Collegare un sistema installato con una ISO più vecchia</b></summary>

Si fa una volta sola, e funziona soltanto sui sistemi DarkLand:

```bash
curl -fsSL https://raw.githubusercontent.com/DarkDestraction/darkland/main/collega.sh -o /tmp/collega.sh
sudo bash /tmp/collega.sh
```

Per scollegarlo, lasciando il sistema com'è:

```bash
sudo bash /tmp/collega.sh --togli
```

</details>

I pacchetti sono firmati, e `pacman` rifiuta tutto quello che non corrisponde a questa chiave:

```
91519584A6BA5E509F84559B7F02ED580A648464
```

### Cosa c'è in questa repo

| File | A cosa serve |
|---|---|
| `darkland-*.pkg.tar.zst`, `.sig` | Gli ultimi pacchetti di DarkLand e le loro firme |
| `darkland.db`, `darkland.files`, `ultima` | L'indice letto da `pacman` e dall'installazione |
| `collega.sh` | Collega un sistema DarkLand agli aggiornamenti |
| `guides/`, `images/` | Guide e immagini |
| `src/mixer/` | Il sorgente del motore del mixer audio |
| `docs/`, `website/` | Il [sito](https://darkdestraction.github.io/darkland/it/) e lo script che lo scrive |

## Domande frequenti

<details>
<summary><b>Posso installarlo sul mio Arch?</b></summary>

No. Il pacchetto richiede un sistema installato con l'ISO di DarkLand, e `collega.sh` si ferma su tutto il resto.
</details>

<details>
<summary><b>Posso tenere Windows?</b></summary>

Sì. L'installazione può usare lo spazio libero e lasciare Windows com'è; il sistema si sceglie all'accensione. Prima copia i tuoi file.
</details>

<details>
<summary><b>Un aggiornamento cancella le mie impostazioni?</b></summary>

Le configurazioni che hai cambiato restano come sono, e quella nuova viene messa a parte. I programmi si aggiornano, con una copia se li avevi modificati.
</details>

<details>
<summary><b>Quali dispositivi RGB funzionano?</b></summary>

Gran parte di quelli supportati da OpenRGB. Sono escluse le lampade di rete, come Philips Hue e Nanoleaf.
</details>

## Cerchiamo tester

DarkLand è stato provato soprattutto in macchine virtuali, quindi una prova sul tuo PC è di grande aiuto. Basta avviarlo dalla chiavetta: sul disco non viene scritto niente. Le prove più utili adesso:

- **Schede NVIDIA**: mai provate su un PC vero.
- **Installazione accanto a Windows**: mai provata con un Windows vero. Falla solo su un PC che puoi permetterti di reinstallare, e copia prima i tuoi file.
- **Portatili**: Wi-Fi, audio, Bluetooth, sospensione e risveglio.

[**Raccontaci com'è andata**](https://github.com/DarkDestraction/darkland/issues/new?template=prova.yml), anche se funziona tutto. Bastano un paio di minuti.

## Segnalazioni

Hai trovato un problema o hai un'idea? [Apri una segnalazione](https://github.com/DarkDestraction/darkland/issues/new/choose), in italiano o in inglese.

## Sostieni il progetto

DarkLand è gratuito e lo resterà. Se ti piace, puoi [sostenere il progetto su Ko-fi](https://ko-fi.com/darkdestraction). Provarlo e segnalare i problemi aiuta altrettanto.

## Licenza

Il codice proprio di DarkLand è distribuito con licenza [GNU GPL 3.0](LICENSE): puoi usarlo, studiarlo, modificarlo e condividerlo, purché le versioni che condividi restino sotto la stessa licenza. Il desktop è fatto di script e file QML leggibili direttamente nel pacchetto; il motore del mixer audio, l'unica parte nostra compilata, ha il sorgente in [`src/mixer`](src/mixer).

I programmi di terzi, compresi quelli elencati qui sotto, mantengono la loro licenza. Nomi e loghi degli altri progetti appartengono ai rispettivi proprietari.

## Ringraziamenti

DarkLand esiste grazie a [Arch Linux](https://archlinux.org), [CachyOS](https://cachyos.org), [Hyprland](https://hypr.land), [Quickshell](https://quickshell.org), [OpenRGB](https://openrgb.org), [UxPlay](https://github.com/FDH2/UxPlay), [scrcpy](https://github.com/Genymobile/scrcpy) e [libratbag](https://github.com/libratbag/libratbag).

Il motore delle luci deriva da OpenRGB (GPL-2.0-or-later) e lo schermo dell'iPhone usa UxPlay modificato (GPL-3.0). Riferimenti ai sorgenti e modifiche sono dentro il pacchetto, in `/usr/share/doc/darkland` e `/usr/share/licenses/darkland`.

DarkLand è un progetto indipendente, non affiliato a nessuno di questi.

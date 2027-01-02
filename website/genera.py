#!/usr/bin/env python3
"""Pagina di presentazione di DarkLand: scrive docs/index.html (inglese) e docs/it/index.html (italiano)."""
import os
Q = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + "/docs/"
G = "https://github.com/DarkDestraction/darkland"
U = "https://darkdestraction.github.io/darkland/"
V = G + "/releases/download/video-fps-2027.01.02/darkland-vs-windows.mp4"  # troppo grande per la repo: sta in una release
T = {
 "en": dict(r="", i="img/", altra="it/", nome_altra="Italiano", sigla="it", url=U, readme=G + "#readme", guida=G + "/blob/main/guides/installation.md", novita=G + "/blob/main/CHANGELOG.md",
  titolo="DarkLand: Hyprland, ready to play", descr="A complete, dark Linux desktop built on Arch and Hyprland. Ready for gaming, set up from windows and buttons instead of config files.",
  m=("Themes", "Discussions"), h1="Hyprland, ready to play.", sotto="DarkLand is a complete Linux desktop built on Arch. Steam, drivers and themes are ready from the start, and you change settings from windows and buttons, not config files.",
  scarica="Download the ISO", guarda="View on GitHub", nota="Free and open source. You can try it from a USB stick without touching the disk.",
  video="One-minute video tour of DarkLand, no sound", alt="The DarkLand desktop with terminal, file manager and app menu",
  blocchi=[("temi", "One theme, everywhere", "Pick one of the 20 built-in themes and the bars, windows, icons, login screen and system apps all follow. Make your own, or get one from the community gallery.", "The themes page"),
           ("negozio", "One store for everything", "Arch packages and Flathub apps are in the same place, with search and updates.", "The DarkLand store"),
           ("luci", "RGB lights without extra programs", "Set each device on its own, give them all one colour, or have them follow the theme. Nothing stays running in the background.", "The lights page, with example devices")],
  h_fps="DarkLand vs Windows, same PC", fps="Average FPS on the developer's PC (i7-13700KF, RX 6600, 1080p), uncapped. Fortnite: 310-346 on Windows over two matches, 390 on DarkLand. Rocket League: 418 on Windows, 520 on DarkLand. These are a few online matches, in different arenas for Rocket League, not a lab benchmark.",
  v_fps="Side-by-side video of Fortnite and Rocket League on Windows and DarkLand, no sound", l_fps="Download the video (192 MB)",
  h_gioco="Made for gaming, comfortable for the rest", punti=[("Ready to play", "Steam, Lutris, GameMode, MangoHud and Gamescope are already installed. The installer picks the graphics driver."),
   ("Keys, macros and DPI", "Remap mouse and keyboard, also for a single app or game."), ("Your phone on the PC", "See and control the screen of Android phones and iPhones."),
   ("Audio mixer", "Virtual inputs and outputs, to send each sound where you want."), ("Snapshots", "One before every system update. You can go back from the boot menu too."), ("32 languages", "The installer suggests yours and asks you to confirm.")],
  h_req="What you need", req=[("Processor", "Intel Core 4th gen (2013) or AMD Ryzen"), ("Memory", "4 GB, 8 GB recommended"), ("Disk", "40 GB, SSD recommended"), ("Firmware", "UEFI, with Secure Boot off during installation"), ("Internet", "Needed: 2-3 GB to download")],
  h_prova="Early project, testers wanted", prova="DarkLand is made by one person, with the help of AI, and has mostly been tested in virtual machines. Back up your files before installing it. Reports from real PCs help the most, above all with NVIDIA cards, laptops or a real Windows next to it.",
  racconta="Tell us how it went", leggi="Read the installation guide", piede="GPL-3.0. Independent project, not affiliated with Arch Linux, CachyOS or Hyprland. Screenshots taken in a virtual machine.", nov="What's new", dona="Support on Ko-fi"),
 "it": dict(r="../", i="../img/it/", altra="../", nome_altra="English", sigla="en", url=U + "it/", readme=G + "/blob/main/README.it.md", guida=G + "/blob/main/guides/installazione.md", novita=G + "/blob/main/CHANGELOG.it.md",
  titolo="DarkLand: Hyprland, pronto per giocare", descr="Un desktop Linux completo e scuro, basato su Arch e Hyprland. Pronto per giocare, si regola da finestre e pulsanti invece che da file di configurazione.",
  m=("Temi", "Discussioni"), h1="Hyprland, pronto per giocare.", sotto="DarkLand è un desktop Linux completo basato su Arch. Steam, driver e temi sono pronti da subito, e le impostazioni si cambiano da finestre e pulsanti, non da file di configurazione.",
  scarica="Scarica la ISO", guarda="Vedi su GitHub", nota="Gratuito e open source. Lo provi dalla chiavetta senza toccare il disco.",
  video="Giro di DarkLand in un minuto, senza audio", alt="Il desktop di DarkLand con terminale, gestore dei file e menu delle app",
  blocchi=[("temi", "Un tema per tutto", "Scegli uno dei 20 temi già pronti e cambiano barre, finestre, icone, schermata di accesso e app di sistema. Puoi crearne uno tuo o prenderlo dalla galleria.", "La pagina dei temi"),
           ("negozio", "Un solo negozio", "Pacchetti di Arch e app di Flathub nello stesso posto, con ricerca e aggiornamenti.", "Il negozio di DarkLand"),
           ("luci", "Luci RGB senza altri programmi", "Ogni dispositivo per conto suo, tutti dello stesso colore, oppure del colore del tema. Non resta niente acceso in background.", "La pagina delle luci, con dispositivi di esempio")],
  h_fps="DarkLand e Windows sullo stesso PC", fps="FPS medi sul PC di chi fa DarkLand (i7-13700KF, RX 6600, 1080p), senza limite. Fortnite: 310-346 su Windows in due partite, 390 su DarkLand. Rocket League: 418 su Windows, 520 su DarkLand. Sono poche partite online, in arene diverse per Rocket League, non un test di laboratorio.",
  v_fps="Video affiancato di Fortnite e Rocket League su Windows e DarkLand, senza audio", l_fps="Scarica il video (192 MB)",
  h_gioco="Fatto per giocare, comodo per il resto", punti=[("Pronto per giocare", "Steam, Lutris, GameMode, MangoHud e Gamescope sono già installati. Il driver video lo sceglie l'installazione."),
   ("Tasti, macro e DPI", "Cambi i tasti di mouse e tastiera, anche per una singola app o un gioco."), ("Telefono sul PC", "Vedi e controlli lo schermo di Android e iPhone."),
   ("Mixer audio", "Ingressi e uscite virtuali, per mandare ogni suono dove vuoi."), ("Istantanee", "Una prima di ogni aggiornamento del sistema. Si torna indietro anche dal menu di avvio."), ("32 lingue", "L'installazione propone la tua e ti chiede conferma.")],
  h_req="Cosa serve", req=[("Processore", "Intel Core di quarta generazione (2013) o AMD Ryzen"), ("Memoria", "4 GB, consigliati 8 GB"), ("Disco", "40 GB, meglio se SSD"), ("Firmware", "UEFI, con Secure Boot spento durante l'installazione"), ("Internet", "Necessario: si scaricano 2-3 GB")],
  h_prova="Progetto giovane, cerchiamo tester", prova="DarkLand è fatto da una sola persona, con l'aiuto dell'IA, ed è stato provato soprattutto in macchine virtuali. Copia i tuoi file prima di installarlo. Le prove su PC veri sono le più utili, soprattutto con schede NVIDIA, portatili o un Windows vero accanto.",
  racconta="Raccontaci com'è andata", leggi="Leggi la guida all'installazione", piede="GPL-3.0. Progetto indipendente, non affiliato ad Arch Linux, CachyOS o Hyprland. Immagini prese in una macchina virtuale.", nov="Novità", dona="Sostieni su Ko-fi"),
}
for l, t in T.items():
    r, i = t["r"], t["i"]
    img = lambda n, alt, x="": '<img src="%s%s.png" width="1920" height="1080" alt="%s"%s>' % (i, n, alt, x)
    h = f'''<!doctype html>
<html lang="{l}">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; img-src 'self' data:; style-src 'self'; media-src 'self' https://github.com https://release-assets.githubusercontent.com https://objects.githubusercontent.com; base-uri 'none'; form-action 'none'">
<title>{t["titolo"]}</title>
<meta name="description" content="{t["descr"]}">
<link rel="canonical" href="{t["url"]}">
<link rel="alternate" hreflang="en" href="{U}"><link rel="alternate" hreflang="it" href="{U}it/"><link rel="alternate" hreflang="x-default" href="{U}">
<meta property="og:type" content="website"><meta property="og:title" content="{t["titolo"]}"><meta property="og:description" content="{t["descr"]}">
<meta property="og:url" content="{t["url"]}"><meta property="og:image" content="{U}img/social.png"><meta name="twitter:card" content="summary_large_image">
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Crect width='32' height='32' rx='8' fill='%23151020'/%3E%3Ccircle cx='16' cy='16' r='7' fill='%23A855F7'/%3E%3C/svg%3E">
<link rel="stylesheet" href="{r}stile.css">
</head>
<body>
<header>
  <a class="marchio" href="./">Dark<b>Land</b></a>
  <nav><a href="https://darkdestraction.github.io/darkland-temi/">{t["m"][0]}</a><a href="{G}/discussions">{t["m"][1]}</a><a href="{t["altra"]}" lang="{t["sigla"]}" hreflang="{t["sigla"]}">{t["nome_altra"]}</a></nav>
</header>
<main>
  <section class="testa">
    <h1>{t["h1"]}</h1>
    <p>{t["sotto"]}</p>
    <div class="azioni"><a class="pulsante pieno" href="{G}/releases/latest">{t["scarica"]}</a><a class="pulsante" href="{t["readme"]}">{t["guarda"]}</a></div>
    <small>{t["nota"]}</small>
  </section>
  <video class="grande" id="video" controls playsinline preload="none" width="1920" height="1080" poster="{i}desktop.png" aria-label="{t["video"]}"><source src="{r}img/darkland-{l}.mp4" type="video/mp4">{t["alt"]}</video>
''' + "".join(f'  <section class="blocco"><div><h2>{a}</h2><p>{b}</p></div>{img(n, c, "")}</section>\n' for n, a, b, c in t["blocchi"]) + f'''  <section id="windows">
    <h2>{t["h_fps"]}</h2><p>{t["fps"]}</p>
    <video class="confronto" controls playsinline preload="none" width="1920" height="1080" poster="{r}img/confronto.jpg" aria-label="{t["v_fps"]}"><source src="{V}" type="video/mp4"></video>
    <small><a href="{V}">{t["l_fps"]}</a></small>
  </section>
  <section>
    <h2>{t["h_gioco"]}</h2>
    <dl class="punti">''' + "".join(f"<div><dt>{a}</dt><dd>{b}</dd></div>" for a, b in t["punti"]) + f'''</dl>
  </section>
  <section class="due">
    <div><h2>{t["h_req"]}</h2><dl class="req">''' + "".join(f"<div><dt>{a}</dt><dd>{b}</dd></div>" for a, b in t["req"]) + f'''</dl></div>
    <div><h2>{t["h_prova"]}</h2><p>{t["prova"]}</p><div class="azioni"><a class="pulsante" href="{G}/issues/new?template=prova.yml">{t["racconta"]}</a><a class="pulsante" href="{t["guida"]}">{t["leggi"]}</a></div></div>
  </section>
</main>
<footer><a href="{t["novita"]}">{t["nov"]}</a> · <a href="https://ko-fi.com/darkdestraction">{t["dona"]}</a><p>{t["piede"]}</p></footer>
</body>
</html>
'''
    open(Q + ("" if l == "en" else "it/") + "index.html", "w").write(h)

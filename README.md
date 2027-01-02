<div align="center">

<img src="images/banner.png" alt="DarkLand" width="100%">

**A complete, dark, gaming-ready Linux desktop built on Arch and Hyprland.<br>Everything is set from windows and buttons, not from config files.**

![Version](https://img.shields.io/badge/version-2.4-A855F7?style=flat-square)
![Base](https://img.shields.io/badge/base-Arch%20Linux-7C3AED?style=flat-square&logo=archlinux&logoColor=white)
![Desktop](https://img.shields.io/badge/desktop-Hyprland-7C3AED?style=flat-square)
![License](https://img.shields.io/badge/license-GPL--3.0-7C3AED?style=flat-square)
![Status](https://img.shields.io/badge/status-early%20development-EC4878?style=flat-square)

**English** · [Italiano](README.it.md)

[**Download**](https://github.com/DarkDestraction/darkland/releases/latest) · [**Video**](https://darkdestraction.github.io/darkland/#video) · [**Themes**](https://darkdestraction.github.io/darkland-temi/) · [Features](#features) · [Screenshots](#screenshots) · [Installation](#installation) · [Updates](#updates) · [FAQ](#faq) · [Changelog](CHANGELOG.md)

<img src="images/en/desktop.png" alt="The DarkLand desktop: terminal, file manager and app menu" width="100%">

</div>

## What is DarkLand?

Hyprland is fast and beautiful, but it usually starts as an empty screen and a text file. DarkLand turns it into a finished system: a guided installer, two bars, an app store, a settings app and its own set of tools, all sharing one theme.

It is based on Arch Linux, with the kernel and optimised packages from [CachyOS](https://cachyos.org).

> [!NOTE]
> DarkLand is a young project, made by one person with the help of AI. Testing on real hardware is still limited, and most translations have not been checked by native speakers yet: corrections are welcome. [You can help by testing it](#testers-wanted).

## Features

| | |
|---|---|
| 🌍 **Your language** | 32 interface languages. The installer works out which one you need and asks you to confirm; you can change it at any time in Settings. |
| 🎨 **One theme everywhere** | 20 built-in themes. Change theme and bars, windows, icons, login screen and system apps follow. Create your own, or [download and share them in the gallery](https://darkdestraction.github.io/darkland-temi/). |
| ⚙️ **A real Settings app** | Displays, network, keyboard and mouse, printers, disks, power, default apps, shortcuts and more. |
| 🛍️ **App store** | Arch packages and Flathub apps in one place. |
| 🎮 **Ready for games** | Steam, Lutris, GameMode, MangoHud and Gamescope are preinstalled, and the graphics driver is chosen by the installer. |
| 💡 **RGB lighting** | Control each device on its own, sync them all to one colour, or follow the theme. Nothing stays running in the background. |
| 🖱️ **Keys, macros and DPI** | Remap mouse and keyboard, even per app or game. DPI settings on supported mice. |
| 📱 **Phone on your desktop** | View and control Android and iPhone screens. |
| 🎚️ **Audio mixer** | Virtual inputs and outputs, to route each source where you want it. |
| ⏪ **Snapshots** | One is taken before every system update, and you can go back even from the boot menu. |
| 🔒 **Security** | Firewall on by default, optional full-disk encryption, signed updates. |

Optional extras, all off until you enable them: tablet as a second screen, remote desktop through Tailscale, fan control.

## DarkLand vs Windows

[![Fortnite side by side on Windows and DarkLand: watch the video](images/confronto.jpg)](https://darkdestraction.github.io/darkland/#windows)

[**Watch the side-by-side video**](https://darkdestraction.github.io/darkland/#windows) (2 minutes, no sound). Same PC (i7-13700KF, RX 6600, 1080p), uncapped, recorded with a capture card on a second PC.

| Average FPS | Windows | DarkLand |
|---|---|---|
| Fortnite | 310-346 (two matches) | 390 (one match) |
| Rocket League | 418 | 520 |

A few online matches on one PC, not a lab benchmark: Rocket League was played in different arenas. Your results may differ. Fortnite needs [a few extra steps](guides/fortnite.md).

## Screenshots

| Store | Lighting |
|---|---|
| ![Store](images/en/negozio.png) | ![Lighting](images/en/luci.png) |
| **Themes** | **Updates and task manager** |
| ![Themes](images/en/temi.png) | ![Updates and task manager](images/en/aggiornamenti.png) |
| **Login** | **Installer** |
| ![Login](images/en/accesso.png) | ![Installer](images/en/installazione.png) |

<details>
<summary><b>Audio mixer</b></summary>

![Mixer](images/en/mixer.png)

</details>

<sub>Taken in a virtual machine with the default theme. The devices on the Lighting page are examples.</sub>

## Installation

### [⬇ Download the latest ISO](https://github.com/DarkDestraction/darkland/releases/latest)

> [!WARNING]
> DarkLand is in early development. **Back up your files before installing**, or try it from the USB stick first: nothing is written to the disk.

| | Minimum | Recommended |
|---|---|---|
| **Processor** | Intel Core 4th gen (2013) or AMD Ryzen | |
| **Memory** | 4 GB | 8 GB |
| **Disk** | 40 GB | SSD |
| **Firmware** | UEFI, with Secure Boot off during installation | |
| **Internet** | Required: 2–3 GB are downloaded | |

You can try DarkLand from the USB stick without touching the disk, install it next to Windows, or use the whole disk. The full walkthrough is in the [installation guide](guides/installation.md).

Want to play Fortnite? It needs a few extra steps: [Fortnite guide](guides/fortnite.md).

<details>
<summary><b>Checking the download</b></summary>

With the ISO and its `.sha256` file in the same folder:

```bash
sha256sum -c darkland-*.iso.sha256
```

On Windows, compare the result of `Get-FileHash` in PowerShell with the text in the `.sha256` file. The `.sig` file is signed with the key shown under [Updates](#updates).

</details>

## Updates

Systems installed from the current ISO are already connected to this repository. New versions appear in **Settings → Updates**.

<details>
<summary><b>Connecting a system installed from an older ISO</b></summary>

Run this once. It only works on DarkLand systems:

```bash
curl -fsSL https://raw.githubusercontent.com/DarkDestraction/darkland/main/collega.sh -o /tmp/collega.sh
sudo bash /tmp/collega.sh
```

To disconnect it, leaving the system as it is:

```bash
sudo bash /tmp/collega.sh --togli
```

</details>

Packages are signed, and `pacman` refuses anything that does not match this key:

```
91519584A6BA5E509F84559B7F02ED580A648464
```

### What is in this repository

| File | Purpose |
|---|---|
| `darkland-*.pkg.tar.zst`, `.sig` | The latest DarkLand packages and their signatures |
| `darkland.db`, `darkland.files`, `ultima` | The package index read by `pacman` and the installer |
| `collega.sh` | Connects a DarkLand system to the updates |
| `guides/`, `images/` | Guides and screenshots |
| `src/mixer/` | Source code of the audio mixer engine |
| `docs/`, `website/` | The [website](https://darkdestraction.github.io/darkland/) and the script that writes it |

## FAQ

<details>
<summary><b>Can I install it on my existing Arch system?</b></summary>

No. The package expects a system installed from the DarkLand ISO, and `collega.sh` stops on anything else.
</details>

<details>
<summary><b>Can I keep Windows?</b></summary>

Yes. The installer can use free space and leave Windows as it is, and you choose the system at startup. Back up your files first.
</details>

<details>
<summary><b>Will an update overwrite my settings?</b></summary>

Configuration files you have changed are left alone, and the new version is stored separately. Programs are updated, and a copy is kept if you had modified them.
</details>

<details>
<summary><b>Which RGB devices work?</b></summary>

Most of those supported by OpenRGB. Network lamps such as Philips Hue and Nanoleaf are not included.
</details>

## Testers wanted

DarkLand has mostly been tested in virtual machines, so a try on your PC really helps. Booting from the USB stick is enough: nothing is written to the disk. The most useful tests right now:

- **NVIDIA cards**: not tested on real hardware yet.
- **Installing next to Windows**: not tested with a real Windows yet. Only try it on a PC you can afford to reinstall, and back up your files first.
- **Laptops**: Wi-Fi, audio, Bluetooth, sleep and wake-up.

[**Tell us how it went**](https://github.com/DarkDestraction/darkland/issues/new?template=prova.yml), even if everything works. It takes a couple of minutes.

## Feedback

Found a problem or have an idea? [Open an issue](https://github.com/DarkDestraction/darkland/issues/new/choose), in English or Italian.

## Support

DarkLand is free and will stay free. If you like it, you can [support the project on Ko-fi](https://ko-fi.com/darkdestraction). Testing it and reporting problems helps just as much.

## License

DarkLand's own code is released under the [GNU GPL 3.0](LICENSE): you can use, study, change and share it, as long as the versions you share stay under the same licence. The desktop is made of scripts and QML files you can read directly in the package; the audio mixer engine, the only compiled part of our own, has its source in [`src/mixer`](src/mixer).

Third-party software, including the parts listed below, keeps its own licence. The names and logos of other projects belong to their owners.

## Credits

DarkLand stands on the work of [Arch Linux](https://archlinux.org), [CachyOS](https://cachyos.org), [Hyprland](https://hypr.land), [Quickshell](https://quickshell.org), [OpenRGB](https://openrgb.org), [UxPlay](https://github.com/FDH2/UxPlay), [scrcpy](https://github.com/Genymobile/scrcpy) and [libratbag](https://github.com/libratbag/libratbag).

The lighting engine is derived from OpenRGB (GPL-2.0-or-later), and iPhone mirroring uses a modified UxPlay (GPL-3.0). Source references and changes ship inside the package, in `/usr/share/doc/darkland` and `/usr/share/licenses/darkland`.

DarkLand is an independent project, not affiliated with or endorsed by any of them.

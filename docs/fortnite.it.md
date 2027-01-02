# Giocare a Fortnite su DarkLand

[English](fortnite.md) · **Italiano**

Fortnite funziona su Linux da dicembre 2026, in beta, attraverso Proton. Il suo anti-cheat (Easy Anti-Cheat Linux v2) parte solo se Secure Boot, TPM 2.0 e IOMMU sono accesi e se il kernel è firmato da una chiave che Epic riconosce. DarkLand usa per questo il kernel apposito di CachyOS, che si aggiunge a quello normale.

> [!WARNING]
> Questa guida cambia le chiavi di Secure Boot. Prima di cominciare:
> - salva i tuoi file;
> - se hai Windows, scrivi su carta la chiave di ripristino di BitLocker (account.microsoft.com/devices/recoverykey): può essere richiesta;
> - se il disco di DarkLand è cifrato, tieni pronta la sua passphrase.

**Cosa è stato provato:** i passaggi da 1 a 5 in una macchina virtuale con disco non cifrato, dove tutti i controlli dell'anti-cheat risultano superati. Il gioco funziona sul PC di chi sviluppa DarkLand (Intel e AMD Radeon). NVIDIA e il disco cifrato non sono ancora stati provati con questa guida.

**Non funziona su:** PC senza TPM 2.0, Steam Deck. I tornei non sono ancora supportati.

## 1. Prepara il BIOS

Entra nel BIOS (di solito Canc o F2 appena accendi) e:

1. accendi il **TPM** (Intel PTT o AMD fTPM) e l'**IOMMU** (VT-d o AMD-Vi);
2. lascia **Secure Boot spento** e mettilo in **Setup Mode**: la voce cambia nome da una scheda all'altra, per esempio "Clear Secure Boot keys" o "Reset to Setup Mode". **Non cancellare il TPM.**

Su schede MSI imposta anche "Image Execution Policy" su "Deny Execute" per tutti i dispositivi.

## 2. Registra le chiavi di DarkLand

Avvia DarkLand, apri un terminale e aggiorna il sistema:

```
sudo pacman -Syu
sudo darkland-sicurezza
```

Serve DarkLand 2.3 o più recente. Fai questo passaggio **prima** del prossimo: firma l'avvio normale di DarkLand, che altrimenti non partirebbe con Secure Boot acceso.

## 3. Aggiungi il kernel per l'anti-cheat

Lo script `eac-setup` è di CachyOS. Questi comandi prendono solo lo script, senza installare le altre impostazioni di CachyOS:

```
sudo pacman -Sw cachyos-settings
sudo bsdtar -xf "$(ls -t /var/cache/pacman/pkg/cachyos-settings-*.zst | head -1)" -C /usr/local/bin --strip-components 2 usr/bin/eac-setup usr/bin/eac-status
sudo eac-setup
```

Con una scheda NVIDIA installa da solo anche i driver per quel kernel.

## 4. Accendi Secure Boot

Riavvia, entra nel BIOS e accendi **Secure Boot**. DarkLand deve ripartire come al solito.

Se il disco è cifrato, esegui di nuovo `sudo darkland-sicurezza` per ricollegarlo al TPM. È normale che segni come non firmati tre file (`BOOTX64.EFI`, `systemd-bootx64.efi` e `vmlinuz-linux-cachyos-eac`): hanno la firma di CachyOS. **Non firmarli a mano**, o l'anti-cheat li rifiuta.

## 5. Avvia per giocare

```
sudo eac-setup boot
```

Il PC si riavvia nella voce "CachyOS (EAC)". Trovi lo stesso comando nel menu delle app: **Reboot into Easy Anti-Cheat**. Controlla che sia tutto a posto:

```
sudo eac-status
```

Deve finire con "All checks passed". Al riavvio successivo torna il DarkLand normale: questa voce serve solo per giocare.

## 6. Installa Fortnite

Ci sono due modi:

- **Epic Games Launcher per Linux**, quello ufficiale: segui la [guida di Epic](https://www.easy.ac/support/articles#linux-setup).
- **Heroic**: in Impostazioni > Avanzate accendi "Allow installation of games with broken or denied anticheat", poi installa Fortnite dalla libreria ([guida di Heroic](https://github.com/Heroic-Games-Launcher/HeroicGamesLauncher/wiki/Fortnite-on-Linux)).

## Se qualcosa non va

- **DarkLand non parte con Secure Boot acceso**: spegnilo nel BIOS, avvia DarkLand e ripeti i passaggi 2 e 3.
- **`eac-status` segna un errore**: di solito è partita la voce sbagliata. Ripeti `sudo eac-setup boot`. Gli altri casi sono nella [guida di CachyOS](https://wiki.cachyos.org/configuration/easy_anti_cheat/).
- **Altro**: [scrivici](https://github.com/DarkDestraction/darkland-aggiornamenti/issues/new?template=prova.yml) e allega il file di Impostazioni > Extra > Segnala un problema.

È una beta: Epic può cambiare i requisiti in qualsiasi momento.

# Playing Fortnite on DarkLand

**English** · [Italiano](fortnite.it.md)

Fortnite has run on Linux since December 2026, in beta, through Proton. Its anti-cheat (Easy Anti-Cheat Linux v2) only starts if Secure Boot, TPM 2.0 and IOMMU are on and the kernel is signed with a key Epic recognises. For this, DarkLand uses CachyOS's dedicated kernel, which is added next to the normal one.

> [!WARNING]
> This guide changes your Secure Boot keys. Before you start:
> - back up your files;
> - if you have Windows, write your BitLocker recovery key down on paper (account.microsoft.com/devices/recoverykey): you may be asked for it;
> - if your DarkLand disk is encrypted, have its passphrase ready.

**What has been tested:** steps 1 to 5 in a virtual machine with an unencrypted disk, where every anti-cheat check passes. The game itself runs on the DarkLand developer's PC (Intel and AMD Radeon). NVIDIA and encrypted disks have not been tested with this guide yet.

**Does not work on:** PCs without TPM 2.0, Steam Deck. Tournaments are not supported yet.

## 1. Prepare the BIOS

Enter the BIOS (usually Del or F2 right after switching on) and:

1. turn on the **TPM** (Intel PTT or AMD fTPM) and the **IOMMU** (VT-d or AMD-Vi);
2. leave **Secure Boot off** and put it in **Setup Mode**: the name changes from board to board, for example "Clear Secure Boot keys" or "Reset to Setup Mode". **Do not clear the TPM.**

On MSI boards, also set "Image Execution Policy" to "Deny Execute" for all devices.

## 2. Enrol DarkLand's keys

Start DarkLand, open a terminal and update the system:

```
sudo pacman -Syu
sudo darkland-sicurezza
```

You need DarkLand 2.3 or newer. Do this step **before** the next one: it signs DarkLand's normal boot, which would not start with Secure Boot on otherwise.

## 3. Add the anti-cheat kernel

The `eac-setup` script comes from CachyOS. These commands take only the script, without installing CachyOS's other settings:

```
sudo pacman -Sw cachyos-settings
sudo bsdtar -xf "$(ls -t /var/cache/pacman/pkg/cachyos-settings-*.zst | head -1)" -C /usr/local/bin --strip-components 2 usr/bin/eac-setup usr/bin/eac-status
sudo eac-setup
```

With an NVIDIA card it also installs the drivers for that kernel.

## 4. Turn on Secure Boot

Restart, enter the BIOS and turn on **Secure Boot**. DarkLand should start as usual.

If your disk is encrypted, run `sudo darkland-sicurezza` again to link it back to the TPM. It is normal for it to list three files as not signed (`BOOTX64.EFI`, `systemd-bootx64.efi` and `vmlinuz-linux-cachyos-eac`): they carry CachyOS's signature. **Do not sign them yourself**, or the anti-cheat will reject them.

## 5. Start the PC for playing

```
sudo eac-setup boot
```

The PC restarts into the "CachyOS (EAC)" entry. The app menu has the same command: **Reboot into Easy Anti-Cheat**. Check that everything is in order:

```
sudo eac-status
```

It should end with "All checks passed". The next restart goes back to normal DarkLand: this entry is only for playing.

## 6. Install Fortnite

There are two ways:

- **Epic Games Launcher for Linux**, the official one: follow [Epic's guide](https://www.easy.ac/support/articles#linux-setup).
- **Heroic**: in Settings > Advanced turn on "Allow installation of games with broken or denied anticheat", then install Fortnite from your library ([Heroic's guide](https://github.com/Heroic-Games-Launcher/HeroicGamesLauncher/wiki/Fortnite-on-Linux)).

## If something goes wrong

- **DarkLand doesn't start with Secure Boot on**: turn it off in the BIOS, start DarkLand and repeat steps 2 and 3.
- **`eac-status` shows an error**: usually the wrong entry was started. Run `sudo eac-setup boot` again. Other cases are in the [CachyOS guide](https://wiki.cachyos.org/configuration/easy_anti_cheat/).
- **Anything else**: [tell us](https://github.com/DarkDestraction/darkland-aggiornamenti/issues/new?template=prova.yml) and attach the file from Settings > Extra > Report a problem.

This is a beta: Epic can change the requirements at any time.

# Installing DarkLand

**English** · [Italiano](installazione.md)

> [Download the latest ISO](https://github.com/DarkDestraction/darkland-aggiornamenti/releases/latest)

## What you need
- A PC with a 4th generation (2013) or newer Intel processor, or an AMD Ryzen. If yours is too old, the USB stick itself will tell you.
- At least 4 GB of RAM (8 recommended) and 40 GB of space, preferably on an SSD.
- Internet, by cable or Wi-Fi. About 2–3 GB are downloaded.
- A USB stick of at least 4 GB. **Everything on it will be erased.**

## Preparing the USB stick (from Windows)
1. Download **balenaEtcher** from its official site (etcher.balena.io) and the DarkLand `.iso` file.
2. In Etcher choose the file, then the USB stick: **check its name and size**, because it will be erased. Press Flash.
3. At the end Windows may say the stick needs formatting: **answer no**. It is normal that Windows cannot read it.

If you use Rufus, choose **Write in DD Image mode** when asked.

If you use **Ventoy**, copy the `.iso` file to the stick (nothing is erased). At startup choose the ISO, then **Boot in normal mode**: "grub2 mode" does not work.

## First, on Windows (only if you want to keep it)
4. **Copy your important files** to another disk.
5. **Save your BitLocker key**: go to account.microsoft.com/devices/recoverykey and write it down on paper. Windows may ask for it once after you turn off Secure Boot.
6. **Make room**: right-click Start > Disk Management > right-click C: > Shrink Volume. Leave the space "unallocated": do not create anything in it.
7. **Turn off fast startup**: Control Panel > Power Options > Choose what the power buttons do > untick "Turn on fast startup".

## Starting from the USB stick
8. Enter the BIOS (usually Del or F2 right after switching on) and **turn off Secure Boot**. Do not change anything else, and do not clear the TPM.
9. Restart, open the boot menu (F8, F11 or F12) and choose the USB stick, using the entry that starts with **UEFI**.
10. Choose **DarkLand - prova o installa / try or install**. If the screen stays black, restart and choose **safe graphics**.

## Trying it without installing
Press **Try without installing**: almost everything works, including the Store (wait a minute after connecting to the internet).
- Whatever you install or save is kept in memory and **disappears when you switch off**. Large apps may not fit.
- There are no snapshots, system updates or login screen: they come with the installation.
- If you lock the screen, press Enter to get back in.

## Installing
11. The installer opens by itself. First it suggests a **language**: confirm it or choose another, and check the keyboard. To find the right one it looks at the Windows already on the PC (without changing anything) and at the country of your internet connection. Until you press the last button, the disk is not touched.
12. **Use the free space** is already selected, and leaves Windows as it is. "Erase the whole disk" asks you to type ERASE (or the word shown in your language).
   If the internet drops, the installer waits for it to come back and continues by itself. If you close the window, it opens again: to stop it, use Stop.
13. At the end press Restart, and remove the USB stick when the screen goes black.

## Afterwards
- At startup you have 5 seconds to choose **Windows** in the menu; otherwise DarkLand starts.
- If an update causes problems, choose **DarkLand - Recovery** in the same menu (**DarkLand - Ripristino** if the system is in Italian or was installed before version 2.0).
- If Windows no longer starts from the menu, enter the BIOS and choose it in the boot order: it has not been erased.

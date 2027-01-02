# Changelog

**English** · [Italiano](CHANGELOG.it.md)

## 2.4 — 2027-01-02
- **New address**: everything about DarkLand is now in [github.com/DarkDestraction/darkland](https://github.com/DarkDestraction/darkland). Updates move to the new address on their own, you don't need to do anything.

## 2.3 — 2027-01-02
- **Report a problem**, in Settings > Extra: prepares a file with your hardware, version and errors to attach to a report. It removes personal data and sends nothing. If the desktop doesn't start, run `darkland-segnala` from a console.
- **Secure Boot**: `darkland-sicurezza` no longer stops on motherboards that don't expose their factory keys, and no longer copies them on ASUS and Gigabyte.
- **Fortnite guide**: [how to play it on DarkLand](guides/fortnite.md).

## 2.2.1 — 2027-01-02
- **The Themes page now has two tabs**: "Built-in" with DarkLand's 20 colours, and "Yours" with the themes you create or import. It opens on the tab of the theme in use.

## 2.2 — 2027-01-02
- **19 new themes**, all built in: Orchid, Rose, Ruby, Coral, Ember, Amber, Lemon, Lime, Forest, Mint, Teal, Ice, Ocean, Sapphire, Indigo, Bronze, Silver, Graphite and Midnight, which is true black for OLED screens. Your current theme stays as it is.
- **Themes page**: themes are sorted by colour, with yours at the end, and the list opens on the one in use.

## 2.1.1 — 2027-01-02
- **Installation**: starting it right after booting from the USB stick no longer stops with an error. Only the ISO changes: if you already have DarkLand, nothing looks different.

## 2.1 — 2027-01-01
- **Lights at startup**: the colours you chose now come back on their own after every restart. Before, mice and other devices could keep the wrong colours.
- **Lights page**: opening it no longer turns off the lights of ASUS motherboards.
- **Logitech G502 HERO**: it should no longer appear twice in the list.

## 2.0 — 2026-12-29
- **32 languages**: windows, menus, notifications and the login screen now follow your language. Change it in Settings; anything not translated appears in English.
- **Installer**: it works out the language, keyboard and time zone you need, then asks you to confirm.
- **Every system language**: dates, numbers and apps can use any of the languages Linux supports, not just the 32 of the interface.
- **Guide and project pages** are now in both English and Italian.

## 1.9.3 — 2026-12-29
- **Keys and macros**: when you choose to open an app, the list of apps now shows up right away. It was empty the first time.

## 1.9.2 — 2026-12-29
- **Displays**: extend, duplicate or turn off each screen, in any combination, from Settings > Displays. The map now shows which screens share the same image.
- **Tablet as a screen**: it can now duplicate any other screen too, and its place is remembered when you turn it back on.

## 1.9.1 — 2026-12-28
- **App icons**: icons of newly installed apps now show up within seconds, without restarting the bar.
- **Every window has an icon**: games and programs without one of their own (Minecraft included) now get the right icon, or a coloured tile with their initial.

## 1.9 — 2026-12-28
- **Fullscreen Windows games**: fixed clicks landing away from the pointer after using the taskbar or when another window opened. New windows now open behind the game.
- **Taskbar**: clicking a hidden game brings it back instead of minimizing it.

## 1.8 — 2026-12-28
- **Show desktop (Super + D)**: with two screens, it now works on a fullscreen game even when the mouse is on the other screen, and always brings the game back.
- **Window grid**: fixed an error that could appear when a window opened.

## 1.7 — 2026-12-28
- **File chooser**: the window for opening and saving files now always fits between the bars, on any screen size.
- **Files**: the preview panel is gone, so the list no longer moves when you select something.

## 1.6 — 2026-12-28
- **Themes are now `.zip` files**: Export creates one, Import accepts it, even if you made it by hand or everything sits inside a folder. Old `.darkland` files still work.

## 1.5 — 2026-12-28
- **Audio mixer**: the engine was rewritten and its source code is now public, in [`src/mixer`](src/mixer). It works exactly as before.

## 1.4 — 2026-12-28
- **RGB lighting** in Settings: each device on its own, one colour for everything, or the theme colour. OpenRGB is no longer needed.

## 1.3 — 2026-12-27
- **Keys, macros and DPI**: remap mouse and keyboard, even per app or game.
- **Phone**: view and control Android and iPhone.
- Fixed the mouse pointer being off after Super + D in full-screen games.

## 1.0 — 2026-12-27
- First version delivered as signed updates.

<sub>1.1 and 1.2 were internal versions.</sub>

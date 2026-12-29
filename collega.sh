#!/usr/bin/env bash
# DarkLand: connects this PC to the DarkLand updates. Run it once, with sudo.  --togli: disconnects the PC and leaves everything as it is
# DarkLand: collega questo PC agli aggiornamenti di DarkLand. Si lancia una volta sola, con sudo.  --togli: scollega il PC e lascia tutto com'e'
set -Eeuo pipefail
URL='https://raw.githubusercontent.com/DarkDestraction/darkland-aggiornamenti/main'; IMPRONTA='91519584A6BA5E509F84559B7F02ED580A648464'; CONF=/etc/pacman.conf
case $(sed -n 's/^LANG=//p' /etc/locale.conf 2>/dev/null) in it*|\"it*) IT=1;; *) IT=;; esac
d() { if [[ -n $IT ]]; then echo "$1"; else echo "$2"; fi; }          # italiano, altrimenti inglese / Italian, otherwise English
[[ $EUID -eq 0 ]] || { d "Lancialo con sudo." "Run it with sudo."; exit 1; }
togli_voce() { sed -i '/^# DarkLand: aggiornamenti$/,/^# fine DarkLand$/d' "$CONF"; }
if [[ ${1:-} == --togli ]]; then
    togli_voce
    ! pacman -Qq darkland &>/dev/null || pacman -Rdd --dbonly --noconfirm darkland
    d "Scollegato: DarkLand resta com'e' e non riceve piu' aggiornamenti." "Disconnected: DarkLand stays as it is and gets no more updates."; exit 0
fi
[[ -e /var/lib/darkland/installato ]] || { d "Questo PC non e' stato installato con la ISO di DarkLand: non lo tocco." "This PC was not installed from the DarkLand ISO: leaving it alone."; exit 1; }
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
cat > "$T/chiave.asc" <<'CHIAVE'
-----BEGIN PGP PUBLIC KEY BLOCK-----

mDMEazE4txYJKwYBBAHaRw8BAQdA+IfHSwNR3k+Tj0/ZMZB29PyyOhnYh4EQ87y8
c5gsYnq0FkRhcmtMYW5kIGFnZ2lvcm5hbWVudGmIkAQTFgoAOBYhBJFRlYSmul5Q
n4RVm38C7VgKZIRkBQJrMTi3AhsDBQsJCAcCBhUKCQgLAgQWAgMBAh4BAheAAAoJ
EH8C7VgKZIRk9n4BAJQy7TlFasHdinHxNLGg/Hv+dJXYw5tto95CUJH0SF6vAP9N
nipWcBhR1V71iYMrlzIwjOMDntfY31oDR5xx6B5zBQ==
=l9vc
-----END PGP PUBLIC KEY BLOCK-----
CHIAVE
nome=$(curl -fsSL --retry 3 "$URL/ultima") || { d "Archivio di DarkLand irraggiungibile: controlla internet e riprova." "DarkLand repository unreachable: check the internet and try again."; exit 1; }
[[ $nome =~ ^darkland-[0-9.]+-[0-9]+-x86_64\.pkg\.tar\.zst$ ]] || { d "Risposta non valida dall'archivio." "Invalid answer from the repository."; exit 1; }
d "==> Aggiungo la chiave di DarkLand" "==> Adding the DarkLand key"
pacman-key --add "$T/chiave.asc" 2>/dev/null
pacman-key --lsign-key "$IMPRONTA" >/dev/null 2>&1
d "==> Installo ${nome%-x86_64*}" "==> Installing ${nome%-x86_64*}"
curl -fsSL --retry 3 -o "$T/$nome" "$URL/$nome"; curl -fsSL --retry 3 -o "$T/$nome.sig" "$URL/$nome.sig"
pacman-key --verify "$T/$nome.sig" "$T/$nome" >/dev/null 2>&1 || { d "Firma non valida: mi fermo, non ho installato niente." "Invalid signature: stopping, nothing was installed."; exit 1; }
if command -v snapper >/dev/null && [[ -e /etc/snapper/configs/root ]]; then snapper -c root create -c number -d "prima di collegare DarkLand" || true; fi
# the files are already there, placed by the installer: here pacman takes charge of them / i file ci sono gia', messi dall'installazione: qui passano sotto il controllo di pacman
pacman -U --noconfirm --overwrite '/usr/share/darkland/*,/usr/lib/darkland/*,/usr/lib/systemd/user/*,/etc/*,/usr/local/*,/usr/share/polkit-1/*,/usr/share/plymouth/themes/darkland/*,/usr/lib/udev/rules.d/*,/usr/lib/modules-load.d/darkland-*,/usr/share/doc/darkland/*,/usr/share/licenses/darkland/*,/usr/share/libratbag/darkland-*,/usr/lib/systemd/system/dbus-org.freedesktop.Avahi.service' "$T/$nome"
cp -n "$CONF" "$CONF.prima-di-darkland"
togli_voce
printf '# DarkLand: aggiornamenti\n[darkland]\nSigLevel = Required DatabaseOptional\nServer = %s\n# fine DarkLand\n' "$URL" >> "$CONF"
# only the DarkLand list: the others are updated all together, as always / elenco del solo archivio DarkLand
curl -fsSL --retry 3 -o "$T/darkland.db" "$URL/darkland.db" && install -m644 "$T/darkland.db" /var/lib/pacman/sync/darkland.db || true
echo; d "Fatto. Da ora gli aggiornamenti di DarkLand arrivano in Impostazioni > Aggiornamenti." "Done. From now on DarkLand updates arrive in Settings > Updates."

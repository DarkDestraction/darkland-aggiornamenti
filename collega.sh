#!/usr/bin/env bash
# DarkLand: collega questo PC agli aggiornamenti di DarkLand. Si lancia una volta sola, con sudo.
# --togli: scollega il PC e lascia tutto com'e'
set -Eeuo pipefail
URL='https://raw.githubusercontent.com/DarkDestraction/darkland-aggiornamenti/main'; IMPRONTA='91519584A6BA5E509F84559B7F02ED580A648464'; CONF=/etc/pacman.conf
[[ $EUID -eq 0 ]] || { echo "Lancialo con sudo."; exit 1; }
togli_voce() { sed -i '/^# DarkLand: aggiornamenti$/,/^# fine DarkLand$/d' "$CONF"; }
if [[ ${1:-} == --togli ]]; then
    togli_voce
    ! pacman -Qq darkland &>/dev/null || pacman -Rdd --dbonly --noconfirm darkland
    echo "Scollegato: DarkLand resta com'e' e non riceve piu' aggiornamenti."; exit 0
fi
[[ -e /var/lib/darkland/installato ]] || { echo "Questo PC non e' stato installato con la ISO di DarkLand: non lo tocco."; exit 1; }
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
nome=$(curl -fsSL --retry 3 "$URL/ultima") || { echo "Archivio di DarkLand irraggiungibile: controlla internet e riprova."; exit 1; }
[[ $nome =~ ^darkland-[0-9.]+-[0-9]+-x86_64\.pkg\.tar\.zst$ ]] || { echo "Risposta non valida dall'archivio."; exit 1; }
echo "==> Aggiungo la chiave di DarkLand"
pacman-key --add "$T/chiave.asc" 2>/dev/null
pacman-key --lsign-key "$IMPRONTA" >/dev/null 2>&1
echo "==> Installo ${nome%-x86_64*}"
curl -fsSL --retry 3 -o "$T/$nome" "$URL/$nome"; curl -fsSL --retry 3 -o "$T/$nome.sig" "$URL/$nome.sig"
pacman-key --verify "$T/$nome.sig" "$T/$nome" >/dev/null 2>&1 || { echo "Firma non valida: mi fermo, non ho installato niente."; exit 1; }
if command -v snapper >/dev/null && [[ -e /etc/snapper/configs/root ]]; then snapper -c root create -c number -d "prima di collegare DarkLand" || true; fi
# i file ci sono gia', messi dall'installazione: qui passano sotto il controllo di pacman
pacman -U --noconfirm --overwrite '/usr/share/darkland/*,/usr/lib/darkland/*,/usr/lib/systemd/user/*,/etc/*,/usr/local/*,/usr/share/polkit-1/*,/usr/share/plymouth/themes/darkland/*,/usr/lib/udev/rules.d/*,/usr/lib/modules-load.d/darkland-*,/usr/share/doc/darkland/*,/usr/share/licenses/darkland/*,/usr/share/libratbag/darkland-*,/usr/lib/systemd/system/dbus-org.freedesktop.Avahi.service' "$T/$nome"
cp -n "$CONF" "$CONF.prima-di-darkland"
togli_voce
printf '# DarkLand: aggiornamenti\n[darkland]\nSigLevel = Required DatabaseOptional\nServer = %s\n# fine DarkLand\n' "$URL" >> "$CONF"
# elenco del solo archivio DarkLand: gli altri si aggiornano, come sempre, tutti insieme
curl -fsSL --retry 3 -o "$T/darkland.db" "$URL/darkland.db" && install -m644 "$T/darkland.db" /var/lib/pacman/sync/darkland.db || true
echo; echo "Fatto. Da ora gli aggiornamenti di DarkLand arrivano in Impostazioni > Aggiornamenti."

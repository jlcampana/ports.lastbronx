#!/usr/bin/env bash
# Installs Last Bronx Recomp and adds it to Steam with its artwork (Steam Deck or Linux PC).
# It comes in the package (LastBronx/instalar.sh). From a terminal or by double-clicking:
#
#   ./instalar.sh [options]
#     --rom <lastbrnx.zip>    copy your MAME set to roms/
#     --intro <video or url>  convert the Saturn intro (convertir-intro.sh; needs ffmpeg)
#     --dest <folder>         where to install (default ~/Games/LastBronx; on the Deck it asks if
#                             there's an SD card)
#     --no-steam              don't add it to Steam
#     --no-art                don't download the SteamGridDB artwork
#     -h, --help              this help
#
# 1. Copies the game to the destination folder. If it was already there, it updates it: your
#    settings, ROM, screenshots and intro are kept.
# 2. Adds it to Steam as a non-Steam game (native Linux, no Proton): on the Deck with Steam open,
#    with steamos-add-to-steam; otherwise by writing shortcuts.vdf with Steam closed. On a PC it
#    also adds it to the applications menu.
# 3. Downloads from SteamGridDB (https://www.steamgriddb.com/game/5245248) the cover, header,
#    hero, logo and icon, and sets them on the game's Steam page.
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
NAME="Last Bronx"
EXEC="LastBronx.sh"
# Las imágenes de la ficha (SteamGridDB, juego 5245248): tipo y URL
ART=(
	"cover  https://cdn2.steamgriddb.com/grid/68fe6e93944b69dea947fcf9a7ac2f97.png"
	"header https://cdn2.steamgriddb.com/grid/daaca03d6db28547ef318f9b40f48571.png"
	"hero   https://cdn2.steamgriddb.com/hero/bca314ed6a27eb1a7ce8434de54e3453.png"
	"logo   https://cdn2.steamgriddb.com/logo/80129ba51baa7bd8ec23379e68fac4fd.png"
	"icon   https://cdn2.steamgriddb.com/icon/36eb49f8bb1c04379dd4ac3ae0f9d9ee.png"
)

say()  { printf '\e[1;34m==>\e[0m %s\n' "$*"; }
warn() { printf '\e[1;33m[warning]\e[0m %s\n' "$*"; }
pause() { [[ -t 0 && "${INSTALAR_SIN_PAUSA:-0}" != 1 ]] && read -rp "Press Enter to close…" _ || true; }
fail() { printf '\e[1;31m[error]\e[0m %s\n' "$*" >&2; pause; exit 1; }

ROM="" INTRO="" DEST="" STEAM=1 GET_ART=1
while (($#)); do
	case "$1" in
	--rom) ROM="${2:?--rom <lastbrnx.zip>}"; shift 2 ;;
	--intro) INTRO="${2:?--intro <video or url>}"; shift 2 ;;
	--dest) DEST="${2:?--dest <folder>}"; shift 2 ;;
	--no-steam) STEAM=0; shift ;;
	--no-art) GET_ART=0; shift ;;
	-h|--help) awk 'NR == 1 && /^#!/ { next } !/^#/ { exit } { sub(/^# ?/, ""); print }' "$0"; exit 0 ;;
	*) fail "Unknown option: $1 (see --help)" ;;
	esac
done
[[ -z "$ROM" ]] || { [[ -f "$ROM" ]] || fail "Can't find $ROM"; ROM="$(realpath "$ROM")"; }
[[ -z "$INTRO" || "$INTRO" == http* ]] || { [[ -f "$INTRO" ]] || fail "Can't find $INTRO"; INTRO="$(realpath "$INTRO")"; }

ON_DECK=0
if grep -qi '^ID=steamos' /etc/os-release 2>/dev/null || command -v steamos-add-to-steam >/dev/null; then ON_DECK=1; fi
say "$NAME Recomp installer ($(cat "$HERE/VERSION" 2>/dev/null || echo '?'))"

# --- 1. Copiar ---------------------------------------------------------------
if [[ -z "$DEST" ]]; then
	options=("$HOME/Games")
	if ((ON_DECK)); then
		while IFS= read -r mnt; do
			[[ -w "$mnt" && "$HERE" != "$mnt"* ]] && options+=("$mnt/Games")
		done < <(findmnt -rn -o TARGET 2>/dev/null | grep '^/run/media/' || true)
	fi
	if ((${#options[@]} > 1)) && [[ -t 0 ]]; then
		echo "Where should it be installed?"
		for i in "${!options[@]}"; do printf '  %d) %s/LastBronx\n' "$((i + 1))" "${options[$i]}"; done
		read -rp "Option [1]: " n
		n="${n:-1}"
		[[ "$n" =~ ^[0-9]+$ ]] && ((n >= 1 && n <= ${#options[@]})) || fail "Not a valid option"
		DEST="${options[$((n - 1))]}/LastBronx"
	else
		DEST="${options[0]}/LastBronx"
	fi
fi
mkdir -p "$DEST"
DEST="$(cd "$DEST" && pwd)"
if [[ "$DEST" != "$HERE" ]]; then
	[[ -f "$DEST/lastbronx" ]] && say "Updating the installation in $DEST (your settings, ROM and intro are kept)" \
		|| say "Installing to $DEST"
	# el paquete por encima: lo del jugador (settings.ini, roms/lastbrnx.zip, intro.mpg…) no está en él
	(cd "$HERE" && tar cf - --exclude=./roms/lastbrnx.zip --exclude=./assets/video/intro.mpg .) | (cd "$DEST" && tar xf -)
	# sin la ROM en destino, la del paquete si se puso ahí
	[[ -f "$HERE/roms/lastbrnx.zip" && ! -f "$DEST/roms/lastbrnx.zip" ]] && cp "$HERE/roms/lastbrnx.zip" "$DEST/roms/"
	[[ -f "$HERE/assets/video/intro.mpg" && ! -f "$DEST/assets/video/intro.mpg" ]] && cp "$HERE/assets/video/intro.mpg" "$DEST/assets/video/"
else
	say "Staying in $DEST"
fi
mkdir -p "$DEST/roms" "$DEST/assets/video"
chmod +x "$DEST/lastbronx" "$DEST/$EXEC" "$DEST/convertir-intro.sh"

if [[ -n "$ROM" ]]; then
	unzip -l "$ROM" 2>/dev/null | grep -qiE '1906[12]a|1905[9]a|19046a' \
		|| warn "$ROM doesn't look like the MAME lastbrnx set; copying it anyway"
	cp "$ROM" "$DEST/roms/lastbrnx.zip" && say "ROM copied to $DEST/roms/lastbrnx.zip"
fi
[[ -f "$DEST/roms/lastbrnx.zip" ]] || warn "No ROM yet: put your lastbrnx.zip (MAME set) in $DEST/roms/ (or pick it when the game starts)"
if [[ -n "$INTRO" ]]; then
	"$DEST/convertir-intro.sh" "$INTRO" "$DEST/assets/video/intro.mpg" || warn "Couldn't convert the intro"
fi
[[ -f "$DEST/assets/video/intro.mpg" ]] || echo "    (Optional) the Saturn intro: ./instalar.sh --intro <video.mp4 or url>; see README.txt"

# --- 2. Steam y menú ---------------------------------------------------------
quote() {   # para Exec= de un .desktop
	local s="${1//\\/\\\\}"
	s="${s//\"/\\\"}"; s="${s//\`/\\\`}"; s="${s//\$/\\\$}"; s="${s//%/%%}"
	printf '"%s"' "$s"
}
ARTDIR="$DEST/.steam-art"
ICON="$DEST/icon.png"
if ((GET_ART)); then
	mkdir -p "$ARTDIR"
	for a in "${ART[@]}"; do
		read -r kind url <<<"$a"
		f="$ARTDIR/$kind.${url##*.}"
		[[ -s "$f" ]] || curl -fsSL --max-time 60 -o "$f" "$url" || { rm -f "$f"; warn "Couldn't download the $kind from SteamGridDB"; }
	done
	[[ -s "$ARTDIR/icon.png" ]] && ICON="$ARTDIR/icon.png"
fi
DESKTOP="$DEST/lastbronx.desktop"
cat >"$DESKTOP" <<EOF
[Desktop Entry]
Type=Application
Name=$NAME
Comment=Last Bronx (SEGA, 1996), recompiled for Linux
Exec=$(quote "$DEST/$EXEC")
Path=$DEST
Icon=$ICON
Terminal=false
Categories=Game;
EOF
chmod +x "$DESKTOP"
if ((!ON_DECK)); then
	apps="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
	mkdir -p "$apps" && cp "$DESKTOP" "$apps/lastbronx-recomp.desktop" && say "Added to the applications menu"
fi

ARTPY=(python3 -I "$DEST/steam-art.py")
if ((STEAM)); then
	if "${ARTPY[@]}" find "$DEST" >/dev/null 2>&1; then
		say "Already in Steam: not added again"
	elif ((ON_DECK)) && pgrep -x steam >/dev/null; then
		say "Adding it to Steam…"
		steamos-add-to-steam "$DESKTOP" || warn "steamos-add-to-steam failed"
		for _ in $(seq 20); do "${ARTPY[@]}" find "$DEST" >/dev/null 2>&1 && break; sleep 1; done
	else
		# shortcuts.vdf a mano: Steam lo reescribe al salir, así que tiene que estar cerrado
		while pgrep -x steam >/dev/null; do
			warn "Steam is open. To add the game it has to be closed (Steam → Exit)."
			read -rp "Close it and press Enter (or type \"n\" not to add it to Steam): " a || a=n
			[[ "$a" =~ ^[nN] ]] && break
		done
		if pgrep -x steam >/dev/null; then
			warn "Not added to Steam; run ./instalar.sh again with Steam closed"
			STEAM=0
		elif "${ARTPY[@]}" add "$DEST/$EXEC" "$NAME" --icon "$ICON" >/dev/null; then
			say "Added \"$NAME\" to Steam"
		else
			warn "Couldn't add it to Steam (is it installed?)"
			STEAM=0
		fi
	fi
	# --- 3. Imágenes ---------------------------------------------------------
	if ((STEAM && GET_ART)) && [[ -d "$ARTDIR" ]]; then
		"${ARTPY[@]}" art "$DEST" "$ARTDIR" && say "Artwork set on the game's Steam page" \
			|| warn "Couldn't set the artwork; try ./instalar.sh again"
	fi
fi

echo
say "Installed: $DEST"
echo "    To play: Steam (or the applications menu), or $DEST/$EXEC"
echo "    If Steam was already open and you don't see the artwork, restart it."
pause

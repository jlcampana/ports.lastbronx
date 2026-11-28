#!/usr/bin/env bash
# Instala Last Bronx Recomp y lo añade a Steam con sus imágenes (Steam Deck o PC con Linux).
# Va dentro del paquete (LastBronx/instalar.sh). Desde una terminal o con doble clic:
#
#   ./instalar.sh [opciones]
#     --rom <lastbrnx.zip>    copia tu set de MAME a roms/
#     --intro <vídeo o url>   convierte la intro de Saturn (convertir-intro.sh; necesita ffmpeg)
#     --dest <carpeta>        dónde instalar (por defecto ~/Games/LastBronx; en la Deck pregunta si
#                             hay tarjeta SD)
#     --no-steam              no añadirlo a Steam
#     --no-art                no descargar las imágenes de SteamGridDB
#     -h, --help              esta ayuda
#
# 1. Copia el juego a la carpeta de destino. Si ya estaba, lo actualiza: tus ajustes, la ROM, las
#    capturas y la intro se quedan.
# 2. Lo añade a Steam como juego no de Steam (nativo de Linux, sin Proton): en la Deck con Steam
#    abierto, con steamos-add-to-steam; si no, escribiendo shortcuts.vdf con Steam cerrado.
#    En un PC lo pone también en el menú de aplicaciones.
# 3. Descarga de SteamGridDB (https://www.steamgriddb.com/game/5245248) la portada, la cabecera, el
#    fondo, el logo y el icono, y los pone en la ficha de Steam.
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
warn() { printf '\e[1;33m[aviso]\e[0m %s\n' "$*"; }
pause() { [[ -t 0 && "${INSTALAR_SIN_PAUSA:-0}" != 1 ]] && read -rp "Pulsa Enter para cerrar…" _ || true; }
fail() { printf '\e[1;31m[error]\e[0m %s\n' "$*" >&2; pause; exit 1; }

ROM="" INTRO="" DEST="" STEAM=1 GET_ART=1
while (($#)); do
	case "$1" in
	--rom) ROM="${2:?--rom <lastbrnx.zip>}"; shift 2 ;;
	--intro) INTRO="${2:?--intro <vídeo o url>}"; shift 2 ;;
	--dest) DEST="${2:?--dest <carpeta>}"; shift 2 ;;
	--no-steam) STEAM=0; shift ;;
	--no-art) GET_ART=0; shift ;;
	-h|--help) awk 'NR == 1 && /^#!/ { next } !/^#/ { exit } { sub(/^# ?/, ""); print }' "$0"; exit 0 ;;
	*) fail "Opción desconocida: $1 (mira --help)" ;;
	esac
done
[[ -z "$ROM" ]] || { [[ -f "$ROM" ]] || fail "No encuentro $ROM"; ROM="$(realpath "$ROM")"; }
[[ -z "$INTRO" || "$INTRO" == http* ]] || { [[ -f "$INTRO" ]] || fail "No encuentro $INTRO"; INTRO="$(realpath "$INTRO")"; }

ON_DECK=0
if grep -qi '^ID=steamos' /etc/os-release 2>/dev/null || command -v steamos-add-to-steam >/dev/null; then ON_DECK=1; fi
say "Instalador de $NAME Recomp ($(cat "$HERE/VERSION" 2>/dev/null || echo '?'))"

# --- 1. Copiar ---------------------------------------------------------------
if [[ -z "$DEST" ]]; then
	options=("$HOME/Games")
	if ((ON_DECK)); then
		while IFS= read -r mnt; do
			[[ -w "$mnt" && "$HERE" != "$mnt"* ]] && options+=("$mnt/Games")
		done < <(findmnt -rn -o TARGET 2>/dev/null | grep '^/run/media/' || true)
	fi
	if ((${#options[@]} > 1)) && [[ -t 0 ]]; then
		echo "¿Dónde lo instalo?"
		for i in "${!options[@]}"; do printf '  %d) %s/LastBronx\n' "$((i + 1))" "${options[$i]}"; done
		read -rp "Opción [1]: " n
		n="${n:-1}"
		[[ "$n" =~ ^[0-9]+$ ]] && ((n >= 1 && n <= ${#options[@]})) || fail "Opción no válida"
		DEST="${options[$((n - 1))]}/LastBronx"
	else
		DEST="${options[0]}/LastBronx"
	fi
fi
mkdir -p "$DEST"
DEST="$(cd "$DEST" && pwd)"
if [[ "$DEST" != "$HERE" ]]; then
	[[ -f "$DEST/lastbronx" ]] && say "Actualizando la instalación de $DEST (tus ajustes, la ROM y la intro se quedan)" \
		|| say "Instalando en $DEST"
	# el paquete por encima: lo del jugador (settings.ini, roms/lastbrnx.zip, intro.mpg…) no está en él
	(cd "$HERE" && tar cf - --exclude=./roms/lastbrnx.zip --exclude=./assets/video/intro.mpg .) | (cd "$DEST" && tar xf -)
	# sin la ROM en destino, la del paquete si se puso ahí
	[[ -f "$HERE/roms/lastbrnx.zip" && ! -f "$DEST/roms/lastbrnx.zip" ]] && cp "$HERE/roms/lastbrnx.zip" "$DEST/roms/"
	[[ -f "$HERE/assets/video/intro.mpg" && ! -f "$DEST/assets/video/intro.mpg" ]] && cp "$HERE/assets/video/intro.mpg" "$DEST/assets/video/"
else
	say "Se queda en $DEST"
fi
mkdir -p "$DEST/roms" "$DEST/assets/video"
chmod +x "$DEST/lastbronx" "$DEST/$EXEC" "$DEST/convertir-intro.sh"

if [[ -n "$ROM" ]]; then
	unzip -l "$ROM" 2>/dev/null | grep -qiE '1906[12]a|1905[9]a|19046a' \
		|| warn "$ROM no parece el set de MAME lastbrnx; se copia igualmente"
	cp "$ROM" "$DEST/roms/lastbrnx.zip" && say "ROM copiada a $DEST/roms/lastbrnx.zip"
fi
[[ -f "$DEST/roms/lastbrnx.zip" ]] || warn "Falta la ROM: pon tu lastbrnx.zip (set de MAME) en $DEST/roms/ (o elígelo al arrancar)"
if [[ -n "$INTRO" ]]; then
	"$DEST/convertir-intro.sh" "$INTRO" "$DEST/assets/video/intro.mpg" || warn "No se ha podido convertir la intro"
fi
[[ -f "$DEST/assets/video/intro.mpg" ]] || echo "    (Opcional) la intro de Saturn: ./instalar.sh --intro <vídeo.mp4 o url>; ver LEEME.txt"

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
		[[ -s "$f" ]] || curl -fsSL --max-time 60 -o "$f" "$url" || { rm -f "$f"; warn "No se ha podido descargar $kind de SteamGridDB"; }
	done
	[[ -s "$ARTDIR/icon.png" ]] && ICON="$ARTDIR/icon.png"
fi
DESKTOP="$DEST/lastbronx.desktop"
cat >"$DESKTOP" <<EOF
[Desktop Entry]
Type=Application
Name=$NAME
Comment=Last Bronx (SEGA, 1996), recompilado para Linux
Exec=$(quote "$DEST/$EXEC")
Path=$DEST
Icon=$ICON
Terminal=false
Categories=Game;
EOF
chmod +x "$DESKTOP"
if ((!ON_DECK)); then
	apps="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
	mkdir -p "$apps" && cp "$DESKTOP" "$apps/lastbronx-recomp.desktop" && say "Añadido al menú de aplicaciones"
fi

ARTPY=(python3 -I "$DEST/steam-art.py")
if ((STEAM)); then
	if "${ARTPY[@]}" find "$DEST" >/dev/null 2>&1; then
		say "Ya estaba en Steam: no se añade otra vez"
	elif ((ON_DECK)) && pgrep -x steam >/dev/null; then
		say "Añadiendo a Steam…"
		steamos-add-to-steam "$DESKTOP" || warn "steamos-add-to-steam ha fallado"
		for _ in $(seq 20); do "${ARTPY[@]}" find "$DEST" >/dev/null 2>&1 && break; sleep 1; done
	else
		# shortcuts.vdf a mano: Steam lo reescribe al salir, así que tiene que estar cerrado
		while pgrep -x steam >/dev/null; do
			warn "Steam está abierto. Para añadir el juego hay que cerrarlo (Steam → Salir)."
			read -rp "Ciérralo y pulsa Enter (o escribe «n» para no añadirlo a Steam): " a || a=n
			[[ "$a" =~ ^[nN] ]] && break
		done
		if pgrep -x steam >/dev/null; then
			warn "No se añade a Steam; vuelve a ejecutar ./instalar.sh con Steam cerrado"
			STEAM=0
		elif "${ARTPY[@]}" add "$DEST/$EXEC" "$NAME" --icon "$ICON" >/dev/null; then
			say "Añadido «$NAME» a Steam"
		else
			warn "No se ha podido añadir a Steam (¿está instalado?)"
			STEAM=0
		fi
	fi
	# --- 3. Imágenes ---------------------------------------------------------
	if ((STEAM && GET_ART)) && [[ -d "$ARTDIR" ]]; then
		"${ARTPY[@]}" art "$DEST" "$ARTDIR" && say "Imágenes puestas en la ficha de Steam" \
			|| warn "No se han podido poner las imágenes; reinténtalo con ./instalar.sh"
	fi
fi

echo
say "Instalado: $DEST"
echo "    Para jugar: Steam (o el menú de aplicaciones), o $DEST/$EXEC"
echo "    Si Steam ya estaba abierto y no ves las imágenes, reinícialo."
pause

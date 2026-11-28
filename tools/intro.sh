#!/bin/sh
# Convierte el vídeo de la intro de Saturn que tenga el jugador (el mp4 o cualquier formato que lea
# ffmpeg) al MPEG-1 + MP2 que reproduce el juego (src/host/intro.cpp, con pl_mpeg).
#   convertir-intro.sh <vídeo> [salida]
#   convertir-intro.sh <url> [salida]     con yt-dlp instalado, lo descarga antes en mp4
# Salida por defecto: assets/video/intro.mpg del juego (junto a este script en el paquete, o en el
# repo si se ejecuta como tools/intro.sh). 1440x1080 (4:3), unos 190 MB para el minuto de la intro.
# Necesita ffmpeg. Nada de esto se versiona.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
IN=${1:?uso: $0 <vídeo o url> [salida]}
if [ -d "$HERE/assets" ]; then OUT=${2:-$HERE/assets/video/intro.mpg}; else OUT=${2:-$HERE/../assets/video/intro.mpg}; fi
command -v ffmpeg >/dev/null || { echo "Falta ffmpeg (Fedora: sudo dnf install ffmpeg; Debian/Ubuntu: sudo apt install ffmpeg)" >&2; exit 1; }
TMP=
case "$IN" in
http://*|https://*)
	command -v yt-dlp >/dev/null || { echo "Para descargar el vídeo hace falta yt-dlp; si no, descárgalo en mp4 y pásame el fichero" >&2; exit 1; }
	TMP=$(mktemp -d)
	yt-dlp -f "bv*[ext=mp4]+ba[ext=m4a]/b[ext=mp4]/bv*+ba/b" --merge-output-format mp4 -o "$TMP/intro.%(ext)s" "$IN"
	IN=$TMP/intro.mp4 ;;
esac
mkdir -p "$(dirname "$OUT")"
echo "Convirtiendo $IN -> $OUT"
ffmpeg -hide_banner -loglevel error -y -i "$IN" -vf "scale=1440:1080:flags=lanczos" \
	-c:v mpeg1video -q:v 2 -qmin 1 -bf 2 -g 15 -c:a mp2 -b:a 224k -ar 44100 -f mpeg "$OUT"
[ -n "$TMP" ] && rm -rf "$TMP"
ls -la "$OUT"

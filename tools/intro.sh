#!/bin/sh
# Convierte el vídeo de la intro de Saturn que tenga el jugador (cualquier formato que lea ffmpeg)
# al MPEG-1 + MP2 que reproduce el juego (src/host/intro.cpp, con pl_mpeg).
#   tools/intro.sh [entrada] [salida]     por defecto assets/video/intro.mkv -> assets/video/intro.mpg
# 1440x1080 (4:3) y calidad alta: unos 190 MB para el minuto de la intro. Nada de esto se versiona.
set -e
IN=${1:-assets/video/intro.mkv}
OUT=${2:-assets/video/intro.mpg}
ffmpeg -hide_banner -loglevel error -y -i "$IN" -vf "scale=1440:1080:flags=lanczos" \
	-c:v mpeg1video -q:v 2 -qmin 1 -bf 2 -g 15 -c:a mp2 -b:a 224k -ar 44100 -f mpeg "$OUT"
ls -la "$OUT"

#!/bin/sh
# Converts the player's Saturn intro video (the mp4, or any format ffmpeg reads) to the MPEG-1 +
# MP2 the game plays (src/host/intro.cpp, with pl_mpeg).
#   convertir-intro.sh <video> [output]
#   convertir-intro.sh <url> [output]     with yt-dlp installed, downloads it as mp4 first
# Default output: the game's assets/video/intro.mpg (next to this script in the package, or in the
# repo when run as tools/intro.sh). 1440x1080 (4:3), about 190 MB for the one-minute intro.
# Needs ffmpeg. None of this goes into git.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
IN=${1:?usage: $0 <video or url> [output]}
if [ -d "$HERE/assets" ]; then OUT=${2:-$HERE/assets/video/intro.mpg}; else OUT=${2:-$HERE/../assets/video/intro.mpg}; fi
command -v ffmpeg >/dev/null || { echo "ffmpeg is missing (Fedora: sudo dnf install ffmpeg; Debian/Ubuntu: sudo apt install ffmpeg)" >&2; exit 1; }
TMP=
case "$IN" in
http://*|https://*)
	command -v yt-dlp >/dev/null || { echo "Downloading the video needs yt-dlp; otherwise download it as mp4 and pass the file" >&2; exit 1; }
	TMP=$(mktemp -d)
	yt-dlp -f "bv*[ext=mp4]+ba[ext=m4a]/b[ext=mp4]/bv*+ba/b" --merge-output-format mp4 -o "$TMP/intro.%(ext)s" "$IN"
	IN=$TMP/intro.mp4 ;;
esac
mkdir -p "$(dirname "$OUT")"
echo "Converting $IN -> $OUT"
ffmpeg -hide_banner -loglevel error -y -i "$IN" -vf "scale=1440:1080:flags=lanczos" \
	-c:v mpeg1video -q:v 2 -qmin 1 -bf 2 -g 15 -c:a mp2 -b:a 224k -ar 44100 -f mpeg "$OUT"
[ -n "$TMP" ] && rm -rf "$TMP"
ls -la "$OUT"

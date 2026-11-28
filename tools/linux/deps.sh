#!/usr/bin/env bash
# Instala lo necesario para compilar Last Bronx en este Linux (tools/linux/build.sh): compilador
# C++20, make, SDL3, FreeType y zlib; y, opcionales, ffmpeg y yt-dlp para la intro de Saturn.
# Fedora, Debian/Ubuntu (SDL3 desde Ubuntu 25.04 / Debian 13), Arch y openSUSE. Usa sudo.
#   tools/linux/deps.sh [--sin-intro]
set -euo pipefail
INTRO=1; [[ "${1:-}" == --sin-intro ]] && INTRO=0
. /etc/os-release
ids=" ${ID:-} ${ID_LIKE:-} "
run() { echo "+ $*"; sudo "$@"; }
case "$ids" in
*" fedora "*|*" rhel "*)
	pk=(gcc-c++ clang make pkgconf-pkg-config SDL3-devel freetype-devel zlib-ng-compat-devel git curl python3)
	((INTRO)) && pk+=(ffmpeg yt-dlp)   # (ffmpeg completo: RPM Fusion; vale también ffmpeg-free)
	run dnf install -y "${pk[@]}" || { ((INTRO)) && run dnf install -y ffmpeg-free yt-dlp; } ;;
*" debian "*|*" ubuntu "*)
	pk=(g++ clang make pkg-config libsdl3-dev libfreetype-dev zlib1g-dev git curl python3)
	((INTRO)) && pk+=(ffmpeg yt-dlp)
	run apt-get update && run apt-get install -y "${pk[@]}" ;;
*" arch "*)
	pk=(base-devel clang sdl3 freetype2 zlib git curl python)
	((INTRO)) && pk+=(ffmpeg yt-dlp)
	run pacman -S --needed --noconfirm "${pk[@]}" ;;
*" suse "*|*" opensuse "*)
	pk=(gcc-c++ clang make pkg-config SDL3-devel freetype2-devel zlib-devel git curl python3)
	((INTRO)) && pk+=(ffmpeg yt-dlp)
	run zypper install -y "${pk[@]}" ;;
*) echo "No conozco esta distribución ($ID). Hace falta: un compilador de C++20 (clang o g++), make, pkg-config y los" >&2
   echo "paquetes de desarrollo de SDL3 (3.2 o posterior), FreeType y zlib." >&2; exit 1 ;;
esac
pkg-config --modversion sdl3 >/dev/null 2>&1 || { echo "No encuentro SDL3 con pkg-config: tu distribución puede no traerlo aún; usa tools/deck/build.sh linux (contenedor)" >&2; exit 1; }
echo "Listo: tools/linux/build.sh"

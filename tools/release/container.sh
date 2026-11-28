#!/usr/bin/env bash
# Compila un paquete de Last Bronx dentro del contenedor del Steam Runtime 3 «sniper» de Valve: el
# programa se enlaza contra las bibliotecas que trae cualquier Steam (glibc 2.31), así que vale para
# la Steam Deck y para casi cualquier Linux x86-64 de los últimos años.
#
#   tools/release/container.sh linux|deck
#     linux  build/release/LastBronx-<versión>-linux-x86_64.tar.gz   (x86-64 genérico, -O2)
#     deck   build/release/LastBronx-<versión>-steamdeck.tar.gz      (-O3 para la CPU de la Deck,
#            Zen 2: x86-64-v3, sin FMA para dar los mismos resultados que el genérico)
#
# Necesita podman o docker (tools/deck/deps.sh los instala). LB_VERSION=v0.1.0 fija la versión
# (por defecto, la de git describe). El paquete no lleva nada de la ROM: el jugador pone su
# lastbrnx.zip en LastBronx/roms/.
set -euo pipefail
cd "$(dirname "$0")/../.."
TARGET=${1:?linux or deck}
[[ "$TARGET" == linux || "$TARGET" == deck ]] || { echo "target: linux or deck" >&2; exit 1; }
IMG=registry.gitlab.steamos.cloud/steamrt/sniper/sdk:latest

if command -v podman >/dev/null; then RUN=(podman run --security-opt label=disable --userns=keep-id)
elif command -v docker >/dev/null; then RUN=(docker run --user "$(id -u):$(id -g)")
else echo "podman or docker is missing: tools/deck/deps.sh" >&2; exit 1; fi

# Las fuentes de SDL3, FreeType y zlib (comprobadas con su SHA-256), para compilarlas en el
# contenedor y para LICENSES.txt
mkdir -p build/deps
fetch() {
	[[ -f "build/deps/$2" ]] || curl -fsSL -o "build/deps/$2" "$1"
	echo "$3  build/deps/$2" | sha256sum -c --quiet -
}
fetch https://github.com/libsdl-org/SDL/releases/download/release-3.4.18/SDL3-3.4.18.tar.gz SDL3.tar.gz \
	9c75cf16330322c217dedd2e0609f1124f1b54b8633e763467b4684d0f4334a3
fetch https://downloads.sourceforge.net/project/freetype/freetype2/2.14.3/freetype-2.14.3.tar.xz freetype.tar.xz \
	36bc4f1cc413335368ee656c42afca65c5a3987e8768cc28cf11ba775e785a5f
fetch https://github.com/madler/zlib/releases/download/v1.3.1/zlib-1.3.1.tar.gz zlib.tar.gz \
	9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23

tools/release/licenses.sh build/release/LICENSES.txt
# la versión y la fecha del menú, de git aquí (el contenedor puede no tener git)
LB_VERSION=${LB_VERSION:-$(git describe --tags --always 2>/dev/null || echo dev)}
LB_DATE=$(git log -1 --format=%cd --date=format:'%b %-d %Y' 2>/dev/null)
LB_COMMIT=$(git rev-parse --short HEAD 2>/dev/null)
"${RUN[@]}" --rm --platform linux/amd64 -e TARGET="$TARGET" -e VF2_VERSION="$LB_VERSION" -e VF2_DATE="$LB_DATE" \
	-e VF2_COMMIT="$LB_COMMIT" -e VF_LOBBY_URL=none -v "$PWD":/src -w /src "$IMG" bash tools/release/inside.sh

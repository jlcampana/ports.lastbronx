#!/usr/bin/env bash
# Compila Last Bronx para este Linux, con las bibliotecas del sistema (tools/linux/deps.sh).
#   tools/linux/build.sh            build/bin/lastbronx (y las herramientas: vf2run, lbdis...)
#   tools/linux/build.sh --release  el paquete para cualquier Linux x86-64, compilado en el contenedor
#                                   del Steam Runtime (como el de la Deck; necesita podman o docker:
#                                   tools/deck/deps.sh): build/release/LastBronx-<v>-linux-x86_64.tar.gz
# Para jugar con lo compilado: build/bin/lastbronx /ruta/a/lastbrnx.zip
set -euo pipefail
cd "$(dirname "$0")/../.."
if [[ "${1:-}" == --release ]]; then exec tools/release/container.sh linux; fi
command -v pkg-config >/dev/null && pkg-config --exists sdl3 freetype2 zlib \
	|| { echo "Missing dependencies: tools/linux/deps.sh" >&2; exit 1; }
CXX=${CXX:-$(command -v clang++ >/dev/null && echo clang++ || echo g++)}
make -j"$(nproc)" CXX="$CXX" "$@"
ls -la build/bin/lastbronx

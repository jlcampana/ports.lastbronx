#!/usr/bin/env bash
# El paquete para la Steam Deck, compilado en el contenedor del Steam Runtime 3 «sniper» de Valve
# (podman o docker: tools/deck/deps.sh) y optimizado para su CPU (Zen 2):
#   tools/deck/build.sh   -> build/release/LastBronx-<versión>-steamdeck.tar.gz
# Dentro, LastBronx/instalar.sh lo instala en la Deck y lo añade a Steam con sus imágenes.
set -euo pipefail
exec "$(dirname "$0")/../release/container.sh" deck

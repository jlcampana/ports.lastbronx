#!/usr/bin/env bash
# Instala lo necesario para compilar el paquete de la Steam Deck (tools/deck/build.sh) y el de Linux
# genérico (tools/linux/build.sh --release): podman (o docker, si ya lo tienes), curl y git. El
# compilador, SDL3 y FreeType van dentro del contenedor del Steam Runtime 3 «sniper» de Valve, que
# se descarga aquí (unos 2 GB). Usa sudo.
set -euo pipefail
. /etc/os-release
ids=" ${ID:-} ${ID_LIKE:-} "
run() { echo "+ $*"; sudo "$@"; }
if ! command -v podman >/dev/null && ! command -v docker >/dev/null; then
	case "$ids" in
	*" fedora "*|*" rhel "*) run dnf install -y podman curl git ;;
	*" debian "*|*" ubuntu "*) run apt-get update && run apt-get install -y podman curl git ;;
	*" arch "*) run pacman -S --needed --noconfirm podman curl git ;;
	*" suse "*|*" opensuse "*) run zypper install -y podman curl git ;;
	*) echo "Instala podman o docker con el gestor de paquetes de tu distribución" >&2; exit 1 ;;
	esac
fi
IMG=registry.gitlab.steamos.cloud/steamrt/sniper/sdk:latest
if command -v podman >/dev/null; then podman pull "$IMG"; else docker pull "$IMG"; fi
echo "Listo: tools/deck/build.sh"

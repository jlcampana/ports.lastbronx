#!/bin/sh
# Lanzador (para Steam y el menú): arranca el juego desde su carpeta, donde guarda sus ajustes.
cd "$(dirname "$0")" && exec ./lastbronx "$@"

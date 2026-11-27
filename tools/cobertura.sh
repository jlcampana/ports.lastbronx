#!/usr/bin/env bash
# Cobertura del i960 con MAME: traza (sin guardarla) lo que ejecuta Last Bronx y deja las pistas
# para el analizador (tools/lbcov).
#
#   tools/cobertura.sh <segundos> <salida.txt> [entradas.lua]
#
# Necesita: mame (0.289 probado), build/rom/maincpu.bin (tools/romset.py) y build/cmake/lbcov.
# ROMS: carpeta con lastbrnx.zip y segabill.zip (MAME exige el billboard aunque no se use).
# entradas.lua: código Lua opcional que se ejecuta al arrancar (p. ej. meter créditos y jugar).
# La traza va unas 20-40 veces más lenta que la máquina real.
set -euo pipefail
cd "$(dirname "$0")/.."
SEG=${1:?segundos}; OUT=${2:?salida}; LUA=${3:-}
ROMS=${ROMS:?define ROMS con la carpeta de lastbrnx.zip y segabill.zip}
WORK=$(mktemp -d "${TMPDIR:-/tmp}/lbcov.XXXXXX")
trap 'rm -rf "$WORK"' EXIT
mkfifo "$WORK/traza"
{
	echo 'manager.machine.debugger:command("trace traza,maincpu,noloop")'
	echo 'manager.machine.debugger:command("go")'
	[ -n "$LUA" ] && cat "$LUA"
} > "$WORK/arranque.lua"
build/cmake/lbcov build/rom/maincpu.bin "$OUT" < "$WORK/traza" &
LBCOV=$!
(cd "$WORK" && mame lastbrnx -rompath "$ROMS" -video none -sound none -nothrottle \
	-seconds_to_run "$SEG" -skip_gameinfo -nvram_directory nv -cfg_directory cfg \
	-debug -debugger none -autoboot_script arranque.lua -autoboot_delay 0 2>&1 | grep -v osd_subst || true)
wait $LBCOV

#!/usr/bin/env bash
# Referencias de MAME para comparar con vf2run frame a frame (tools/compare.py): la captura y las
# RAM de la placa al acabar los frames pedidos, con los mismos nombres que `vf2run --dump`
# (mame_fNNNNN.png, mame_fNNNNN_workram.bin...).
#
#   tools/mame_snap.sh <carpeta> <frames a,b,c> [entradas.lua]
#
# ROMS: carpeta con lastbrnx.zip y segabill.zip. El SHARC va sin DRC (-nodrc), como nuestro
# intérprete. NVRAM nueva en cada ejecución (EEPROM y backup de fábrica, como vf2run).
# SCRIPT_EVENTS: las entradas de un guion de vf2run (el script_events.txt que deja `vf2run --script`
# en su carpeta), puestas al acabar su frame como hace vf2run.
# Lo que escribe sale de la ROM: déjalo en build/.
set -euo pipefail
cd "$(dirname "$0")/.."
OUT=$(realpath -m "${1:?carpeta}"); FRAMES=${2:?frames}; LUA=${3:-}
ROMS=${ROMS:?define ROMS con la carpeta de lastbrnx.zip y segabill.zip}
mkdir -p "$OUT"
WORK=$(mktemp -d "${TMPDIR:-/tmp}/lbsnap.XXXXXX")
trap 'rm -rf "$WORK"' EXIT
LAST=$(tr ',' '\n' <<< "$FRAMES" | sort -n | tail -1)
{
	cat <<EOF
local out = "$OUT"
local want, last = {}, $LAST
for f in string.gmatch("$FRAMES", "%d+") do want[tonumber(f)] = true end
local events_path = "${SCRIPT_EVENTS:+$(realpath "${SCRIPT_EVENTS:-.}")}"
EOF
	cat <<'EOF'
local scr = manager.machine.screens[":screen"]
local cpu = manager.machine.devices[":maincpu"]
local sp = cpu.spaces["program"]
local function save(name, data)
	local f = assert(io.open(out .. "/" .. name, "wb")); f:write(data); f:close()
end
local function region(n, what, base, size)
	save(string.format("mame_f%05d_%s.bin", n, what), sp:read_range(base, base + size - 1, 8))
end
-- Las entradas del guion: { frame, puerto, máscara, pulsado }, en orden.
local events, nextev = {}, 1
if events_path ~= "" then
	for line in io.lines(events_path) do
		local f, port, mask, press = line:match("(%d+) (%w+) (%x+) (%d)")
		events[#events + 1] = { tonumber(f), ":" .. port:upper(), tonumber(mask, 16), press == "1" }
	end
end
local function apply(n)
	while events[nextev] and events[nextev][1] <= n do
		local e = events[nextev]
		local port, done = manager.machine.ioport.ports[e[2]], 0
		for _, field in pairs(port.fields) do
			if field.mask & e[3] ~= 0 then field:set_value(e[4] and 1 or 0); done = done | field.mask end
		end
		if done & e[3] ~= e[3] then print(string.format("guion: %s:%02x sin campo en MAME", e[2], e[3] & ~done)) end
		nextev = nextev + 1
	end
end
local frame = 0
emu.register_frame_done(function()
	local n = frame
	frame = frame + 1
	apply(n)
	if want[n] then
		scr:snapshot(string.format("%s/mame_f%05d.png", out, n))
		region(n, "workram", 0x00500000, 0x100000)
		region(n, "tileram", 0x01000000, 0x10000)
		region(n, "palram", 0x01800000, 0x4000)
		region(n, "colorxlat", 0x01810000, 0xc000)
		region(n, "backup", 0x01d00000, 0x4000)
		region(n, "bufferram", 0x00900000, 0x20000)
		local st = cpu.state
		local names = { "ip", "pc", "ac", "pfp", "sp", "rip" }
		for i = 3, 15 do names[#names + 1] = "r" .. i end
		for i = 0, 14 do names[#names + 1] = "g" .. i end
		names[#names + 1] = "fp"
		local regs = {}
		for i, k in ipairs(names) do   -- con los nombres de vf2run (r0-r2 en vez de pfp, sp, rip)
			local as = (i >= 4 and i <= 6) and ("r" .. (i - 4)) or k
			regs[#regs + 1] = string.format("%s %08x", as, st[k].value)
		end
		regs = table.concat(regs, " ")
		save(string.format("mame_f%05d_regs.txt", n), regs .. "\n")
	end
	if n >= last then manager.machine:exit() end
end)
EOF
	[ -n "$LUA" ] && cat "$LUA"
} > "$WORK/snap.lua"
(cd "$WORK" && mame lastbrnx -rompath "$ROMS" -nodrc -video none -sound none -nothrottle -seconds_to_run 100000 \
	-skip_gameinfo -nvram_directory nv -cfg_directory cfg -snapshot_directory "$OUT" \
	-autoboot_script snap.lua -autoboot_delay 0 2>&1 | grep -v osd_subst || true)
ls "$OUT" | grep -c '^mame_f' | xargs echo "ficheros:"

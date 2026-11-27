// El set de MAME de Last Bronx del jugador ("lastbrnx", Model 2B CRX), leído del zip: cada ROM
// comprobada por CRC y colocada en las regiones que monta el driver de MAME (sega/model2.cpp,
// ROM_START( lastbrnx )). El programa puede ser el Export (base), el de USA o el de Japón.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace romset {

enum region_id {
	MAINCPU,        // i960 program, 0x200000
	MAIN_DATA,      // i960 data ROMs, 0x2000000 (0x02000000 and 0x06000000 in the memory map)
	COPRO_DATA,     // vacía en Last Bronx (MAME: ROMREGION_ERASE00), 0x800000; el SHARC la ve en 0x1c00000
	POLYGONS,       // model data for the geometrizer, 0x800000
	TEXTURES,       // 0x800000, unused bytes 0xff
	AUDIOCPU,       // 68000 sound program, 0x80000
	SAMPLES,        // SCSP samples, 0x800000
	COPRO_TABLES,   // (Model 2A: tablas del TGP; en Last Bronx no hay, queda a cero)
	OTHER_DATA,     // (ídem)
	VIDEO_UNK,      // (ídem: tablas de la placa de vídeo de 2A)
	N_REGIONS
};

const char *region_name(int r);

struct rom_status
{
	std::string name;
	uint32_t crc;
	int region;
	uint32_t offset;
	enum { OK, MISSING, WRONG, DAMAGED } state;
};

struct result
{
	bool ok = false;
	std::string error;                  // what's missing or wrong, for the player
	std::vector<uint8_t> regions[N_REGIONS];
	std::vector<rom_status> roms;       // the checklist, one line per ROM
	const char *version = "";           // versión del programa cargada: "Export", "USA" o "Japón"
};

result load(const std::string &zip);

} // namespace romset

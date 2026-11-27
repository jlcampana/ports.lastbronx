// sharcdis: extrae y desensambla los programas SHARC que el i960 de Last Bronx sube al arrancar.
//
//   sharcdis <maincpu.bin> copro|geo [salida.bin]
//
// copro: el SHARC del coprocesador. El i960 (función 0x98d0) lo sube por el IOP externo
//        (0x8c0000): DMA6 con control 0xa1 (empaquetado 16/48, primero la media palabra
//        baja), índice interno 0x20000, desde la ROM 0x99f8; el número de medias palabras
//        está en la ROM 0x133dc.
// geo:   el programa que la función 0x6bc0 sube a 0x804000 (el geometrizador; MAME no lo usa
//        porque emula el geometrizador a alto nivel): 0x2856 medias palabras desde 0x1b10,
//        mismo empaquetado (IOP en 0x840000 con control 0xa1).
//
// Escribe el desensamblado en la salida estándar y, si se pide, las instrucciones como
// palabras de 64 bits LE (las 48 bajas) en salida.bin. Todo sale de la ROM: a build/.
#include "emu.h"
#include "../third_party/mame/sharc/sharc_dasm.h"
#include <cstdio>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>

int main(int argc, char **argv)
{
	if (argc < 3) { fprintf(stderr, "uso: sharcdis <maincpu.bin> copro|geo [salida.bin]\n"); return 2; }
	std::vector<uint8_t> rom;
	FILE *f = fopen(argv[1], "rb");
	if (!f) { fprintf(stderr, "no se puede abrir %s\n", argv[1]); return 1; }
	uint8_t buf[65536];
	size_t n;
	while ((n = fread(buf, 1, sizeof buf, f)) > 0) rom.insert(rom.end(), buf, buf + n);
	fclose(f);
	auto rd16 = [&](uint32_t a) -> uint32_t { return a + 2 <= rom.size() ? rom[a] | (rom[a + 1] << 8) : 0; };
	auto rd32 = [&](uint32_t a) -> uint32_t { return rd16(a) | (rd16(a + 2) << 16); };

	uint32_t start, halves;
	if (!strcmp(argv[2], "copro")) { start = 0x99f8; halves = rd32(0x133dc); }
	else if (!strcmp(argv[2], "geo")) { start = 0x1b10; halves = 0x2856; }
	else { fprintf(stderr, "programa desconocido: %s\n", argv[2]); return 2; }

	const uint32_t base = 0x20000;   // índice interno de la DMA: memoria de programa
	std::vector<uint64_t> pm(halves / 3);
	for (uint32_t i = 0; i < pm.size(); i++)
		pm[i] = uint64_t(rd16(start + i * 6)) | (uint64_t(rd16(start + i * 6 + 2)) << 16) | (uint64_t(rd16(start + i * 6 + 4)) << 32);
	printf("; programa SHARC '%s': ROM i960 %06x, %u medias palabras, %zu instrucciones en PM %05x-%05x\n",
		   argv[2], start, halves, pm.size(), base, base + uint32_t(pm.size()) - 1);

	sharc_disassembler dis;
	for (uint32_t i = 0; i < pm.size(); i++) {
		std::ostringstream s;
		dis.disassemble_one(s, base + i, pm[i]);
		printf("%05x: %012llx  %s\n", base + i, (unsigned long long)pm[i], s.str().c_str());
	}
	if (argc > 3) {
		FILE *o = fopen(argv[3], "wb");
		if (!o) { fprintf(stderr, "no se puede escribir %s\n", argv[3]); return 1; }
		fwrite(pm.data(), 8, pm.size(), o);
		fclose(o);
	}
	return 0;
}

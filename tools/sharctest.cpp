// sharctest: prueba aislada del SHARC (src/core/sharc.*) con el programa del coprocesador de
// Last Bronx. Hace la misma subida que el i960 (función 0x98d0, docs/sharc.md) por el IOP
// externo, comprueba la memoria de programa contra la ROM y ejecuta el arranque.
//
//   sharctest <maincpu.bin> [ciclos]
#include "../src/core/sharc.h"
#include "emu.h"
#include "../third_party/mame/sharc/sharc_dasm.h"
#include <cstdio>
#include <cstring>
#include <deque>
#include <algorithm>
#include <map>
#include <sstream>
#include <vector>

struct test_bus : sharc_bus
{
	std::deque<uint32_t> fifo_in;    // i960 -> SHARC (lectura en 0x400000-0xbfffff)
	std::vector<uint32_t> fifo_out;  // SHARC -> i960 (escritura en 0xc00000-0x13fffff)
	std::vector<uint32_t> buffer = std::vector<uint32_t>(0x8000);
	std::map<uint32_t, int> ext_reads, ext_writes;
	struct timer { int64_t at = -1; int param = 0; } timers[11];
	int64_t now = 0;
	u32 dm_ext_r(u32 a) override
	{
		ext_reads[a & ~0xfffu]++;
		if (a >= 0x400000 && a < 0xc00000) {
			if (fifo_in.empty()) return 0;
			uint32_t v = fifo_in.front(); fifo_in.pop_front(); return v;
		}
		if (a >= 0x1400000 && a < 0x1c00000) return buffer[a & 0x7fff];
		return 0;
	}
	void dm_ext_w(u32 a, u32 v) override
	{
		ext_writes[a & ~0xfffu]++;
		if (a >= 0xc00000 && a < 0x1400000) fifo_out.push_back(v);
		else if (a >= 0x1400000 && a < 0x1c00000) buffer[a & 0x7fff] = v;
	}
	void timer_adjust(int id, int64_t cycles, int param) override { timers[id].at = cycles < 0 ? -1 : now + cycles; timers[id].param = param; }
	bool other_cpu_executing() override { return false; }
	void synchronize() override {}
};

int main(int argc, char **argv)
{
	if (argc < 2) { fprintf(stderr, "uso: sharctest <maincpu.bin> [ciclos]\n"); return 2; }
	std::vector<uint8_t> rom;
	FILE *f = fopen(argv[1], "rb");
	if (!f) return 1;
	uint8_t b[65536]; size_t n;
	while ((n = fread(b, 1, sizeof b, f)) > 0) rom.insert(rom.end(), b, b + n);
	fclose(f);
	auto rd16 = [&](uint32_t a) -> uint32_t { return rom[a] | (rom[a + 1] << 8); };
	const long total = argc > 2 ? atol(argv[2]) : 2000000;

	test_bus bus;
	adsp21062_device sharc(bus);
	sharc.start();
	sharc.reset();
	sharc.set_flag_input(0, 1);   // FIFO de entrada vacía
	sharc.set_flag_input(1, 0);   // FIFO de salida no llena

	// La subida del i960 (0x98d0): cada registro del IOP en dos medias palabras
	const uint32_t halves = rd16(0x133dc) | (rd16(0x133de) << 16);
	auto iop = [&](uint32_t reg, uint32_t lo, uint32_t hi) { sharc.external_iop_write(reg, lo); sharc.external_iop_write(reg, hi); };
	iop(0x0f, 0x6716, 0x6716);
	iop(0x1c, 0, 0);
	iop(0x40, 0, 0);
	iop(0x41, 1, 0);
	iop(0x42, halves / 3, 0);
	iop(0x1c, 0xa1, 0);
	for (uint32_t i = 0; i < halves; i++) sharc.external_iop_write(0x04, rd16(0x99f8 + i * 2));

	// ¿Está el programa en la memoria de programa?
	int bad = 0;
	for (uint32_t i = 0; i < halves / 3; i++) {
		const uint64_t want = uint64_t(rd16(0x99f8 + i * 6)) | (uint64_t(rd16(0x99f8 + i * 6 + 2)) << 16) | (uint64_t(rd16(0x99f8 + i * 6 + 4)) << 32);
		const uint64_t got = sharc.pm_peek(0x20000 + i);
		if (got != want && bad++ < 5) printf("PM %05x: %012llx, ROM %012llx\n", 0x20000 + i, (unsigned long long)got, (unsigned long long)want);
	}
	printf("programa subido: %u instrucciones, %d distintas de la ROM\n", halves / 3, bad);

	// Arranque: el SHARC corre hasta que se queda esperando datos del i960
	std::map<uint32_t, uint64_t> pcs;
	long done = 0;
	while (done < total) {
		const int slice = 64;
		bus.now += slice;
		sharc.run(slice);
		done += slice;
		pcs[sharc.pc()]++;
		for (int id = 0; id < 11; id++)
			if (bus.timers[id].at >= 0 && bus.timers[id].at <= bus.now) { bus.timers[id].at = -1; sharc.timer_expired(id, bus.timers[id].param); }
	}
	printf("%ld ciclos, %llu instrucciones, PC %05x\n", done, (unsigned long long)sharc.instructions(), sharc.pc());
	std::vector<std::pair<uint64_t, uint32_t>> top;
	for (auto &[a, c] : pcs) top.push_back({ c, a });
	std::sort(top.rbegin(), top.rend());
	sharc_disassembler dis;
	for (size_t i = 0; i < top.size() && i < 6; i++) {
		std::ostringstream s;
		dis.disassemble_one(s, top[i].second, sharc.pm_peek(top[i].second));
		printf("  PC %05x en %llu muestras: %s\n", top[i].second, (unsigned long long)top[i].first, s.str().c_str());
	}
	for (auto &[a, c] : bus.ext_reads) printf("  lecturas externas %07x: %d\n", a, c);
	for (auto &[a, c] : bus.ext_writes) printf("  escrituras externas %07x: %d\n", a, c);
	return 0;
}

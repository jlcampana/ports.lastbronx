// lbcov: convierte una traza del depurador de MAME (trace fichero,maincpu,noloop) en pistas para
// el analizador (formato del mapa de src/rec/i960_analyse.h), sin guardar la traza: se lee en
// streaming, normalmente desde un FIFO (ver tools/cobertura.sh).
//
//   lbcov <maincpu.bin> <salida.txt> < traza
//
// Escribe:
//   pc A N      instrucción en A ejecutada N veces (solo direcciones de la ROM de programa)
//   edge A B    cambio de flujo de A a B que no se deduce del código: destinos de saltos y
//               llamadas indirectas, y entradas de interrupción (desde la instrucción
//               interrumpida). Las vueltas de ret no se apuntan.
#include "../src/rec/i960_decode.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <unordered_map>
#include <vector>

using namespace i960rec;

static std::vector<uint8_t> g_rom;
static uint32_t rd(uint32_t a)
{
	uint32_t v = 0;
	if (a + 4 <= g_rom.size()) memcpy(&v, &g_rom[a], 4);
	return v;
}

int main(int argc, char **argv)
{
	if (argc < 3) { fprintf(stderr, "uso: lbcov <maincpu.bin> <salida.txt> < traza\n"); return 2; }
	FILE *f = fopen(argv[1], "rb");
	if (!f) { fprintf(stderr, "no se puede abrir %s\n", argv[1]); return 1; }
	uint8_t buf[65536];
	size_t n;
	while ((n = fread(buf, 1, sizeof buf, f)) > 0) g_rom.insert(g_rom.end(), buf, buf + n);
	fclose(f);

	std::unordered_map<uint32_t, uint64_t> pcs;
	std::map<uint32_t, std::set<uint32_t>> edges;
	std::unordered_map<uint32_t, decoded> cache;
	auto dec = [&](uint32_t a) -> const decoded & {
		auto it = cache.find(a);
		if (it != cache.end()) return it->second;
		return cache[a] = decode(a, rd);
	};

	char line[512];
	uint32_t prev = 0;
	bool have_prev = false;
	uint64_t lines = 0, loops = 0;
	while (fgets(line, sizeof line, stdin)) {
		// "0000ABCD: mnemónico ..." ; noloop añade "   (loops for N instructions)"
		char *end;
		const unsigned long a = strtoul(line, &end, 16);
		if (end == line || *end != ':') {
			if (strstr(line, "loops for")) loops++;
			continue;
		}
		const uint32_t pc = uint32_t(a);
		lines++;
		if (pc + 4 <= g_rom.size()) pcs[pc]++;
		if (have_prev && prev + 4 <= g_rom.size()) {
			const decoded &d = dec(prev);
			const uint32_t next = prev + uint32_t(d.len);
			bool expected = pc == next && d.k != kind::jump && d.k != kind::ijump && d.k != kind::ret;
			if ((d.k == kind::branch || d.k == kind::jump || d.k == kind::call) && d.has_target && pc == d.target) expected = true;
			if (d.k == kind::branch && pc == next) expected = true;
			// noloop: el bucle que se repite se omite y la traza sigue en su cabeza; eso no es un cambio de flujo
			if (!expected && d.k != kind::ret && pc + 4 <= g_rom.size()) edges[prev].insert(pc);
		}
		prev = pc;
		have_prev = true;
	}

	FILE *o = fopen(argv[2], "w");
	if (!o) { fprintf(stderr, "no se puede escribir %s\n", argv[2]); return 1; }
	fprintf(o, "# cobertura de Last Bronx (lbcov): %llu instrucciones trazadas\n", (unsigned long long)lines);
	std::map<uint32_t, uint64_t> sorted(pcs.begin(), pcs.end());
	for (auto &[a, c] : sorted) fprintf(o, "pc %06x %llu\n", a, (unsigned long long)c);
	for (auto &[a, ts] : edges)
		for (uint32_t t : ts) fprintf(o, "edge %06x %06x\n", a, t);
	fclose(o);
	size_t ne = 0;
	for (auto &[a, ts] : edges) ne += ts.size();
	fprintf(stderr, "lbcov: %llu líneas, %zu instrucciones distintas, %zu aristas, %llu bucles plegados\n",
			(unsigned long long)lines, sorted.size(), ne, (unsigned long long)loops);
	return 0;
}

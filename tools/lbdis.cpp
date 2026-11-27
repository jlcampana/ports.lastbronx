// lbdis: desensamblador y analizador del programa i960 de Last Bronx.
//
//   lbdis <maincpu.bin> dis <dirección hex> [cuántas]
//       desensambla desde una dirección (desensamblador de MAME)
//   lbdis <maincpu.bin> tablas
//       registro de arranque, PRCB, tabla de interrupciones, de fallos y de procedimientos
//   lbdis <maincpu.bin> analiza [-p] [-b] [-c fin] [-l listado.s] [-m mapa.txt] [pistas...]
//       recorre el código desde las semillas (arranque y tablas) y las pistas (formato del
//       mapa: "entry A", "edge A B", "thunk A", "pc A N"); da estadísticas y, si se pide,
//       el listado completo por funciones y el mapa de direcciones. -p añade como semillas las
//       palabras de la ROM que apuntan a un inicio de función plausible (por debajo de -c);
//       -b barre los huecos buscando funciones a las que nada apunta (menos fiable).
//
// maincpu.bin: la región del i960 tal como la escribe tools/romset.py (palabras LE).
// El listado sale de la ROM: va a build/ y nunca se versiona.
#include "emu.h"
#include "../third_party/mame/i960/i960dis.h"
#include "../src/rec/i960_analyse.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>

using namespace i960rec;

static std::vector<uint8_t> g_rom;

static uint32_t rd(uint32_t a)
{
	uint32_t v = 0;
	if (a + 4 <= g_rom.size()) memcpy(&v, &g_rom[a], 4);
	return v;
}

static bool in_rom(uint32_t a) { return a + 4 <= g_rom.size(); }

static std::string disasm(uint32_t pc, offs_t &len)
{
	static i960_disassembler dis;
	util::disasm_interface::data_buffer buf;
	buf.rd = [](offs_t a) -> u8 { return a < g_rom.size() ? g_rom[a] : 0; };
	std::ostringstream s;
	len = dis.disassemble(s, pc, buf, buf) & util::disasm_interface::LENGTHMASK;
	return s.str();
}

// Las tablas que el i960 lee por sí mismo: de ellas salen las primeras semillas.
struct tables
{
	uint32_t sat, prcb, ip, int_tab, int_stack, fault_tab, sys_tab;
	std::vector<std::pair<int, uint32_t>> irq;      // vector -> manejador
	std::vector<std::pair<int, uint32_t>> faults;   // tipo -> manejador (llamada local)
	std::vector<std::pair<int, uint32_t>> procs;    // número -> procedimiento
};

static tables read_tables()
{
	tables t;
	t.sat = rd(0);
	t.prcb = rd(4);
	t.ip = rd(12);
	t.int_tab = rd(t.prcb + 20);
	t.int_stack = rd(t.prcb + 24);
	t.fault_tab = rd(t.prcb + 40);
	t.sys_tab = rd(t.sat + 152);
	// tabla de interrupciones: 8 palabras de pendientes + 1, después los vectores 8-255
	if (in_rom(t.int_tab))
		for (int v = 8; v < 256; v++) {
			const uint32_t h = rd(t.int_tab + 36 + (v - 8) * 4);
			if (h && in_rom(h) && !(h & 3)) t.irq.push_back({ v, h });
		}
	// tabla de fallos: 32 entradas de 8 bytes; tipo 00 en los bits bajos = llamada local
	if (in_rom(t.fault_tab))
		for (int f = 0; f < 32; f++) {
			const uint32_t h = rd(t.fault_tab + f * 8);
			if ((h & 3) == 0 && in_rom(h) && h) t.faults.push_back({ f, h });
		}
	// tabla de procedimientos de sistema (calls): entradas desde +48
	// (acaba donde empieza la siguiente tabla: en Last Bronx, la de fallos)
	uint32_t sys_end = t.sys_tab + 48 + 260 * 4;
	for (uint32_t other : { t.prcb, t.int_tab, t.fault_tab })
		if (other > t.sys_tab && other < sys_end) sys_end = other;
	if (in_rom(t.sys_tab))
		for (int n = 0; t.sys_tab + 48 + n * 4 < sys_end; n++) {
			const uint32_t h = rd(t.sys_tab + 48 + n * 4);
			if (in_rom(h & ~3u) && (h & ~3u)) t.procs.push_back({ n, h });
		}
	return t;
}

static int cmd_tablas()
{
	const tables t = read_tables();
	printf("SAT       %08x\nPRCB      %08x\nIP        %08x\n", t.sat, t.prcb, t.ip);
	printf("PRCB:");
	for (int i = 0; i < 12; i++) printf(" %08x", rd(t.prcb + i * 4));
	printf("\ninterrupciones %08x (pila %08x)\nfallos         %08x\nproc. sistema  %08x\n", t.int_tab, t.int_stack, t.fault_tab, t.sys_tab);
	std::map<uint32_t, std::vector<int>> by;
	for (auto &[v, h] : t.irq) by[h].push_back(v);
	printf("manejadores de interrupción (%zu distintos):\n", by.size());
	for (auto &[h, vs] : by) {
		printf("  %08x  vectores", h);
		if (vs.size() > 6) printf(" %d..%d (%zu)", vs.front(), vs.back(), vs.size());
		else for (int v : vs) printf(" %d", v);
		printf("\n");
	}
	printf("fallos:\n");
	for (auto &[f, h] : t.faults) printf("  tipo %2d  %08x\n", f, h);
	printf("procedimientos de sistema: %zu\n", t.procs.size());
	for (auto &[n, h] : t.procs) printf("  %3d  %08x%s\n", n, h & ~3u, (h & 2) ? " (supervisor)" : "");
	return 0;
}

static int cmd_dis(uint32_t pc, int n)
{
	for (int i = 0; i < n && in_rom(pc); i++) {
		offs_t len;
		const std::string s = disasm(pc, len);
		char extra[16] = "";
		if (len > 4) snprintf(extra, sizeof extra, "%08x", rd(pc + 4));
		printf("%08x: %08x %-9s %s\n", pc, rd(pc), extra, s.c_str());
		pc += len ? len : 4;
	}
	return 0;
}

static const char *kind_name(kind k)
{
	switch (k) {
	case kind::normal: return "normal";
	case kind::branch: return "salto condicional";
	case kind::jump: return "salto";
	case kind::ijump: return "salto indirecto";
	case kind::call: return "llamada";
	case kind::ret: return "ret";
	case kind::bad: return "no válida";
	}
	return "?";
}

// ¿Puede empezar una función en t? Lo que hay justo antes tiene que cortar el flujo (ret, b,
// bx, relleno a cero) y desde t, siguiendo sus saltos sin entrar en llamadas, todo tiene que
// ser código válido que acaba en ret/salto (hasta un límite). Así se descartan los números
// que por casualidad caen dentro del código.
static bool plausible_entry(uint32_t t, uint32_t code_end)
{
	if (t < 0x8b0 || t >= code_end || (t & 3)) return false;
	const uint32_t before = rd(t - 4);
	const uint32_t bo = before >> 24;
	const bool cut = before == 0 || before == 0x0a000000 /* ret */ || bo == 0x08 /* b */ || bo == 0x84 /* bx */;
	if (!cut) {
		// también vale tras una instrucción de 8 bytes que corte (bx con desplazamiento)
		const uint32_t b8 = rd(t - 8);
		if (!((b8 >> 24) == 0x84 && length(b8) == 8)) return false;
	}
	std::set<uint32_t> seen;
	std::vector<uint32_t> work{ t };
	bool ends = false;
	while (!work.empty()) {
		const uint32_t a = work.back();
		work.pop_back();
		if (seen.count(a)) continue;
		if (a < 0x8b0 || a >= code_end || seen.size() > 4000) return false;
		seen.insert(a);
		const decoded d = decode(a, rd);
		if (d.k == kind::bad) return false;
		if (d.op == 0) return false;   // una palabra a cero no es una instrucción útil
		switch (d.k) {
		case kind::ret: case kind::ijump: ends = true; break;
		case kind::jump: if (d.target < 0x8b0 || d.target >= code_end) return false; work.push_back(d.target); break;
		case kind::branch: if (d.target < 0x8b0 || d.target >= code_end) return false; work.push_back(d.target); work.push_back(a + d.len); break;
		case kind::call: if (d.has_target && (d.target < 0x8b0 || d.target >= code_end || (d.target & 3))) return false; work.push_back(a + d.len); break;
		default: work.push_back(a + d.len); break;
		}
	}
	return ends;
}

// Hasta dónde puede haber código (-c; por defecto toda la ROM). En Last Bronx el arranque copia
// la sección de datos inicializados desde 0xc9100 a RAM, así que el código está antes.
static uint32_t g_code_end;

// Palabras de la ROM que apuntan a un inicio de función plausible: destino -> dónde está la palabra
static std::map<uint32_t, std::vector<uint32_t>> pointer_candidates()
{
	std::map<uint32_t, std::vector<uint32_t>> out;
	for (uint32_t a = 0; a + 4 <= g_rom.size(); a += 4) {
		const uint32_t t = rd(a);
		if (plausible_entry(t, g_code_end)) out[t].push_back(a);
	}
	return out;
}

// Tablas de switch de gcc960: "ld TABLA[gI*4],gN" (MEMB modo 0xe), o "lda TABLA,gB ... ld (gB),gN",
// y luego "bx (gN)", con la tabla justo detrás. Una entrada vale mientras apunte a código válido; la tabla acaba donde
// empieza el primero de sus destinos (el código de los casos va detrás) o en una entrada mala.
struct jump_table { uint32_t bx, table; std::vector<uint32_t> targets; };

static bool find_jump_table(const program &p, uint32_t bx_addr, const decoded &bx, jump_table &jt)
{
	if ((bx.op >> 24) != 0x84 || !(bx.op & 0x1000) || ((bx.op >> 10) & 0xf) != 4) return false;   // bx (gN)
	const uint32_t reg = (bx.op >> 14) & 0x1f;
	for (uint32_t b = bx_addr - 4, n = 0; n < 6 && b < bx_addr; b -= 4, n++) {
		auto it = p.insns.find(b);
		if (it == p.insns.end()) continue;
		const decoded &ld = it->second;
		if (((ld.op >> 19) & 0x1f) != reg) continue;                    // otra instrucción que escribe gN
		if ((ld.op >> 24) != 0x90 || !(ld.op & 0x1000)) return false;
		const uint32_t mode = (ld.op >> 10) & 0xf;
		if (mode == 0xe && ((ld.op >> 7) & 7) == 2) jt.table = ld.disp;      // ld TABLA[gI*4],gN
		else if (mode == 4) {                                                // lda TABLA,gB ... ld (gB),gN
			const uint32_t base = (ld.op >> 14) & 0x1f;
			bool found = false;
			for (uint32_t c = b - 4, m = 0; m < 10 && c < b; c -= 4, m++) {
				auto ct = p.insns.find(c);
				if (ct == p.insns.end() || ((ct->second.op >> 19) & 0x1f) != base) continue;
				found = (ct->second.op >> 24) == 0x8c && static_ea(c, ct->second.op, ct->second.disp, jt.table);
				break;
			}
			if (!found) return false;
		}
		else return false;
		jt.bx = bx_addr;
		uint32_t lowest = 0xffffffff;
		for (uint32_t slot = jt.table; slot < lowest && in_rom(slot) && jt.targets.size() < 1024; slot += 4) {
			const uint32_t t = rd(slot);
			if (t < 0x8b0 || t >= g_code_end || (t & 3) || decode(t, rd).k == kind::bad) break;
			jt.targets.push_back(t);
			lowest = std::min(lowest, t);
		}
		return !jt.targets.empty();
	}
	return false;
}

static int cmd_analiza(int argc, char **argv)
{
	const char *listing = nullptr, *mapfile = nullptr;
	bool scan_ptrs = false, sweep = false;
	hints user, check;   // check (-v): cobertura con la que comparar, sin usarla como pista
	for (int i = 0; i < argc; i++) {
		if (!strcmp(argv[i], "-l") && i + 1 < argc) listing = argv[++i];
		else if (!strcmp(argv[i], "-m") && i + 1 < argc) mapfile = argv[++i];
		else if (!strcmp(argv[i], "-p")) scan_ptrs = true;
		else if (!strcmp(argv[i], "-b")) sweep = true;
		else if (!strcmp(argv[i], "-v") && i + 1 < argc) { if (!check.read(argv[++i])) { fprintf(stderr, "no se puede leer %s\n", argv[i]); return 1; } }
		else if (!strcmp(argv[i], "-c") && i + 1 < argc) g_code_end = uint32_t(strtoul(argv[++i], nullptr, 16));
		else if (!user.read(argv[i])) { fprintf(stderr, "no se puede leer %s\n", argv[i]); return 1; }
	}
	const tables t = read_tables();
	std::set<uint32_t> base;   // semillas seguras: tablas del procesador y reinicios IAC
	for (auto &[v, a] : t.irq) base.insert(a);
	for (auto &[f, a] : t.faults) base.insert(a);
	for (auto &[n, a] : t.procs) base.insert(a & ~3u);

	std::map<uint32_t, std::vector<uint32_t>> ptrs;
	if (scan_ptrs) ptrs = pointer_candidates();

	std::map<uint32_t, jump_table> jts;   // bx -> tabla
	std::set<uint32_t> slots;             // palabras que son entradas de una tabla de saltos
	std::set<uint32_t> swept;             // funciones halladas por el barrido
	bool swept_now = false;

	// Hasta un punto fijo: cada vuelta puede destapar reinicios IAC, tablas de saltos y, al
	// final, funciones del barrido; los punteros que solo están dentro de tablas de saltos no
	// son funciones sino casos de un switch.
	program p;
	hints h;
	for (;;) {
		h = user;
		h.entries.insert(base.begin(), base.end());
		size_t from_ptrs = 0;
		for (auto &[tgt, srcs] : ptrs)
			if (std::any_of(srcs.begin(), srcs.end(), [&](uint32_t s) { return !slots.count(s); })) { h.entries.insert(tgt); from_ptrs++; }
		h.entries.insert(swept.begin(), swept.end());
		for (auto &[a, jt] : jts) h.edges[a].insert(jt.targets.begin(), jt.targets.end());

		p = analyse(rd, uint32_t(g_rom.size()), h);
		bool changed = false;

		// IAC de reinicio: synmovq de un bloque {0x93xxxxxx, SAT, PRCB, IP} a 0xff000010. El
		// arranque copia el PRCB a RAM y reinicia así el procesador en la IP del juego. La
		// dirección del bloque está en el lda que carga el registro fuente justo antes.
		for (auto &[a, d] : p.insns) {
			if ((d.op >> 24) != 0x60 || ((d.op >> 7) & 0xf) != 2) continue;   // synmovq
			const uint32_t src = (d.op >> 14) & 0x1f;
			for (uint32_t b = a - 4; b + 16 > a && b < a; b -= 4) {
				auto it = p.insns.find(b);
				if (it == p.insns.end() || (it->second.op >> 24) != 0x8c || ((it->second.op >> 19) & 0x1f) != src) continue;
				uint32_t blk;
				if (static_ea(b, it->second.op, it->second.disp, blk) && in_rom(blk + 12) && (rd(blk) >> 24) == 0x93 && !base.count(rd(blk + 12))) {
					printf("IAC de reinicio en %08x: bloque %08x -> SAT %08x PRCB %08x IP %08x\n", a, blk, rd(blk + 4), rd(blk + 8), rd(blk + 12));
					base.insert(rd(blk + 12));
					changed = true;
				}
				break;
			}
		}
		for (auto &[a, d] : p.insns) {
			if (d.k != kind::ijump || jts.count(a)) continue;
			jump_table jt;
			if (!find_jump_table(p, a, d, jt)) continue;
			for (size_t i = 0; i < jt.targets.size(); i++) slots.insert(jt.table + uint32_t(i) * 4);
			jts[a] = std::move(jt);
			changed = true;
		}
		if (changed) { swept_now = false; continue; }

		// barrido lineal (-b), una vez que lo demás está quieto: en los huecos, tras un corte de
		// flujo, lo que empiece una función válida (y no sea una tabla de saltos)
		if (sweep && !swept_now) {
			swept_now = true;
			const size_t before = swept.size();
			for (uint32_t a = 0x8b0; a < g_code_end; a += 4) {
				if (p.insns.count(a) || p.insns.count(a - 4) || h.entries.count(a) || slots.count(a)) continue;
				if (plausible_entry(a, g_code_end)) swept.insert(a);
			}
			if (swept.size() != before) continue;
		}
		if (scan_ptrs) printf("punteros a código en la ROM: %zu funciones (de %zu candidatos; el resto son casos de switch)\n", from_ptrs, ptrs.size());
		break;
	}
	size_t jt_targets = 0;
	for (auto &[a, jt] : jts) jt_targets += jt.targets.size();
	printf("tablas de saltos (switch): %zu, con %zu entradas\n", jts.size(), jt_targets);
	if (sweep) printf("barrido lineal: %zu funciones nuevas en los huecos\n", swept.size());

	std::map<kind, size_t> kinds;
	size_t bytes = 0, ind_jumps = 0, ind_calls = 0;
	for (auto &[a, d] : p.insns) {
		kinds[d.k]++;
		if (d.k != kind::bad) bytes += d.len;
		if (d.k == kind::ijump) ind_jumps++;
		if (d.k == kind::call && !d.has_target && (d.op >> 24) != 0x66) ind_calls++;
	}
	printf("semillas: IP %08x, %zu manejadores de interrupción, %zu de fallos, %zu procedimientos de sistema, %zu pistas\n",
		   t.ip, t.irq.size(), t.faults.size(), t.procs.size(), h.entries.size());
	printf("%zu funciones, %zu instrucciones (%zu bytes de código, %.1f%% de la ROM)\n",
		   p.functions.size(), p.insns.size(), bytes, 100.0 * double(bytes) / double(g_rom.size()));
	for (auto &[k, n] : kinds) printf("  %-18s %zu\n", kind_name(k), n);
	// retornos de procedimiento hoja: "bx (gN)" donde gN es una copia de g14 (bal deja ahí la
	// vuelta; gcc960 hace "mov g14,gN; mov 0,g14" al entrar)
	size_t leaf_rets = 0;
	std::vector<uint32_t> unknown_ij;
	for (auto &[a, d] : p.insns) {
		if (d.k != kind::ijump || p.hinted.count(a)) continue;
		bool leaf = false;
		if ((d.op >> 24) == 0x84 && (d.op & 0x1000) && ((d.op >> 10) & 0xf) == 4) {
			const uint32_t reg = (d.op >> 14) & 0x1f;
			const int fn = p.owner_of(a);
			if (fn >= 0)
				for (uint32_t x : p.functions[size_t(fn)].body) {
					const uint32_t op = p.insns.at(x).op;
					if ((op >> 24) == 0x5c && ((op >> 7) & 0xf) == 0xc && !(op & 0x800) && (op & 0x1f) == 30 && ((op >> 19) & 0x1f) == reg) { leaf = true; break; }
				}
		}
		if (leaf) leaf_rets++;
		else unknown_ij.push_back(a);
	}
	printf("saltos indirectos: %zu switch resueltos, %zu retornos de hoja (bx a la copia de g14), %zu desconocidos\n",
		   p.hinted.size(), leaf_rets, unknown_ij.size());
	for (size_t i = 0; i < unknown_ij.size() && i < 12; i++) printf("  desconocido: %08x\n", unknown_ij[i]);
	printf("llamadas indirectas (callx/balx por registro): %zu\n", ind_calls);
	printf("bucles de espera: %zu\n", p.spins.size());

	if (!check.covered.empty()) {
		// ¿Está en el programa todo lo que se vio ejecutarse?
		uint64_t ran = 0, in = 0;
		std::map<uint32_t, uint64_t> missing;
		for (auto &[a, c] : check.covered) {
			ran += c;
			auto it = p.insns.find(a);
			if (it != p.insns.end() && it->second.k != kind::bad) in += c;
			else missing[a] = c;
		}
		printf("verificación: %zu instrucciones distintas ejecutadas, %zu fuera del programa hallado (%.4f%% de las ejecuciones dentro)\n",
			   check.covered.size(), missing.size(), ran ? 100.0 * double(in) / double(ran) : 0.0);
		size_t shown = 0;
		uint32_t last = 0;
		for (auto &[a, c] : missing) {
			if (shown < 25 && (a > last + 64 || !last)) { printf("  falta %08x (ejecutada %llu veces)\n", a, (unsigned long long)c); shown++; }
			last = a;
		}
		size_t bad_edges = 0;
		for (auto &[a, ts] : check.edges) {
			auto it = p.insns.find(a);
			if (it == p.insns.end()) continue;
			const decoded &d = it->second;
			if (d.k == kind::ijump && p.hinted.count(a))
				for (uint32_t t : ts)
					if (std::find(p.hinted.at(a).begin(), p.hinted.at(a).end(), t) == p.hinted.at(a).end()) { printf("  switch %08x fue a %08x, fuera de su tabla\n", a, t); bad_edges++; }
		}
		printf("aristas de switch que no casan con la tabla: %zu\n", bad_edges);
	}

	if (listing) {
		FILE *f = fopen(listing, "w");
		if (!f) { fprintf(stderr, "no se puede escribir %s\n", listing); return 1; }
		std::set<uint32_t> entries;
		for (const function &fn : p.functions) entries.insert(fn.entry);
		std::set<uint32_t> targets;
		for (auto &[a, d] : p.insns) if (d.has_target) targets.insert(d.target);
		uint32_t prev_end = 0;
		for (auto &[a, d] : p.insns) {
			if (a > prev_end && prev_end) fprintf(f, "\n\t; --- %u bytes sin código conocido (%08x-%08x) ---\n", a - prev_end, prev_end, a - 1);
			if (entries.count(a)) fprintf(f, "\nfn_%06x:\n", a);
			else if (targets.count(a)) fprintf(f, "l_%06x:\n", a);
			offs_t len;
			const std::string s = d.k == kind::bad ? ".word" : disasm(a, len);
			fprintf(f, "\t%08x: %08x %s%s\n", a, d.op, s.c_str(), d.k == kind::bad ? "  ; no válida" : "");
			prev_end = a + uint32_t(d.len);
		}
		fclose(f);
		printf("listado: %s\n", listing);
	}
	if (mapfile) {
		write_map(p, h, mapfile);
		printf("mapa: %s\n", mapfile);
	}
	return 0;
}

int main(int argc, char **argv)
{
	if (argc < 3) {
		fprintf(stderr, "uso: lbdis <maincpu.bin> dis <dir> [n] | tablas | analiza [-p] [-b] [-c fin_código] [-l listado] [-m mapa] [pistas...]\n");
		return 2;
	}
	FILE *f = fopen(argv[1], "rb");
	if (f) { fseek(f, 0, SEEK_END); g_code_end = uint32_t(ftell(f)); rewind(f); }
	if (!f) { fprintf(stderr, "no se puede abrir %s\n", argv[1]); return 1; }
	uint8_t buf[65536];
	size_t n;
	while ((n = fread(buf, 1, sizeof buf, f)) > 0) g_rom.insert(g_rom.end(), buf, buf + n);
	fclose(f);

	const std::string cmd = argv[2];
	if (cmd == "dis" && argc >= 4) return cmd_dis(uint32_t(strtoul(argv[3], nullptr, 16)), argc > 4 ? atoi(argv[4]) : 32);
	if (cmd == "tablas") return cmd_tablas();
	if (cmd == "analiza") return cmd_analiza(argc - 3, argv + 3);
	fprintf(stderr, "orden desconocida: %s\n", argv[2]);
	return 2;
}

#include "romset.h"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <zlib.h>

namespace romset {

namespace {

// ---- a minimal zip reader: the central directory, stored and deflated entries ----

struct entry { std::string name; uint32_t crc = 0, csize = 0, usize = 0, local = 0; uint16_t method = 0; };

uint16_t le16(const uint8_t *p) { return uint16_t(p[0] | p[1] << 8); }
uint32_t le32(const uint8_t *p) { return uint32_t(p[0] | p[1] << 8 | p[2] << 16 | uint32_t(p[3]) << 24); }

struct zip
{
	std::vector<uint8_t> data;
	std::vector<entry> entries;

	bool open(const std::string &path)
	{
		// vf2.zip is about 20 MB: anything over 256 MB isn't the set, and isn't read
		std::error_code ec;
		const uintmax_t size = std::filesystem::file_size(path, ec);
		if (ec || size < 22 || size > (256u << 20)) return false;
		FILE *f = fopen(path.c_str(), "rb");
		if (!f) return false;
		const long n = long(size);
		data.resize(size_t(n));
		const bool got = fread(data.data(), 1, data.size(), f) == data.size();
		fclose(f);
		if (!got) return false;
		// the end of central directory record, within the last 64 KB
		long eocd = -1;
		for (long i = n - 22; i >= 0 && i >= n - 22 - 65535; i--)
			if (le32(&data[i]) == 0x06054b50) { eocd = i; break; }
		if (eocd < 0) return false;
		const uint16_t count = le16(&data[eocd + 10]);
		size_t at = le32(&data[eocd + 16]);
		for (int k = 0; k < count; k++) {
			if (at + 46 > data.size() || le32(&data[at]) != 0x02014b50) return false;
			entry e;
			e.method = le16(&data[at + 10]);
			e.crc = le32(&data[at + 16]);
			e.csize = le32(&data[at + 20]);
			e.usize = le32(&data[at + 24]);
			const uint16_t nlen = le16(&data[at + 28]), xlen = le16(&data[at + 30]), clen = le16(&data[at + 32]);
			e.local = le32(&data[at + 42]);
			if (at + 46 + nlen > data.size()) return false;
			e.name.assign(reinterpret_cast<const char *>(&data[at + 46]), nlen);
			const size_t slash = e.name.find_last_of('/');
			if (slash != std::string::npos) e.name = e.name.substr(slash + 1);
			entries.push_back(e);
			at += 46 + nlen + xlen + clen;
		}
		return true;
	}

	bool read(const entry &e, std::vector<uint8_t> &out) const
	{
		const size_t local = e.local;
		if (local + 30 > data.size() || le32(&data[local]) != 0x04034b50) return false;
		const size_t start = local + 30 + le16(&data[local + 26]) + le16(&data[local + 28]);
		if (start + size_t(e.csize) > data.size() || e.usize > (64u << 20)) return false;
		out.resize(e.usize);
		if (e.method == 0) {
			if (e.csize != e.usize) return false;
			memcpy(out.data(), &data[start], e.usize);
		} else if (e.method == 8) {
			z_stream z{};
			if (inflateInit2(&z, -MAX_WBITS) != Z_OK) return false;
			z.next_in = const_cast<Bytef *>(&data[start]);
			z.avail_in = e.csize;
			z.next_out = out.data();
			z.avail_out = e.usize;
			const int r = inflate(&z, Z_FINISH);
			inflateEnd(&z);
			if (r != Z_STREAM_END || z.total_out != e.usize) return false;
		} else {
			return false;
		}
		return uint32_t(crc32(0, out.data(), uInt(out.size()))) == e.crc;
	}
};

// ---- el set, como ROM_START( lastbrnx ) de MAME (Model 2B CRX; sin MODEL2_CPU_BOARD) ----

struct region_def { const char *name; size_t size; uint8_t fill; };
const region_def REGIONS[N_REGIONS] = {
	{ "maincpu", 0x200000, 0 }, { "main_data", 0x2000000, 0 }, { "copro_data", 0x800000, 0 },
	{ "polygons", 0x800000, 0 }, { "textures", 0x800000, 0xff }, { "audiocpu", 0x80000, 0 },
	{ "samples", 0x800000, 0 }, { "copro_tgp_tables", 0x40000, 0 }, { "other_data", 0x80000, 0 },
	{ "video_unk", 0x200000, 0 },
};
// ROM_LOAD32_WORD (16-bit halves of 32-bit words), ROM_LOAD16_WORD_SWAP, ROM_LOAD32_BYTE
enum kind { WORD32, WORDSWAP, BYTE32 };
struct rom { const char *name; uint32_t crc; region_id region; uint32_t offset; kind k; };
// Las tres versiones del programa (Export, la base; USA; Japón), sobre los mismos datos
const rom PROGRAMS[3][2] = {
	{ { "epr-19061a.15", 0xc0aebab2, MAINCPU, 0x000000, WORD32 }, { "epr-19062a.16", 0xcdf597e8, MAINCPU, 0x000002, WORD32 } },
	{ { "epr-19059a.15", 0x25478257, MAINCPU, 0x000000, WORD32 }, { "epr-19060a.16", 0xc48906b2, MAINCPU, 0x000002, WORD32 } },
	{ { "epr-19046a.15", 0x75be7b7a, MAINCPU, 0x000000, WORD32 }, { "epr-19047a.16", 0x1f5541e2, MAINCPU, 0x000002, WORD32 } },
};
const char *const PROGRAM_NAMES[3] = { "Export", "USA", "Japón" };
const rom ROMS[] = {
	{ "mpr-19050.11", 0xe6af2b61, MAIN_DATA, 0x000000, WORD32 },
	{ "mpr-19051.12", 0x14b88961, MAIN_DATA, 0x000002, WORD32 },
	{ "mpr-19048.9", 0x02180215, MAIN_DATA, 0x800000, WORD32 },
	{ "mpr-19049.10", 0xdb7eecd6, MAIN_DATA, 0x800002, WORD32 },
	{ "mpr-19052.17", 0xd7f27216, POLYGONS, 0x000000, WORD32 },
	{ "mpr-19053.21", 0x1f328465, POLYGONS, 0x000002, WORD32 },
	{ "mpr-19055.27", 0x85a57d49, TEXTURES, 0x000000, WORD32 },
	{ "mpr-19054.25", 0x05366277, TEXTURES, 0x000002, WORD32 },
	{ "mpr-19056.31", 0x22a22918, AUDIOCPU, 0x000000, WORDSWAP },
	{ "mpr-19057.32", 0x64809438, SAMPLES, 0x000000, WORDSWAP },
	{ "mpr-19058.34", 0xe237c11c, SAMPLES, 0x400000, WORDSWAP },
};

void place(std::vector<uint8_t> &r, const rom &ro, const std::vector<uint8_t> &d)
{
	const size_t off = ro.offset;
	switch (ro.k) {
	case WORD32:
		for (size_t i = 0; i + 1 < d.size() && off + 2 * i + 1 < r.size(); i += 2) { r[off + 2 * i] = d[i]; r[off + 2 * i + 1] = d[i + 1]; }
		break;
	case WORDSWAP:
		for (size_t i = 0; i + 1 < d.size() && off + i + 1 < r.size(); i += 2) { r[off + i] = d[i + 1]; r[off + i + 1] = d[i]; }
		break;
	case BYTE32:
		for (size_t i = 0; i < d.size() && off + 4 * i < r.size(); i++) r[off + 4 * i] = d[i];
		break;
	}
}

} // namespace

const char *region_name(int r) { return r >= 0 && r < N_REGIONS ? REGIONS[r].name : "?"; }

result load(const std::string &path)
{
	result res;
	zip z;
	if (!z.open(path)) { res.error = "No se puede leer " + path + " como zip."; return res; }
	for (int r = 0; r < N_REGIONS; r++) res.regions[r].assign(REGIONS[r].size, REGIONS[r].fill);
	int bad = 0;
	std::vector<uint8_t> d;
	// Por CRC primero (con cualquier nombre); si no está, se informa de un archivo del mismo nombre con otro contenido
	auto find = [&](const rom &ro, rom_status &st) -> const entry * {
		const entry *e = nullptr;
		for (const entry &x : z.entries) if (x.crc == ro.crc && x.name == ro.name) { e = &x; break; }
		if (!e) for (const entry &x : z.entries) if (x.crc == ro.crc) { e = &x; break; }
		if (!e) {
			st.state = rom_status::MISSING;
			for (const entry &x : z.entries) if (x.name == ro.name) st.state = rom_status::WRONG;
		}
		return e;
	};
	auto load_rom = [&](const rom &ro) {
		rom_status st{ ro.name, ro.crc, ro.region, ro.offset, rom_status::OK };
		const entry *e = find(ro, st);
		if (e && !z.read(*e, d)) st.state = rom_status::DAMAGED;
		else if (e) place(res.regions[ro.region], ro, d);
		if (st.state != rom_status::OK) {
			if (!bad++) res.error = "No es un set completo de Last Bronx (el \"lastbrnx\" de MAME). Falta o está mal:";
			res.error += std::string(" ") + ro.name;
		}
		res.roms.push_back(st);
	};
	// El programa: la primera versión que esté entera en el zip (Export si no hay ninguna)
	int version = 0;
	for (int v = 0; v < 3; v++) {
		rom_status st{};
		if (find(PROGRAMS[v][0], st) && find(PROGRAMS[v][1], st)) { version = v; break; }
	}
	res.version = PROGRAM_NAMES[version];
	for (const rom &ro : PROGRAMS[version]) load_rom(ro);
	for (const rom &ro : ROMS) load_rom(ro);
	res.ok = bad == 0;
	return res;
}

} // namespace romset

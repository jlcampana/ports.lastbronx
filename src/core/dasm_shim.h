// Del proyecto vf2-recomp (MIT, mr-finster): ver third_party/README.md.
// MAME's disassembler interface, reduced to what the ported disassemblers use.
#pragma once
#include "mame_shim.h"

namespace util {
class disasm_interface
{
public:
	virtual ~disasm_interface() = default;
	enum : u32 {
		FLAGS_MASK = 0xf0000000, LENGTHMASK = 0x0000ffff,
		STEP_OUT = 0x80000000, STEP_OVER = 0x40000000, STEP_COND = 0x20000000,
		SUPPORTED = 0x10000000,
	};
	// Reads the code being disassembled: little-endian, byte-addressed.
	class data_buffer
	{
	public:
		std::function<u8(offs_t)> rd;
		u8 r8(offs_t a) const { return rd(a); }
		u16 r16(offs_t a) const { return rd(a) | (rd(a + 1) << 8); }
		u32 r32(offs_t a) const { return r16(a) | (u32(r16(a + 2)) << 16); }
		// Last Bronx: el desensamblador del SHARC lee instrucciones de 48 bits por dirección de palabra
		std::function<u64(offs_t)> rd64;
		u64 r64(offs_t a) const { return rd64 ? rd64(a) : (r32(a) | (u64(r32(a + 4)) << 32)); }
	};
	// (Last Bronx: el del SHARC lo usa) instrucciones extra tras un salto con retardo
	static constexpr u32 step_over_extra(u32 n) { return n << 24; }
	static constexpr u32 step_out_extra(u32 n) { return n << 24; }
	virtual u32 opcode_alignment() const = 0;
	virtual offs_t disassemble(std::ostream &stream, offs_t pc, const data_buffer &opcodes, const data_buffer &params) = 0;
};
}

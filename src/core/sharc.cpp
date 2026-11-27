// license:BSD-3-Clause
// copyright-holders:Ville Linde
// ADSP-21062 SHARC: el intérprete de MAME (src/devices/cpu/sharc/sharc.cpp) sin el framework de
// dispositivos ni el DRC. Last Bronx: ver sharc.h para lo que cambia. Las funciones copiadas lo
// están tal cual salvo lo indicado con "Last Bronx:".
#include "sharc.h"
#include "emu.h"
#include "../../third_party/mame/sharc/sharcinternal.ipp"

#include "../../third_party/mame/sharc/sharc_dasm.h"

#include <algorithm>
#include <cstdio>
#include <sstream>

std::string adsp21062_device::disassemble_one(uint32_t pc, uint64_t opcode)
{
	std::ostringstream buffer;
	sharc_disassembler().disassemble_one(buffer, pc, opcode);
	return buffer.str();
}

const attotime attotime::never{ -1 };

adsp21062_device::adsp21062_device(sharc_bus &bus)
	: m_boot_mode(BOOT_MODE_HOST)
	, m_flag_pending_val{ 0, 0, 0, 0 }
	, m_write_stalled_pending_val{ false }
	, m_flag_pending{ false, false, false, false }
	, m_write_stalled_pending(false)
	, m_input_update_pending(false)
	, m_bus(&bus)
	, m_spin_skip(getenv("LB_SHARC_NOSKIP") == nullptr)
{
	for (auto &b : m_blocks) b.assign(BLOCK_WORDS, 0);
}

adsp21062_device::~adsp21062_device()
{
}

uint32_t adsp21062_device::pc() const { return m_core->pc; }
uint64_t adsp21062_device::pm_peek(uint32_t a) { return pm_read48(a); }
int adsp21062_device::cycles_used() const { return m_cycles_running - m_core->icount; }
void adsp21062_device::eat_cycles(int c) { m_core->icount -= c; }

void adsp21062_device::CHANGE_PC(uint32_t newpc)
{
	m_core->pc = newpc;
	m_core->daddr = newpc;
	m_core->faddr = newpc+1;
	m_core->nfaddr = newpc+2;
}

void adsp21062_device::CHANGE_PC_DELAYED(uint32_t newpc)
{
	m_core->nfaddr = newpc;

	m_core->delay_slot1 = m_core->pc;
	m_core->delay_slot2 = m_core->daddr;
}

void adsp21062_device::sharc_iop_delayed_write_callback(int param)
{
	switch (m_core->iop_delayed_reg)
	{
		case 0x1c:
		{
			if (m_core->iop_delayed_data & 0x1)
			{
				sharc_dma_exec(6);
			}
			break;
		}

		case 0x1d:
		{
			if (m_core->iop_delayed_data & 0x1)
			{
				sharc_dma_exec(7);
			}
			break;
		}

		default:
			throw emu_fatalerror("SHARC: sharc_iop_delayed_write: unknown IOP register %02X\n", m_core->iop_delayed_reg);
	}

	m_core->delayed_iop_timer->adjust(attotime::never, 0);
}

void adsp21062_device::sharc_iop_delayed_w(uint32_t reg, uint32_t data, int cycles)
{
	m_core->iop_delayed_reg = reg;
	m_core->iop_delayed_data = data;

	m_core->delayed_iop_timer->adjust(cycles_to_attotime(cycles), 0);
}

// 0 012 0h 0l 1h
// 1 453 2h 2l 1l
// 2 678 3h 3l 4h
// 3 ab9 5h 5l 4l
// 4 cde 6h 6l 7h

template <unsigned N>
uint64_t adsp21062_device::pm_r(offs_t offset)
{
	offs_t slot = offset >> 12;
	offs_t base = (offset & 0xfff) + (slot >> 1) * (3<<12);
	if (slot & 1)
		return (uint64_t(m_blocks[N][base + 0x2000]) << 16) | (m_blocks[N][base + 0x1000] & 0xffff);
	else
		return (uint64_t(m_blocks[N][base         ]) << 16) | (m_blocks[N][base + 0x1000] >> 16);
}

template <unsigned N>
void adsp21062_device::pm_w(offs_t offset, uint64_t data, uint64_t mem_mask)
{
	offs_t slot = offset >> 12;
	offs_t base = (offset & 0xfff) + (slot >> 1) * (3<<12);
	if (slot & 1)
	{
		if (ACCESSING_BITS_0_15)
			m_blocks[N][base + 0x1000] = (m_blocks[N][base + 0x1000] & 0xffff0000) | (data & 0xffff);
		m_blocks[N][base + 0x2000] = (m_blocks[N][base + 0x2000] & ~(mem_mask >> 16)) | ((data & mem_mask) >> 16);
	}
	else
	{
		m_blocks[N][base + 0x0000] = (m_blocks[N][base + 0x0000] & ~(mem_mask >> 16)) | ((data & mem_mask) >> 16);
		if (ACCESSING_BITS_0_15)
			m_blocks[N][base + 0x1000] = (m_blocks[N][base + 0x1000] & 0xffff) | ((data & 0xffff) << 16);
	}
}

template <unsigned N>
uint32_t adsp21062_device::dm_short_r(offs_t offset)
{
	return util::little_endian_cast<uint16_t const>(&m_blocks[N][0])[offset];
}

template <unsigned N>
uint32_t adsp21062_device::dm_short_se_r(offs_t offset)
{
	return uint32_t(int32_t(util::little_endian_cast<int16_t const>(&m_blocks[N][0])[offset]));
}

template <unsigned N>
void adsp21062_device::dm_short_w(offs_t offset, uint32_t data)
{
	util::little_endian_cast<uint16_t>(&m_blocks[N][0])[offset] = uint16_t(data);
}

uint32_t adsp21062_device::iop_r(offs_t offset)
{
	switch (offset)
	{
		case 0x00: return 0;    // System configuration

		case 0x37:      // DMA status
		{
			return m_core->dma_status;
		}
		default:
					throw emu_fatalerror("sharc_iop_r: Unimplemented IOP reg %02X at %08X\n", offset, m_core->pc);

		return 0;
	}
}

void adsp21062_device::iop_w(offs_t offset, uint32_t data)
{
	switch (offset)
	{
		case 0x00: m_core->syscon = data; break;
		case 0x02: break;       // External Memory Wait State Configuration
		case 0x04: // External port DMA buffer 0
		{
			external_dma_write(m_core->extdma_shift, data);
			m_core->extdma_shift++;
			if (m_core->extdma_shift == 3)
				m_core->extdma_shift = 0;
			break;
		}

		case 0x08: break;       // Message Register 0
		case 0x09: break;       // Message Register 1
		case 0x0a: break;       // Message Register 2
		case 0x0b: break;       // Message Register 3
		case 0x0c: break;       // Message Register 4
		case 0x0d: break;       // Message Register 5
		case 0x0e: break;       // Message Register 6
		case 0x0f: break;       // Message Register 7

		case 0x14: // reserved??? written by Last Bronx
		case 0x17: break;

		// DMA 6
		case 0x1c:
		{
			m_core->dma[6].control = data;
			if (data & 0x1)
			{
				sharc_iop_delayed_w(0x1c, data, 1);
			}
			break;
		}

		case 0x20: break;

		case 0x40: m_core->dma[6].int_index = data; return;
		case 0x41: m_core->dma[6].int_modifier = data; return;
		case 0x42: m_core->dma[6].int_count = data; return;
		case 0x43: m_core->dma[6].chain_ptr = data; return;
		case 0x44: m_core->dma[6].gen_purpose = data; return;
		case 0x45: m_core->dma[6].ext_index = data; return;
		case 0x46: m_core->dma[6].ext_modifier = data; return;
		case 0x47: m_core->dma[6].ext_count = data; return;

		// DMA 7
		case 0x1d:
		{
			m_core->dma[7].control = data;
			if (data & 0x1)
			{
				sharc_iop_delayed_w(0x1d, data, 30);
			}
			break;
		}

		case 0x48: m_core->dma[7].int_index = data; return;
		case 0x49: m_core->dma[7].int_modifier = data; return;
		case 0x4a: m_core->dma[7].int_count = data; return;
		case 0x4b: m_core->dma[7].chain_ptr = data; return;
		case 0x4c: m_core->dma[7].gen_purpose = data; return;
		case 0x4d: m_core->dma[7].ext_index = data; return;
		case 0x4e: m_core->dma[7].ext_modifier = data; return;
		case 0x4f: m_core->dma[7].ext_count = data; return;

		default:
			throw emu_fatalerror("sharc_iop_w: Unimplemented IOP reg %02X, %08X at %08X\n", offset, data, m_core->pc);
	}
}


// Last Bronx: los espacios de memoria del SHARC (MAME: pgm_2m, data_2m y el mapa externo de la placa)
uint64_t adsp21062_device::program_space::read_qword(offs_t a)
{
	// pgm_2m: 0x20000-0x24fff bloque 0; sus espejos (0x18000) el bloque 1
	if (a >= 0x20000 && a < 0x40000 && (a & 0x7fff) < 0x5000) {
		const offs_t o = a & 0x7fff;
		return (a & 0x18000) ? d.pm_r<1>(o) : d.pm_r<0>(o);
	}
	return 0;
}

void adsp21062_device::program_space::write_qword(offs_t a, uint64_t v, uint64_t mask)
{
	if (a >= 0x20000 && a < 0x40000 && (a & 0x7fff) < 0x5000) {
		const offs_t o = a & 0x7fff;
		if (a & 0x18000) d.pm_w<1>(o, v, mask); else d.pm_w<0>(o, v, mask);
	}
}

uint32_t adsp21062_device::data_space::read_dword(offs_t a)
{
	// data_2m
	if (a < 0x100) return d.iop_r(a);
	if (a >= 0x20000 && a < 0x40000) return d.m_blocks[(a & 0x18000) ? 1 : 0][a & 0x7fff];
	if (a >= 0x40000 && a < 0x80000) {
		const offs_t o = a & 0xffff;
		const int n = (a & 0x30000) ? 1 : 0;
		if (d.m_dm_short_view.se) return n ? d.dm_short_se_r<1>(o) : d.dm_short_se_r<0>(o);
		return n ? d.dm_short_r<1>(o) : d.dm_short_r<0>(o);
	}
	if (a >= 0x400000) return d.m_bus->dm_ext_r(a);
	return 0;
}

void adsp21062_device::data_space::write_dword(offs_t a, uint32_t v)
{
	if (a < 0x100) { d.iop_w(a, v); return; }
	if (a >= 0x20000 && a < 0x40000) { d.m_blocks[(a & 0x18000) ? 1 : 0][a & 0x7fff] = v; return; }
	if (a >= 0x40000 && a < 0x80000) {
		const offs_t o = a & 0xffff;
		if (a & 0x30000) d.dm_short_w<1>(o, v); else d.dm_short_w<0>(o, v);
		return;
	}
	if (a >= 0x400000) d.m_bus->dm_ext_w(a, v);
}

#include "../../third_party/mame/sharc/sharcdma.hxx"
#include "../../third_party/mame/sharc/sharcops.hxx"

void adsp21062_device::build_opcode_table()
{
	for (int i = 0; i < std::size(m_sharc_op); i++)
	{
		m_sharc_op[i] = &adsp21062_device::sharcop_unimplemented;

		const uint16_t op = i << 7;

		int j = 0;
		while (j < s_num_ops)
		{
			auto &opcode = s_sharc_opcode_table[j++];
			if ((opcode.op_mask & op) == opcode.op_bits)
			{
				m_sharc_op[i] = opcode.handler;
				break;
			}
		}
		while (j < s_num_ops)
		{
			auto &opcode = s_sharc_opcode_table[j++];
			if ((opcode.op_mask & op) == opcode.op_bits)
			{
				throw emu_fatalerror("build_opcode_table: table already filled! (i=%04X, j=%d)\n", i, j);
			}
		}
	}
}

void adsp21062_device::external_iop_write(offs_t address, uint32_t data)
{
	// host packing mode used to determine width of external host bus width (16/32)
	// if writing to external port DMA buffer, just write the data directly;
	// external_dma_write() handles packed data
	if (m_core->syscon & 0x10 && address != 0x04)
	{
		if ((m_core->iop_write_num++ & 1) == 0)
		{
			m_core->iop_data = data & 0xffff;
			return;
		}
		else
		{
			m_core->iop_data |= (data & 0xffff) << 16;
		}
	}
	else
	{
		m_core->iop_data = data;
	}

	if (address == 0x1c)
	{
		m_core->dma[6].control = m_core->iop_data;
	}
	else
	{
		LOG("SHARC IOP write %08X, %08X\n", address, m_core->iop_data);
		m_data.write_dword(address, m_core->iop_data);
	}
}

void adsp21062_device::external_dma_write(offs_t address, uint64_t data)
{
	/*
	All addresses in the 17-bit index registers are offset by 0x0002 0000, the
	first internal RAM location, before they are used by the DMA controller.
	*/

	offs_t const index = (m_core->dma[6].int_index & 0x1ffff) | 0x20000;
	unsigned const mswf = BIT(m_core->dma[6].control, 8);
	unsigned const pmode = BIT(m_core->dma[6].control, 6, 2);
	unsigned const dtype = BIT(m_core->dma[6].control, 5);
	switch (pmode)
	{
		case 0:         // no packing
		{
			if (dtype)
				pm_write32(index, data);
			else
				dm_write32(index, data);

			m_core->dma[6].int_index += m_core->dma[6].int_modifier;
			break;
		}
		case 2:         // 16/48 packing
		{
			// FIXME: honour DTYPE
			unsigned const word = address % 3;
			unsigned const shift = (mswf ? (2 - word) : word) * 16;

			uint64_t r = pm_read48(index);
			r &= ~(uint64_t(0xffff) << shift);
			r |= (data & 0xffff) << shift;

			pm_write48(index, r);

			if (word == 2)
			{
				m_core->dma[6].int_index += m_core->dma[6].int_modifier;
			}
			break;
		}
		default:
		{
			throw emu_fatalerror("sharc_external_dma_write: unimplemented packing mode %d\n", pmode);
		}
	}
}

void adsp21062_device::start()
{
	// Last Bronx: device_start sin el DRC ni el registro de estado/guardado
	m_heap_core = std::make_unique<sharc_internal_state>();
	m_core = m_heap_core.get();
	memset(m_core, 0, sizeof(sharc_internal_state));

	build_opcode_table();

	m_core->delayed_iop_timer = new emu_timer(m_bus, 0);

	for (int i = 0; i < int(std::size(m_core->dma_op)); i++)
	{
		auto &elem = m_core->dma_op[i];
		elem.src = 0;
		elem.dst = 0;
		elem.chain_ptr = 0;
		elem.src_modifier = 0;
		elem.dst_modifier = 0;
		elem.src_count = 0;
		elem.dst_count = 0;
		elem.pmode = 0;
		elem.chained_direction = 0;
		elem.active = false;
		elem.timer = new emu_timer(m_bus, 1 + i);
	}

	for (int i=0; i < 16; i++)
	{
		m_core->r[i].r = 0;
		m_core->reg_alt[i].r = 0;
	}
	m_core->mrf = 0;
	m_core->mrb = 0;
	std::fill(std::begin(m_core->pcstack), std::end(m_core->pcstack), 0);
	std::fill(std::begin(m_core->lcstack), std::end(m_core->lcstack), 0);
	std::fill(std::begin(m_core->lastack), std::end(m_core->lastack), 0);
	m_core->pcstk = 0;
	m_core->laddr.addr = m_core->laddr.code = m_core->laddr.loop_type = 0;
	m_core->curlcntr = 0;
	m_core->lcntr = 0;
	for (int i=0; i < 8; i++)
	{
		m_core->dag1.i[i] = m_core->dag1.m[i] = m_core->dag1.b[i] = m_core->dag1.l[i] = 0;
		m_core->dag2.i[i] = m_core->dag2.m[i] = m_core->dag2.b[i] = m_core->dag2.l[i] = 0;
		m_core->dag1_alt.i[i] = m_core->dag1_alt.m[i] = m_core->dag1_alt.b[i] = m_core->dag1_alt.l[i] = 0;
		m_core->dag2_alt.i[i] = m_core->dag2_alt.m[i] = m_core->dag2_alt.b[i] = m_core->dag2_alt.l[i] = 0;
	}
	for (auto & elem : m_core->dma)
	{
		elem.control = 0;
		elem.int_index = 0;
		elem.int_modifier = 0;
		elem.int_count = 0;
		elem.chain_ptr = 0;
		elem.gen_purpose = 0;
		elem.ext_index = 0;
		elem.ext_modifier = 0;
		elem.ext_count = 0;
	}
	m_core->mode1 = 0;
	m_core->mode2 = 0;
	m_core->astat = 0;
	m_core->irptl = 0;
	m_core->imask = 0;
	m_core->imaskp = 0;
	m_core->ustat1 = 0;
	m_core->ustat2 = 0;
	m_core->flag[0] = m_core->flag[1] = m_core->flag[2] = m_core->flag[3] = 0;
	m_core->syscon = 0;
	m_core->sysstat = 0;
	for (auto & elem : m_core->status_stack)
	{
		elem.mode1 = 0;
		elem.astat = 0;
	}
	m_core->status_stkp = 0;
	m_core->px = 0;
	m_core->opcode = 0;
	m_core->irq_pending = 0;
	m_core->active_irq_num = 0;
	m_core->dma_status = 0;
	m_core->iop_delayed_reg = 0;
	m_core->iop_delayed_data = 0;
	m_core->delay_slot1 = 0;
	m_core->delay_slot2 = 0;
	m_core->systemreg_latency_cycles = 0;
	m_core->systemreg_latency_reg = 0;
	m_core->systemreg_latency_data = 0;
	m_core->systemreg_previous_data = 0;
	m_core->astat_old = 0;
	m_core->astat_old_old = 0;
	m_core->astat_old_old_old = 0;

	m_core->fp_const.k0_0 = 0.0F;
	m_core->fp_const.k0_5 = 0.5F;
	m_core->fp_const.k1_0 = 1.0F;
	m_core->fp_const.k2_0 = 2.0F;

}

void adsp21062_device::reset()
{
	for (auto &block : m_blocks)
		std::fill(std::begin(block), std::end(block), 0);

	switch (m_boot_mode)
	{
		case BOOT_MODE_EPROM:
		{
			m_core->dma[6].int_index      = 0x20000;
			m_core->dma[6].int_modifier   = 1;
			m_core->dma[6].int_count      = 0x100;
			m_core->dma[6].ext_index      = 0x400000;
			m_core->dma[6].ext_modifier   = 1;
			m_core->dma[6].ext_count      = 0x600;
			m_core->dma[6].control        = 0x2a1;

			sharc_dma_exec(6);
			dma_op(6);

			m_core->dma_op[6].timer->adjust(attotime::never, 0);
			break;
		}

		case BOOT_MODE_HOST:
		{
			m_core->dma[6].int_index      = 0x20000;
			m_core->dma[6].int_modifier   = 1;
			m_core->dma[6].int_count      = 0x100;
			m_core->dma[6].ext_index      = 0x400000;
			m_core->dma[6].ext_modifier   = 1;
			m_core->dma[6].ext_count      = 0x600;
			m_core->dma[6].control        = 0xa1;
			break;
		}

		default:
			throw emu_fatalerror("SHARC: Unimplemented boot mode %d\n", m_boot_mode);
	}

	m_core->pc = 0x20004;
	m_core->extdma_shift = 0;
	m_core->daddr = m_core->pc + 1;
	m_core->faddr = m_core->daddr + 1;
	m_core->nfaddr = m_core->faddr+1;

	m_core->idle = 0;
	m_core->mode1 = 0x00000000;
	m_core->mode2 &= 0xf0000000;
	m_core->astat &= FLG0 | FLG1 | FLG2 | FLG3;
	m_core->stky = PCEM | SSEM | LSEM;
	m_core->irptl = 0x0000;
	m_core->imask = 0x0003;
	m_core->ustat1 = 0x0000;
	m_core->ustat2 = 0x0000;

	m_core->pcstkp = 0;
	m_core->lstkp = 0;
	m_core->pcstk = 0x00ffffff;
	m_core->curlcntr = 0xffffffff;
	m_core->lcntr = m_core->lcstack[0];
	m_core->laddr.unpack(0xffffffff);
	m_core->status_stkp = 0;
	m_core->interrupt_active = 0;

	m_core->syscon = 0x00000010;
	m_core->sysstat &= 0x00000ff0;
	m_core->iop_write_num = 0;
	m_core->iop_data = 0;

}

void adsp21062_device::execute_set_input(int irqline, int state)
{
	if (irqline >= 0 && irqline <= 2)
	{
		if (state == ASSERT_LINE)
		{
			m_core->irq_pending |= 1 << (8-irqline);
		}
		else
		{
			m_core->irq_pending &= ~(1 << (8-irqline));
		}
	}
}

void adsp21062_device::set_flag_input(int flag_num, int state)
{
	assert((flag_num >= 0) && (flag_num < 4));

	// Check if flag is set to input in MODE2 (bit == 0)
	if (BIT(m_core->mode2, flag_num + 15))
		throw emu_fatalerror("sharc_set_flag_input: flag %d is set output!\n", flag_num);

	state = state ? 1 : 0;
	bool const not_executing = m_bus->other_cpu_executing();   // Last Bronx
	if (not_executing || m_flag_pending[flag_num])
	{
		if (m_flag_pending[flag_num] || (m_core->flag[flag_num] != state))
		{
			m_flag_pending_val[flag_num] = state;
			m_flag_pending[flag_num] = true;
			if (!m_input_update_pending)
			{
				m_input_update_pending = true;
				m_bus->synchronize();   // Last Bronx
			}
		}
	}
	else
	{
		m_core->flag[flag_num] = state ? 1 : 0;
	}
}

void adsp21062_device::write_stall(int state)
{
	bool const stall = state != 0;
	bool const not_executing = m_bus->other_cpu_executing();   // Last Bronx
	if (m_enable_drc || not_executing || m_write_stalled_pending)
	{
		if (m_write_stalled_pending || (m_core->write_stalled != stall))
		{
			m_write_stalled_pending_val = stall;
			m_write_stalled_pending = true;
			if (!m_input_update_pending)
			{
				m_input_update_pending = true;
				m_bus->synchronize();   // Last Bronx
			}
		}
	}
	else
	{
		m_core->write_stalled = stall;
	}
}

void adsp21062_device::sharc_update_inputs(int param)
{
	m_input_update_pending = false;

	for (unsigned i = 0; 4 > i; ++i)
	{
		if (m_flag_pending[i])
		{
			m_core->flag[i] = m_flag_pending_val[i];
			m_flag_pending[i] = false;
		}
	}

	if (m_write_stalled_pending)
	{
		if (m_core->write_stalled != m_write_stalled_pending_val)
		{
			m_core->write_stalled = m_write_stalled_pending_val;
#if 0 // FIXME: this implementation breaks Thrill Drive on Hornet
			if (m_enable_drc)
			{
				if (m_core->write_stalled)
				{
					m_core->dma_op[6].timer->adjust(attotime::never, 0);
					m_core->dma_op[7].timer->adjust(attotime::never, 0);
				}
				else
				{
					if (m_core->dma_status & (1 << 6))
						m_core->dma_op[6].timer->adjust(cycles_to_attotime(m_core->dma_op[6].src_count / 4), 6);
					if (m_core->dma_status & (1 << 7))
						m_core->dma_op[7].timer->adjust(cycles_to_attotime(m_core->dma_op[7].src_count / 4), 7);
				}
			}
#endif
		}
		m_write_stalled_pending = false;
	}
}

void adsp21062_device::check_interrupts()
{
	if ((m_core->imask & m_core->irq_pending) && (m_core->mode1 & MODE1_IRPTEN) && !m_core->interrupt_active &&
		m_core->pc != m_core->delay_slot1 && m_core->pc != m_core->delay_slot2)
	{
		int which = 0;
		for (int i = 0; i < 32; i++)
		{
			if (BIT(m_core->irq_pending, i))
				break;
			which++;
		}

		PUSH_PC();
		if (m_core->idle)
			m_core->pcstk = m_core->pc + 1;
		else
			m_core->pcstk = m_core->daddr;

		m_core->irptl |= 1 << which;

		// TODO: timer and VIRPT interrupts also push the status stack
		if (which >= 6 && which <= 8)
			PUSH_STATUS_STACK();

		CHANGE_PC(0x20000 + (which * 0x4));

		/* TODO: alter IMASKP */

		m_core->active_irq_num = which;
		m_core->irq_pending &= ~(1 << which);

		m_core->interrupt_active = 1;
	}
}

void adsp21062_device::execute_run()
{
	{
		if (m_core->write_stalled)
			eat_cycles(m_core->icount);

		if (m_core->idle && m_core->irq_pending == 0)
		{
			debugger_wait_hook();

			int dma_count = m_core->icount;

			// run active DMAs even while idling
			while ((dma_count > 0) && (m_core->dma_status & ((1 << 6) | (1 << 7))))
			{
				if (!m_core->write_stalled)
				{
					dma_run_cycle(6);
					dma_run_cycle(7);
				}
				dma_count--;
			}

			m_core->icount = 0;
		}
		if (m_core->irq_pending != 0)
		{
			check_interrupts();
			m_core->idle = 0;
		}

		while (m_core->icount > 0 && !m_core->idle && !m_core->write_stalled)
		{
			m_core->pc = m_core->daddr;
			m_core->daddr = m_core->faddr;
			m_core->faddr = m_core->nfaddr;
			m_core->nfaddr++;

			m_core->astat_old_old_old = m_core->astat_old_old;
			m_core->astat_old_old = m_core->astat_old;
			m_core->astat_old = m_core->astat;

			debugger_instruction_hook(m_core->pc);

			m_core->opcode = m_program.read_qword(m_core->pc);

			// Last Bronx: la espera de las FIFOs, "IF FLAG0_IN/FLAG1_IN, JUMP (self)" (absoluto o
			// relativo a 0). Mientras el SHARC corre su porción de tiempo, sus FLAG no cambian (lo
			// que hace la otra CPU llega en la siguiente sincronización: set_flag_input), así que
			// cada vuelta hace lo mismo: solo gasta un ciclo. Sin DMA, interrupciones, latencias ni
			// fin de bucle en esta dirección, el resto de la porción se gasta de una vez, con el
			// mismo estado que darían las vueltas (astat_old* = astat tras tres o más).
			// Lo mismo con un bucle hardware de una instrucción sobre un NOP, "DO (pc) UNTIL cond"
			// (p. ej. UNTIL NOT FLAG0_IN): el NOP no cambia nada y la condición tampoco dentro de la
			// porción, así que si ahora sigue el bucle, seguirá hasta el final de la porción.
			if (m_spin_skip && m_core->icount >= 3 && !m_core->irq_pending && !(m_core->dma_status & ((1 << 6) | (1 << 7))) &&
				m_core->systemreg_latency_cycles <= 0 && m_core->opcode == 0 && !(m_core->stky & LSEM) &&
				m_core->pc == m_core->laddr.addr && m_core->laddr.loop_type == 0 && TOP_PC() == m_core->pc &&
				!DO_CONDITION_CODE(m_core->laddr.code))
			{
				m_core->astat_old_old_old = m_core->astat_old_old = m_core->astat_old = m_core->astat;
				m_instructions += uint64_t(m_core->icount);
				m_spin_cycles += uint64_t(m_core->icount);
				CHANGE_PC(m_core->pc);
				m_core->icount = 0;
				break;
			}
			if (m_spin_skip && m_core->icount >= 3 && !m_core->irq_pending && !(m_core->dma_status & ((1 << 6) | (1 << 7))) &&
				m_core->systemreg_latency_cycles <= 0 && ((m_core->stky & LSEM) || m_core->pc != m_core->laddr.addr) &&
				m_core->daddr == m_core->pc + 1 && m_core->faddr == m_core->pc + 2)
			{
				const uint64_t op = m_core->opcode;
				const uint64_t kind = op >> 24;
				const bool self = ((kind == 0x061200 || kind == 0x061400) && (op & 0xffffff) == m_core->pc) ||
					op == 0x071200000000ull || op == 0x071400000000ull;
				const int flag = (kind & 0xff) == 0x12 ? 0 : 1;
				if (self && m_core->flag[flag])
				{
					m_core->astat_old_old_old = m_core->astat_old_old = m_core->astat_old = m_core->astat;
					m_instructions += uint64_t(m_core->icount);
					m_spin_cycles += uint64_t(m_core->icount);
					CHANGE_PC(m_core->pc);
					m_core->icount = 0;
					break;
				}
			}

			// handle looping
			if (!(m_core->stky & LSEM) && (m_core->pc == m_core->laddr.addr))
			{
				switch (m_core->laddr.loop_type)
				{
				case 0:     // arithmetic condition-based
				{
					if ((m_core->pc - TOP_PC()) > 2)
					{
						m_core->astat = m_core->astat_old_old_old;
					}

					if (DO_CONDITION_CODE(m_core->laddr.code))
					{
						POP_LOOP();
						POP_PC();
					}
					else
					{
						CHANGE_PC(TOP_PC());
					}

					m_core->astat = m_core->astat_old;
					break;
				}
				case 1:     // counter-based, length 1
				{
					//throw emu_fatalerror("SHARC: counter-based loop, length 1 at %08X\n", m_pc);
					//break;
				}
				case 2:     // counter-based, length 2
				{
					//throw emu_fatalerror("SHARC: counter-based loop, length 2 at %08X\n", m_pc);
					//break;
				}
				case 3:     // counter-based, length >2
				{
					--m_core->curlcntr;
					if (m_core->curlcntr == 0)
					{
						POP_LOOP();
						POP_PC();
					}
					else
					{
						CHANGE_PC(TOP_PC());
					}
				}
				}
			}

			(this->*m_sharc_op[(m_core->opcode >> 39) & 0x1ff])();
			m_instructions++;   // Last Bronx


			// System register latency effect
			if (m_core->systemreg_latency_cycles > 0)
			{
				--m_core->systemreg_latency_cycles;
				if (m_core->systemreg_latency_cycles <= 0)
				{
					systemreg_write_latency_effect();
				}
			}

			if (!m_core->write_stalled)
			{
				dma_run_cycle(6);
				dma_run_cycle(7);
			}

			--m_core->icount;
		};
	}
}

// Last Bronx: estado en bytes
void adsp21062_device::save_state(std::vector<uint8_t> &out) const
{
	out.clear();
	auto put = [&](const void *p, size_t n) { const uint8_t *b = static_cast<const uint8_t *>(p); out.insert(out.end(), b, b + n); };
	put(m_core, sizeof(sharc_internal_state));
	for (const auto &b : m_blocks) put(b.data(), b.size() * 4);
	put(m_flag_pending_val, sizeof m_flag_pending_val);
	put(&m_write_stalled_pending_val, sizeof m_write_stalled_pending_val);
	put(m_flag_pending, sizeof m_flag_pending);
	put(&m_write_stalled_pending, sizeof m_write_stalled_pending);
	put(&m_input_update_pending, sizeof m_input_update_pending);
	put(&m_boot_mode, sizeof m_boot_mode);
	put(&m_instructions, sizeof m_instructions);
	const bool se = m_dm_short_view.se;
	put(&se, sizeof se);
}

void adsp21062_device::load_state(const std::vector<uint8_t> &in)
{
	size_t at = 0;
	auto get = [&](void *p, size_t n) { if (at + n <= in.size()) memcpy(p, &in[at], n); at += n; };
	emu_timer *iop = m_core->delayed_iop_timer;
	constexpr size_t NDMA = sizeof(m_core->dma_op) / sizeof(m_core->dma_op[0]);
	emu_timer *dma[NDMA];
	for (size_t i = 0; i < NDMA; i++) dma[i] = m_core->dma_op[i].timer;
	get(m_core, sizeof(sharc_internal_state));
	m_core->delayed_iop_timer = iop;
	for (size_t i = 0; i < NDMA; i++) m_core->dma_op[i].timer = dma[i];
	for (auto &b : m_blocks) get(b.data(), b.size() * 4);
	get(m_flag_pending_val, sizeof m_flag_pending_val);
	get(&m_write_stalled_pending_val, sizeof m_write_stalled_pending_val);
	get(m_flag_pending, sizeof m_flag_pending);
	get(&m_write_stalled_pending, sizeof m_write_stalled_pending);
	get(&m_input_update_pending, sizeof m_input_update_pending);
	get(&m_boot_mode, sizeof m_boot_mode);
	get(&m_instructions, sizeof m_instructions);
	bool se = false;
	get(&se, sizeof se);
	m_dm_short_view.se = se;
}

// Last Bronx: lo que la placa usa en lugar del planificador de MAME
int adsp21062_device::run(int cycles)
{
	m_cycles_running = cycles;
	m_core->icount = cycles;
	execute_run();
	return m_cycles_running - m_core->icount;
}

void adsp21062_device::abort_timeslice()
{
	const int left = m_core->icount;
	m_cycles_running -= left;
	m_core->icount -= left;
}

void adsp21062_device::timer_expired(int id, int param)
{
	if (id == 0) sharc_iop_delayed_write_callback(param);
	else sharc_dma_callback(param);
}

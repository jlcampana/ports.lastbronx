// license:BSD-3-Clause
// copyright-holders:Ville Linde
// Analog Devices ADSP-21062 SHARC: el intérprete de MAME (cpu/sharc) sin el framework de
// dispositivos ni el recompilador (DRC). Last Bronx (Model 2B): ver docs/sharc.md.
//
// Cambios respecto a MAME: la clase no deriva de cpu_device; la memoria externa, los
// temporizadores (DMA, escritura retardada del IOP), las salidas FLAG y la sincronización
// con el planificador van por sharc_bus, que implementa la placa. sharcops.hxx,
// compute.hxx, sharcdma.hxx y sharcinternal.ipp son los de MAME sin cambios.
#ifndef LASTBRONX_CORE_SHARC_H
#define LASTBRONX_CORE_SHARC_H

#pragma once

#include "mame_shim.h"

#include <array>
#include <functional>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>


class sharc_disassembler;

#ifndef ATTR_COLD
#define ATTR_COLD
#endif

// Lo que los fragmentos de MAME usan de emucore.h / coretmpl.h
template <typename T, typename U, typename V> constexpr T BIT(T x, U n, V w) noexcept { return (x >> n) & ((T(1) << w) - 1); }
namespace util {
// (el host es little-endian: x86-64 y ARM64)
template <typename T, typename U> T *little_endian_cast(U *p) noexcept { return reinterpret_cast<T *>(p); }
template <typename T, typename U> constexpr T make_bitmask(U n) noexcept { return T((n < U(8 * sizeof(T))) ? ((std::make_unsigned_t<T>(1) << n) - 1) : ~T(0)); }
}
#define ACCESSING_BITS_0_15 ((mem_mask & 0x0000ffffU) != 0)
// eminline.h: producto de 32x32 con signo desplazado (MAME lo trunca a 32 bits)
inline int32_t mul_32x32_shift(int32_t a, int32_t b, uint8_t shift) { return int32_t((int64_t(a) * int64_t(b)) >> shift); }
#ifndef LOG
#define LOG(...) do {} while (0)
#endif

// MAME: los callbacks de temporizador reciben un parámetro entero
#define TIMER_CALLBACK_MEMBER(name) void name(int param)

// Errores fatales del core (MAME: emu_fatalerror)
struct emu_fatalerror : std::runtime_error
{
	template <typename... A> emu_fatalerror(const char *f, const A &...a) : std::runtime_error(mame_fmt::fmt(f, a...)) {}
};

// Tiempo en ciclos del SHARC (MAME: attotime; aquí basta con ciclos y "nunca")
struct attotime
{
	int64_t cycles = -1;   // -1: nunca
	static const attotime never;
};

// Lo que el SHARC necesita de la placa
struct sharc_bus
{
	virtual ~sharc_bus() = default;
	// memoria de datos externa (direcciones >= 0x400000)
	virtual u32 dm_ext_r(u32 a) = 0;
	virtual void dm_ext_w(u32 a, u32 v) = 0;
	// temporizador `id` (0: IOP retardado, 1-10: DMA por canal + 1) que vence dentro de
	// `cycles` ciclos del SHARC (cycles < 0: desactivado); al vencer, la placa llama a
	// adsp21062_device::timer_expired(id, param)
	virtual void timer_adjust(int id, int64_t cycles, int param) = 0;
	// salida FLAGn (MODE2 la configura como salida)
	virtual void flag_out(int n, int state) {}
	// ¿se está ejecutando otra CPU ahora mismo? (MAME: scheduler().currently_executing())
	virtual bool other_cpu_executing() = 0;
	// pide que se llame a adsp21062_device::update_inputs() en el próximo punto de
	// sincronización (MAME: scheduler().synchronize())
	virtual void synchronize() = 0;
};

// MAME: emu_timer, sobre los temporizadores de la placa
class emu_timer
{
public:
	emu_timer(sharc_bus *bus, int id) : m_bus(bus), m_id(id) {}
	void adjust(attotime t, int param = 0) { m_bus->timer_adjust(m_id, t.cycles, param); }
private:
	sharc_bus *m_bus;
	int m_id;
};


class adsp21062_device
{
public:
	enum sharc_boot_mode
	{
		BOOT_MODE_EPROM,
		BOOT_MODE_HOST,
		BOOT_MODE_LINK,
		BOOT_MODE_NOBOOT
	};


	explicit adsp21062_device(sharc_bus &bus);
	~adsp21062_device();

	void set_boot_mode(const sharc_boot_mode boot_mode) { m_boot_mode = boot_mode; }

	// Lo que la placa usa (MAME: device_t / device_execute_interface)
	void start();                         // device_start
	void reset();                         // device_reset
	int run(int cycles);                  // execute_run con icount = cycles; ciclos usados
	int cycles_used() const;
	void abort_timeslice();               // devuelve lo que queda del presupuesto
	void set_input_line(int line, int state) { execute_set_input(line, state); }
	void timer_expired(int id, int param);
	void update_inputs() { sharc_update_inputs(0); }
	uint32_t pc() const;
	// Hasta qué punto llegó: instrucciones ejecutadas desde el arranque
	uint64_t instructions() const { return m_instructions; }
	// Last Bronx: ciclos gastados de golpe en las esperas de las FIFOs (LB_SHARC_NOSKIP=1: no)
	uint64_t spin_cycles() const { return m_spin_cycles; }
	// Se llama antes de cada instrucción (trazas), si está puesto
	std::function<void(uint32_t)> on_instruction;
	// Estado completo en bytes (registros, memorias internas, entradas pendientes), para el
	// lockstep y los estados guardados; load_state conserva los temporizadores propios
	void save_state(std::vector<uint8_t> &out) const;
	void load_state(const std::vector<uint8_t> &in);
	// Para pruebas: lectura directa de la memoria interna de programa
	uint64_t pm_peek(uint32_t a);

	void external_iop_write(offs_t address, uint32_t data);
	void external_dma_write(offs_t address, uint64_t data);

	void set_flag_input(int flag_num, int state);
	void write_stall(int state);

	template <unsigned N> uint64_t pm_r(offs_t offset);
	template <unsigned N> void pm_w(offs_t offset, uint64_t data, uint64_t mem_mask = ~0);
	template <unsigned N> uint32_t dm_short_r(offs_t offset);
	template <unsigned N> uint32_t dm_short_se_r(offs_t offset);
	template <unsigned N> void dm_short_w(offs_t offset, uint32_t data);
	uint32_t iop_r(offs_t offset);
	void iop_w(offs_t offset, uint32_t data);

	enum ASTAT_SHIFT
	{
		AZ_SHIFT = 0,
		AV_SHIFT = 1,
		AN_SHIFT = 2,
		AC_SHIFT = 3,
		AS_SHIFT = 4,
		AI_SHIFT = 5,
		MN_SHIFT = 6,
		MV_SHIFT = 7,
		MU_SHIFT = 8,
		MI_SHIFT = 9,
		AF_SHIFT = 10,
		SV_SHIFT = 11,
		SZ_SHIFT = 12,
		SS_SHIFT = 13,
		BTF_SHIFT = 18,
		FLG0_SHIFT = 19,
		FLG1_SHIFT = 20,
		FLG2_SHIFT = 21,
		FLG3_SHIFT = 22
	};

	enum MODE1_DELAY_MODE
	{
		MODE1_WRITE_IMM,
		MODE1_WRITE_REG,
		MODE1_SET,
		MODE1_CLEAR,
		MODE1_TOGGLE,
	};

	enum
	{
		EXCEPTION_INTERRUPT = 0,
		EXCEPTION_COUNT
	};

protected:
	void execute_run();
	void execute_set_input(int inputnum, int state);

private:
	// ASTAT flags
	static constexpr uint32_t AZ =              0x0000'0001;    // ALU result zero
	static constexpr uint32_t AV =              0x0000'0002;    // ALU overflow
	static constexpr uint32_t AN =              0x0000'0004;    // ALU result negative
	static constexpr uint32_t AC =              0x0000'0008;    // ALU fixed-point carry
	static constexpr uint32_t AS =              0x0000'0010;    // ALU X input sign
	static constexpr uint32_t AI =              0x0000'0020;    // ALU floating-point invalid operation
	static constexpr uint32_t MN =              0x0000'0040;    // Multiplier result negative
	static constexpr uint32_t MV =              0x0000'0080;    // Multiplier overflow
	static constexpr uint32_t MU =              0x0000'0100;    // Multiplier underflow
	static constexpr uint32_t MI =              0x0000'0200;    // Multiplier floating-point invalid operation
	static constexpr uint32_t AF =              0x0000'0400;    // Last ALU operation was a floating-point operation
	static constexpr uint32_t SV =              0x0000'0800;    // Shifter overflow
	static constexpr uint32_t SZ =              0x0000'1000;    // Shifter result zero
	static constexpr uint32_t SS =              0x0000'2000;    // Shifter input sign
	static constexpr uint32_t BTF =             0x0004'0000;    // Bit Test Flag
	static constexpr uint32_t FLG0 =            0x0008'0000;    // FLAG0
	static constexpr uint32_t FLG1 =            0x0010'0000;    // FLAG1
	static constexpr uint32_t FLG2 =            0x0020'0000;    // FLAG2
	static constexpr uint32_t FLG3 =            0x0040'0000;    // FLAG3

	// STKY flags
	static constexpr uint32_t AUS =             0x0000'0001;    // ALU floating-point underflow
	static constexpr uint32_t AVS =             0x0000'0002;    // ALU floating-point overflow
	static constexpr uint32_t AOS =             0x0000'0004;    // ALU fixed-point overflow
	static constexpr uint32_t AIS =             0x0000'0020;    // ALU floating-point invalid operation
	static constexpr uint32_t MOS =             0x0000'0040;    // Multiplier fixed-point overflow
	static constexpr uint32_t MVS =             0x0000'0080;    // Multiplier floating-point overflow
	static constexpr uint32_t MUS =             0x0000'0100;    // Multiplier underflow
	static constexpr uint32_t MIS =             0x0000'0200;    // Multiplier floating-point invalid operation
	static constexpr uint32_t PCFL =            0x0020'0000;    // PC stack full
	static constexpr uint32_t PCEM =            0x0040'0000;    // PC stack empty
	static constexpr uint32_t SSOV =            0x0080'0000;    // Status stack overflow
	static constexpr uint32_t SSEM =            0x0100'0000;    // Status stack empty
	static constexpr uint32_t LSOV =            0x0200'0000;    // Loop stacks overflow
	static constexpr uint32_t LSEM =            0x0400'0000;    // Loop stacks empty

	// MODE1 flags
	static constexpr uint32_t MODE1_BR8 =       0x0000'0001;    // Bit-reverse for I8
	static constexpr uint32_t MODE1_BR0 =       0x0000'0002;    // Bit-reverse for I0
	static constexpr uint32_t MODE1_SRCU =      0x0000'0004;    // Alternate register select for computational units
	static constexpr uint32_t MODE1_SRD1H =     0x0000'0008;    // DAG alternate register select (7-4)
	static constexpr uint32_t MODE1_SRD1L =     0x0000'0010;    // DAG alternate register select (3-0)
	static constexpr uint32_t MODE1_SRD2H =     0x0000'0020;    // DAG alternate register select (15-12)
	static constexpr uint32_t MODE1_SRD2L =     0x0000'0040;    // DAG alternate register select (11-8)
	static constexpr uint32_t MODE1_SRRFH =     0x0000'0080;    // Register file alternate select for R(15-8)
	static constexpr uint32_t MODE1_SRRFL =     0x0000'0400;    // Register file alternate select for R(7-0)
	static constexpr uint32_t MODE1_NESTM =     0x0000'0800;    // Interrupt nesting enable
	static constexpr uint32_t MODE1_IRPTEN =    0x0000'1000;    // Global interrupt enable
	static constexpr uint32_t MODE1_ALUSAT =    0x0000'2000;    // Enable ALU fixed-point saturation
	static constexpr uint32_t MODE1_SSE =       0x0000'4000;    // Enable short word sign extension
	static constexpr uint32_t MODE1_TRUNCATE =  0x0000'8000;    // (1) Floating-point truncation / (0) round to nearest
	static constexpr uint32_t MODE1_RND32 =     0x0001'0000;    // (1) 32-bit floating-point rounding / (0) 40-bit rounding
	static constexpr uint32_t MODE1_CSEL =      0x0006'0000;    // CSelect

	// MODE2 flags
	static constexpr uint32_t MODE2_IRQ0E =     0x0000'0001;    // IRQ0 (1) Edge sens. / (0) Level sens.
	static constexpr uint32_t MODE2_IRQ1E =     0x0000'0002;    // IRQ1 (1) Edge sens. / (0) Level sens.
	static constexpr uint32_t MODE2_IRQ2E =     0x0000'0004;    // IRQ2 (1) Edge sens. / (0) Level sens.
	static constexpr uint32_t MODE2_CADIS =     0x0000'0010;    // Cache disable
	static constexpr uint32_t MODE2_TIMEN =     0x0000'0020;    // Timer enable
	static constexpr uint32_t MODE2_BUSLK =     0x0000'0040;    // External bus lock
	static constexpr uint32_t MODE2_FLG0O =     0x0000'8000;    // FLAG0 (1) Output / (0) Input
	static constexpr uint32_t MODE2_FLG1O =     0x0001'0000;    // FLAG1 (1) Output / (0) Input
	static constexpr uint32_t MODE2_FLG2O =     0x0002'0000;    // FLAG2 (1) Output / (0) Input
	static constexpr uint32_t MODE2_FLG3O =     0x0004'0000;    // FLAG3 (1) Output / (0) Input
	static constexpr uint32_t MODE2_CAFRZ =     0x0008'0000;    // Cache freeze


	struct cfuncs;

	using opcode_func = void (adsp21062_device::*)();
	struct SHARC_OP
	{
		uint32_t op_mask;
		uint32_t op_bits;
		opcode_func handler;
	};


	union SHARC_REG
	{
		int32_t r;
		float f;
	};

	struct SHARC_DMA_REGS
	{
		uint32_t control;
		uint32_t int_index;
		uint32_t int_modifier;
		uint32_t int_count;
		uint32_t chain_ptr;
		uint32_t gen_purpose;
		uint32_t ext_index;
		uint32_t ext_modifier;
		uint32_t ext_count;
	};

	struct SHARC_DMA_OP
	{
		uint32_t src;
		uint32_t dst;
		uint32_t chain_ptr;
		int32_t src_modifier;
		int32_t dst_modifier;
		int32_t src_count;
		int32_t dst_count;
		int32_t pmode;
		int32_t chained_direction;
		emu_timer *timer;
		bool active;
		bool chained;
	};

	struct alignas(16) sharc_internal_state;


	static const SHARC_OP s_sharc_opcode_table[];
	static const size_t s_num_ops;

	static const uint32_t recips_mantissa_lookup[128];
	static const uint32_t rsqrts_mantissa_lookup[128];



	sharc_internal_state *m_core;

	sharc_boot_mode m_boot_mode;

	// UML stuff





	opcode_func m_sharc_op[512];

	std::unique_ptr<sharc_internal_state> m_heap_core;
	uint8_t m_flag_pending_val[4];
	bool m_write_stalled_pending_val;
	bool m_flag_pending[4];
	bool m_write_stalled_pending;
	bool m_input_update_pending;

	static std::string disassemble_one(uint32_t pc, uint64_t opcode) ATTR_COLD;
	void build_opcode_table() ATTR_COLD;

	void sharc_iop_delayed_write_callback(int param);
	void sharc_dma_callback(int param);
	void sharc_update_inputs(int param);

	// Sustitutos del framework (ver sharc.cpp)
	struct program_space { adsp21062_device &d; uint64_t read_qword(offs_t a); void write_qword(offs_t a, uint64_t v, uint64_t mask = ~uint64_t(0)); } m_program{ *this };
	struct data_space { adsp21062_device &d; uint32_t read_dword(offs_t a); void write_dword(offs_t a, uint32_t v); } m_data{ *this };
	struct dm_short_view_t { bool se = false; void select(int) { se = true; } void disable() { se = false; } } m_dm_short_view;
	struct flag_out_t { adsp21062_device *d; int n; void operator()(int state) { d->m_bus->flag_out(n, state); } };
	std::array<flag_out_t, 4> m_flag_out_cb{ { { this, 0 }, { this, 1 }, { this, 2 }, { this, 3 } } };
	static constexpr bool m_enable_drc = false;
	static constexpr size_t BLOCK_WORDS = 0x8000;   // 2 Mbit: dos bloques de 128 KB
	std::array<std::vector<uint32_t>, 2> m_blocks;
	sharc_bus *m_bus;
	bool m_spin_skip;
	uint64_t m_spin_cycles = 0;
	int m_cycles_running = 0;
	uint64_t m_instructions = 0;
	uint32_t clock() const { return 32000000; }
	const char *tag() const { return ":copro_adsp"; }
	attotime cycles_to_attotime(int64_t c) const { return attotime{ c }; }
	void eat_cycles(int c);
	void debugger_wait_hook() {}
	void debugger_instruction_hook(offs_t pc) { if (on_instruction) on_instruction(pc); }

	inline void CHANGE_PC(uint32_t newpc);
	inline void CHANGE_PC_DELAYED(uint32_t newpc);
	void sharc_iop_delayed_w(uint32_t reg, uint32_t data, int cycles);
	uint32_t pm_read32(uint32_t address);
	void pm_write32(uint32_t address, uint32_t data);
	uint64_t pm_read48(uint32_t address);
	void pm_write48(uint32_t address, uint64_t data);
	uint32_t dm_read32(uint32_t address);
	void dm_write32(uint32_t address, uint32_t data);
	void schedule_chained_dma_op(int channel, uint32_t dma_chain_ptr, int chained_direction);
	void schedule_dma_op(int channel, uint32_t src, uint32_t dst, int src_modifier, int dst_modifier, int src_count, int dst_count, int pmode);
	void dma_op(int channel);
	void sharc_dma_exec(int channel);
	void dma_run_cycle(int channel);
	void add_systemreg_write_latency_effect(int sysreg, uint32_t data, uint32_t prev_data);
	void systemreg_write_latency_effect();
	uint32_t GET_UREG(int ureg);
	void SET_UREG(int ureg, uint32_t data);
	void SHIFT_OPERATION_IMM(int shiftop, int data, int rn, int rx);
	void COMPUTE(uint32_t opcode);
	void check_interrupts();
	void PUSH_PC();
	uint32_t POP_PC();
	uint32_t TOP_PC();
	void PUSH_LOOP();
	void POP_LOOP();
	void PUSH_STATUS_STACK();
	void POP_STATUS_STACK();
	int IF_CONDITION_CODE(int cond);
	int DO_CONDITION_CODE(int cond);
	void sharcop_compute_dreg_dm_dreg_pm();
	void sharcop_compute();
	void sharcop_compute_ureg_dmpm_premod();
	void sharcop_compute_ureg_dmpm_postmod();
	void sharcop_compute_dm_to_dreg_immmod();
	void sharcop_compute_dreg_to_dm_immmod();
	void sharcop_compute_pm_to_dreg_immmod();
	void sharcop_compute_dreg_to_pm_immmod();
	void sharcop_compute_ureg_to_ureg();
	void sharcop_imm_shift_dreg_dmpm();
	void sharcop_imm_shift();
	void sharcop_compute_modify();
	void sharcop_direct_call();
	void sharcop_direct_jump();
	void sharcop_relative_call();
	void sharcop_relative_jump();
	void sharcop_indirect_jump();
	void sharcop_indirect_call();
	void sharcop_relative_jump_compute();
	void sharcop_relative_call_compute();
	void sharcop_indirect_jump_compute_dreg_dm();
	void sharcop_relative_jump_compute_dreg_dm();
	void sharcop_rts();
	void sharcop_rti();
	void sharcop_do_until_counter_imm();
	void sharcop_do_until_counter_ureg();
	void sharcop_do_until();
	void sharcop_dm_to_ureg_direct();
	void sharcop_ureg_to_dm_direct();
	void sharcop_pm_to_ureg_direct();
	void sharcop_ureg_to_pm_direct();
	void sharcop_dm_to_ureg_indirect();
	void sharcop_ureg_to_dm_indirect();
	void sharcop_pm_to_ureg_indirect();
	void sharcop_ureg_to_pm_indirect();
	void sharcop_imm_to_dmpm();
	void sharcop_imm_to_ureg();
	void sharcop_sysreg_bitop();
	void sharcop_modify();
	void sharcop_bit_reverse();
	void sharcop_push_pop_stacks();
	void sharcop_nop();
	void sharcop_idle();
	[[noreturn]] void sharcop_unimplemented() ATTR_COLD;

	// ALU helpers
	inline SHARC_REG FADD(int fx, int fy);
	inline SHARC_REG FSUB(int fx, int fy);
	inline SHARC_REG FAVG(int fx, int fy);
	inline SHARC_REG FABS(int fx);
	inline SHARC_REG FMIN(int fx, int fy);
	inline SHARC_REG FMAX(int fx, int fy);
	inline std::pair<SHARC_REG, SHARC_REG> FADD_FSUB(int fx, int fy);
	inline uint32_t SCALB(SHARC_REG fx, int ry);

	// Multiplier helpers
	inline SHARC_REG FMUL(int fx, int fy);

	// ALU fixed-point
	inline void compute_add(int rn, int rx, int ry);
	inline void compute_sub(int rn, int rx, int ry);
	inline void compute_add_ci(int rn, int rx, int ry);
	inline void compute_sub_ci(int rn, int rx, int ry);
	inline void compute_comp(int rx, int ry);
	inline void compute_add_ci(int rn, int rx);
	inline void compute_sub_ci(int rn, int rx);
	inline void compute_inc(int rn, int rx);
	inline void compute_dec(int rn, int rx);
	inline void compute_neg(int rn, int rx);
	inline void compute_abs(int rn, int rx);
	inline void compute_pass(int rn, int rx);
	inline void compute_and(int rn, int rx, int ry);
	inline void compute_or(int rn, int rx, int ry);
	inline void compute_xor(int rn, int rx, int ry);
	inline void compute_not(int rn, int rx);
	inline void compute_min(int rn, int rx, int ry);
	inline void compute_max(int rn, int rx, int ry);
	inline void compute_clip(int rn, int rx, int ry);

	// ALU floating-point
	inline void compute_fadd(int fn, int fx, int fy);
	inline void compute_fsub(int fn, int fx, int fy);
	inline void compute_fadd_abs(int fn, int fx, int fy);
	inline void compute_fsub_abs(int fn, int fx, int fy);
	inline void compute_favg(int fn, int fx, int fy);
	inline void compute_fcomp(int fx, int fy);
	inline void compute_fneg(int fn, int fx);
	inline void compute_fabs(int fn, int fx);
	inline void compute_fpass(int fn, int fx);
	inline void compute_scalb(int fn, int fx, int ry);
	inline void compute_logb(int rn, int fx);
	inline void compute_fix_scaled(int rn, int fx, int ry);
	inline void compute_fix(int rn, int fx);
	inline void compute_float_scaled(int fn, int rx, int ry);
	inline void compute_float(int fn, int rx);
	inline void compute_recips(int fn, int fx);
	inline void compute_rsqrts(int fn, int fx);
	inline void compute_fcopysign(int fn, int fx, int fy);
	inline void compute_fmin(int fn, int fx, int fy);
	inline void compute_fmax(int fn, int fx, int fy);
	inline void compute_fclip(int fn, int fx, int fy);

	// Multiplier
	inline void compute_mul_uuin(int rn, int rx, int ry);
	inline void compute_mul_ssin(int rn, int rx, int ry);
	inline uint32_t compute_mrf_plus_mul_ssin(int rx, int ry);
	inline uint32_t compute_mrb_plus_mul_ssin(int rx, int ry);
	inline void compute_fmul(int fn, int fx, int fy);

	// Dual add/subtract
	inline void compute_dual_add_sub(int ra, int rs, int rx, int ry);
	inline void compute_dual_fadd_fsub(int fa, int fs, int fx, int fy);

	// Fixed-Point multiply/accumulate and add, subtract or average
	inline void compute_mul_ssfr_add(int rm, int rxm, int rym, int ra, int rxa, int rya);
	inline void compute_mul_ssfr_sub(int rm, int rxm, int rym, int ra, int rxa, int rya);

	// Floating-Point multiplication and ALU operation
	inline void compute_fmul_fadd(int fm, int fxm, int fym, int fa, int fxa, int fya);
	inline void compute_fmul_fsub(int fm, int fxm, int fym, int fa, int fxa, int fya);
	inline void compute_fmul_float_scaled(int fm, int fxm, int fym, int fa, int rxa, int rya);
	inline void compute_fmul_fix_scaled(int fm, int fxm, int fym, int ra, int fxa, int rya);
	inline void compute_fmul_favg(int fm, int fxm, int fym, int fa, int fxa, int fya);
	inline void compute_fmul_fabs(int fm, int fxm, int fym, int fa, int fxa);
	inline void compute_fmul_fmax(int fm, int fxm, int fym, int fa, int fxa, int fya);
	inline void compute_fmul_fmin(int fm, int fxm, int fym, int fa, int fxa, int fya);

	// Multiplication and dual add/subtract
	inline void compute_fmul_dual_fadd_fsub(int fm, int fxm, int fym, int fa, int fs, int fxa, int fya);

	inline void compute_multi_mr_to_reg(int ai, int rk);
	inline void compute_multi_reg_to_mr(int ai, int rk);

};


#endif // LASTBRONX_CORE_SHARC_H

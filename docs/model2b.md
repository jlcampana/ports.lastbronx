# From Model 2A (vf2-recomp) to Model 2B CRX (Last Bronx)

The differences applied to `src/machine/model2a.*`, taken from MAME's driver
(`ref/mame/model2.cpp`: `model2b_crx_mem`, `model2b_state::machine_start/reset`, `copro_*`;
`ref/mame/gen_fifo.*`).

## Coprocessor: a SHARC (src/core/sharc.*) instead of the TGP

- 32 MHz clock (`ADSP21062(config, m_copro_adsp, 32_MHz_XTAL)`), `BOOT_MODE_HOST` boot.
- External data map (`copro_sharc_map`):
  - `0x0400000-0x0bfffff` read: pop from `copro_fifo_in` (i960 → SHARC)
  - `0x0c00000-0x13fffff` write: push to `copro_fifo_out` (SHARC → i960)
  - `0x1400000-0x1bfffff`: `bufferram[offset & 0x7fff]` (32-bit words)
  - `0x1c00000-0x1dfffff` read: the `copro_data` region (empty in Last Bronx)
- `machine_reset`: SHARC stopped (HALT), FLAG0 = 1 (input FIFO empty), FLAG1 = 0.
- `copro_ctl1_w` (`0x980000`): on an edge of bit 31: 1 → `m_coprocnt = 0` and HALT; 0 → release
  HALT (no SHARC reset, unlike the TGP).
- `copro_fifo_w` (`0x884000`): with ctl's bit 31, `external_dma_write(coprocnt++, data &
  0xffff)`; otherwise a push to `copro_fifo_in`.
- `copro_fifo_r`: pop from `copro_fifo_out`.
- `copro_function_port_w` (`0x880000-0x883fff`): `d = (data & 0x800fffff) | (((offset >> 2)
  & 0xff) << 23)` (offset in dwords), pushed to `copro_fifo_in`.
- `0x8c0000-0x8c0fff`: `external_iop_write(offset_in_dwords, data)`.
- `0x980014` `copro_status_r`: `coprocnt == 0 ? -1 : 0`. `0x980020`: nothing (bank).
- `0x980004` `fifo_control_r`: `copro_fifo_out` empty ? 1 : 0.
- `0x840000-0x840fff` (the geometrizer SHARC's IOP): unmapped in MAME (log only).

## FIFOs (generic_fifo_u32, 16 deep on 2B)

`setup(size, empty_pre_sync, empty_post_sync, unempty, full_post_sync, unfull, on_push, on_pop)`;
`on_push` is called on every push (even an overflowing one), `on_pop` only on a pop with data.

| | `copro_fifo_in` (i960 → SHARC) | `copro_fifo_out` (SHARC → i960) |
| --- | --- | --- |
| empty_pre_sync | — | `i960_stall()` |
| empty_post_sync | — | i960 HALT |
| unempty | — | release the i960's HALT |
| full_post_sync | i960 HALT | — |
| unfull | release the i960's HALT | — |
| on_push / on_pop | SHARC FLAG0 = empty | SHARC FLAG1 = full |

The SHARC is never stopped by the FIFOs: it polls FLAG0/FLAG1.

## i960 memory

- RAM `0x200000-0x23ffff` (as on 2A-CRX).
- Textures: plain 32-bit RAM at `0x11000000-0x110fffff` (mirror `0x11100000`) = textureram0 and
  `0x11200000-0x112fffff` (mirror `0x11300000`) = textureram1. On 2A they were at
  `0x12000000`/`0x12400000` with 16-bit writes per dword (`tex0_w`). The size kept is the same
  (0x40000 dwords).
- Luma RAM: `0x11400000-0x1140ffff` with `umask16(0x00ff)`: one byte per 16 bits (on 2A,
  `0x12800000` with `umask32(0xff)`). The same 0x8000 bytes.
- Framebuffers `0x11600000`/`0x11680000` (Last Bronx's title screen uses them).
- `0x10800000` (2A's polygon counter) isn't on 2B.
- `0x009c0000` i8251 UART (on 2A-CRX it was at `0x01c80000`, umask16).
- No `copro_tgp_tables`/`other_data`/`video_unk` tables.

## Reference

`mame lastbrnx -nodrc`: MAME runs this SHARC on its DRC by default; the reference to compare our
interpreter with has to be without the DRC.

# De Model 2A (vf2-recomp) a Model 2B CRX (Last Bronx)

Diferencias que hay que aplicar a `src/machine/model2a.*`, sacadas del driver de MAME
(`ref/mame/model2.cpp`: `model2b_crx_mem`, `model2b_state::machine_start/reset`,
`copro_*`; `ref/mame/gen_fifo.*`).

## Coprocesador: SHARC (src/core/sharc.*) en lugar del TGP

- Reloj 32 MHz (`ADSP21062(config, m_copro_adsp, 32_MHz_XTAL)`), arranque `BOOT_MODE_HOST`.
- Mapa de datos externo (`copro_sharc_map`):
  - `0x0400000-0x0bfffff` lectura: pop de `copro_fifo_in` (i960 → SHARC)
  - `0x0c00000-0x13fffff` escritura: push a `copro_fifo_out` (SHARC → i960)
  - `0x1400000-0x1bfffff`: `bufferram[offset & 0x7fff]` (palabras de 32 bits)
  - `0x1c00000-0x1dfffff` lectura: región `copro_data` (vacía en Last Bronx)
- `machine_reset`: SHARC parado (HALT), FLAG0 = 1 (FIFO de entrada vacía), FLAG1 = 0.
- `copro_ctl1_w` (`0x980000`): flanco del bit 31: 1 → `m_coprocnt = 0` y HALT; 0 → quitar
  HALT (no hay reset del SHARC, a diferencia del TGP).
- `copro_fifo_w` (`0x884000`): con el bit 31 de ctl, `external_dma_write(coprocnt++, data &
  0xffff)`; si no, push a `copro_fifo_in`.
- `copro_fifo_r`: pop de `copro_fifo_out`.
- `copro_function_port_w` (`0x880000-0x883fff`): `d = (data & 0x800fffff) | (((offset >> 2)
  & 0xff) << 23)` (offset en dwords), push a `copro_fifo_in`.
- `0x8c0000-0x8c0fff`: `external_iop_write(offset_en_dwords, data)`.
- `0x980014` `copro_status_r`: `coprocnt == 0 ? -1 : 0`. `0x980020`: nada (banco).
- `0x980004` `fifo_control_r`: `copro_fifo_out` vacía ? 1 : 0.
- `0x840000-0x840fff` (IOP del SHARC del geometrizador): sin mapear en MAME (solo log).

## FIFOs (generic_fifo_u32, 16 de profundidad en 2B)

`setup(size, empty_pre_sync, empty_post_sync, unempty, full_post_sync, unfull, on_push, on_pop)`;
`on_push` se llama en todo push (también si desborda), `on_pop` solo en un pop con dato.

| | `copro_fifo_in` (i960 → SHARC) | `copro_fifo_out` (SHARC → i960) |
| --- | --- | --- |
| empty_pre_sync | — | `i960_stall()` |
| empty_post_sync | — | i960 HALT |
| unempty | — | quitar HALT del i960 |
| full_post_sync | i960 HALT | — |
| unfull | quitar HALT del i960 | — |
| on_push / on_pop | FLAG0 del SHARC = vacía | FLAG1 del SHARC = llena |

El SHARC no se para nunca por las FIFOs: consulta FLAG0/FLAG1.

## Memoria del i960

- RAM `0x200000-0x23ffff` (igual que 2A-CRX).
- Texturas: RAM normal de 32 bits en `0x11000000-0x110fffff` (espejo `0x11100000`) =
  textureram0 y `0x11200000-0x112fffff` (espejo `0x11300000`) = textureram1. En 2A eran
  `0x12000000`/`0x12400000` con escrituras de 16 bits por dword (`tex0_w`). El tamaño
  guardado es el mismo (0x40000 dwords).
- Luma RAM: `0x11400000-0x1140ffff` con `umask16(0x00ff)`: un byte por cada 16 bits (en 2A,
  `0x12800000` con `umask32(0xff)`). Mismos 0x8000 bytes.
- Framebuffers `0x11600000`/`0x11680000` (los usa la pantalla de título de Last Bronx).
- `0x10800000` (contador de polígonos de 2A) no está en 2B.
- `0x009c0000` UART i8251 (en 2A-CRX estaba en `0x01c80000`, umask16).
- No hay tablas `copro_tgp_tables`/`other_data`/`video_unk`.

## Referencia

`mame lastbrnx -nodrc`: MAME ejecuta este SHARC con su DRC por defecto; la referencia para
comparar con nuestro intérprete tiene que ser sin DRC.

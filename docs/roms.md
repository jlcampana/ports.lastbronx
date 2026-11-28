# Last Bronx ROMs (Model 2B CRX)

Sets looked at:

| Zip | Contents |
| --- | --- |
| `lastbrnx_mame0228.zip` | Full MAME set: data + Export, US (`lastbrnxu/`) and JP (`lastbrnxj/`) programs |
| `lastbrnx.zip` | Data + Export program (short names `ep`/`mp`) |
| `lastbrnxj.zip` | Data + JP program |

The data ROMs (`mpr-*`) are identical in every set (same SHA1).

## Regions

`tools/romset.py` writes them to `build/rom/`. The 32-bit regions are put together with
`ROM_LOAD32_WORD`: the ROM at offset 0 gives bits 0-15 and the one at offset 2 bits 16-31,
little-endian (as the i960 reads them).

| Region | Size | ROMs | i960 address |
| --- | --- | --- | --- |
| `maincpu` | 1 MB | `epr-19061a.15` + `epr-19062a.16` (Export) | `0x00000000` |
| `main_data` | 16 MB | `mpr-19050.11`+`19051.12` (0x000000), `19048.9`+`19049.10` (0x800000) | `0x02000000` |
| `polygons` | 8 MB | `mpr-19052.17` + `19053.21` | read by the coprocessor / geometrizer |
| `textures` | 8 MB (4 MB used) | `mpr-19055.27` + `19054.25` | likewise |
| `audiocpu` | 512 KB | `mpr-19056.31` | 68000 (16-bit big-endian; `romset.py` leaves it as is) |
| `samples` | 8 MB | `mpr-19057.32` (0x000000), `19058.34` (0x400000) | SCSP |

Program versions:

| Version | ROMs | SHA1 |
| --- | --- | --- |
| Export rev. A (base) | `epr-19061a.15` / `epr-19062a.16` | `fa63081b…` / `a85ca36a…` |
| US rev. A | `epr-19059a.15` / `epr-19060a.16` | `c6b7a578…` / `a0904c97…` |
| JP rev. A | `epr-19046a.15` / `epr-19047a.16` | `e57320ac…` / `87214f28…` |

There's no program ROM for the SHARC: the i960 uploads its programs through `0x008c0000`
(external IOP) and `0x00804000` (`geo_prg`) from `maincpu` (see `docs/sharc.md`).

The billboard (Z80, `epr-18022.ic2`) that MAME lists isn't needed.

## i960 program (Export)

Boot record (i960 KA/KB, the first words at `0x0`):

| Field | Value |
| --- | --- |
| SAT | `0x00000000` |
| PRCB | `0x000000b0` |
| Initial IP | `0x00000730` |
| Interrupt stack (PRCB+24) | `0x00530000` (in `workram`) |

- It fills up to `~0xF6180`; the rest is `0xFF`.
- It has the i960 fault error strings (`SYSTEM PROCEDURE ENTRY ERROR %08x %08x`,
  `Trace Faults…`), `printf`-style. It looks like compiled C, which makes recompiling easier.

## i960 memory map (Model 2B CRX, per MAME)

| Range | Use |
| --- | --- |
| `0x00000000-0x001fffff` | Program ROM |
| `0x00200000-0x0023ffff` | RAM (2B) |
| `0x00500000-0x005fffff` | Work RAM |
| `0x00800000-0x00803fff` | Geometrizer |
| `0x00804000-0x00807fff` | `geo_prg` (the SHARC's program/FIFO) |
| `0x00880000-0x00887fff` | Coprocessor function port and FIFO |
| `0x008c0000-0x008c0fff` | The SHARC's external IOP |
| `0x00900000-0x0091ffff` | `bufferram` (mirrored up to 0x97ffff) |
| `0x00980000-0x0098003f` | Control: coprocessor, FIFO, video, TGP id |
| `0x009c0000` | i8251 UART |
| `0x00e00000` | CPU control (wait states) |
| `0x00e80000-0x00e80007` | IRQ request, ACK and enable |
| `0x00f00000-0x00f0000f` | Timers |
| `0x01000000-0x010fffff` | Tilemaps (System 24): tiles, sync and characters |
| `0x01800000-0x01803fff` | Palette |
| `0x01810000-0x0181bfff` | Colour translation |
| `0x0181c000` | 3D zclip |
| `0x01a00000` | Comms board |
| `0x01c00000-0x01c0001f` | 315-5649 I/O (controls) |
| `0x01d00000-0x01d03fff` | Backup SRAM |
| `0x02000000-0x03ffffff` | `main_data` |
| `0x10000000-0x101fffff` | Render mode |
| `0x11000000-0x113fffff` | Texture RAM 0/1 |
| `0x11400000-0x1140ffff` | Luma RAM |

Known addresses (Export): P1 wins `0x0056bc18`, P2 wins `0x0056bc1c`, credits `0x0056ced0`.

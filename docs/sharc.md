# Last Bronx's SHARC programs

There's no separate ROM for the SHARC: the i960 uploads two SHARC programs from its own ROM at
boot. `build/bin/sharcdis build/rom/maincpu.bin copro|geo [out.bin]` extracts and disassembles
them (MAME's disassembler).

## Coprocessor (`copro`): the SHARC MAME emulates

i960 function `0x98d0`:

1. `0x980000` ← bit 31 (SHARC stopped, upload starts); `0x980020` ← 0 (bank).
2. The SHARC's external IOP (`0x8c0000`, each register written as two half-words):
   `0x8c003c` ← `0x6716`, DMA6: internal index (`0x8c0100`) 0 → PM `0x20000`, modifier 1, count
   N/3, control (`0x8c0070`) `0xa1` = DMA on, 16/48 packing with the low half-word first.
3. N half-words (N in ROM at `0x133dc` = 19,698) from ROM `0x99f8` to the EPB0 buffer
   (`0x8c0010`).
4. `0x980000` ← 0: the SHARC starts; it waits for bit 0 of `0x980004` and sends `8` through the
   FIFO at `0x884000`.

Result: 6,566 48-bit instructions in PM `0x20000-0x219a5`. The vector table is at `0x20000`
(reset at `0x20004`: `MODE1`, `MODE2`, register set-up).

## Geometrizer (`geo`): MAME doesn't use it

i960 function `0x6bc0`: fills `bufferram` (`0x900000`) with `0x07800f0f`, sets bit 31 of
`0x980008` (`geo_ctl1`) and sets up a second IOP at `0x840000` with the same pattern (`0x3100`,
DMA6 `0xa1`). Then it uploads 0x2856 = 10,326 half-words from ROM `0x1b10` to `0x804000`
(`geo_prg`): 3,442 SHARC instructions.

On Model 2B-CRX the geometrizer is a SHARC too. MAME emulates it at a high level (`geo_prg_w`
counts the words and drops them), and the game works that way.

## For the port

- `copro`: it has to run. MAME's SHARC interpreter (BSD-3, as vf2-recomp did with MAME's TGP)
  does it; if speed ever requires it, it could be recompiled (6,566 instructions, no known
  self-modifying code).
- `geo`: MAME's / vf2-recomp's high-level geometrizer; the program is a reference if something
  doesn't match.

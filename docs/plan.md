# Port plan (fork of vf2-recomp)

The vf2/vf3-recomp method: measure → a core identical to the reference (MAME) frame by frame →
recompiler → game (host, renderer, extras). Reference: MAME 0.289 (`lastbrnx`).

## Phase 1: headless Model 2B core, identical to MAME

1. **SHARC** (`src/core/sharc.*`): MAME's ADSP-21062 interpreter (`ref/mame/sharc`:
   `sharc.cpp`, `sharcops.hxx`, `compute.hxx`, `sharcdma.hxx`, `sharcinternal.ipp`; without the
   DRC) without MAME's framework, with a bus interface like `src/core/mb86233.h`: internal
   memories, IOP, DMA (EPB0 from the host, the program upload), FLAG0-3 and the FIFOs' stall
   input. Tested with the `copro` program (`docs/sharc.md`).
2. **romset** (`src/host/romset.*`): the `lastbrnx` set (Export) by CRC: the regions in
   `docs/roms.md`; no `COPRO_TABLES`/`OTHER_DATA`/`VIDEO_UNK` (those are the TGP's / 2A's).
3. **Machine** (`src/machine/model2a.*` → `model2b`): MAME's `model2b_crx_mem` map
   (`docs/roms.md`), the SHARC instead of the TGP (`copro_ctl1`, FIFOs `copro_fifo_in/out` with
   the SHARC: `copro_sharc_map`, `copro_function_port_w`, `copro_fifo_r/w`, `geo_prg_w` and the
   geometrizer's IOP that MAME doesn't use), RAM at 0x200000, 2B textures at 0x11000000, luma
   RAM. VF2's own features (random fighters, HUD names, widescreen backgrounds) removed or
   switched off.
4. **Headless runner** (`tools/vf2run.cpp`): N frames, screenshots, state dumps; compared with
   MAME (`tools/mame_snap.sh`, `tools/compare.py`).

## Phase 2: recompiler

- Code map: `lbdis` (static, complete for branches) + coverage (`lbcov`) for the `callx` through
  pointers and the interrupts; the map (`src/rec/lastbronx_map.cpp`, addresses only) replaces
  `vf2_map.cpp`.
- `make rec` (development C++) and interpreter/recompiled lockstep (`tools/vf2lock.cpp`).
- SHARC: interpreter first; if it isn't fast enough on the Deck, recompile its program.

## Phase 3: game

- vf2's SDL3 host (window, gamepads, menu) and GPU renderer (SDL_GPU → Vulkan).
- Last Bronx's controls (3 buttons: Guard, Punch, Kick).
- Steam Deck: packages built in the Steam Runtime container (`tools/deck/`, `tools/release/`).

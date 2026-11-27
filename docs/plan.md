# Plan del port (fork de vf2-recomp)

Método de vf2/vf3-recomp: medir → núcleo idéntico a la referencia (MAME) frame a frame →
recompilador → juego (host, renderer, extras). Referencia: MAME 0.289 (`lastbrnx`).

## Fase 1: núcleo Model 2B headless, idéntico a MAME

1. **SHARC** (`src/core/sharc.*`): el intérprete ADSP-21062 de MAME (`ref/mame/sharc`:
   `sharc.cpp`, `sharcops.hxx`, `compute.hxx`, `sharcdma.hxx`, `sharcinternal.ipp`; sin el
   DRC) sin el framework de MAME, con una interfaz de bus como `src/core/mb86233.h`:
   memorias internas, IOP, DMA (EPB0 desde el host, la subida del programa), FLAG0-3 y
   la entrada de stall de las FIFOs. Probar con el programa `copro` (`docs/sharc.md`).
2. **romset** (`src/host/romset.*`): el set `lastbrnx` (Export) por CRC: regiones de
   `docs/roms.md`; sin `COPRO_TABLES`/`OTHER_DATA`/`VIDEO_UNK` (son del TGP / 2A).
3. **Máquina** (`src/machine/model2a.*` → `model2b`): el mapa `model2b_crx_mem` de MAME
   (`docs/roms.md`), el SHARC en lugar del TGP (`copro_ctl1`, FIFOs `copro_fifo_in/out`
   con el SHARC: `copro_sharc_map`, `copro_function_port_w`, `copro_fifo_r/w`,
   `geo_prg_w` y el IOP del geometrizador que MAME no usa), RAM 0x200000, texturas de
   2B en 0x11000000, luma RAM. Quitar lo propio de VF2 (luchadores aleatorios, nombres
   del HUD, fondos de pantalla ancha) o desactivarlo.
4. **Runner headless** (`tools/vf2run.cpp` → `lbrun`): N frames, capturas, volcado de
   estado; comparar con MAME (capturas con `-snapshot`, RAM con el depurador).

## Fase 2: recompilador

- Mapa de código: `lbdis` (estático, ya completo para saltos) + cobertura (`lbcov`) para
  los `callx` por puntero e interrupciones; el mapa (`src/rec/lastbronx_map.cpp`, solo
  direcciones) sustituye a `vf2_map.cpp`.
- `make rec` (C++ de desarrollo) y lockstep intérprete/recompilado (`tools/vf2lock.cpp`).
- SHARC: primero intérprete; si no da velocidad en la Deck, recompilar su programa.

## Fase 3: juego

- Host SDL3 (ventana, mandos, menú) y renderer GPU de vf2 (SDL_GPU → Vulkan).
- Controles de Last Bronx (3 botones: Guard, Punch, Kick; ver `Keisho/data/games.xml`).
- Steam Deck: `tools/deck/` de vf2 e integración en `~/Projects/steamdeck.ports`.

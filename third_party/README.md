# Código de terceros

## vf2-recomp (MIT)

<https://github.com/mr-finster/vf2-recomp>, commit `13800395313d` (2026-11-16).
Licencia en `third_party/vf2-recomp/LICENSE` (Copyright (c) 2026 mr-finster).

**Este proyecto es un fork de vf2-recomp** (todo su árbol salvo `android/`): `src/`,
`tools/`, `assets/`, `Makefile` y `third_party/` vienen de ahí y se van adaptando a
Model 2B. Su README y sus documentos están en `docs/vf2/`. Su nota sobre terceros,
tal cual, al final de este archivo.

Archivos de vf2-recomp que ya hemos cambiado (lo indican en su cabecera):

- `src/core/mame_shim.*`, `src/core/dasm_shim.h`, `src/core/shim_include/`: sustituto
  mínimo del framework de MAME para compilar sus cores sin cambios.
- `src/rec/i960_decode.h`: decodificación del i960 para el recompilador.
- `src/rec/i960_analyse.*`: descubrimiento de código y partición en funciones
  (adaptado: sin el mapa de VF2 y con los textos del mapa de Last Bronx).

## pl_mpeg (MIT)

<https://github.com/phoboslab/pl_mpeg>, commit `c871f2be022e` (Dominic Szablewski), sin cambios:
`third_party/pl_mpeg/pl_mpeg.h` (licencia MIT en su cabecera). Decodifica el MPEG-1 y el MP2
de la intro de Saturn (`src/host/intro.cpp`).

## MAME (BSD-3-Clause)

<https://github.com/mamedev/mame>, tal como lo trae vf2-recomp (sin cambios
salvo `private:` → `protected:` en `i960.h`).

- `mame/i960/`: core Intel 80960 y su desensamblador (copyright-holders:
  Farfetch'd, R. Belmont).
- `mame/sharc/`: el ADSP-2106x SHARC (copyright-holders: Ville Linde): desensamblador
  (`sharc_dasm.*`), tabla de opcodes (`sharcops_table.cpp`) y los fragmentos del
  intérprete (`sharcops.hxx`, `compute.hxx`, `sharcdma.hxx`, `sharcinternal.ipp`), sin
  cambios. `src/core/sharc.*` es el `sharc.cpp`/`sharc.h` de MAME sin el framework de
  dispositivos ni el DRC (ver su cabecera). Para compilarlo, `src/core/dasm_shim.h` tiene además
  `r64()` (lectura de instrucciones de 48 bits).

## SLJIT (BSD-2-Clause)

`sljit/`, tal como lo trae vf2-recomp: generación de código nativo en tiempo de
ejecución. Licencia en `sljit/LICENSE`.

---

## Nota original de vf2-recomp sobre `third_party/`


- `mame/`: MAME's i960 core and disassembler and its 68000, BSD-3-Clause (see mame/README.md for what else was ported from MAME).
- `sljit/`: Zoltan Herczeg's SLJIT (BSD-2-Clause, see sljit/LICENSE; the commit in sljit/VERSION), as
  vf1-recomp has it: the native code the i960 program is recompiled to when the game starts (src/rec).
- `rmlui/`: RmlUi 6.3 (MIT, see rmlui/LICENSE.txt), the in-game menu: Include, Source/Core and the SDL
  platform and renderer backends, as vf1-recomp has them. Three changes: RmlUi_Renderer_SDL.cpp loads images
  with SDL 3.4's own SDL_LoadSurface_IO (BMP, PNG) instead of SDL_image, has BeginOverlay(): BeginFrame without
  the clear, and uses SDL3's built-in premultiplied blend (the same blend as its custom one, which the software
  renderer doesn't support). For the menus' languages, as VF3 has it: fallback faces ordered by language, then style
  and weight (`Rml::SetFallbackFontOrder`, FontProvider, FontFaceHandleDefault), and lines broken between Chinese,
  Japanese and Korean letters with the kinsoku rules (ElementText's BuildToken).
- `stb/`: Sean Barrett's stb_image 2.30 (public domain / MIT, see the end of the file), for loading the
  widescreen's painted sides (PNG, JPG).

The menu's typeface, Barlow Condensed, is in assets/fonts (SIL Open Font License 1.1, assets/fonts/OFL.txt).

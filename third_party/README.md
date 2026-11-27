# Código de terceros

## vf2-recomp (MIT)

<https://github.com/mr-finster/vf2-recomp>, commit `13800395313d` (2026-11-16).
Licencia en `third_party/vf2-recomp/LICENSE` (Copyright (c) 2026 mr-finster).

Archivos tomados (cada uno lo indica en su cabecera):

- `src/core/mame_shim.*`, `src/core/dasm_shim.h`, `src/core/shim_include/`: sustituto
  mínimo del framework de MAME para compilar sus cores sin cambios.
- `src/rec/i960_decode.h`: decodificación del i960 para el recompilador.
- `src/rec/i960_analyse.*`: descubrimiento de código y partición en funciones
  (adaptado: sin el mapa de VF2, textos del mapa, y los casos de un `switch`
  se quedan en la función del salto).

## MAME (BSD-3-Clause)

<https://github.com/mamedev/mame>, tal como lo trae vf2-recomp (sin cambios
salvo `private:` → `protected:` en `i960.h`).

- `mame/i960/`: core Intel 80960 y su desensamblador (copyright-holders:
  Farfetch'd, R. Belmont).
- `mame/sharc/sharc_dasm.*`: desensamblador del ADSP-2106x SHARC (copyright-holders:
  Ville Linde), sin cambios. Para compilarlo, `src/core/dasm_shim.h` tiene además
  `r64()` (lectura de instrucciones de 48 bits).

## SLJIT (BSD-2-Clause)

`sljit/`, tal como lo trae vf2-recomp: generación de código nativo en tiempo de
ejecución. Licencia en `sljit/LICENSE`.

# CLAUDE.md

Port nativo de **Last Bronx / Tokyo Bangaichi** (Sega, 1996, Model 2B CRX) a
Linux y después a Steam Deck. Objetivo completo en [`objetivo.md`](objetivo.md).

No es un emulador: se recompila estáticamente el programa del i960 a C (como
hace `vf3-recomp` con el PowerPC de Model 3) y el resto de la placa
(geometría, render, sonido) se implementa como código propio.

## Convenciones

- Idioma: español en docs, código (comentarios), commits y al hablar con el
  usuario.
- La documentación y el registro de trabajo van en el repo (`docs/`), no en la
  memoria de `~/.claude`.
- Nunca subir archivos de juego ni nada derivado de ellos: `build/`, `ref/` y
  cualquier `*.bin` están en `.gitignore`. El juego leerá las ROMs del usuario.

## Decisiones tomadas

- **Gráficos: Vulkan** (decisión del usuario, 2026-11-27).
- **Controles: mandos** (y teclado). Cuando lleguemos a ese punto se revisa
  cómo lo hacen los otros ports (`vf3-recomp`, `Keisho`, los de
  `~/Projects/steamdeck.ports`); vf3-recomp y Keisho usan SDL.
- **Versión base: Export** (`lastbrnx`, rev. A, `epr-19061a/19062a`): es el
  set padre de MAME y la que usa Keisho. US y JP tienen el código desplazado
  (difieren en ~570 000 bytes), así que se tratarían como builds aparte.
- Destino posterior: Steam Deck, integrándolo en `~/Projects/steamdeck.ports`.

## Estructura

- `tools/romset.py`: monta las regiones de ROM desde el zip de MAME
  (`build/rom/*.bin`), comprobando SHA1. Ver `docs/roms.md`.
- `docs/`: hardware, ROMs y registro de trabajo (`docs/registro.md`).
- `ref/` (no versionado): referencias clonadas.
  - `ref/vf3-recomp` (MIT): método de recompilación estática; ver sus
    `docs/step*.md`.
  - `ref/Keisho` (GPLv3): emulador de Model 1/2/3 con i960, SHARC, SCSP y
    renderer Vulkan. **Solo como documentación del hardware**: no copiar
    código si queremos otra licencia.
  - `ref/mame/`: driver `model2` de MAME (BSD-3/GPL), mapa de memoria.
- ROMs del usuario: `/run/media/pandi/Roms/isos.ports/lastbrox/`
  (`lastbrnx_mame0228.zip` es el set completo con las tres versiones).

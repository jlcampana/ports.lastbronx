# CLAUDE.md

Port nativo de **Last Bronx / Tokyo Bangaichi** (Sega, 1996, Model 2B CRX) a
Linux y después a Steam Deck. Objetivo completo en [`objetivo.md`](objetivo.md).

No es un emulador: se recompila estáticamente el programa del i960 a C (como
hace `vf3-recomp` con el PowerPC de Model 3) y el resto de la placa
(geometría, render, sonido) se implementa como código propio.

## Convenciones

- Idioma: la documentación del repo (README, `docs/`, el README del paquete y los mensajes
  de los scripts para el jugador) en **inglés** (decisión del usuario, 2026-11-28); comentarios
  del código, commits y al hablar con el usuario, en español.
- La documentación y el registro de trabajo van en el repo (`docs/`), no en la
  memoria de `~/.claude`.
- Nunca subir archivos de juego ni nada derivado de ellos: `build/`, `ref/` y
  cualquier `*.bin` están en `.gitignore`. El juego leerá las ROMs del usuario.

## Decisiones tomadas

- **Base: fork de vf2-recomp** (decisión del usuario, 2026-11-27): su máquina Model 2A
  pasa a 2B (SHARC en vez de TGP); se reutilizan el recompilador del i960, el renderer,
  el sonido y el host.
- **Gráficos: Vulkan** (decisión del usuario, 2026-11-27), a través de la API GPU de
  SDL3, que en Linux y Steam Deck usa Vulkan (como vf2-recomp).
- **Licencia: MIT** (decisión del usuario, 2026-11-27). El código de MAME conserva su
  BSD-3. Keisho es GPLv3: solo se lee como documentación, no se copia.
- **Controles: mandos** (y teclado). Cuando lleguemos a ese punto se revisa
  cómo lo hacen los otros ports (`vf3-recomp`, `Keisho`, los de
  `~/Projects/steamdeck.ports`); vf3-recomp y Keisho usan SDL.
- **Versión base: Export** (`lastbrnx`, rev. A, `epr-19061a/19062a`): es el
  set padre de MAME y la que usa Keisho. US y JP tienen el código desplazado
  (difieren en ~570 000 bytes), así que se tratarían como builds aparte.
- Steam Deck: proyecto **independiente** (decisión del usuario, 2026-11-28), no va en
  `~/Projects/steamdeck.ports`. Repo: https://github.com/jlcampana/recomp.lastbronx; builds con
  `tools/linux/build.sh` y `tools/deck/build.sh`, releases con sus paquetes (ver README).

## Estructura

- Compilar: `make -j$(nproc)` (o `make lbtools` para las herramientas de análisis).
- `tools/romset.py`: monta las regiones de ROM desde el zip de MAME
  (`build/rom/*.bin`), comprobando SHA1. Ver `docs/roms.md`.
- `tools/lbdis.cpp`: desensamblador y análisis del i960 (`docs/i960.md`). Uso típico:
  `build/bin/lbdis build/rom/maincpu.bin analiza -p -b -c c9100 -l build/lastbronx.s`.
- `tools/sharcdis.cpp`: extrae y desensambla los programas SHARC (`docs/sharc.md`).
- `tools/cobertura.sh` + `tools/lbcov.cpp`: cobertura real del i960 con el depurador de
  MAME (`ROMS=<carpeta con lastbrnx.zip y segabill.zip>`). Muy lenta (~100x).
- `src/`, `third_party/`: piezas de vf2-recomp y MAME (`third_party/README.md`).
- `docs/`: hardware, ROMs y registro de trabajo (`docs/worklog.md`).
- `ref/` (no versionado): referencias clonadas.
  - `ref/vf2-recomp` (MIT): **Virtua Fighter 2 en Model 2A**, i960 recompilado y el
    resto de la placa portado de MAME. Base principal del port.
  - `ref/vf3-recomp` (MIT): método de recompilación estática; ver sus
    `docs/step*.md`.
  - `ref/Keisho` (GPLv3): emulador de Model 1/2/3 con i960, SHARC, SCSP y
    renderer Vulkan. **Solo como documentación del hardware**: no copiar
    código si queremos otra licencia.
  - `ref/mame/`: driver `model2` de MAME (BSD-3/GPL), mapa de memoria.
- ROMs del usuario: `/run/media/pandi/Roms/isos.ports/lastbrox/`
  (`lastbrnx_mame0228.zip` es el set completo con las tres versiones). MAME 0.289 necesita
  además `segabill.zip`: `/run/media/pandi/Roms/fullsets/mame/MAME 0.289 ROMs (non-merged)/`.

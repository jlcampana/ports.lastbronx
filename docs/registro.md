# Registro de trabajo

## 2026-11-27

- Leído `objetivo.md`. Decisiones: Vulkan para gráficos; mandos (se mirará
  cómo lo hacen vf3-recomp, Keisho y los ports de `steamdeck.ports`; los dos
  primeros usan SDL).
- Analizados los sets de ROM: tres versiones del programa i960 (Export, US,
  JP) sobre los mismos datos. Base elegida: Export. Ver `docs/roms.md`.
- `tools/romset.py`: monta las regiones en `build/rom/` comprobando SHA1.
- Leído el registro de arranque del i960: IP `0x730`, PRCB `0xb0`.
- Referencias en `ref/`: vf3-recomp (MIT), Keisho (GPLv3), driver `model2`
  de MAME.

### Siguiente

1. Desensamblador i960 propio (`tools/`), validado contra MAME (`mame -debug`).
2. Recorrer el código desde `0x730`, la tabla de interrupciones y la de
   fallos y la SAT para descubrir funciones (análisis de flujo).
3. Localizar el programa del SHARC (lo que el i960 sube a `0x008c0000` /
   `0x00804000`).
4. Leer `ref/vf3-recomp/docs/step*.md` para seguir su método (medir,
   núcleo, recompilador, juego).

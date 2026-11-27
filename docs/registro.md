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

### Desensamblador y análisis (misma fecha)

- Encontrado **vf2-recomp** (MIT, mismo autor que vf3-recomp): Virtua Fighter 2 en
  Model 2A, con el i960 recompilado (SLJIT al arrancar, o C++ para desarrollo), y el
  resto de la placa portado de MAME (BSD-3): i960, 68000, SCSP, geometrizador y
  renderer de Model 2, tiles de System 24. Es la base natural: a Model 2B le cambia el
  coprocesador (SHARC en vez de TGP). Clonado en `ref/vf2-recomp`.
- Tomados de vf2-recomp: el shim de MAME, el decodificador y el analizador del i960;
  de MAME el core i960 y su desensamblador; SLJIT. Ver `third_party/README.md`.
- `tools/lbdis.cpp`: desensamblador (MAME) y análisis: tablas del procesador, reinicio
  IAC, punteros en la ROM, barrido lineal, tablas de `switch`, retornos de hoja.
  Resultado y detalles del programa en `docs/i960.md`.
- `tools/lbcov.cpp` + `tools/cobertura.sh`: cobertura real con el depurador de MAME.
  Lanzada una de 120 s del modo attract (unas 3 h).

### Programas SHARC (misma fecha)

- Encontrados en la ROM del i960: el del coprocesador (`0x99f8`, 6 566 instrucciones) y el
  del geometrizador (`0x1b10`, 3 442). `tools/sharcdis.cpp` los extrae y desensambla.
  Ver `docs/sharc.md`.

### Fork de vf2-recomp y SHARC (misma fecha)

- Decisiones del usuario: fork de vf2-recomp, SDL3 GPU sobre Vulkan, licencia MIT.
- Importado el árbol de vf2-recomp (salvo `android/`); compila y sigue siendo VF2.
- `src/core/sharc.*`: el intérprete SHARC de MAME sin framework ni DRC, con interfaz de
  bus (memoria externa, temporizadores, FLAG, sincronización). `tools/sharctest.cpp` hace
  la subida del i960 por el IOP: el programa queda idéntico a la ROM y el SHARC arranca,
  inicializa y espera la FIFO en `0x20118` (`IF FLAG0_IN, JUMP (self)`), como debe.
- Ojo: MAME ejecuta este SHARC con su DRC; para comparar frame a frame con nuestro
  intérprete la referencia tiene que ser `mame -nodrc`.

### Last Bronx corre en la máquina 2B (misma fecha)

- `romset` lee el set `lastbrnx` (Export/USA/Japón). `model2a.*` es ya la placa 2B CRX
  (`docs/model2b.md`).
- `build/bin/vf2run <lastbrnx.zip> 3000 --interp --png ...`: logo de SEGA, título y el
  **modo demo en 3D** (Yoko contra Zaimoku en Cross Street) correctos. 3000 frames en
  53 s con el i960 y el SHARC interpretados (unos 57 fps, el ritmo real es 57,5).
- Pendiente de comprobar contra MAME (`-nodrc`) frame a frame.

### Siguiente

1. Revisar la cobertura del attract; hacer otra jugando (Lua de MAME con entradas).
2. Mapa del recompilador para Last Bronx (`lbdis` + cobertura) en lugar de `vf2_map.cpp`.
3. Quitar o adaptar lo propio de VF2 en la máquina y el host (luchadores aleatorios,
   nombres del HUD, fondos de pantalla ancha, ajustes del backup RAM, controles: Last
   Bronx usa Guard/Punch/Kick).
4. Comparar con `mame lastbrnx -nodrc` (capturas y RAM).
5. Velocidad: el SHARC interpretado es lo más caro.

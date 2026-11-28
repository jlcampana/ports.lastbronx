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

### Mapa del recompilador y host (misma fecha)

- Cobertura con nuestro runner (`vf2run --interp --cov`, a velocidad real, en lugar de la
  traza de MAME, que se abandonó): modo demo y cuatro partidas al azar
  (`tools/lb_script.py`): 40 649 instrucciones distintas, todas dentro del análisis estático.
  Sin thunks. Las "aristas fuera de tabla" de dos `switch` son interrupciones (`0xc30`).
- `src/rec/lastbronx_map.cpp` sustituye al mapa de VF2; `make map` lo regenera.
- **Comprobación nativo frente a intérprete**: 20 002 frames de una partida al azar
  (`build/cov/s/1p_2.txt`) idénticos (IP, registros, IRQ, hash de la RAM de trabajo).
  Ojo: `--frames-log` escribe en stderr; la primera comparación (3000 frames, commit
  b6dfcf5) comparó ficheros vacíos y no valía.
- Host (`build/bin/vf2`): ROM `lastbrnx.zip`, título y carpeta de datos de Last Bronx, 4:3
  por defecto, sin el fondo pintado de VF2. Lo propio de VF2 en la máquina, apagado con
  `VF2_FEATURES`. El 3D va en la GPU con Vulkan (RADV) e idéntico al de la CPU.
- Controles: Last Bronx usa los puertos de VF2 en MAME (P 0x01, K 0x02, G 0x04): la
  configuración de mandos de vf2 vale tal cual.

### Velocidad: las esperas del SHARC (misma fecha)

- Con el i960 recompilado, el juego iba justo a 57 fps (98 % ocupado): el SHARC
  interpretado ejecutaba unos 31 M instrucciones/s, el 85 % en la espera de la FIFO
  `DO (0x20123) UNTIL NOT FLAG0_IN` sobre un NOP, y el resto de esperas `IF FLAGn_IN,
  JUMP (self)`.
- `src/core/sharc.cpp` gasta de golpe el resto de la porción de tiempo en esas esperas
  (sus FLAG no cambian dentro de la porción; condiciones en el comentario).
  `LB_SHARC_NOSKIP=1` lo desactiva. Comprobado: 20 002 frames idénticos con y sin él.
- Resultado: la emulación sola a 113 fps (antes 61); en el juego, 4,2 ms por frame
  (antes 29,9).

### Controles y nombre propio (2026-11-28)

- Los botones y las combinaciones (G+P, P+K, G+K, las tres) ya se podían reasignar en
  Controles > Jugador N (de vf2-recomp). Teclado del jugador 1: combinaciones en A, S, D, V.
- Restos de VF2 quitados: el binario es `build/bin/lastbronx`; icono propio «LB»
  (`tools/release/make_icon.py --final red`, dibujado desde cero, sin arte del juego), también
  como icono de la ventana; los textos de la ROM en los 13 idiomas piden `lastbrnx.zip`.
  Quedan nombres de VF2 en los paquetes de Mac/Windows/Deck (`VirtuaFighter2`, el bundle id)
  y en las herramientas de desarrollo (`vf2run`, `vf2dis`...): se tocan al empaquetar.

### Intro de Saturn (2026-11-28)

- El vídeo del usuario (`assets/video/intro.mkv`, VP9 + AAC) se convierte con `tools/intro.sh` a
  MPEG-1 1440x1080 + MP2 (`intro.mpg`, ~190 MB) y lo reproduce `src/host/intro.cpp` con pl_mpeg
  (MIT, un solo fichero, sin dependencias: vale igual en la Deck). Las cabeceras de FFmpeg no
  están instaladas y en la Deck no estaría garantizado.
- Al arrancar (Extras > Intro de Saturn al arrancar, guardado como `saturn_intro`) y desde
  Extras > Ver la intro de Saturn. Cualquier tecla, botón o clic la salta. Imagen 4:3 con bandas,
  sonido en un stream propio al volumen general.
- Comprobado: va a tiempo real (21,7 s de vídeo en 21,7 s), ~8 ms de decodificación por paso en
  el i5-6500; `LB_INTRO_SHOT=f.bmp` guarda la imagen a los 15 s.
- Ojo al probar con `timeout`: el SIGTERM llega a SDL como salir y la intro se corta.

### START TO SKIP con la fuente del juego (2026-11-28)

- Los textos del HUD (STAGE 1, FREE PLAY, PRESS START BUTTON) son de la capa de tiles, no 3D: letras
  de 8x16, dos tiles de 8x8 compartidos entre letras. La rutina 0x2bdf8 escribe una letra con la tabla
  de la RAM 0x56c1a0 (A-Z, 0-9: tile de arriba y de abajo); 0x2beb0 escribe una cadena ASCII.
- Los tiles 0x500-0x65b (la fuente del HUD y más) son una copia de la ROM de datos desde 0xa06150
  (0x02a06150 en el mapa). `intro::game_text` monta el rótulo leyendo la ROM del jugador con la tabla
  (índices) en el código; los colores, medidos en un combate (naranja a amarillo y borde azul oscuro).
- En la intro: «START TO SKIP» abajo, a escala entera de la letra del arcade, parpadeando.

### Red Eye jugable (2026-11-28)

- Código del arcade (revistas): acabar el juego con los 8 en la misma placa y, en la selección,
  →→←←↑↓↑↓↑↓; se ríe y el luchador elegido pasa a ser Red Eye. En la ROM, la cadena «RRLLUDUDUD» en
  0x502b70 (.data); 0x24830 avanza el código con cada movimiento del cursor (0x248e0 L, 0x24910 R,
  0x24940 U, 0x24990 D) solo si 0x56bd90 != 0, y al completarlo pone +0x54 de la ficha del jugador
  (0x56b9c0 + jugador·0x60) y suena la risa. 0x252b8 lo lee al elegir.
- 0x56bd90 lo calcula 0x278f0: 1 si los 8 contadores de partidas acabadas por luchador de la RAM con
  batería (0x1d00394 + i·4; el 9.º, 0x1d003b4, es Red Eye) son distintos de 0. 0x56bd94, otro secreto
  sin mirar: además Red Eye acabado y más de 99 días de funcionamiento (0x1d00390 cuenta días).
- `model2a::set_red_eye` escribe cada frame 0x56bd90 = 1 y, en modo «siempre», el +0x54 del jugador; la
  RAM con batería no se toca (quitar la opción deja el arcade como estaba). Extras > Red Eye: No / Con el
  código / Jugador 1 / Jugador 2 / Los dos (`red_eye` en settings.ini). `vf2run --red-eye N`.
- Comprobado con capturas: sin desbloquear el código no hace nada; con el modo 1 y el código, o con el
  modo «siempre», el jugador 1 es Red Eye; 30 000 frames de partida al azar con él sin problemas.
- Ojo: `vf2run --ko` usa direcciones de VF2 (0x50002b, 0x510980): en Last Bronx no vale.

### Trucos de las revistas (2026-11-28)

Fuentes: GameSpot y GameFAQs (arcade, Saturn y PC; GameFAQs no deja leerla a herramientas),
gaminghell.co.uk (Saturn), la página oficial de SEGA AGES 2500 Vol.24 (ages.sega.jp/vol24/secret.html)
y el análisis de Game Watch (2006-07-27). Del arcade:

- **Red Eye**: hecho (arriba).
- **Armas de broma** («アーケード版にもある裏技», según SEGA): Start 13 veces en la selección y elegir. En
  la ROM: Start suma 1 al +0x4c de la ficha del jugador (0x25280); 0x25188 lo compara con 13 y al
  elegir se pone +0x50 (el arma). `model2a::set_joke_weapons` escribe 13 cada frame; Extras > Armas de
  broma (No / Jugador 1 / Jugador 2 / Los dos, `joke_weapons`); `vf2run --joke M`. Comprobado con
  capturas: Joe con mazorcas de maíz, Red Eye con papardas.
- **Traje alternativo**: mantener Start al elegir (0x532950, bits 4 y 5 al elegir: +0x1c). Ya está en
  el juego; no hace falta opción.
- **Cara grande** tras muchas victorias seguidas (la selección se acerca a la cara): del juego, sin
  opción.
- **Gris / metal**: en el arcade solo el clon del escenario especial (Brilliant Room). El modelo se
  carga con un modo en g3 (0x249e0 lo guarda en +0x5c); el combate del clon pasa 0x56bd94 + 1 (1 gris,
  2 metal, según el secreto de 0x56bd94). Forzar +0x5c del jugador en un escenario normal deja a los
  luchadores invisibles (solo la sombra): necesita lo que monta ese escenario. Pendiente, si se quiere.
- De Saturn, PC y PS2 (no del arcade): EXTRA SETTING de PS2 (cabeza grande, arma grande, invencible,
  doble vida, «home run», gris), músicas arregladas, retratos; no están en esta ROM.

### Pantalla ancha (2026-11-28)

- vf2-recomp ya ensanchaba el 3D (Hor+): `model2_video` abre a los lados las ventanas que cubren toda la
  pantalla (`set_ext`, el viewport y sus planos de recorte), el HUD de tiles queda en 4:3 en el centro.
  Pero solo las de 0 a 495: los combates de Last Bronx usan x de 8 a 506 (y de 90 a 474), así que no se
  ensanchaban. Ahora vale toda ventana de 490 columnas o más. `LB_VP_LOG=1` lista los viewports.
- Comprobado con vf2run en 16:9 y 21:9 (demo, partidas al azar en Cross Street y Tears Bridge) y en el
  juego con el 3D en la GPU: los escenarios siguen hasta los bordes, sin huecos a la vista. El logo de
  SEGA, el título y la selección (ventanas más pequeñas o solo 2D) se quedan en 4:3 con bandas.
- La forma de imagen vuelve a «Ajustar» por defecto (la de la ventana o la pantalla), y 16:10 en la Deck,
  como en vf2-recomp. Pantalla > Forma de la imagen la cambia (4:3 para el original).
- Por mirar: si en algún escenario o cámara (repeticiones, finales) el juego deja de mandar objetos que
  caen fuera del 4:3.

### Comparación con MAME frame a frame (2026-11-28)

- `tools/mame_snap.sh <carpeta> <frames>` saca de `mame lastbrnx -nodrc` (0.289, Lua) la captura, las
  RAM de la placa y los registros del i960 al acabar esos frames, con los nombres de `vf2run --dump`;
  `tools/compare.py` las compara. `SCRIPT_EVENTS=<carpeta>/script_events.txt` mete en MAME las entradas
  de un guion de `vf2run --script`, en el mismo frame. MAME va al 60 % de la velocidad real sin DRC.
- Los frames de vf2run y los de MAME se corresponden sin desfase. Hay que usar `vf2run --sound`: sin la
  placa de sonido (68000 parado) el i960 toma otros caminos de espera y los registros no cuadran.
- Modo demo, 12 000 frames (i960 recompilado): **imagen idéntica** en 1000, 3000, 5000, 7000, 9000 y
  12 000; tile RAM, paleta, colorxlat, backup y buffer RAM idénticas.
- Partida al azar de un jugador (`tools/lb_script.py 1p 7 6000`: monedas, selección, Cross Street,
  continuar, Tears Bridge): imagen y las mismas RAM idénticas en los seis frames comprobados.
- En la RAM de trabajo difieren siempre 40-80 palabras, sin crecer con el tiempo:
  - `0x5c1660-0x5c18a0`, `0x532938`, `0x541ef0-0x541f40`: lecturas de un temporizador de la placa. El
    bucle principal (`0x1408`) pone `0xfffff` en `0xf00000` y en `0x5c1660/64`; el juego guarda
    cuánto contó (medidas de tiempo, `g7` ~ `0xf7xxx`). Difieren en unas pocas cuentas porque los
    ciclos no son exactos al de MAME; el juego no decide nada con ellas.
  - `0x5302dc-0x5303a0`: restos de la pila por debajo del puntero actual (y por eso a veces los
    registros locales y el `ip` dentro de la espera del vblank).
- Sin comparar todavía: el sonido (`tools/sound_compare.py` necesita la salida de MAME por Lua) y
  más escenarios y luchadores.

### Repo público, builds y releases (2026-11-28)

- Repo: <https://github.com/jlcampana/recomp.lastbronx> (fork de vf2-recomp, enlazado en el README).
  Fuera `.github/FUNDING.yml` (era el de mr-finster). El README dice qué ROMs hacen falta y cómo
  sacar la intro de Saturn del vídeo de YouTube (`tools/intro.sh` acepta el mp4 o la URL, con yt-dlp).
- Sin `intro.mpg` el juego arranca sin más (comprobado: directo al modo demo).
- Builds:
  - `tools/linux/deps.sh` + `tools/linux/build.sh`: nativo con las bibliotecas del sistema.
  - `tools/deck/deps.sh` (podman o docker y la imagen del Steam Runtime 3 sniper) +
    `tools/deck/build.sh`: el paquete de la Deck (-O3, x86-64-v3, tune znver2, sin FMA).
  - `tools/linux/build.sh --release`: el de Linux genérico (-O2), en el mismo contenedor.
  - Los dos en `tools/release/container.sh` + `inside.sh` (antes `tools/deck/inside.sh` de vf2).
- Paquete `LastBronx/`: `lastbronx`, `lib/libSDL3.so.0`, `assets/`, `roms/`, `LastBronx.sh`,
  `instalar.sh`, `steam-art.py` (de steamdeck.ports), `convertir-intro.sh`, `LEEME.txt`, `LICENSES.txt`.
- `instalar.sh`: copia a `~/Games/LastBronx` (o la SD en la Deck) sin pisar lo del jugador, `--rom`,
  `--intro`, lo añade a Steam (steamos-add-to-steam con Steam abierto en la Deck; si no,
  shortcuts.vdf con Steam cerrado) y pone las imágenes de SteamGridDB (juego 5245248), que descarga
  del CDN al instalar (no van en el repo ni en el paquete).

### Siguiente

1. Comparar con MAME (hecho: imagen idéntica en demo y partida; falta el sonido).
2. Probar en la Steam Deck (CPU más lenta); si no llega, recompilar el SHARC. Después,
   integrarlo en `~/Projects/steamdeck.ports` (paquete con nombre propio).
3. Más cobertura jugando (todos los luchadores y escenarios).
4. Navegar con el mando por el menú de servicio (falta la marca de modo test en RAM).
5. Nombres de las tablas de monedas #2-26.

### Ideas del usuario (2026-11-28)

- **Pantalla ancha** en lugar de 4:3 (hecho, ver arriba). `vf3-recomp` lo hace (`ref/vf3-recomp/docs/step4-game.md`,
  «Widescreen»): los viewports que cubren toda la pantalla se ensanchan a la forma de la imagen
  (Hor+) con los planos laterales del recorte; el HUD se queda en 4:3. En Model 2 los fondos son
  polígonos 3D (no hay tilemap como en Model 3), así que ensanchar el viewport y el recorte del
  geometrizador (SHARC) debería bastar; falta ver qué deja fuera el propio juego al decidir qué
  objetos manda dibujar. vf2-recomp lo resolvió con fondos pintados (lo que apagamos con
  `VF2_FEATURES`).
- **Opciones propias en el menú del juego**, más allá de los ajustes del arcade.
- **La intro anime de la versión de Saturn** (hecho, ver arriba): el usuario pasará su copia del juego. Hay que ver el
  formato del vídeo en el disco (probablemente Sega FILM/Cinepak) y reproducirlo antes del
  arranque o desde el menú; sin incluir nada del disco en el repo.
  Ya está en `assets/video/intro.mkv` (sin versionar): 60 s, VP9 1920x1440 (4:3, 30 fps,
  reescalado) y AAC estéreo 44,1 kHz. Para reproducirlo: FFmpeg (libavformat/libavcodec,
  LGPL, enlazado dinámico; en la Deck, dentro del Steam Runtime) o libvpx + un decodificador
  AAC. Alternativa sin dependencias: recodificarlo a un formato sencillo al instalar.
- **Desbloquear al jefe final (Red Eye) como luchador** (hecho, ver arriba): en el arcade no se puede elegir. Buscar la
  tabla de la selección de personaje y el número del jefe (como el «luchador secreto» de
  vf2-recomp, que pone a Dural en el hueco de Akira), y comprobar que sus movimientos y su
  escenario funcionan con un jugador humano.

# Los programas SHARC de Last Bronx

No hay ROM aparte para el SHARC: el i960 sube dos programas SHARC desde su propia ROM
al arrancar. `build/cmake/sharcdis build/rom/maincpu.bin copro|geo [salida.bin]` los
extrae y desensambla (desensamblador de MAME).

## Coprocesador (`copro`): el SHARC que MAME emula

Función i960 `0x98d0`:

1. `0x980000` ← bit 31 (SHARC parado, empieza la subida); `0x980020` ← 0 (banco).
2. IOP externo del SHARC (`0x8c0000`, cada registro escrito en dos medias palabras):
   `0x8c003c` ← `0x6716`, DMA6: índice interno (`0x8c0100`) 0 → PM `0x20000`,
   modificador 1, cuenta N/3, control (`0x8c0070`) `0xa1` = DMA activa, empaquetado
   16/48 con la media palabra baja primero.
3. N medias palabras (N en la ROM `0x133dc` = 19 698) desde la ROM `0x99f8` al buffer
   EPB0 (`0x8c0010`).
4. `0x980000` ← 0: el SHARC arranca; espera el bit 0 de `0x980004` y manda `8` por la
   FIFO `0x884000`.

Resultado: 6 566 instrucciones de 48 bits en PM `0x20000-0x219a5`. La tabla de vectores
está en `0x20000` (reset en `0x20004`: `MODE1`, `MODE2`, inicialización de registros).

## Geometrizador (`geo`): no lo usa MAME

Función i960 `0x6bc0`: llena `bufferram` (`0x900000`) con `0x07800f0f`, pone el bit 31
de `0x980008` (`geo_ctl1`) y configura un segundo IOP en `0x840000` con el mismo patrón
(`0x3100`, DMA6 `0xa1`). Después sube 0x2856 = 10 326 medias palabras desde la ROM
`0x1b10` a `0x804000` (`geo_prg`): 3 442 instrucciones SHARC.

En Model 2B-CRX el geometrizador también es un SHARC. MAME (y Keisho) lo emulan a alto
nivel (`geo_prg_w` cuenta las palabras y las descarta), y el juego funciona así.

## Para el port

- `copro`: hay que ejecutarlo. Opciones: el intérprete SHARC de MAME (BSD-3, como hizo
  vf2-recomp con el TGP de MAME) o, por velocidad, recompilarlo (6 566 instrucciones,
  sin código automodificable conocido).
- `geo`: el geometrizador a alto nivel de MAME/vf2-recomp; el programa sirve de
  referencia si algo no cuadra.

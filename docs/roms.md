# ROMs de Last Bronx (Model 2B CRX)

Sets en `/run/media/pandi/Roms/isos.ports/lastbrox/`:

| Zip | Contenido |
| --- | --- |
| `lastbrnx_mame0228.zip` | Set completo de MAME: datos + programa Export, US (`lastbrnxu/`) y JP (`lastbrnxj/`) |
| `lastbrnx.zip` | Datos + programa Export (nombres cortos `ep`/`mp`) |
| `lastbrnxj.zip` | Datos + programa JP |
| `lastbexp.zip` | Solo el programa Export (+ un `readme.html` de una web de ROMs) |

Las ROMs de datos (`mpr-*`) son idénticas en todos los sets (mismo SHA1).

## Regiones

`tools/romset.py` las escribe en `build/rom/`. Las regiones de 32 bits se
montan con `ROM_LOAD32_WORD`: la ROM de offset 0 da los bits 0-15 y la de
offset 2 los bits 16-31, en little-endian (como las lee el i960).

| Región | Tamaño | ROMs | Dirección i960 |
| --- | --- | --- | --- |
| `maincpu` | 1 MB | `epr-19061a.15` + `epr-19062a.16` (Export) | `0x00000000` |
| `main_data` | 16 MB | `mpr-19050.11`+`19051.12` (0x000000), `19048.9`+`19049.10` (0x800000) | `0x02000000` |
| `polygons` | 8 MB | `mpr-19052.17` + `19053.21` | la lee el coprocesador / geometrizador |
| `textures` | 8 MB (4 MB usados) | `mpr-19055.27` + `19054.25` | ídem |
| `audiocpu` | 512 KB | `mpr-19056.31` | 68000 (16 bits big-endian; `romset.py` la deja tal cual) |
| `samples` | 8 MB | `mpr-19057.32` (0x000000), `19058.34` (0x400000) | SCSP |

Versiones del programa:

| Versión | ROMs | SHA1 |
| --- | --- | --- |
| Export rev. A (base) | `epr-19061a.15` / `epr-19062a.16` | `fa63081b…` / `a85ca36a…` |
| US rev. A | `epr-19059a.15` / `epr-19060a.16` | `c6b7a578…` / `a0904c97…` |
| JP rev. A | `epr-19046a.15` / `epr-19047a.16` | `e57320ac…` / `87214f28…` |

No hay ROM de programa para el SHARC: el i960 le sube el programa a través de
`0x008c0000` (IOP externo) y `0x00804000` (`geo_prg`), así que está dentro de
`maincpu` o de `main_data`. Hay que localizarlo.

El billboard (Z80, `epr-18022.ic2`) que lista MAME no hace falta.

## Programa i960 (Export)

Registro de arranque (i960 KA/KB, primeras palabras en `0x0`):

| Campo | Valor |
| --- | --- |
| SAT | `0x00000000` |
| PRCB | `0x000000b0` |
| IP inicial | `0x00000730` |
| Pila de interrupciones (PRCB+24) | `0x00530000` (en `workram`) |

- Ocupa hasta `~0xF6180`; el resto es `0xFF`.
- Contiene las cadenas de error de fallos del i960 (`SYSTEM PROCEDURE ENTRY
  ERROR %08x %08x`, `Trace Faults…`), con formato tipo `printf`. Parece C
  compilado, lo que facilita la recompilación.

## Mapa de memoria del i960 (Model 2B CRX, según MAME)

| Rango | Uso |
| --- | --- |
| `0x00000000-0x001fffff` | ROM de programa |
| `0x00200000-0x0023ffff` | RAM (2B) |
| `0x00500000-0x005fffff` | RAM de trabajo |
| `0x00800000-0x00803fff` | Geometrizador |
| `0x00804000-0x00807fff` | `geo_prg` (programa/FIFO del SHARC) |
| `0x00880000-0x00887fff` | Puerto de función y FIFO del coprocesador |
| `0x008c0000-0x008c0fff` | IOP externo del SHARC |
| `0x00900000-0x0091ffff` | `bufferram` (espejos hasta 0x97ffff) |
| `0x00980000-0x0098003f` | Control: coprocesador, FIFO, vídeo, id TGP |
| `0x009c0000` | UART i8251 |
| `0x00e00000` | Control de CPU (estados de espera) |
| `0x00e80000-0x00e80007` | Petición, ACK y habilitación de IRQ |
| `0x00f00000-0x00f0000f` | Temporizadores |
| `0x01000000-0x010fffff` | Tilemaps (System 24): tiles, sincronización y caracteres |
| `0x01800000-0x01803fff` | Paleta |
| `0x01810000-0x0181bfff` | Traducción de color |
| `0x0181c000` | zclip 3D |
| `0x01a00000` | Placa de comunicaciones |
| `0x01c00000-0x01c0001f` | E/S 315-5649 (controles) |
| `0x01d00000-0x01d03fff` | SRAM de respaldo |
| `0x02000000-0x03ffffff` | `main_data` |
| `0x10000000-0x101fffff` | Modo de render |
| `0x11000000-0x113fffff` | RAM de texturas 0/1 |
| `0x11400000-0x1140ffff` | RAM de luminancia |

Direcciones conocidas (de `Keisho/data/games.xml`, versión Export): victorias
de P1 `0x0056bc18`, de P2 `0x0056bc1c`, créditos `0x0056ced0`.

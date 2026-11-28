# Last Bronx Recomp

**Last Bronx / Tokyo Bangaichi** (SEGA, 1996, Model 2B CRX) como juego nativo para Linux (y
después Steam Deck): el programa del i960 de la placa, recompilado a código nativo a partir de
tu ROM, y el resto de la placa (SHARC, geometrizador, renderer, tiles, sonido) como código
propio o portado de MAME. Fork de [vf2-recomp](https://github.com/mr-finster/vf2-recomp).

> No incluye nada del juego. Necesitas tu propio volcado: el set `lastbrnx` de MAME
> (`lastbrnx.zip`; vale la versión Export, USA o Japón).

## Compilar

Fedora: `sudo dnf install gcc-c++ make SDL3-devel freetype-devel zlib-ng-compat-devel`.

```sh
make -j$(nproc)          # build/bin/lastbronx (el juego) y las herramientas
```

## Jugar

```sh
build/bin/lastbronx /ruta/a/lastbrnx.zip
```

### Intro de Saturn (opcional)

La versión de Saturn trae una intro de anime. Si tienes el vídeo, conviértelo con
`tools/intro.sh tu_video.mkv assets/video/intro.mpg` (necesita `ffmpeg`; también vale dejar
`intro.mpg` en la carpeta de datos). El juego la pone al arrancar (cualquier tecla o botón la
salta) y en **Extras** se puede ver o desactivar.

Los gráficos van por la API GPU de SDL3, que en Linux usa Vulkan. El 3D se dibuja en la GPU
y se compara al arrancar con el de la CPU, píxel a píxel.

## Estado

| Parte | Estado |
| --- | --- |
| i960: recompilado a nativo con el mapa de Last Bronx | Funciona; idéntico al intérprete en los frames comprobados |
| SHARC (coprocesador): intérprete de MAME, con las esperas de las FIFOs saltadas | Funciona; idéntico sin el salto. Un frame cuesta ~4 ms (i5-6500) |
| Modo demo, partidas, 3D, 2D | Funcionan |
| Comparación con MAME frame a frame | Imagen y RAM idénticas en demo (12 000 frames) y en una partida (`tools/mame_snap.sh`) |
| Menú, mandos | Los de vf2-recomp; ajustes del arcade, botones y combinaciones reasignables |
| Pantalla ancha | 16:9, 21:9 o la forma de la ventana: el 3D se ensancha, el HUD queda en 4:3 |
| Extras | Intro de Saturn (el vídeo del jugador), Red Eye jugable, armas de broma |
| Steam Deck | Pendiente |

Documentación técnica en `docs/` (empieza por `docs/plan.md` y `docs/registro.md`).

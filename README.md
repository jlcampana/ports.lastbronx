# Last Bronx Recomp

**Last Bronx / Tokyo Bangaichi** (SEGA, 1996, Model 2B CRX) como juego nativo para Linux y Steam
Deck: el programa del i960 de la placa, recompilado a código nativo a partir de tu ROM, y el resto
de la placa (SHARC, geometrizador, renderer, tiles, sonido) como código propio o portado de MAME.

Es un **fork de [vf2-recomp](https://github.com/mr-finster/vf2-recomp)** (Virtua Fighter 2 en
Model 2A, de mr-finster): de ahí vienen el recompilador del i960, el renderer, el sonido y el host
(menú, mandos, pantalla ancha). Aquí la máquina pasa a Model 2B (con el SHARC en lugar del TGP) y
todo se adapta a Last Bronx.

> Proyecto de aficionados, no oficial: ni hecho, ni aprobado, ni soportado por SEGA.
> **No incluye nada del juego**: necesitas tu propio volcado de la recreativa.

*English, in short: an unofficial native Linux / Steam Deck port of SEGA's Last Bronx arcade game,
forked from vf2-recomp. Bring your own MAME `lastbrnx.zip`. Downloads in
[Releases](https://github.com/jlcampana/recomp.lastbronx/releases).*

## Las ROMs

Hace falta el set de MAME **`lastbrnx`** (`lastbrnx.zip`, Last Bronx Export rev. A):

| Qué | Ficheros (MAME) |
| --- | --- |
| Programa del i960 (Export, el que usa el port) | `epr-19061a.15`, `epr-19062a.16` |
| Datos, 3D, texturas, sonido (comunes a todas las versiones) | `mpr-19048.9` … `mpr-19058.34` |

- También valen las versiones de **USA** (`epr-19059a/19060a`, set `lastbrnxu`) o **Japón**
  (`epr-19046a/19047a`, set `lastbrnxj`) si su programa está en el zip: el juego elige la primera
  que encuentre entera (Export si están todas, como en un set *non-merged* o *merged* de MAME).
- Los ficheros se reconocen por su CRC, no por su nombre.
- El billboard (`segabill.zip`) que pide MAME **no** hace falta.

El juego lee `roms/lastbrnx.zip` junto al programa (o el zip que le pases por la línea de
órdenes); si no lo encuentra, te deja elegirlo con un selector de ficheros y lo copia ahí.

## Jugar (releases)

En [Releases](https://github.com/jlcampana/recomp.lastbronx/releases) hay dos paquetes:

- `LastBronx-<versión>-steamdeck.tar.gz`: optimizado para la CPU de la Steam Deck (Zen 2).
- `LastBronx-<versión>-linux-x86_64.tar.gz`: para cualquier PC Linux x86-64.

Los dos van compilados contra el Steam Runtime de Valve (llevan su SDL3), así que funcionan en
SteamOS y en casi cualquier distribución con Vulkan. Para instalarlo:

```sh
tar xzf LastBronx-*-steamdeck.tar.gz     # o el de linux-x86_64
cd LastBronx
./instalar.sh --rom /ruta/a/lastbrnx.zip
```

`instalar.sh` lo copia a `~/Games/LastBronx` (en la Deck pregunta si lo quieres en la tarjeta SD),
lo añade a **Steam** como juego nativo (sin Proton) con las imágenes de
[SteamGridDB](https://www.steamgriddb.com/game/5245248) (portada, cabecera, fondo, logo e icono,
que descarga al instalar) y, en un PC, al menú de aplicaciones. Al actualizar, tus ajustes, la ROM
y la intro se quedan. `./instalar.sh --help` para el resto de opciones. Más detalles (controles,
extras) en el `LEEME.txt` del paquete.

## La intro de anime de Saturn (opcional)

La versión de Saturn de Last Bronx tenía una intro de anime. El juego la reproduce al arrancar si
encuentra `assets/video/intro.mpg` (cualquier tecla o botón la salta; en **Extras** se puede ver o
desactivar). No va en el repo ni en los paquetes:

1. Descarga el vídeo de YouTube <https://youtu.be/nI23Gm2jvAE> **en mp4** (por ejemplo con
   [yt-dlp](https://github.com/yt-dlp/yt-dlp): `yt-dlp -f "bv*[ext=mp4]+ba[ext=m4a]" --merge-output-format mp4 -o intro.mp4 https://youtu.be/nI23Gm2jvAE`).
2. Conviértelo al formato que reproduce el juego (MPEG-1 con sonido MP2, 1440x1080) con `ffmpeg`:
   en el paquete, `./convertir-intro.sh intro.mp4`; en el repo, `tools/intro.sh intro.mp4`. Lo deja
   en `assets/video/intro.mpg` (unos 190 MB).

Con `yt-dlp` y `ffmpeg` instalados se puede hacer todo de una vez:
`./instalar.sh --intro https://youtu.be/nI23Gm2jvAE` (o `tools/intro.sh <url>`). En la Steam Deck
no suele haber `ffmpeg`: conviértelo en un PC y copia `intro.mpg` a `assets/video/` del juego.

## Compilar

### Linux (para tu máquina)

```sh
tools/linux/deps.sh      # dependencias: compilador, make, SDL3, FreeType, zlib (y ffmpeg + yt-dlp)
tools/linux/build.sh     # build/bin/lastbronx y las herramientas
build/bin/lastbronx /ruta/a/lastbrnx.zip
```

`deps.sh` conoce Fedora, Debian/Ubuntu, Arch y openSUSE (SDL3 hace falta en versión 3.2 o
posterior: Ubuntu 25.04, Debian 13, Fedora 42 o más nuevas). A mano, en Fedora:
`sudo dnf install gcc-c++ make SDL3-devel freetype-devel zlib-ng-compat-devel`, y `make -j$(nproc)`.

### Steam Deck (y el paquete de Linux)

```sh
tools/deck/deps.sh              # podman (o docker) y la imagen del Steam Runtime 3 «sniper» (~2 GB)
tools/deck/build.sh             # build/release/LastBronx-<v>-steamdeck.tar.gz
tools/linux/build.sh --release  # build/release/LastBronx-<v>-linux-x86_64.tar.gz
```

Los dos paquetes se compilan en el contenedor del SDK del Steam Runtime de Valve (con SDL3 3.4 y
FreeType compilados ahí), igual que los de vf2-recomp, para que el binario funcione con las
bibliotecas de cualquier Steam. `LB_VERSION=v0.1.0` fija la versión que muestra el menú.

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
| Steam Deck | Paquete e instalador; pendiente de probar en la Deck |

Documentación técnica en `docs/` (empieza por `docs/plan.md` y `docs/registro.md`).

## Licencia

MIT (`LICENSE`), como vf2-recomp. El código de MAME conserva su BSD-3-Clause; el resto de
terceros, en `third_party/README.md`. Last Bronx es © SEGA.

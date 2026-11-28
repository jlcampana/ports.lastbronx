> **This repository has moved** to the [ports.m2](https://github.com/jlcampana/ports.m2) monorepo:
> the game is now in [`games/lastbronx`](https://github.com/jlcampana/ports.m2/tree/main/games/lastbronx),
> with its history, and its new releases are tagged `lastbronx-v*` there. This repository is archived;
> its releases stay available below.

# Last Bronx Recomp

**Last Bronx / Tokyo Bangaichi** (SEGA, 1996, Model 2B CRX) as a native game for Linux and the
Steam Deck: the board's i960 program, recompiled to native code from your ROM, and the rest of the
board (SHARC, geometrizer, renderer, tiles, sound) as our own code or ported from MAME.

It is a **fork of [vf2-recomp](https://github.com/mr-finster/vf2-recomp)** (Virtua Fighter 2 on
Model 2A, by mr-finster): the i960 recompiler, the renderer, the sound and the host (menu, gamepads,
widescreen) come from there. Here the machine becomes a Model 2B (a SHARC instead of the TGP) and
everything is adapted to Last Bronx.

> An unofficial fan project: not made, approved or supported by SEGA.
> **No game files are included**: you need your own dump of the arcade game.

## ROMs

You need MAME's **`lastbrnx`** set (`lastbrnx.zip`, Last Bronx Export rev. A):

| What | Files (MAME names) |
| --- | --- |
| i960 program (Export, the one the port is built on) | `epr-19061a.15`, `epr-19062a.16` |
| Data, 3D, textures, sound (shared by every version) | `mpr-19048.9` … `mpr-19058.34` |

- The **USA** (`epr-19059a/19060a`, set `lastbrnxu`) or **Japan** (`epr-19046a/19047a`, set
  `lastbrnxj`) programs work too if they're in the zip: the game uses the first complete version it
  finds (Export when there are several, as in a *non-merged* or *merged* MAME set).
- Files are recognised by their CRC, not their names.
- The billboard (`segabill.zip`) that MAME asks for is **not** needed.

The game reads `roms/lastbrnx.zip` next to the program (or a zip given on the command line); if it
isn't there, it lets you pick it with a file picker and copies it there.

## Playing (releases)

[Releases](https://github.com/jlcampana/ports.lastbronx/releases) has two packages:

- `LastBronx-<version>-steamdeck.tar.gz`: tuned for the Steam Deck's CPU (Zen 2).
- `LastBronx-<version>-linux-x86_64.tar.gz`: for any x86-64 Linux PC.

Both are built against Valve's Steam Runtime (and carry their own SDL3), so they run on SteamOS and
on almost any distribution with Vulkan. To install:

```sh
tar xzf LastBronx-*-steamdeck.tar.gz     # or the linux-x86_64 one
cd LastBronx
./install.sh --rom /path/to/lastbrnx.zip
```

`install.sh` copies the game to `~/Games/LastBronx` (on the Deck it asks whether you want it on
the SD card), adds it to **Steam** as a native game (no Proton) with the
[SteamGridDB](https://www.steamgriddb.com/game/5245248) artwork (cover, header, hero, logo and icon,
downloaded at install time) and, on a PC, to the applications menu. When updating, your settings,
ROM and intro are kept. `./install.sh --help` lists the other options. More details (controls,
extras) in the package's `README.txt`.

## The Saturn anime intro (optional)

The Saturn version of Last Bronx had an anime intro. The game plays it at start-up if it finds
`assets/video/intro.mpg` (any key or button skips it; **Extras** in the menu plays it again or turns
it off). It isn't in the repo or the packages:

1. Download the YouTube video <https://youtu.be/nI23Gm2jvAE> **as mp4** (for example with
   [yt-dlp](https://github.com/yt-dlp/yt-dlp): `yt-dlp -f "bv*[ext=mp4]+ba[ext=m4a]" --merge-output-format mp4 -o intro.mp4 https://youtu.be/nI23Gm2jvAE`).
2. Convert it to the format the game plays (MPEG-1 with MP2 sound, 1440x1080) with `ffmpeg`: in
   the package, `./convert-intro.sh intro.mp4`; in the repo, `tools/intro.sh intro.mp4`. It writes
   `assets/video/intro.mpg` (about 190 MB).

With `yt-dlp` and `ffmpeg` installed, both steps at once:
`./install.sh --intro https://youtu.be/nI23Gm2jvAE` (or `tools/intro.sh <url>`). The Steam Deck
usually has no `ffmpeg`: convert it on a PC and copy `intro.mpg` to the game's `assets/video/`.

## Building

### Linux (for your own machine)

```sh
tools/linux/deps.sh      # dependencies: compiler, make, SDL3, FreeType, zlib (and ffmpeg + yt-dlp)
tools/linux/build.sh     # build/bin/lastbronx and the tools
build/bin/lastbronx /path/to/lastbrnx.zip
```

`deps.sh` knows Fedora, Debian/Ubuntu, Arch and openSUSE (SDL3 3.2 or later is needed: Ubuntu
25.04, Debian 13, Fedora 42 or newer). By hand, on Fedora:
`sudo dnf install gcc-c++ make SDL3-devel freetype-devel zlib-ng-compat-devel`, then `make -j$(nproc)`.

### Steam Deck (and the Linux package)

```sh
tools/deck/deps.sh              # podman (or docker) and the Steam Runtime 3 "sniper" image (~2 GB)
tools/deck/build.sh             # build/release/LastBronx-<v>-steamdeck.tar.gz
tools/linux/build.sh --release  # build/release/LastBronx-<v>-linux-x86_64.tar.gz
```

Both packages are built in the container of Valve's Steam Runtime SDK (with SDL3 3.4 and FreeType
built there), as vf2-recomp's are, so the binary runs with the libraries every Steam install has.
`LB_VERSION=v0.1.0` sets the version shown in the menu.

## Status

| Part | Status |
| --- | --- |
| i960: recompiled to native code with Last Bronx's code map | Works; identical to the interpreter in the frames checked |
| SHARC (coprocessor): MAME's interpreter, skipping its FIFO wait loops | Works; identical without the skip. A frame costs ~4 ms (i5-6500) |
| Attract mode, games, 3D, 2D | Work |
| Frame-by-frame comparison with MAME | Picture and RAM identical in attract mode (12,000 frames) and in a game (`tools/mame_snap.sh`) |
| Menu, gamepads | vf2-recomp's; arcade settings, remappable buttons and button combinations |
| Widescreen | 16:9, 21:9 or the window's shape: the 3D is widened, the HUD stays 4:3 |
| Extras | Saturn intro (the player's video), playable Red Eye (his own "?" place at the select), joke weapons |
| Steam Deck | Package and installer; not yet tested on a real Deck |

Technical documentation in `docs/` (start with `docs/plan.md` and `docs/worklog.md`).

## License

MIT (`LICENSE`), as vf2-recomp. MAME's code keeps its BSD-3-Clause license; the other third-party
code is listed in `third_party/README.md`. Last Bronx is © SEGA.

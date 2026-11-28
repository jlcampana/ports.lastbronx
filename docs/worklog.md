# Worklog

## 2026-11-27

- Read `objetivo.md`. Decisions: Vulkan for graphics; gamepads (looking at how vf3-recomp,
  Keisho and the `steamdeck.ports` ports do it; the first two use SDL).
- Analysed the ROM sets: three versions of the i960 program (Export, US, JP) on the same data.
  Base chosen: Export. See `docs/roms.md`.
- `tools/romset.py`: puts the regions together in `build/rom/`, checking SHA1s.
- Read the i960's boot record: IP `0x730`, PRCB `0xb0`.
- References in `ref/`: vf3-recomp (MIT), Keisho (GPLv3), MAME's `model2` driver.

### Disassembler and analysis (same day)

- Found **vf2-recomp** (MIT, same author as vf3-recomp): Virtua Fighter 2 on Model 2A, with the
  i960 recompiled (SLJIT at start-up, or C++ for development), and the rest of the board ported
  from MAME (BSD-3): i960, 68000, SCSP, Model 2 geometrizer and renderer, System 24 tiles. It's
  the natural base: Model 2B changes the coprocessor (a SHARC instead of the TGP). Cloned into
  `ref/vf2-recomp`.
- Taken from vf2-recomp: the MAME shim, the i960 decoder and analyser; from MAME the i960 core
  and its disassembler; SLJIT. See `third_party/README.md`.
- `tools/lbdis.cpp`: disassembler (MAME's) and analysis: processor tables, IAC reinitialisation,
  pointers in the ROM, linear sweep, `switch` tables, leaf returns. Results and program details
  in `docs/i960.md`.
- `tools/lbcov.cpp` + `tools/cobertura.sh`: real coverage with MAME's debugger. Started a 120 s
  run of attract mode (about 3 h).

### SHARC programs (same day)

- Found in the i960's ROM: the coprocessor's (`0x99f8`, 6,566 instructions) and the
  geometrizer's (`0x1b10`, 3,442). `tools/sharcdis.cpp` extracts and disassembles them. See
  `docs/sharc.md`.

### Fork of vf2-recomp and SHARC (same day)

- The user's decisions: fork vf2-recomp, SDL3 GPU on Vulkan, MIT license.
- Imported vf2-recomp's tree (except `android/`); it builds and is still VF2.
- `src/core/sharc.*`: MAME's SHARC interpreter without the framework or the DRC, with a bus
  interface (external memory, timers, FLAGs, sync). `tools/sharctest.cpp` does the i960's
  upload through the IOP: the program ends up identical to the ROM and the SHARC starts,
  initialises and waits on the FIFO at `0x20118` (`IF FLAG0_IN, JUMP (self)`), as it should.
- Note: MAME runs this SHARC on its DRC; to compare frame by frame with our interpreter the
  reference has to be `mame -nodrc`.

### Last Bronx runs on the 2B machine (same day)

- `romset` reads the `lastbrnx` set (Export/USA/Japan). `model2a.*` is now the 2B CRX board
  (`docs/model2b.md`).
- `build/bin/vf2run <lastbrnx.zip> 3000 --interp --png ...`: SEGA logo, title and the **3D
  attract mode** (Yoko against Zaimoku in Cross Street) correct. 3000 frames in 53 s with the
  i960 and the SHARC interpreted (about 57 fps; the real rate is 57.5).
- Still to check against MAME (`-nodrc`) frame by frame.

### Recompiler map and host (same day)

- Coverage with our runner (`vf2run --interp --cov`, at real speed, instead of MAME's trace,
  which was dropped): attract mode and four random games (`tools/lb_script.py`): 40,649
  distinct instructions, all inside the static analysis. No thunks. The "edges outside a table"
  of two `switch`es are interrupts (`0xc30`).
- `src/rec/lastbronx_map.cpp` replaces VF2's map; `make map` regenerates it.
- **Native against interpreter**: 20,002 frames of a random game (`build/cov/s/1p_2.txt`)
  identical (IP, registers, IRQs, work RAM hash). Note: `--frames-log` writes to stderr; the
  first comparison (3000 frames, commit b6dfcf5) compared empty files and didn't count.
- Host (`build/bin/vf2`): ROM `lastbrnx.zip`, Last Bronx's title and data folder, 4:3 by
  default, without VF2's painted background. VF2's own machine features switched off with
  `VF2_FEATURES`. The 3D runs on the GPU with Vulkan (RADV), identical to the CPU's.
- Controls: Last Bronx uses VF2's ports in MAME (P 0x01, K 0x02, G 0x04): vf2's gamepad set-up
  works as it is.

### Speed: the SHARC's wait loops (same day)

- With the i960 recompiled, the game only just made 57 fps (98% busy): the interpreted SHARC ran
  about 31 M instructions/s, 85% of them in the FIFO wait `DO (0x20123) UNTIL NOT FLAG0_IN` on a
  NOP, and the rest in `IF FLAGn_IN, JUMP (self)` waits.
- `src/core/sharc.cpp` spends the rest of the timeslice at once in those waits (their FLAGs don't
  change within a slice; the conditions are in the comment). `LB_SHARC_NOSKIP=1` turns it off.
  Checked: 20,002 frames identical with and without it.
- Result: the emulation alone at 113 fps (61 before); in the game, 4.2 ms per frame (29.9
  before).

### Controls and its own name (2026-11-28)

- Buttons and combinations (G+P, P+K, G+K, all three) could already be remapped in Controls >
  Player N (from vf2-recomp). Player 1's keyboard: the combinations on A, S, D, V.
- VF2 leftovers removed: the binary is `build/bin/lastbronx`; its own "LB" icon
  (`tools/release/make_icon.py --final red`, drawn from scratch, no game art), also as the
  window's icon; the ROM messages in the 13 languages ask for `lastbrnx.zip`. VF2 names remain in
  the Mac/Windows packages (`VirtuaFighter2`, the bundle id) and in the development tools
  (`vf2run`, `vf2dis`...).

### Saturn intro (2026-11-28)

- The user's video (`assets/video/intro.mkv`, VP9 + AAC) is converted with `tools/intro.sh` to
  MPEG-1 1440x1080 + MP2 (`intro.mpg`, ~190 MB) and played by `src/host/intro.cpp` with pl_mpeg
  (MIT, a single file, no dependencies: works the same on the Deck). FFmpeg's headers aren't
  installed, and on the Deck it wouldn't be guaranteed.
- At start-up (Extras > Saturn intro at start-up, saved as `saturn_intro`) and from Extras >
  Watch the Saturn intro. Any key, button or click skips it. 4:3 picture with bars, sound on a
  stream of its own at the overall volume.
- Checked: it plays in real time (21.7 s of video in 21.7 s), ~8 ms of decoding per pass on the
  i5-6500; `LB_INTRO_SHOT=f.bmp` saves the picture at 15 s.
- Careful when testing with `timeout`: SIGTERM reaches SDL as quit and the intro is cut short.

### START TO SKIP in the game's font (2026-11-28)

- The HUD's texts (STAGE 1, FREE PLAY, PRESS START BUTTON) are on the tile layer, not 3D: 8x16
  letters, two 8x8 tiles shared between letters. The routine at 0x2bdf8 writes a letter using the
  table in RAM at 0x56c1a0 (A-Z, 0-9: top and bottom tile); 0x2beb0 writes an ASCII string.
- Tiles 0x500-0x65b (the HUD font and more) are a copy of the data ROM from 0xa06150 (0x02a06150
  in the map). `intro::game_text` builds the caption reading the player's ROM with the table
  (indices) in the code; the colours were measured in a fight (orange to yellow, dark blue edge).
- In the intro: "START TO SKIP" at the bottom, at a whole multiple of the arcade letter's size,
  blinking.

### Playable Red Eye (2026-11-28)

- The arcade code (magazines): finish the game with all 8 fighters on the same board and, at the
  select screen, →→←←↑↓↑↓↑↓; he laughs and the chosen fighter becomes Red Eye. In the ROM, the
  string "RRLLUDUDUD" at 0x502b70 (.data); 0x24830 advances the code with each cursor move
  (0x248e0 L, 0x24910 R, 0x24940 U, 0x24990 D) only if 0x56bd90 != 0, and when it completes it
  sets +0x54 of the player's block (0x56b9c0 + player·0x60) and plays the laugh. 0x252b8 reads it
  on choosing.
- 0x56bd90 is computed by 0x278f0: 1 if the 8 per-fighter "game finished" counters in battery RAM
  (0x1d00394 + i·4; the 9th, 0x1d003b4, is Red Eye's) are all non-zero. 0x56bd94, another secret
  not looked into: also needs Red Eye finished and more than 99 days of operation (0x1d00390
  counts days).
- `model2a::set_red_eye` writes 0x56bd90 = 1 every frame and, in "always" mode, the player's
  +0x54; battery RAM is not touched (turning the option off leaves the arcade as it was). Extras >
  Red Eye: No / With the code / Player 1 / Player 2 / Both (`red_eye` in settings.ini).
  `vf2run --red-eye N`.
- Checked with screenshots: without unlocking, the code does nothing; with mode 1 and the code, or
  with "always", player 1 is Red Eye; 30,000 frames of random play with him without problems.
- Note: `vf2run --ko` uses VF2 addresses (0x50002b, 0x510980): it doesn't work for Last Bronx.

### Magazine cheats (2026-11-28)

Sources: GameSpot and GameFAQs (arcade, Saturn and PC; GameFAQs blocks tools), gaminghell.co.uk
(Saturn), SEGA's official SEGA AGES 2500 Vol.24 page (ages.sega.jp/vol24/secret.html) and Game
Watch's review (2006-07-27). From the arcade:

- **Red Eye**: done (above).
- **Joke weapons** ("アーケード版にもある裏技", per SEGA): Start 13 times at the select screen, then
  choose. In the ROM: Start adds 1 to +0x4c of the player's block (0x25280); 0x25188 compares it
  with 13 and on choosing +0x50 (the weapon) is set. `model2a::set_joke_weapons` writes 13 every
  frame; Extras > Joke weapons (No / Player 1 / Player 2 / Both, `joke_weapons`);
  `vf2run --joke M`. Checked with screenshots: Joe with corn cobs, Red Eye with saury fish.
- **Alternate costume**: hold Start when choosing (0x532950, bits 4 and 5 on choosing: +0x1c).
  Already in the game; no option needed.
- **Big head** after many wins in a row (the select screen zooms in on the face): the game's own,
  no option.
- **Grey / metal**: in the arcade only the clone on the special stage (Brilliant Room). The model
  is loaded with a mode in g3 (0x249e0 keeps it in +0x5c); the clone fight passes 0x56bd94 + 1 (1
  grey, 2 metal, per the 0x56bd94 secret). Forcing the player's +0x5c on a normal stage makes the
  fighters invisible (only the shadow): it needs what that stage sets up. To do, if wanted.
- From the Saturn, PC and PS2 versions (not the arcade): PS2's EXTRA SETTING (big head, big
  weapon, invincible, double health, "home run", grey), arranged music, portraits; not in this
  ROM.

### Widescreen (2026-11-28)

- vf2-recomp already widened the 3D (Hor+): `model2_video` opens up to the sides the viewports
  that cover the whole screen (`set_ext`, the viewport and its clip planes), and the tile HUD stays
  4:3 in the middle. But only those from 0 to 495: Last Bronx's fights use x from 8 to 506 (and y
  from 90 to 474), so they weren't widened. Now any viewport 490 columns wide or more is.
  `LB_VP_LOG=1` lists the viewports.
- Checked with vf2run at 16:9 and 21:9 (attract mode, random games in Cross Street and Tears
  Bridge) and in the game with the 3D on the GPU: the stages go on to the edges, no gaps in view.
  The SEGA logo, the title and the select screen (smaller viewports or 2D only) stay 4:3 with
  bars.
- The picture shape is back to "Fit" by default (the window's or screen's), and 16:10 on the
  Deck, as in vf2-recomp. Display > Picture shape changes it (4:3 for the original).
- To look at: whether on some stage or camera (replays, endings) the game stops sending objects
  that fall outside the 4:3 area.

### Frame-by-frame comparison with MAME (2026-11-28)

- `tools/mame_snap.sh <dir> <frames>` takes from `mame lastbrnx -nodrc` (0.289, Lua) the
  screenshot, the board's RAMs and the i960's registers at the end of those frames, with
  `vf2run --dump`'s names; `tools/compare.py` compares them. `SCRIPT_EVENTS=<dir>/script_events.txt`
  feeds MAME the inputs of a `vf2run --script` script, on the same frames. MAME runs at 60% of
  real speed without the DRC.
- vf2run's frames and MAME's line up with no offset. `vf2run --sound` is needed: without the sound
  board (68000 held) the i960 takes other wait paths and the registers don't match.
- Attract mode, 12,000 frames (recompiled i960): **identical picture** at 1000, 3000, 5000, 7000,
  9000 and 12,000; tile RAM, palette, colorxlat, backup and buffer RAM identical.
- A random one-player game (`tools/lb_script.py 1p 7 6000`: coins, select, Cross Street, continue,
  Tears Bridge): picture and the same RAMs identical in the six frames checked.
- In work RAM 40-80 words always differ, without growing over time:
  - `0x5c1660-0x5c18a0`, `0x532938`, `0x541ef0-0x541f40`: readings of a board timer. The main loop
    (`0x1408`) writes `0xfffff` to `0xf00000` and to `0x5c1660/64`; the game keeps how far it
    counted (timing measurements, `g7` ~ `0xf7xxx`). They differ by a few counts because the
    cycles aren't exactly MAME's; the game decides nothing with them.
  - `0x5302dc-0x5303a0`: leftovers on the stack below the current pointer (hence sometimes the
    local registers and the `ip` inside the vblank wait).
- Not compared yet: the sound (`tools/sound_compare.py` needs MAME's output through Lua) and
  more stages and fighters.

### Public repo, builds and releases (2026-11-28)

- Repo: <https://github.com/jlcampana/ports.lastbronx> (a fork of vf2-recomp, linked in the
  README). `.github/FUNDING.yml` removed (it was mr-finster's). The README says which ROMs are
  needed and how to get the Saturn intro from the YouTube video (`tools/intro.sh` takes the mp4 or
  the URL, with yt-dlp).
- Without `intro.mpg` the game simply starts (checked: straight into attract mode).
- Builds:
  - `tools/linux/deps.sh` + `tools/linux/build.sh`: native, with the system's libraries.
  - `tools/deck/deps.sh` (podman or docker and the Steam Runtime 3 sniper image) +
    `tools/deck/build.sh`: the Deck package (-O3, x86-64-v3, tuned for znver2, no FMA).
  - `tools/linux/build.sh --release`: the generic Linux package (-O2), in the same container.
  - Both in `tools/release/container.sh` + `inside.sh` (formerly vf2's `tools/deck/inside.sh`).
- Package `LastBronx/`: `lastbronx`, `lib/libSDL3.so.0`, `assets/`, `roms/`, `LastBronx.sh`,
  `install.sh`, `steam-art.py` (from steamdeck.ports), `convert-intro.sh`, `README.txt`,
  `LICENSES.txt`.
- `install.sh`: copies to `~/Games/LastBronx` (or the SD card on the Deck) without overwriting
  the player's files, `--rom`, `--intro`, adds it to Steam (steamos-add-to-steam with Steam open
  on the Deck; otherwise shortcuts.vdf with Steam closed) and sets the SteamGridDB artwork (game
  5245248), downloaded from its CDN at install time (not in the repo or the package).
- Release v0.1.0 (pre-release, both packages). Docs translated to English (this log was
  `docs/registro.md`); v0.1.1. The package's scripts renamed to English: `install.sh` (was
  `instalar.sh`) and `convert-intro.sh` (was `convertir-intro.sh`).

### Repo renamed (2026-11-28)

- GitHub repo renamed from `recomp.lastbronx` to `ports.lastbronx` (GitHub redirects the old URLs).

### Next

1. Compare the sound with MAME.
2. Test on the Steam Deck (slower CPU); if it can't keep up, recompile the SHARC.
3. More coverage by playing (every fighter and stage).
4. Gamepad navigation in the service menu (the test-mode flag in RAM is missing).
5. Names for coin tables #2-26.

### The user's ideas (2026-11-28)

- **Widescreen** instead of 4:3 (done, see above). `vf3-recomp` does it
  (`ref/vf3-recomp/docs/step4-game.md`, "Widescreen"): the viewports covering the whole screen
  are widened to the picture's shape (Hor+) with the clip's side planes; the HUD stays 4:3.
- **Options of our own in the game's menu**, beyond the arcade settings (done: Extras).
- **The Saturn version's anime intro** (done, see above), without anything from the disc in the
  repo.
- **Unlock the final boss (Red Eye) as a fighter** (done, see above).

### Red Eye's own place at the select (2026-11-28)

- The user asked for the secret characters as places of their own after the last fighter, with a "?"
  portrait. Extras > Red Eye > Own place at the select (the new default, `red_eye = 5`).
- The select is a 2 x 4 grid: the cursor (0-7) at +0x8 of the player's block in state 4; left/right
  flip bit 0, up/down add 6 or 2 mod 8; the fighter is `0x502b80[cursor]` (a .data table in RAM, more
  data after it). The 3 instructions that read it (0x24b5c, 0x24fdc, 0x250a4) are pointed at a table of
  ours in the ROM in memory (0x1fff00: the 8, and Red Eye at 8 and 9); the cursor goes to 8 with right
  from 7 (bottom right) and back with left, after the frame (the game does nothing with those presses
  there; a 9, right while on 8, goes back to 8). The grid is drawn by 0x265dc with the table as it was;
  the 9th place is drawn by `model2a::red_eye_place` right of the last (layer 2, column 39, rows
  35-45, 8 x 11 tiles) with a "?" of ours in char block 0x7f (free at the select). The player's 1P/2P
  marker (6 x 3 tiles of layer 0, column 0x502c28[cursor & 1], row (cursor >> 1) * 11 + 3 or 8) is
  moved next to the "?" (column 47) while on it.
- Red Eye has no portrait: his entry in 0x502ba0 (the grid's graphics) only draws his name. The unused
  9-entry tables at 0x5040b0/0x5040c0 belong to the records screen, not the select.
- Checked in vf2run and the game: the "?" place, Red Eye's head, name and model at the select, back to
  Kurosawa, the fight as Red Eye.

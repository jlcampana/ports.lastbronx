LAST BRONX RECOMP for Linux / Steam Deck
========================================

An unofficial fan project: not made, approved or supported by SEGA. Use it at your own risk.
Source: https://github.com/jlcampana/recomp.lastbronx (MIT), a fork of vf2-recomp
(https://github.com/mr-finster/vf2-recomp).

Last Bronx / Tokyo Bangaichi (SEGA, 1996, Model 2B CRX) as a native Linux game: the arcade's
program is recompiled to native code from your ROM as it starts, and the rest of the board (SHARC,
3D, tiles, sound) runs on our own code or MAME's. No game files are included.

WHAT YOU NEED
- Your own MAME set of Last Bronx: lastbrnx.zip (the Export version; the USA or Japan program ROMs
  work too if they're in the zip). The billboard (segabill.zip) isn't needed.
- An x86-64 Linux (the Steam Deck or any distribution from the last few years) with Vulkan.

INSTALL (Steam Deck or PC)
1. Unpack the download (on the Deck, in Desktop Mode: right-click > Extract here; unpacking it on
   Windows or copying it through a USB stick can lose the files' permissions).
2. Open a terminal in the LastBronx folder and run:
       ./instalar.sh --rom /path/to/lastbrnx.zip
   It installs to ~/Games/LastBronx (on the Deck it asks whether you want it on the SD card), adds
   it to Steam (native, no Proton) with its SteamGridDB cover, logo and background and, on a PC,
   to the applications menu. On a PC with Steam open, it asks you to close Steam first.
   ./instalar.sh --help lists the options.
3. On the Deck, go back to Game Mode and launch it from your Library.

Without installing: put lastbrnx.zip in roms/ and run ./LastBronx.sh.

THE SATURN ANIME INTRO (optional)
The Saturn version had an anime intro. The game plays it at start-up if it finds
assets/video/intro.mpg (any key or button skips it; Menu > Extras turns it off or plays it again).
To get it:
1. Download the video https://youtu.be/nI23Gm2jvAE as mp4 (for example with yt-dlp).
2. Convert it to the game's format (MPEG-1) with ffmpeg:
       ./convertir-intro.sh intro.mp4
   or, with yt-dlp and ffmpeg installed, both at once:
       ./instalar.sh --intro https://youtu.be/nI23Gm2jvAE
The Deck usually has no ffmpeg: convert it on a PC and copy intro.mpg to assets/video/.

CONTROLS (gamepad)
  D-pad / stick   move              X  guard      A  punch      B  kick
  Y   guard + punch                 RB punch + kick             LB guard + kick
  RT  guard + punch + kick          Start  start
  View (Select)   the menu: display, sound, game, arcade settings, controls, extras and quit
  View + LB / RB  3D render scale / picture shape
Keyboard: arrows, Z guard, X punch, C kick, A/S/D/V the combinations, 1 start, Esc the menu.
Everything can be changed in the menu (Controls).

EXTRAS (in the menu)
  The Saturn intro, playable Red Eye (the final boss), the arcade's joke weapons.
  Widescreen (16:9, 16:10, 21:9) widens the 3D; Display > Picture shape > 4:3 shows it as the
  arcade did.

Settings, screenshots and log.txt are kept in this folder. LICENSES.txt lists the third-party
software it uses (MAME, SDL, RmlUi, FreeType, zlib, pl_mpeg, stb_image, SLJIT and the fonts).

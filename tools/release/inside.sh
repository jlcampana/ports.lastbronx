#!/bin/bash
# Se ejecuta dentro del contenedor del Steam Runtime (ver container.sh): compila el juego y arma el
# paquete de TARGET (linux o deck). Nada de la ROM: el jugador pone su lastbrnx.zip en
# LastBronx/roms/.
set -euo pipefail
SDL_VERSION=3.4.18
FT_VERSION=2.14.3
D=build/release
mkdir -p $D
export CC=gcc-14 CXX=g++-14
export HOME=/tmp   # (podman con --userns=keep-id: el usuario no tiene casa dentro)

# SDL3 (compartida, va junto al juego) y FreeType (estática), compiladas una vez
if [ ! -f $D/sdl/lib/libSDL3.so.0 ]; then
	rm -rf $D/SDL-src $D/sdl-build
	tar xzf build/deps/SDL3.tar.gz -C $D && mv $D/SDL3-$SDL_VERSION $D/SDL-src
	cmake -S $D/SDL-src -B $D/sdl-build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=$PWD/$D/sdl \
		-DCMAKE_INSTALL_LIBDIR=lib -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DSDL_STATIC=OFF >/dev/null
	cmake --build $D/sdl-build >/dev/null
	cmake --install $D/sdl-build >/dev/null
fi
if [ ! -f $D/ft/lib/libfreetype.a ]; then
	rm -rf $D/ft-src $D/ft-build
	tar xJf build/deps/freetype.tar.xz -C $D && mv $D/freetype-$FT_VERSION $D/ft-src
	cmake -S $D/ft-src -B $D/ft-build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=$PWD/$D/ft \
		-DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DBUILD_SHARED_LIBS=OFF -DFT_DISABLE_ZLIB=ON -DFT_DISABLE_BZIP2=ON \
		-DFT_DISABLE_PNG=ON -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_BROTLI=ON >/dev/null
	cmake --build $D/ft-build >/dev/null
	cmake --install $D/ft-build >/dev/null
fi

# el juego (zlib es la libz.so.1 del runtime)
WARN="-Wall -Wno-unused-variable -Wno-unused-but-set-variable -Wno-unused-function"
if [ "$TARGET" = deck ]; then
	# la CPU de la Deck (Zen 2: AVX2), sin multiplicaciones-sumas fusionadas: los mismos resultados
	export CXXFLAGS="-std=c++20 -O3 -g -march=x86-64-v3 -mtune=znver2 -ffp-contract=off $WARN"
	NAME=steamdeck
else
	export CXXFLAGS="-std=c++20 -O2 -g $WARN"
	NAME=linux-x86_64
fi
B=$D/$TARGET
make -j"$(nproc)" OBJ=$B/obj BIN=$B/bin SDL_CFLAGS="-I$PWD/$D/sdl/include" \
	SDL_LIBS="-L$PWD/$D/sdl/lib -lSDL3 -lpthread -ldl "'-Wl,-rpath,\$$ORIGIN/lib' \
	FT_CFLAGS="-I$PWD/$D/ft/include/freetype2" FT_LIBS="$PWD/$D/ft/lib/libfreetype.a" $B/bin/lastbronx

# el paquete: LastBronx/
P=$B/LastBronx
rm -rf "$P" && mkdir -p "$P/lib" "$P/roms" "$P/assets/video"
cp $B/bin/lastbronx "$P/lastbronx" && strip "$P/lastbronx"
cp -L $D/sdl/lib/libSDL3.so.0 "$P/lib/"
cp -R assets/ui assets/fonts "$P/assets/"
cp assets/icon/icon.png "$P/icon.png"
cp tools/release/LastBronx.sh tools/release/instalar.sh tools/release/steam-art.py tools/release/LEEME.txt \
	$D/LICENSES.txt "$P/"
cp tools/intro.sh "$P/convertir-intro.sh"
printf 'Pon aquí tu lastbrnx.zip (el set de MAME de Last Bronx).\nPut your lastbrnx.zip (MAME set) here.\n' > "$P/roms/LEEME.txt"
printf 'Pon aquí intro.mpg (../convertir-intro.sh video.mp4).\nPut intro.mpg here (../convertir-intro.sh video.mp4).\n' > "$P/assets/video/LEEME.txt"
echo "$VF2_VERSION" > "$P/VERSION"
chmod +x "$P/lastbronx" "$P/LastBronx.sh" "$P/instalar.sh" "$P/convertir-intro.sh"
OUT=$D/LastBronx-$VF2_VERSION-$NAME.tar.gz
tar czf "$OUT" -C $B LastBronx
ls -la "$OUT"

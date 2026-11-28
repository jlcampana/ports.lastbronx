// La intro de anime de la versión de Saturn: un vídeo MPEG-1 (con sonido MP2) que pone el jugador,
// reproducido en la ventana del juego antes de arrancar o desde Extras. Nada del disco va en el
// repo ni en los paquetes: tools/intro.sh convierte el vídeo que tenga el jugador.
#pragma once
#include <SDL3/SDL.h>
#include <string>

namespace intro {

// El vídeo, si está: <datos>/intro.mpg, o assets/video/intro.mpg junto al programa. Vacío si no.
std::string find(const std::string &assets, const std::string &data);

// Lo reproduce entero en la ventana (4:3, con bandas), con su sonido en un stream propio a
// `gain` (0..1). Termina al acabar o al pulsar una tecla, un botón del mando o del ratón. Los
// eventos que no son suyos se devuelven a la cola para el bucle del juego. Devuelve false si
// no se pudo abrir el vídeo.
bool play(SDL_Window *win, SDL_Renderer *ren, const std::string &path, float gain);

}

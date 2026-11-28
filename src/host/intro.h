// La intro de anime de la versión de Saturn: un vídeo MPEG-1 (con sonido MP2) que pone el jugador,
// reproducido en la ventana del juego antes de arrancar o desde Extras. Nada del disco va en el
// repo ni en los paquetes: tools/intro.sh convierte el vídeo que tenga el jugador.
#pragma once
#include <SDL3/SDL.h>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace intro {

// El vídeo, si está: <datos>/intro.mpg, o assets/video/intro.mpg junto al programa. Vacío si no.
std::string find(const std::string &assets, const std::string &data);

// Un rótulo con la fuente del HUD de Last Bronx (la de PRESS START), sacado de la ROM del jugador:
// rom32(a) lee la palabra de la placa en a (model2a::peek32). Vacío si la ROM no lo tiene.
struct caption { std::vector<uint32_t> rgba; int w = 0, h = 0; };
caption game_text(const std::string &text, const std::function<uint32_t(uint32_t)> &rom32);

// Lo reproduce entero en la ventana (4:3, con bandas), con su sonido en un stream propio a
// `gain` (0..1). Termina al acabar o al pulsar una tecla, un botón del mando o del ratón. Los
// eventos que no son suyos se devuelven a la cola para el bucle del juego. Devuelve false si
// no se pudo abrir el vídeo.
// `label`: el rótulo que parpadea debajo (START TO SKIP), si lo hay.
bool play(SDL_Window *win, SDL_Renderer *ren, const std::string &path, float gain, const caption &label = {});

}

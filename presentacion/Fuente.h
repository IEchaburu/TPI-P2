#pragma once
#include <string>
#include "Pantalla.h"

/// declaracion adelantada: asi quien incluye Fuente.h no ve SDL_ttf.h. Repite el typedef de
/// SDL_ttf.h, que cambia segun la version: la de Windows (SDL2/, 2.24) llama TTF_Font al
/// struct y la que trae Emscripten para la web (2.20) lo llama _TTF_Font.
#ifdef __EMSCRIPTEN__
typedef struct _TTF_Font TTF_Font;
#else
typedef struct TTF_Font TTF_Font;
#endif

/// Dibuja texto con una fuente TTF (fuentes/PressStart2P-Regular.ttf). La cierra en el destructor.
/// Referencia para implementarla: el main.cpp del primer commit (TTF_OpenFont, TTF_RenderUTF8_Blended).
class Fuente
{
public:
    Fuente();
    ~Fuente();

    bool abrir(std::string ruta, int tamanio);

    void dibujar(Pantalla &pantalla, std::string texto, int x, int y, int rojo, int verde, int azul);

    int medirAncho(std::string texto);    /// en pixeles, para centrar

private:
    TTF_Font *_fuente;
};

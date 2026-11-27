#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include "Pantalla.h"

using namespace std;

Pantalla::Pantalla()
{
    _ventana = nullptr;
    _renderer = nullptr;
    _ancho = 0;
    _alto = 0;
    _iniciada = false;
    _caracter = '\0';
}

Pantalla::~Pantalla()
{
    cerrar();
}

bool Pantalla::iniciar(std::string titulo, int ancho, int alto)
{
    /// main.cpp no incluye SDL.h, asi que SDL no reemplaza main: hay que avisarle
    SDL_SetMainReady();

    if(SDL_Init(SDL_INIT_VIDEO) < 0){
        _errorMessage = string("No se pudo iniciar SDL: ") + SDL_GetError();
        return false;
    }
    if(!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)){
        _errorMessage = string("No se pudo iniciar SDL_image: ") + IMG_GetError();
        SDL_Quit();
        return false;
    }
    if(TTF_Init() < 0){
        _errorMessage = string("No se pudo iniciar SDL_ttf: ") + TTF_GetError();
        IMG_Quit();
        SDL_Quit();
        return false;
    }
    _iniciada = true;

    _ventana = SDL_CreateWindow(titulo.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                ancho, alto, 0);
    if(_ventana == nullptr){
        _errorMessage = string("No se pudo crear la ventana: ") + SDL_GetError();
        cerrar();
        return false;
    }

    _renderer = SDL_CreateRenderer(_ventana, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if(_renderer == nullptr){
        _errorMessage = string("No se pudo crear el renderer: ") + SDL_GetError();
        cerrar();
        return false;
    }

    /// SDL arranca con la escritura de texto activada: se apaga hasta que haga falta
    SDL_StopTextInput();

    _ancho = ancho;
    _alto = alto;
    _errorMessage = "";
    return true;
}

void Pantalla::cerrar()
{
    if(_renderer != nullptr){
        SDL_DestroyRenderer(_renderer);
        _renderer = nullptr;
    }
    if(_ventana != nullptr){
        SDL_DestroyWindow(_ventana);
        _ventana = nullptr;
    }
    if(_iniciada){
        TTF_Quit();
        IMG_Quit();
        SDL_Quit();
        _iniciada = false;
    }
}

void Pantalla::ocultar()
{
    if(_ventana != nullptr){
        SDL_HideWindow(_ventana);
    }
}

void Pantalla::mostrar()
{
    if(_ventana == nullptr){
        return;
    }
    SDL_ShowWindow(_ventana);
    SDL_RaiseWindow(_ventana);   /// al frente, para que reciba el teclado

    /// las teclas que se apretaron mientras la ventana estaba oculta no son para el juego
    SDL_PumpEvents();
    SDL_FlushEvents(SDL_KEYDOWN, SDL_KEYUP);
}

void Pantalla::limpiar()
{
    SDL_SetRenderDrawColor(_renderer, 0, 0, 0, 255);
    SDL_RenderClear(_renderer);
}

void Pantalla::presentar()
{
    SDL_RenderPresent(_renderer);
}

void Pantalla::dibujarRectangulo(int x, int y, int ancho, int alto, int rojo, int verde, int azul)
{
    SDL_Rect rectangulo = {x, y, ancho, alto};
    SDL_SetRenderDrawColor(_renderer, rojo, verde, azul, 255);
    SDL_RenderFillRect(_renderer, &rectangulo);
}

Tecla Pantalla::leerTecla()
{
    SDL_Event evento;

    while(SDL_PollEvent(&evento)){
        if(evento.type == SDL_QUIT){
            return Tecla::CERRAR;
        }
        if(evento.type == SDL_KEYDOWN){
            switch(evento.key.keysym.sym){
                case SDLK_UP:        return Tecla::ARRIBA;
                case SDLK_DOWN:      return Tecla::ABAJO;
                case SDLK_LEFT:      return Tecla::IZQUIERDA;
                case SDLK_RIGHT:     return Tecla::DERECHA;
                case SDLK_RETURN:    return Tecla::ACEPTAR;
                case SDLK_ESCAPE:    return Tecla::CANCELAR;
                case SDLK_BACKSPACE: return Tecla::BORRAR;
                default: break;   /// otra tecla: se ignora y se sigue leyendo
            }
        }
        /// solo llega entre empezarTexto y terminarTexto. Viene en UTF-8: una letra comun es un
        /// byte, y una con tilde o la enie son dos que empiezan con un byte > 127, que el
        /// Validador rechaza. Por eso alcanza con el primero.
        if(evento.type == SDL_TEXTINPUT){
            _caracter = evento.text.text[0];
            return Tecla::CARACTER;
        }
    }
    return Tecla::NINGUNA;
}

void Pantalla::empezarTexto()
{
    SDL_StartTextInput();
}

void Pantalla::terminarTexto()
{
    SDL_StopTextInput();
}

char Pantalla::getCaracter(){ return _caracter; }

int Pantalla::getAncho(){ return _ancho; }
int Pantalla::getAlto(){ return _alto; }

SDL_Renderer *Pantalla::getRenderer(){ return _renderer; }

std::string Pantalla::getLastError(){ return _errorMessage; }

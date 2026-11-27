#include <iostream>
#include <cstdlib>
#include "Menu.h"

using namespace std;

Menu::Menu(int cantidadOpciones)
{
    _cantOpciones = (cantidadOpciones < 1) ? 1 : cantidadOpciones;
    _seleccionada = 1;

    _vOpciones = new string[_cantOpciones];

    if(_vOpciones == nullptr){
        cout << "No se pudo pedir memoria para el menu..." << endl;
        exit(-100);
    }
}

Menu::~Menu()
{
    delete [] _vOpciones;
}

void Menu::setOpcion(int indice, std::string texto)
{
    /// el indice es desde 1, el vector desde 0
    if(indice >= 1 && indice <= _cantOpciones){
        _vOpciones[indice - 1] = texto;
    }
}

void Menu::reiniciar()
{
    _seleccionada = 1;
}

int Menu::procesarTecla(Tecla tecla)
{
    switch(tecla){
        case Tecla::ARRIBA:
            /// de la primera se pasa a la ultima
            _seleccionada--;
            if(_seleccionada < 1){
                _seleccionada = _cantOpciones;
            }
            break;
        case Tecla::ABAJO:
            /// de la ultima se vuelve a la primera
            _seleccionada++;
            if(_seleccionada > _cantOpciones){
                _seleccionada = 1;
            }
            break;
        case Tecla::ACEPTAR:
            return _seleccionada;
        default:
            break;
    }
    return 0;
}

int Menu::getSeleccionada()
{
    return _seleccionada;
}

void Menu::dibujar(Pantalla &pantalla, Fuente &fuente, int y, int altoLinea)
{
    dibujar(pantalla, fuente, y, altoLinea, _cantOpciones);
}

void Menu::dibujar(Pantalla &pantalla, Fuente &fuente, int y, int altoLinea, int cantidadVisible)
{
    if(cantidadVisible < 1 || cantidadVisible > _cantOpciones){
        cantidadVisible = _cantOpciones;
    }

    /// la primera que se ve: la seleccionada queda en el medio de la ventanita, salvo
    /// cerca del principio o del final de la lista, donde se frena
    int primera = (_seleccionada - 1) - cantidadVisible / 2;
    if(primera > _cantOpciones - cantidadVisible){
        primera = _cantOpciones - cantidadVisible;
    }
    if(primera < 0){
        primera = 0;
    }

    if(primera > 0){
        int x = (pantalla.getAncho() - fuente.medirAncho("...")) / 2;
        fuente.dibujar(pantalla, "...", x, y - altoLinea, 150, 140, 130);
    }
    if(primera + cantidadVisible < _cantOpciones){
        int x = (pantalla.getAncho() - fuente.medirAncho("...")) / 2;
        fuente.dibujar(pantalla, "...", x, y + cantidadVisible * altoLinea, 150, 140, 130);
    }

    for(int i = primera; i < primera + cantidadVisible; i++){
        int ancho = fuente.medirAncho(_vOpciones[i]);
        int x = (pantalla.getAncho() - ancho) / 2;
        int yOpcion = y + (i - primera) * altoLinea;

        if(i + 1 == _seleccionada){
            /// la elegida, en dorado y con una flecha a la izquierda
            fuente.dibujar(pantalla, ">", x - fuente.medirAncho("> "), yOpcion, 240, 200, 90);
            fuente.dibujar(pantalla, _vOpciones[i], x, yOpcion, 240, 200, 90);
        }
        else{
            fuente.dibujar(pantalla, _vOpciones[i], x, yOpcion, 150, 140, 130);
        }
    }
}

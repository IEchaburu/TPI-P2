#pragma once
#include <string>

/// Todo ingreso del usuario pasa por aca (criterio obligatorio). Los pedir* son por consola
/// (el ABM); las reglas sueltas sirven tambien para lo que se escribe en la ventana.
class Validador
{
public:
    /// un caracter comun: del espacio (32) a la ~ (126). Sin tildes ni enie, porque la
    /// consola de Windows no las manda en UTF-8 y la fuente del juego las dibujaria mal
    bool esCaracterComun(char caracter);

    /// el texto sin los espacios del principio ni del final
    std::string recortarEspacios(std::string texto);

    /// repite el pedido hasta que el numero este entre minimo y maximo
    int pedirEntero(std::string mensaje, int minimo, int maximo);

    /// repite el pedido hasta que el texto no este vacio y tenga como mucho longitudMaxima
    std::string pedirTexto(std::string mensaje, int longitudMaxima);

    /// S o N
    bool pedirConfirmacion(std::string mensaje);
};

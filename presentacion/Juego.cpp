#include <iostream>
#include <cstdlib>
#include "Juego.h"
#include "Estadisticas.h"
#include "Enemigo.h"
#include "Fecha.h"
#include "RegistroPartida.h"
#include "ArchivoJugadores.h"
#include "ArchivoPartidas.h"
#include "ArchivoNiveles.h"
#include "MenuAdministracion.h"

/// __EMSCRIPTEN__ lo define el compilador de la version web (em++): ahi el juego corre en
/// el navegador. Con g++ no esta definido y todo queda como en Windows.
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

using namespace std;

/// opciones del menu principal (desde 1). En el navegador no hay consola para el ABM ni
/// ventana que cerrar: quedan Jugar, Ranking y Creditos, y las otras dos no existen.
const int NO_EXISTE = -1;   /// Menu::setOpcion ignora un indice fuera de rango
#ifdef __EMSCRIPTEN__
const int CANTIDAD_OPCIONES_MENU = 3;
const int OPCION_JUGAR = 1;
const int OPCION_ADMINISTRAR = NO_EXISTE;
const int OPCION_RANKING = 2;
const int OPCION_CREDITOS = 3;
const int OPCION_SALIR = NO_EXISTE;
#else
const int CANTIDAD_OPCIONES_MENU = 5;
const int OPCION_JUGAR = 1;
const int OPCION_ADMINISTRAR = 2;
const int OPCION_RANKING = 3;
const int OPCION_CREDITOS = 4;
const int OPCION_SALIR = 5;
#endif

/// ventana: el laberinto (13 x 19 celdas de 32 px) arriba y el HUD abajo
const int ANCHO_VENTANA = 640;
const int ALTO_VENTANA = 560;
const int TAMANIO_CELDA = 32;
const int MARGEN_Y = 8;
const int HUD_Y = 432;
const int ALTO_LINEA = 14;            /// renglones con la fuente chica (8 px)
const int TAMANIO_FUENTE = 8;
const int TAMANIO_FUENTE_GRANDE = 16;

/// Teseo al empezar la partida
const int VIDA_INICIAL = 40;
const int ATAQUE_INICIAL = 6;
const int DEFENSA_INICIAL = 3;

const int CASTIGO_ACERTIJO = 5;       /// vida que cuesta responder mal
const int PUNTOS_POR_PISO = 100;
const int PUNTOS_POR_VICTORIA = 500;
const int LARGO_NOMBRE_JUGADOR = 19;  /// char[20] en RegistroJugador, menos el '\0'
const int ID_SPRITE_TESEO = 1;        /// el mismo que devuelve Personaje::getIdSprite
const int ID_SPRITE_MINOTAURO = 18;   /// solo para la portada del menu

/// los creditos (textos de pantalla sin tildes ni enie)
const int CANTIDAD_INTEGRANTES = 3;
const string INTEGRANTES[CANTIDAD_INTEGRANTES] = {"Inaki", "Joaquin", "Emi"};

/// funciones auxiliares (no necesitan nada del Juego)

/// dos posiciones pegadas en horizontal o vertical
bool sonVecinas(Posicion a, Posicion b)
{
    return abs(a.getFila() - b.getFila()) + abs(a.getColumna() - b.getColumna()) == 1;
}

/// lo que hace un item que se aplica al recogerlo, para el mensaje del HUD
string describirEfecto(Item *item)
{
    string poder = to_string(item->getPoder());
    switch(item->getTipo()){
        case TipoItem::ARMA:     return " (ataque +" + poder + ")";
        case TipoItem::ARMADURA: return " (defensa +" + poder + ")";
        case TipoItem::RELIQUIA: return " (vida maxima +" + poder + ")";
        case TipoItem::CURACION: return " (cura " + poder + ")";
    }
    return "";
}

string textoResultado(ResultadoPartida resultado)
{
    switch(resultado){
        case ResultadoPartida::VICTORIA: return "VICTORIA";
        case ResultadoPartida::DERROTA:  return "DERROTA";
        case ResultadoPartida::ABANDONO: return "ABANDONO";
    }
    return "?";
}

/// 7 -> "07", para las fechas
string dosDigitos(int numero)
{
    return (numero < 10 ? "0" : "") + to_string(numero);
}

Fecha fechaDeHoy()
{
    time_t ahora = time(nullptr);
    tm *local = localtime(&ahora);
    return Fecha(local->tm_mday, local->tm_mon + 1, local->tm_year + 1900);
}

bool existeJugador(RegistroJugador jugadores[], int cantidad, string nombre)
{
    for(int i = 0; i < cantidad; i++){
        if(!jugadores[i].getEliminado() && jugadores[i].getNombre() == nombre){
            return true;
        }
    }
    return false;
}

/// partidas guardadas en el navegador (solo la version web)
///
/// En la web los archivos viven en la memoria de la pagina y se pierden al cerrarla. Por
/// eso Jugadores.dat y Partidas.dat (los unicos que cambian al jugar: el ABM no esta en la
/// web) se copian a una carpeta /minotauro que Emscripten guarda en el almacenamiento del
/// navegador (IndexedDB). El juego y las clases Archivo* siguen usando los mismos archivos
/// de siempre: solo se copian al arrancar y despues de cada guardado.
/// EM_JS declara una funcion de C++ cuyo cuerpo es JavaScript (FS es el sistema de archivos
/// de Emscripten). syncfs(true) trae lo guardado al arrancar; syncfs(false) lo guarda.
#ifdef __EMSCRIPTEN__
EM_JS(void, montarGuardado, (), {
    Module.guardadoListo = false;
    FS.mkdir('/minotauro');
    FS.mount(IDBFS, {}, '/minotauro');
    FS.syncfs(true, function (error) {
        if (error) {
            console.warn('No se pudieron leer las partidas guardadas: ' + error);
        }
        ['Jugadores.dat', 'Partidas.dat'].forEach(function (nombre) {
            if (FS.analyzePath('/minotauro/' + nombre).exists) {
                FS.writeFile('/' + nombre, FS.readFile('/minotauro/' + nombre));
            }
        });
        Module.guardadoListo = true;
    });
});

/// 1 cuando montarGuardado termino de traer las partidas (es asincronico)
EM_JS(int, guardadoListo, (), {
    return Module.guardadoListo ? 1 : 0;
});

EM_JS(void, guardarEnNavegador, (), {
    ['Jugadores.dat', 'Partidas.dat'].forEach(function (nombre) {
        if (FS.analyzePath('/' + nombre).exists) {
            FS.writeFile('/minotauro/' + nombre, FS.readFile('/' + nombre));
        }
    });
    FS.syncfs(false, function (error) {
        if (error) {
            console.warn('No se pudo guardar en el navegador: ' + error);
        }
    });
});
#else
/// en Windows los .dat ya quedan en el disco: no hay nada que copiar
void guardarEnNavegador()
{
}
#endif

/// construccion

/// los Menu no tienen constructor por defecto: se construyen en la lista de inicializacion
Juego::Juego() : _menuPrincipal(CANTIDAD_OPCIONES_MENU), _menuPausa(2), _menuAcertijo(3)
{
    /// en el navegador ADMINISTRAR y SALIR valen NO_EXISTE y setOpcion no hace nada
    _menuPrincipal.setOpcion(OPCION_JUGAR, "Jugar");
    _menuPrincipal.setOpcion(OPCION_ADMINISTRAR, "Administrar");
    _menuPrincipal.setOpcion(OPCION_RANKING, "Ranking");
    _menuPrincipal.setOpcion(OPCION_CREDITOS, "Creditos");
    _menuPrincipal.setOpcion(OPCION_SALIR, "Salir");

    _menuPausa.setOpcion(1, "Continuar");
    _menuPausa.setOpcion(2, "Abandonar partida");

    _estado = EstadoJuego::MENU;
    _salir = false;
    _jugadores = nullptr;
    _cantidadJugadores = 0;
    _posicionesPerfil = nullptr;
    _menuPerfil = nullptr;
    _cantidadActivos = 0;
    _posicionJugador = -1;
    _teseo = nullptr;
    _nivel = nullptr;
    _respondiendoAcertijo = false;
    _pisoAlcanzado = 0;
    _enemigosDerrotados = 0;
    _experienciaGanada = 0;
    _horaInicio = 0;
    _resultado = ResultadoPartida::ABANDONO;
    _puntaje = 0;
    _duracionSegundos = 0;
    _esMejorPuntaje = false;
    _guardadoOk = false;
    _cantidadRanking = 0;
}

Juego::~Juego()
{
    liberarPerfil();   /// si se cerro la ventana con la lista de jugadores abierta
    liberarPartida();
}

void Juego::ejecutar()
{
    if(!_pantalla.iniciar("El Laberinto del Minotauro", ANCHO_VENTANA, ALTO_VENTANA)){
        cout << _pantalla.getLastError() << endl;
        return;
    }

    if(!cargarGraficos()){
        cout << "Hay que ejecutar el juego desde la carpeta del proyecto (TPI-P2)." << endl;
        return;
    }

#ifdef __EMSCRIPTEN__
    montarGuardado();   /// empieza a traer las partidas guardadas (vueltaNavegador lo espera)

    /// en el navegador no puede haber un while que no termina: la pagina se congela. Se le
    /// pide que llame a vueltaNavegador una vez por cuadro (0: al ritmo del monitor). El 1
    /// final hace que ejecutar() no siga de largo, asi el Juego de main sigue vivo.
    emscripten_set_main_loop_arg(vueltaNavegador, this, 0, 1);
#else
    /// el bucle del juego: una vuelta por cuadro hasta que se pida salir.
    /// presentar() espera el refresco del monitor, asi que da unas 60 vueltas por segundo.
    bool seguir = true;
    while(seguir){
        seguir = darVuelta();
    }
#endif
}

#ifdef __EMSCRIPTEN__
void Juego::vueltaNavegador(void *juego)
{
    /// mientras no llegaron las partidas guardadas no se juega: si se creara un jugador
    /// antes, la copia que llega despues lo pisaria. Tarda unos milisegundos.
    if(!guardadoListo()){
        return;
    }

    /// el navegador solo sabe guardar un puntero sin tipo: es el this que se le paso
    Juego *esteJuego = (Juego *)juego;
    if(!esteJuego->darVuelta()){
        emscripten_cancel_main_loop();   /// no deberia pasar: en la web no hay "Salir"
    }
}
#endif

bool Juego::darVuelta()
{
    /// primero todas las teclas pendientes, despues un dibujo
    Tecla tecla = _pantalla.leerTecla();
    while(tecla != Tecla::NINGUNA && !_salir){
        procesarTecla(tecla);
        tecla = _pantalla.leerTecla();
    }

    if(_salir){
        return false;
    }

    _pantalla.limpiar();
    dibujar();
    _pantalla.presentar();
    return true;
}

bool Juego::cargarGraficos()
{
    /// en el mismo orden que el enum TipoCelda, asi el tipo sirve de indice
    string nombresCeldas[CANTIDAD_TIPOS_CELDA] = {"pared", "piso", "entrada", "escalera", "cofre", "puerta"};

    for(int i = 0; i < CANTIDAD_TIPOS_CELDA; i++){
        string ruta = "images/celdas/" + nombresCeldas[i] + ".png";
        if(!_spritesCeldas[i].cargar(_pantalla, ruta)){
            cout << "No se pudo cargar " << ruta << endl;
            return false;
        }
    }

    /// los sprites van por id: se intenta cargar cada uno y los que no existen quedan vacios
    /// (un enemigo dado de alta en el ABM puede usar cualquier id que tenga imagen)
    for(int id = 0; id < CANTIDAD_SPRITES; id++){
        _sprites[id].cargar(_pantalla, "images/sprites/" + to_string(id) + ".png");
    }

    if(_sprites[ID_SPRITE_TESEO].getAncho() == 0){
        cout << "No se pudo cargar la imagen de Teseo en images/sprites/" << endl;
        return false;
    }

    if(!_fuente.abrir("fuentes/PressStart2P-Regular.ttf", TAMANIO_FUENTE)
       || !_fuenteGrande.abrir("fuentes/PressStart2P-Regular.ttf", TAMANIO_FUENTE_GRANDE)){
        cout << "No se pudo abrir fuentes/PressStart2P-Regular.ttf" << endl;
        return false;
    }

    return true;
}

/// teclas

void Juego::procesarTecla(Tecla tecla)
{
    /// cerrar la ventana corta todo; si habia una partida, cuenta como abandonada
    if(tecla == Tecla::CERRAR){
        if(_teseo != nullptr){
            terminarPartida(ResultadoPartida::ABANDONO);
        }
        _salir = true;
        return;
    }

    switch(_estado){
        case EstadoJuego::MENU:
        case EstadoJuego::ADMINISTRACION:   /// solo dura lo que tarda el ABM en la consola
            procesarMenu(tecla);
            break;
        case EstadoJuego::PERFIL:
            procesarPerfil(tecla);
            break;
        case EstadoJuego::NOMBRE_NUEVO:
            procesarNombreNuevo(tecla);
            break;
        case EstadoJuego::JUGANDO:
            if(_respondiendoAcertijo){
                procesarAcertijo(tecla);
            }
            else{
                procesarJugando(tecla);
            }
            break;
        case EstadoJuego::PAUSA:
            procesarPausa(tecla);
            break;
        case EstadoJuego::FIN_PARTIDA:
        case EstadoJuego::RANKING:
        case EstadoJuego::CREDITOS:
            procesarVolverAlMenu(tecla);
            break;
    }
}

void Juego::procesarMenu(Tecla tecla)
{
    /// Esc sale del juego, salvo en el navegador (ahi no hay opcion Salir)
    if(tecla == Tecla::CANCELAR){
        if(OPCION_SALIR != NO_EXISTE){
            _salir = true;
        }
        return;
    }

    /// if encadenados y no switch: en la web dos opciones valen lo mismo (NO_EXISTE) y un
    /// switch no puede tener dos case iguales. 0 = se movio la seleccion, no se eligio nada.
    int opcion = _menuPrincipal.procesarTecla(tecla);
    if(opcion == 0){
        return;
    }

    if(opcion == OPCION_JUGAR){
        _aviso = "";
        if(abrirPerfil()){
            _estado = EstadoJuego::PERFIL;
        }
    }
    else if(opcion == OPCION_ADMINISTRAR){
        administrar();
    }
    else if(opcion == OPCION_RANKING){
        cargarRanking();   /// una sola vez al entrar, no en cada dibujo
        _estado = EstadoJuego::RANKING;
    }
    else if(opcion == OPCION_CREDITOS){
        _estado = EstadoJuego::CREDITOS;
    }
    else if(opcion == OPCION_SALIR){
        _salir = true;
    }
}

void Juego::procesarPerfil(Tecla tecla)
{
    if(tecla == Tecla::CANCELAR){
        liberarPerfil();
        _aviso = "";
        _estado = EstadoJuego::MENU;
        return;
    }

    int opcion = _menuPerfil->procesarTecla(tecla);
    if(opcion == 0){
        return;
    }

    _aviso = "";
    if(opcion == _cantidadActivos + 1){
        /// la ultima opcion: a escribir el nombre
        _nombreNuevo = "";
        _pantalla.empezarTexto();
        _estado = EstadoJuego::NOMBRE_NUEVO;
        return;
    }

    /// un jugador que ya existe
    _posicionJugador = _posicionesPerfil[opcion - 1];
    _jugador = _jugadores[_posicionJugador];
    liberarPerfil();
    comenzarPartida();
}

void Juego::procesarNombreNuevo(Tecla tecla)
{
    switch(tecla){
        case Tecla::CANCELAR:
            /// vuelve a la lista sin crear a nadie
            _pantalla.terminarTexto();
            _aviso = "";
            _estado = EstadoJuego::PERFIL;
            break;
        case Tecla::BORRAR:
            if(!_nombreNuevo.empty()){
                _nombreNuevo.pop_back();
            }
            _aviso = "";
            break;
        case Tecla::CARACTER:
            /// se valida letra por letra: lo que no vale ni siquiera se escribe
            if(!_validador.esCaracterComun(_pantalla.getCaracter())){
                _aviso = "Sin tildes ni enie: letras comunes, numeros y signos";
            }
            else if((int)_nombreNuevo.size() >= LARGO_NOMBRE_JUGADOR){
                _aviso = "Puede tener como mucho " + to_string(LARGO_NOMBRE_JUGADOR) + " caracteres";
            }
            else{
                _nombreNuevo += _pantalla.getCaracter();
                _aviso = "";
            }
            break;
        case Tecla::ACEPTAR:
            crearJugador();
            break;
        default:
            break;   /// las flechas no hacen nada mientras se escribe
    }
}

void Juego::procesarJugando(Tecla tecla)
{
    switch(tecla){
        case Tecla::ARRIBA:    moverTeseo(Direccion::ARRIBA); break;
        case Tecla::ABAJO:     moverTeseo(Direccion::ABAJO); break;
        case Tecla::IZQUIERDA: moverTeseo(Direccion::IZQUIERDA); break;
        case Tecla::DERECHA:   moverTeseo(Direccion::DERECHA); break;
        case Tecla::ACEPTAR:   usarCuracion(); break;
        case Tecla::CANCELAR:
            _menuPausa.reiniciar();
            _estado = EstadoJuego::PAUSA;
            break;
        default:
            break;
    }
}

void Juego::procesarAcertijo(Tecla tecla)
{
    /// ESC: Teseo se aleja de la puerta sin responder (no cuesta nada)
    if(tecla == Tecla::CANCELAR){
        _respondiendoAcertijo = false;
        _mensaje = "Teseo se alejo de la puerta";
        return;
    }

    int opcion = _menuAcertijo.procesarTecla(tecla);
    if(opcion == 0){
        return;
    }

    if(_nivel->responderDesafio(opcion)){
        _respondiendoAcertijo = false;
        _mensajeEnemigos = "";
        recoger(_nivel->tomarPremioDesafio());
        _mensaje = "Correcto! Se abrio la puerta. " + _mensaje;
        return;
    }

    /// respuesta incorrecta: cuesta vida, pero se puede volver a intentar
    _teseo->recibirDanio(CASTIGO_ACERTIJO);
    _mensaje = "Incorrecto: Teseo pierde " + to_string(CASTIGO_ACERTIJO) + " de vida";
    if(!_teseo->estaVivo()){
        terminarPartida(ResultadoPartida::DERROTA);
    }
}

void Juego::procesarPausa(Tecla tecla)
{
    if(tecla == Tecla::CANCELAR){
        _estado = EstadoJuego::JUGANDO;
        return;
    }

    int opcion = _menuPausa.procesarTecla(tecla);
    if(opcion == 1){
        _estado = EstadoJuego::JUGANDO;
    }
    else if(opcion == 2){
        terminarPartida(ResultadoPartida::ABANDONO);
    }
}

void Juego::procesarVolverAlMenu(Tecla tecla)
{
    if(tecla == Tecla::ACEPTAR || tecla == Tecla::CANCELAR){
        _estado = EstadoJuego::MENU;
    }
}

void Juego::administrar()
{
    /// el ABM es por consola: mientras tanto la ventana no se ve
    _estado = EstadoJuego::ADMINISTRACION;
    _pantalla.ocultar();

    MenuAdministracion administracion;
    administracion.ejecutar();

    cout << "Volve a la ventana del juego." << endl;
    _pantalla.mostrar();
    _estado = EstadoJuego::MENU;
}

void Juego::cargarRanking()
{
    _cantidadRanking = 0;

    ArchivoPartidas archivoPartidas;
    int cantidad = archivoPartidas.getCantidadRegistros();
    if(cantidad == 0){
        return;
    }

    RegistroPartida *partidas = new RegistroPartida[cantidad];
    if(partidas == nullptr){
        return;
    }
    if(archivoPartidas.leerTodos(partidas, cantidad) != ArchivoError::OK){
        delete [] partidas;
        return;
    }

    /// de mayor a menor puntaje. Solo se intercambia si el de atras tiene MAS
    /// puntos: en un empate no se mueven, asi queda primero la partida mas vieja
    /// (el archivo esta en el orden en que se jugaron)
    for(int i = 0; i < cantidad - 1; i++){
        for(int j = 0; j < cantidad - 1 - i; j++){
            if(partidas[j + 1].getPuntaje() > partidas[j].getPuntaje()){
                RegistroPartida auxiliar = partidas[j];
                partidas[j] = partidas[j + 1];
                partidas[j + 1] = auxiliar;
            }
        }
    }

    /// las primeras, con el nombre de su jugador (relacion Partidas.idJugador -> Jugadores)
    ArchivoJugadores archivoJugadores;
    for(int i = 0; i < cantidad && i < CANTIDAD_RANKING; i++){
        _ranking[i] = partidas[i];
        int posicion = archivoJugadores.buscarByID(partidas[i].getIdJugador());
        if(posicion != -1){
            _nombresRanking[i] = archivoJugadores.leer(posicion).getNombre();
        }
        else{
            _nombresRanking[i] = "(sin jugador)";
        }
        _cantidadRanking++;
    }

    delete [] partidas;
}

///  partida

bool Juego::abrirPerfil()
{
    liberarPerfil();   /// por las dudas: nunca dos listas a la vez

    ArchivoJugadores archivo;
    _cantidadJugadores = archivo.getCantidadRegistros();

    if(_cantidadJugadores > 0){
        _jugadores = new RegistroJugador[_cantidadJugadores];
        _posicionesPerfil = new int[_cantidadJugadores];
        if(_jugadores == nullptr || _posicionesPerfil == nullptr){
            liberarPerfil();
            _aviso = "No hay memoria para leer los jugadores";
            return false;
        }
        if(archivo.leerTodos(_jugadores, _cantidadJugadores) != ArchivoError::OK){
            liberarPerfil();
            _aviso = "No se pudo leer Jugadores.dat";
            return false;
        }
    }

    /// borrado logico: los eliminados no entran en el menu
    _cantidadActivos = 0;
    for(int i = 0; i < _cantidadJugadores; i++){
        if(!_jugadores[i].getEliminado()){
            _posicionesPerfil[_cantidadActivos] = i;
            _cantidadActivos++;
        }
    }

    /// el menu se arma ahora porque recien ahora se sabe cuantas opciones tiene
    _menuPerfil = new Menu(_cantidadActivos + 1);
    if(_menuPerfil == nullptr){
        liberarPerfil();
        _aviso = "No hay memoria para la lista de jugadores";
        return false;
    }
    for(int i = 0; i < _cantidadActivos; i++){
        _menuPerfil->setOpcion(i + 1, _jugadores[_posicionesPerfil[i]].getNombre());
    }
    _menuPerfil->setOpcion(_cantidadActivos + 1, "Crear jugador nuevo");
    return true;
}

void Juego::crearJugador()
{
    string nombre = _validador.recortarEspacios(_nombreNuevo);
    if(nombre.empty()){
        _aviso = "El nombre no puede quedar vacio";
        return;
    }
    if(existeJugador(_jugadores, _cantidadJugadores, nombre)){
        _aviso = "Ya hay un jugador con ese nombre";
        return;
    }

    ArchivoJugadores archivo;
    RegistroJugador nuevo;
    nuevo.setIdJugador(archivo.getNewID());
    nuevo.setNombre(nombre);
    if(archivo.guardar(nuevo) != ArchivoError::OK){
        _aviso = archivo.getLastError();
        return;
    }

    guardarEnNavegador();   /// en Windows no hace nada

    _posicionJugador = archivo.getCantidadRegistros() - 1;   /// se agrego al final
    _jugador = nuevo;
    _pantalla.terminarTexto();
    liberarPerfil();
    comenzarPartida();
}

void Juego::liberarPerfil()
{
    /// delete de nullptr no hace nada: se puede llamar aunque no haya lista
    delete [] _jugadores;
    _jugadores = nullptr;
    delete [] _posicionesPerfil;
    _posicionesPerfil = nullptr;
    delete _menuPerfil;
    _menuPerfil = nullptr;
    _cantidadJugadores = 0;
    _cantidadActivos = 0;
}

void Juego::comenzarPartida()
{
    if(!iniciarPartida()){
        _estado = EstadoJuego::MENU;   /// iniciarPartida dejo el motivo en _aviso
        return;
    }
    _estado = EstadoJuego::JUGANDO;
    if(esPisoJefeSinJefe()){
        terminarPartida(ResultadoPartida::VICTORIA);
    }
}

bool Juego::iniciarPartida()
{
    liberarPartida();

    RegistroNivel receta;
    if(!buscarPiso(0, receta)){
        _aviso = "No hay pisos en Niveles.dat";
        return false;
    }

    _teseo = new Personaje("Teseo", Estadisticas(VIDA_INICIAL, ATAQUE_INICIAL, DEFENSA_INICIAL), Posicion());
    if(_teseo == nullptr){
        _aviso = "No hay memoria para empezar la partida";
        return false;
    }

    _respondiendoAcertijo = false;
    _pisoAlcanzado = 0;
    _enemigosDerrotados = 0;
    _experienciaGanada = 0;
    _horaInicio = time(nullptr);

    if(!prepararPiso(receta)){
        _aviso = "No se pudo armar el piso: faltan Enemigos.dat o Items.dat";
        liberarPartida();
        return false;
    }
    return true;
}

bool Juego::buscarPiso(int pisoAnterior, RegistroNivel &receta)
{
    ArchivoNiveles archivo;
    int cantidad = archivo.getCantidadRegistros();
    if(cantidad == 0){
        return false;
    }

    RegistroNivel *niveles = new RegistroNivel[cantidad];
    if(niveles == nullptr){
        return false;
    }
    if(archivo.leerTodos(niveles, cantidad) != ArchivoError::OK){
        delete [] niveles;
        return false;
    }

    /// el de numeroPiso mas chico entre los que vienen despues del anterior (sin eliminados).
    /// Asi el orden lo da numeroPiso y no el orden en que se cargaron en el ABM.
    int elegido = -1;
    for(int i = 0; i < cantidad; i++){
        if(niveles[i].getEliminado() || niveles[i].getNumeroPiso() <= pisoAnterior){
            continue;
        }
        if(elegido == -1 || niveles[i].getNumeroPiso() < niveles[elegido].getNumeroPiso()){
            elegido = i;
        }
    }

    if(elegido != -1){
        receta = niveles[elegido];
    }
    delete [] niveles;
    return elegido != -1;
}

bool Juego::prepararPiso(RegistroNivel receta)
{
    /// el piso anterior se libera entero (laberinto, enemigos, cofres) antes de armar el nuevo
    delete _nivel;
    _nivel = new Nivel(receta);
    if(_nivel == nullptr){
        return false;
    }
    if(!_nivel->preparar()){
        return false;
    }

    _teseo->setPosicion(_nivel->getLaberinto().buscar(TipoCelda::ENTRADA));
    _pisoAlcanzado = _nivel->getNumeroPiso();
    _mensaje = "Piso " + to_string(_nivel->getNumeroPiso()) + ": " + _nivel->getNombre();
    _mensajeEnemigos = "";
    return true;
}

void Juego::moverTeseo(Direccion direccion)
{
    Posicion destino = _teseo->getPosicion().desplazar(direccion);
    Enemigo *enemigo = _nivel->getEnemigoEn(destino);

    if(enemigo != nullptr){
        /// hacia un enemigo: se lo ataca y Teseo se queda donde esta
        bool derrotado = _combate.atacarEnemigo(*_teseo, *enemigo);
        _mensaje = _combate.getUltimoMensaje();

        if(derrotado){
            _enemigosDerrotados++;
            _experienciaGanada += enemigo->getExperienciaOtorgada();
            if(enemigo->getTipo() == TipoEnemigo::JEFE){
                terminarPartida(ResultadoPartida::VICTORIA);
                return;
            }
        }
    }
    else{
        Laberinto &laberinto = _nivel->getLaberinto();
        TipoCelda tipo = laberinto.getTipoCelda(destino);

        if(tipo == TipoCelda::PUERTA){
            abrirAcertijo();
            return;
        }
        /// contra una pared no pasa nada y no se gasta el turno
        if(!laberinto.esTransitable(destino)){
            return;
        }

        _teseo->setPosicion(destino);
        _mensaje = "";

        if(tipo == TipoCelda::COFRE){
            recoger(_nivel->abrirCofre(destino));
        }
        else if(tipo == TipoCelda::ESCALERA){
            bajarPiso();   /// en el piso nuevo los enemigos todavia no juegan
            return;
        }
    }

    turnoEnemigos();
}

void Juego::recoger(Item *item)
{
    if(item == nullptr){
        _mensaje = "El cofre estaba vacio";
        return;
    }

    string nombre = item->getNombre();

    if(item->seGuardaEnInventario()){
        if(_teseo->getInventario().agregar(item)){
            _mensaje = "Teseo guardo " + nombre + describirEfecto(item);   /// ahora es del inventario
            return;
        }
        /// inventario lleno: se usa en el momento para no perderla
        item->aplicar(*_teseo);
        _mensaje = "Inventario lleno: Teseo uso " + nombre;
        delete item;
        return;
    }

    /// arma, armadura o reliquia: el efecto se aplica ya y el item no se guarda
    item->aplicar(*_teseo);
    _mensaje = "Teseo encontro " + nombre + describirEfecto(item);
    delete item;
}

void Juego::usarCuracion()
{
    Inventario &inventario = _teseo->getInventario();
    if(inventario.getCantidad() == 0){
        _mensaje = "No hay curaciones en el inventario";
        return;
    }

    Estadisticas antes = _teseo->getEstadisticas();
    if(antes.getVida() == antes.getVidaMaxima()){
        _mensaje = "La vida ya esta completa";
        return;
    }

    string nombre = inventario.getItem(0)->getNombre();
    _teseo->usarItem(0);   /// aplica la curacion y la libera

    int curado = _teseo->getEstadisticas().getVida() - antes.getVida();
    _mensaje = "Teseo uso " + nombre + " (+" + to_string(curado) + " de vida)";

    turnoEnemigos();   /// curarse gasta el turno
}

void Juego::abrirAcertijo()
{
    Desafio &desafio = _nivel->getDesafio();
    for(int i = 1; i <= 3; i++){
        _menuAcertijo.setOpcion(i, desafio.getOpcion(i));
    }
    _menuAcertijo.reiniciar();
    _respondiendoAcertijo = true;
    _mensaje = "";
    _mensajeEnemigos = "";
}

void Juego::turnoEnemigos()
{
    Posicion posicionTeseo = _teseo->getPosicion();
    int vidaAntes = _teseo->getEstadisticas().getVida();
    int atacantes = 0;
    _mensajeEnemigos = "";   /// se borra solo cuando hay un turno nuevo (chocar una pared no lo es)

    /// primero atacan los que ya estaban pegados a Teseo...
    for(int i = 0; i < _nivel->getCantidadEnemigos() && _teseo->estaVivo(); i++){
        Enemigo *enemigo = _nivel->getEnemigo(i);
        if(enemigo->estaVivo() && sonVecinas(enemigo->getPosicion(), posicionTeseo)){
            _combate.atacarJugador(*enemigo, *_teseo);
            atacantes++;
        }
    }

    /// ...despues se mueven los demas (los que llegan al lado atacan en el turno siguiente)
    _nivel->moverEnemigos(posicionTeseo);

    if(atacantes == 1){
        _mensajeEnemigos = _combate.getUltimoMensaje();
    }
    else if(atacantes > 1){
        int danio = vidaAntes - _teseo->getEstadisticas().getVida();
        _mensajeEnemigos = to_string(atacantes) + " enemigos le hicieron " + to_string(danio) + " a Teseo";
    }

    if(!_teseo->estaVivo()){
        terminarPartida(ResultadoPartida::DERROTA);
    }
}

void Juego::bajarPiso()
{
    RegistroNivel receta;

    /// sin piso siguiente (por ejemplo, si en el ABM se borro el del Minotauro) se gano
    if(!buscarPiso(_nivel->getNumeroPiso(), receta)){
        terminarPartida(ResultadoPartida::VICTORIA);
        return;
    }

    if(!prepararPiso(receta)){
        terminarPartida(ResultadoPartida::ABANDONO);
        _aviso = "No se pudo armar el piso siguiente";
        return;
    }

    if(esPisoJefeSinJefe()){
        terminarPartida(ResultadoPartida::VICTORIA);
    }
}

bool Juego::esPisoJefeSinJefe()
{
    /// un piso JEFE no tiene escalera: si no hay jefe (lo dieron de baja en el ABM), Teseo
    /// quedaria encerrado. Se gana al entrar, igual que cuando no hay piso siguiente.
    if(_nivel->getTipo() != TipoNivel::JEFE){
        return false;
    }
    for(int i = 0; i < _nivel->getCantidadEnemigos(); i++){
        Enemigo *enemigo = _nivel->getEnemigo(i);
        if(enemigo->estaVivo() && enemigo->getTipo() == TipoEnemigo::JEFE){
            return false;
        }
    }
    return true;
}

void Juego::terminarPartida(ResultadoPartida resultado)
{
    _resultado = resultado;
    _duracionSegundos = (int)(time(nullptr) - _horaInicio);

    _puntaje = _experienciaGanada + PUNTOS_POR_PISO * _pisoAlcanzado;
    if(resultado == ResultadoPartida::VICTORIA){
        _puntaje += PUNTOS_POR_VICTORIA;
    }

    _esMejorPuntaje = _puntaje > _jugador.getMejorPuntaje();
    _guardadoOk = guardarPartida();
    guardarEnNavegador();   /// en Windows no hace nada

    liberarPartida();
    _respondiendoAcertijo = false;
    _estado = EstadoJuego::FIN_PARTIDA;
}

bool Juego::guardarPartida()
{
    ArchivoPartidas archivoPartidas;
    RegistroPartida partida;
    partida.setIdPartida(archivoPartidas.getNewID());
    partida.setIdJugador(_jugador.getIdJugador());
    partida.setFecha(fechaDeHoy());
    partida.setNivelAlcanzado(_pisoAlcanzado);
    partida.setEnemigosDerrotados(_enemigosDerrotados);
    partida.setPuntaje(_puntaje);
    partida.setResultado(_resultado);
    partida.setDuracionSegundos(_duracionSegundos);
    bool partidaOk = archivoPartidas.guardar(partida) == ArchivoError::OK;

    /// el perfil se actualiza en su misma posicion del archivo
    _jugador.setPartidasJugadas(_jugador.getPartidasJugadas() + 1);
    if(_puntaje > _jugador.getMejorPuntaje()){
        _jugador.setMejorPuntaje(_puntaje);
    }
    if(_pisoAlcanzado > _jugador.getNivelMaximoAlcanzado()){
        _jugador.setNivelMaximoAlcanzado(_pisoAlcanzado);
    }
    ArchivoJugadores archivoJugadores;
    bool jugadorOk = archivoJugadores.actualizar(_posicionJugador, _jugador) == ArchivoError::OK;

    return partidaOk && jugadorOk;
}

void Juego::liberarPartida()
{
    /// delete de nullptr no hace nada: se puede llamar aunque no haya partida
    delete _nivel;
    _nivel = nullptr;
    delete _teseo;
    _teseo = nullptr;
}

///  dibujo

void Juego::dibujar()
{
    switch(_estado){
        case EstadoJuego::MENU:
        case EstadoJuego::ADMINISTRACION:   /// la ventana esta oculta mientras dura el ABM
            dibujarMenu();
            break;
        case EstadoJuego::PERFIL:
            dibujarPerfil();
            break;
        case EstadoJuego::NOMBRE_NUEVO:
            dibujarNombreNuevo();
            break;
        case EstadoJuego::JUGANDO:
            dibujarPartida();
            if(_respondiendoAcertijo){
                dibujarAcertijo();
            }
            break;
        case EstadoJuego::PAUSA:
            dibujarPartida();
            dibujarPausa();
            break;
        case EstadoJuego::FIN_PARTIDA:
            dibujarFinPartida();
            break;
        case EstadoJuego::RANKING:
            dibujarRanking();
            break;
        case EstadoJuego::CREDITOS:
            dibujarCreditos();
            break;
    }
}

void Juego::dibujarMenu()
{
    dibujarCentrado(_fuenteGrande, "EL LABERINTO", 90, 240, 200, 90);
    dibujarCentrado(_fuenteGrande, "DEL MINOTAURO", 118, 240, 200, 90);

    /// Teseo frente al Minotauro, como portada
    dibujarSprite(ID_SPRITE_TESEO, ANCHO_VENTANA / 2 - 48, 160);
    dibujarSprite(ID_SPRITE_MINOTAURO, ANCHO_VENTANA / 2 + 16, 160);

    _menuPrincipal.dibujar(_pantalla, _fuenteGrande, 240, 32);

    if(!_aviso.empty()){
        dibujarCentrado(_fuente, _aviso, 420, 230, 90, 80);
    }
    if(OPCION_SALIR != NO_EXISTE){
        dibujarCentrado(_fuente, "Flechas: elegir   Enter: aceptar   Esc: salir", 520, 120, 110, 100);
    }
    else{
        dibujarCentrado(_fuente, "Flechas: elegir   Enter: aceptar", 520, 120, 110, 100);
    }
}

void Juego::dibujarPerfil()
{
    const int MENU_Y = 130;
    const int ALTO_OPCION = 30;
    const int OPCIONES_VISIBLES = 9;   /// las demas se ven al bajar con las flechas

    dibujarCentrado(_fuenteGrande, "ELEGIR JUGADOR", 50, 240, 200, 90);
    if(_cantidadActivos == 0){
        dibujarCentrado(_fuente, "Todavia no hay jugadores", 80, 220, 210, 200);
    }

    _menuPerfil->dibujar(_pantalla, _fuenteGrande, MENU_Y, ALTO_OPCION, OPCIONES_VISIBLES);

    /// los datos del jugador marcado (la ultima opcion es "Crear jugador nuevo")
    int seleccionada = _menuPerfil->getSeleccionada();
    if(seleccionada <= _cantidadActivos){
        RegistroJugador &jugador = _jugadores[_posicionesPerfil[seleccionada - 1]];
        dibujarCentrado(_fuente, "Partidas: " + to_string(jugador.getPartidasJugadas())
                        + "   Mejor puntaje: " + to_string(jugador.getMejorPuntaje())
                        + "   Piso maximo: " + to_string(jugador.getNivelMaximoAlcanzado()),
                        450, 220, 210, 200);
    }

    if(!_aviso.empty()){
        dibujarCentrado(_fuente, _aviso, 480, 230, 90, 80);
    }
    dibujarCentrado(_fuente, "Flechas: elegir   Enter: jugar   Esc: volver", 520, 120, 110, 100);
}

void Juego::dibujarNombreNuevo()
{
    const int ANCHO_CAJA = 360;   /// entran los 19 caracteres con la fuente grande (16 px)
    const int ALTO_CAJA = 48;
    const int CAJA_X = (ANCHO_VENTANA - ANCHO_CAJA) / 2;
    const int CAJA_Y = 200;

    dibujarCentrado(_fuenteGrande, "JUGADOR NUEVO", 110, 240, 200, 90);
    dibujarCentrado(_fuente, "Escribi tu nombre (hasta " + to_string(LARGO_NOMBRE_JUGADOR) + " caracteres)",
                    160, 220, 210, 200);

    /// el nombre con un guion bajo de cursor al final
    dibujarRecuadro(CAJA_X, CAJA_Y, ANCHO_CAJA, ALTO_CAJA);
    _fuenteGrande.dibujar(_pantalla, _nombreNuevo + "_", CAJA_X + 16, CAJA_Y + 16, 240, 235, 220);

    if(!_aviso.empty()){
        dibujarCentrado(_fuente, _aviso, 280, 230, 90, 80);
    }
    dibujarCentrado(_fuente, "Enter: crear y jugar   Borrar: corregir   Esc: volver", 520, 120, 110, 100);
}

void Juego::dibujarPartida()
{
    dibujarLaberinto();
    dibujarEntidades();
    dibujarHud();
}

int Juego::getMargenX()
{
    return (ANCHO_VENTANA - _nivel->getLaberinto().getColumnas() * TAMANIO_CELDA) / 2;
}

void Juego::dibujarLaberinto()
{
    Laberinto &laberinto = _nivel->getLaberinto();
    int margenX = getMargenX();
    int indicePiso = (int)TipoCelda::PISO;

    for(int f = 0; f < laberinto.getFilas(); f++){
        for(int c = 0; c < laberinto.getColumnas(); c++){
            int x = margenX + c * TAMANIO_CELDA;
            int y = MARGEN_Y + f * TAMANIO_CELDA;
            TipoCelda tipo = laberinto.getTipoCelda(Posicion(f, c));

            /// todo lo que no es pared se apoya sobre el piso (el cofre tiene fondo transparente)
            if(tipo != TipoCelda::PARED){
                _spritesCeldas[indicePiso].dibujar(_pantalla, x, y);
            }
            if(tipo != TipoCelda::PISO){
                _spritesCeldas[(int)tipo].dibujar(_pantalla, x, y);
            }
        }
    }
}

void Juego::dibujarEntidades()
{
    int margenX = getMargenX();

    for(int i = 0; i < _nivel->getCantidadEnemigos(); i++){
        Enemigo *enemigo = _nivel->getEnemigo(i);
        if(enemigo->estaVivo()){
            Posicion p = enemigo->getPosicion();
            dibujarSprite(enemigo->getIdSprite(), margenX + p.getColumna() * TAMANIO_CELDA,
                          MARGEN_Y + p.getFila() * TAMANIO_CELDA);
        }
    }

    Posicion p = _teseo->getPosicion();
    dibujarSprite(_teseo->getIdSprite(), margenX + p.getColumna() * TAMANIO_CELDA,
                  MARGEN_Y + p.getFila() * TAMANIO_CELDA);
}

void Juego::dibujarHud()
{
    const int X_IZQUIERDA = 16;
    const int X_DERECHA = 400;
    const int ANCHO_BARRA = 180;
    Estadisticas e = _teseo->getEstadisticas();

    /// columna izquierda: piso, barras y numeros
    _fuente.dibujar(_pantalla, "Piso " + to_string(_nivel->getNumeroPiso()) + " - " + _nivel->getNombre(),
                    X_IZQUIERDA, HUD_Y + 4, 240, 200, 90);

    int y = HUD_Y + 4 + ALTO_LINEA + 4;
    _fuente.dibujar(_pantalla, "Vida", X_IZQUIERDA, y, 220, 210, 200);
    dibujarBarra(X_IZQUIERDA + 48, y - 1, ANCHO_BARRA, e.getVida(), e.getVidaMaxima(), 200, 40, 40);
    _fuente.dibujar(_pantalla, to_string(e.getVida()) + "/" + to_string(e.getVidaMaxima()),
                    X_IZQUIERDA + 56 + ANCHO_BARRA, y, 220, 210, 200);

    y += ALTO_LINEA + 2;
    int experienciaParaSubir = _teseo->getNivel() * 100;   /// la regla de Personaje::ganarExperiencia
    _fuente.dibujar(_pantalla, "Exp", X_IZQUIERDA, y, 220, 210, 200);
    dibujarBarra(X_IZQUIERDA + 48, y - 1, ANCHO_BARRA, _teseo->getExperiencia(), experienciaParaSubir, 60, 110, 220);
    _fuente.dibujar(_pantalla, to_string(_teseo->getExperiencia()) + "/" + to_string(experienciaParaSubir),
                    X_IZQUIERDA + 56 + ANCHO_BARRA, y, 220, 210, 200);

    y += ALTO_LINEA + 2;
    _fuente.dibujar(_pantalla, "Nivel " + to_string(_teseo->getNivel()) + "   Ataque " + to_string(e.getAtaque())
                    + "   Defensa " + to_string(e.getDefensa()), X_IZQUIERDA, y, 220, 210, 200);

    /// columna derecha: las curaciones del inventario, una imagen por item
    Inventario &inventario = _teseo->getInventario();
    _fuente.dibujar(_pantalla, "Curaciones " + to_string(inventario.getCantidad()) + "/"
                    + to_string(inventario.getCapacidad()), X_DERECHA, HUD_Y + 4, 220, 210, 200);
    for(int i = 0; i < inventario.getCantidad(); i++){
        dibujarSprite(inventario.getItem(i)->getIdSprite(), X_DERECHA + i * (TAMANIO_CELDA + 2), HUD_Y + 20);
    }

    /// lo que paso en el ultimo turno
    y = HUD_Y + 74;
    _fuente.dibujar(_pantalla, _mensaje, X_IZQUIERDA, y, 240, 235, 220);
    _fuente.dibujar(_pantalla, _mensajeEnemigos, X_IZQUIERDA, y + ALTO_LINEA + 2, 230, 110, 90);

    dibujarCentrado(_fuente, "Flechas: mover/atacar   Enter: curarse   Esc: pausa",
                    ALTO_VENTANA - 16, 120, 110, 100);
}

void Juego::dibujarAcertijo()
{
    const int X = 32;
    const int Y = 80;
    const int ANCHO = ANCHO_VENTANA - 2 * X;
    dibujarRecuadro(X, Y, ANCHO, 300);

    dibujarCentrado(_fuenteGrande, "LA PUERTA ESTA CERRADA", Y + 20, 240, 200, 90);

    Desafio &desafio = _nivel->getDesafio();
    int y = dibujarParrafo(desafio.getEnunciado(), X + 24, Y + 60, ANCHO - 48);

    _menuAcertijo.dibujar(_pantalla, _fuenteGrande, y + 20, 30);

    /// el resultado de la ultima respuesta (si fue incorrecta)
    dibujarCentrado(_fuente, _mensaje, Y + 240, 230, 110, 90);
    dibujarCentrado(_fuente, "Flechas y Enter: responder   Esc: alejarse", Y + 270, 120, 110, 100);
}

void Juego::dibujarPausa()
{
    dibujarRecuadro(160, 150, 320, 140);
    dibujarCentrado(_fuenteGrande, "PAUSA", 175, 240, 200, 90);
    _menuPausa.dibujar(_pantalla, _fuenteGrande, 215, 30);
}

void Juego::dibujarFinPartida()
{
    switch(_resultado){
        case ResultadoPartida::VICTORIA:
            dibujarCentrado(_fuenteGrande, "VICTORIA", 70, 240, 200, 90);
            dibujarCentrado(_fuente, "Teseo vencio al Minotauro", 100, 220, 210, 200);
            break;
        case ResultadoPartida::DERROTA:
            dibujarCentrado(_fuenteGrande, "DERROTA", 70, 220, 60, 50);
            dibujarCentrado(_fuente, "Teseo cayo en el laberinto", 100, 220, 210, 200);
            break;
        case ResultadoPartida::ABANDONO:
            dibujarCentrado(_fuenteGrande, "PARTIDA ABANDONADA", 70, 180, 170, 160);
            break;
    }

    int minutos = _duracionSegundos / 60;
    int segundos = _duracionSegundos % 60;
    string textoSegundos = (segundos < 10 ? "0" : "") + to_string(segundos);

    int y = 150;
    dibujarCentrado(_fuente, "Jugador: " + _jugador.getNombre(), y, 220, 210, 200);
    dibujarCentrado(_fuente, "Piso alcanzado: " + to_string(_pisoAlcanzado), y + 24, 220, 210, 200);
    dibujarCentrado(_fuente, "Enemigos derrotados: " + to_string(_enemigosDerrotados), y + 48, 220, 210, 200);
    dibujarCentrado(_fuente, "Experiencia ganada: " + to_string(_experienciaGanada), y + 72, 220, 210, 200);
    dibujarCentrado(_fuente, "Duracion: " + to_string(minutos) + ":" + textoSegundos, y + 96, 220, 210, 200);

    dibujarCentrado(_fuenteGrande, "Puntaje: " + to_string(_puntaje), y + 140, 240, 200, 90);
    if(_esMejorPuntaje){
        dibujarCentrado(_fuente, "Nuevo mejor puntaje!", y + 170, 120, 200, 120);
    }
    if(!_guardadoOk){
        dibujarCentrado(_fuente, "No se pudo guardar la partida", y + 200, 230, 90, 80);
    }

    dibujarCentrado(_fuente, "Enter: volver al menu", 520, 120, 110, 100);
}

void Juego::dibujarRanking()
{
    dibujarCentrado(_fuenteGrande, "RANKING", 50, 240, 200, 90);
    dibujarCentrado(_fuente, "Las " + to_string(CANTIDAD_RANKING) + " mejores partidas", 80, 220, 210, 200);

    if(_cantidadRanking == 0){
        dibujarCentrado(_fuente, "Todavia no hay partidas", 240, 220, 210, 200);
        dibujarCentrado(_fuente, "Enter o Esc: volver al menu", 520, 120, 110, 100);
        return;
    }

    /// una columna por dato, cada una en una x fija
    const int X_PUESTO = 40;
    const int X_JUGADOR = 80;
    const int X_PUNTAJE = 248;
    const int X_RESULTADO = 330;
    const int X_PISO = 440;
    const int X_FECHA = 496;
    const int ALTO_RENGLON = 26;

    int y = 120;
    _fuente.dibujar(_pantalla, "#", X_PUESTO, y, 150, 140, 130);
    _fuente.dibujar(_pantalla, "JUGADOR", X_JUGADOR, y, 150, 140, 130);
    _fuente.dibujar(_pantalla, "PUNTOS", X_PUNTAJE, y, 150, 140, 130);
    _fuente.dibujar(_pantalla, "RESULTADO", X_RESULTADO, y, 150, 140, 130);
    _fuente.dibujar(_pantalla, "PISO", X_PISO, y, 150, 140, 130);
    _fuente.dibujar(_pantalla, "FECHA", X_FECHA, y, 150, 140, 130);
    _pantalla.dibujarRectangulo(X_PUESTO, y + 14, ANCHO_VENTANA - 2 * X_PUESTO, 2, 150, 110, 50);

    for(int i = 0; i < _cantidadRanking; i++){
        y += ALTO_RENGLON;
        RegistroPartida partida = _ranking[i];
        Fecha fecha = partida.getFecha();

        /// los tres primeros en dorado
        int rojo = 220, verde = 210, azul = 200;
        if(i < 3){
            rojo = 240; verde = 200; azul = 90;
        }

        _fuente.dibujar(_pantalla, to_string(i + 1), X_PUESTO, y, rojo, verde, azul);
        _fuente.dibujar(_pantalla, _nombresRanking[i], X_JUGADOR, y, rojo, verde, azul);
        _fuente.dibujar(_pantalla, to_string(partida.getPuntaje()), X_PUNTAJE, y, rojo, verde, azul);
        _fuente.dibujar(_pantalla, textoResultado(partida.getResultado()), X_RESULTADO, y, rojo, verde, azul);
        _fuente.dibujar(_pantalla, to_string(partida.getNivelAlcanzado()), X_PISO, y, rojo, verde, azul);
        _fuente.dibujar(_pantalla, dosDigitos(fecha.getDia()) + "/" + dosDigitos(fecha.getMes()) + "/"
                        + to_string(fecha.getAnio()), X_FECHA, y, rojo, verde, azul);
    }

    dibujarCentrado(_fuente, "Enter o Esc: volver al menu", 520, 120, 110, 100);
}

void Juego::dibujarCreditos()
{
    dibujarCentrado(_fuenteGrande, "CREDITOS", 50, 240, 200, 90);
    dibujarCentrado(_fuente, "El Laberinto del Minotauro", 90, 240, 235, 220);

    dibujarCentrado(_fuente, "Programacion II - UTN FRGP", 130, 220, 210, 200);
    dibujarCentrado(_fuente, "Tecnicatura Universitaria en Programacion", 148, 220, 210, 200);
    dibujarCentrado(_fuente, "2026, segundo cuatrimestre - Comision Jueves Virtual", 166, 220, 210, 200);

    int y = 206;
    dibujarCentrado(_fuente, "INTEGRANTES", y, 240, 200, 90);
    for(int i = 0; i < CANTIDAD_INTEGRANTES; i++){
        y += 18;
        dibujarCentrado(_fuente, INTEGRANTES[i], y, 240, 235, 220);
    }

    y += 40;
    dibujarCentrado(_fuente, "RECURSOS", y, 240, 200, 90);
    dibujarCentrado(_fuente, "Graficos: Dungeon Crawl 32x32 tiles", y + 18, 220, 210, 200);
    dibujarCentrado(_fuente, "(OpenGameArt, licencia CC0)", y + 32, 150, 140, 130);
    dibujarCentrado(_fuente, "Fuente: Press Start 2P", y + 54, 220, 210, 200);
    dibujarCentrado(_fuente, "(SIL Open Font License 1.1)", y + 68, 150, 140, 130);
    dibujarCentrado(_fuente, "Hecho con SDL 2, SDL_image y SDL_ttf", y + 90, 220, 210, 200);
    dibujarCentrado(_fuente, "(licencia zlib)", y + 104, 150, 140, 130);

    dibujarCentrado(_fuente, "Enter o Esc: volver al menu", 520, 120, 110, 100);
}

/// ayudas de dibujo

void Juego::dibujarSprite(int idSprite, int x, int y)
{
    /// sin imagen para ese id: un cuadrado violeta, para que se note pero no se rompa nada
    if(idSprite < 0 || idSprite >= CANTIDAD_SPRITES || _sprites[idSprite].getAncho() == 0){
        _pantalla.dibujarRectangulo(x + 4, y + 4, TAMANIO_CELDA - 8, TAMANIO_CELDA - 8, 200, 0, 200);
        return;
    }
    _sprites[idSprite].dibujar(_pantalla, x, y);
}

void Juego::dibujarBarra(int x, int y, int ancho, int valor, int maximo, int rojo, int verde, int azul)
{
    const int ALTO_BARRA = 10;
    _pantalla.dibujarRectangulo(x, y, ancho, ALTO_BARRA, 60, 55, 50);   /// el fondo, gris

    /// la parte llena es proporcional: ancho * valor / maximo (sin dividir por cero)
    if(maximo > 0 && valor > 0){
        int lleno = ancho * valor / maximo;
        if(lleno > ancho){
            lleno = ancho;
        }
        _pantalla.dibujarRectangulo(x, y, lleno, ALTO_BARRA, rojo, verde, azul);
    }
}

void Juego::dibujarRecuadro(int x, int y, int ancho, int alto)
{
    const int BORDE = 3;
    _pantalla.dibujarRectangulo(x, y, ancho, alto, 150, 110, 50);   /// borde bronce
    _pantalla.dibujarRectangulo(x + BORDE, y + BORDE, ancho - 2 * BORDE, alto - 2 * BORDE, 20, 16, 12);
}

void Juego::dibujarCentrado(Fuente &fuente, std::string texto, int y, int rojo, int verde, int azul)
{
    int x = (ANCHO_VENTANA - fuente.medirAncho(texto)) / 2;
    fuente.dibujar(_pantalla, texto, x, y, rojo, verde, azul);
}

int Juego::dibujarParrafo(std::string texto, int x, int y, int anchoMaximo)
{
    /// se arma cada renglon palabra por palabra mientras entre en el ancho
    string renglon = "";
    string palabra = "";

    for(int i = 0; i <= (int)texto.size(); i++){
        bool finDePalabra = (i == (int)texto.size() || texto[i] == ' ');
        if(!finDePalabra){
            palabra += texto[i];
            continue;
        }
        if(palabra.empty()){
            continue;
        }

        string probado = renglon.empty() ? palabra : renglon + " " + palabra;
        if(!renglon.empty() && _fuente.medirAncho(probado) > anchoMaximo){
            _fuente.dibujar(_pantalla, renglon, x, y, 230, 220, 190);
            y += ALTO_LINEA;
            renglon = palabra;
        }
        else{
            renglon = probado;
        }
        palabra = "";
    }

    if(!renglon.empty()){
        _fuente.dibujar(_pantalla, renglon, x, y, 230, 220, 190);
        y += ALTO_LINEA;
    }
    return y;
}

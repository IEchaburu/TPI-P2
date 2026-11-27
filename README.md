# TPI-P2 · El Laberinto del Minotauro

Trabajo práctico integrador de Programación II (UTN FRGP, TUP). Videojuego en C++ con
**SDL 2** (+ SDL_image para PNG y SDL_ttf para fuentes).

## Jugar

- **En el navegador, sin instalar nada:** https://iechaburu.github.io/TPI-P2/
  (con el teclado de una computadora; las partidas quedan guardadas en ese navegador).
- **En Windows:** descargar el zip de la
  [release v1.0](https://github.com/IEchaburu/TPI-P2/releases/tag/v1.0), descomprimirlo y
  abrir `TPI-P2.exe`.

## Esta rama: `version-web`

`main` es el juego **tal como se entregó y se defendió** (tag `v1.0`) y no cambia. Esta rama
parte de ahí y suma lo necesario para jugarlo en el navegador; nunca se mergea a `main`.

| Cambio | Dónde |
|---|---|
| Elegir y crear el jugador en la ventana (antes era por consola), también en Windows | `Juego` (estados `PERFIL` y `NOMBRE_NUEVO`), `Pantalla`, `Validador`, `Menu` |
| Una vuelta del bucle por llamada: el navegador la llama una vez por cuadro | `Juego::darVuelta()` y `Juego::vueltaNavegador()` |
| Sin "Administrar" ni "Salir" en la web (no hay consola para el ABM ni ventana que cerrar) | Opciones del menú en `Juego.cpp` |
| `Jugadores.dat` y `Partidas.dat` guardados en el navegador (IndexedDB) | `montarGuardado()` y `guardarEnNavegador()` en `Juego.cpp` |
| La página y el script de compilación | `web/index.html`, `web/compilar-web.ps1` |

Lo que es solo de la web está entre `#ifdef __EMSCRIPTEN__` y solo en `presentacion/`: con
Code::Blocks el proyecto compila y se juega igual que siempre (con el perfil en la ventana).

**Compilar la versión web** (hace falta [Emscripten](https://emscripten.org/docs/getting_started/downloads.html)
instalado fuera del repo):

```powershell
.\web\compilar-web.ps1 -Emsdk C:\ruta\a\emsdk
py -m http.server 8000 --directory web\salida    # y abrir http://localhost:8000
```

La página publicada está en la rama `gh-pages` (solo los archivos compilados de `web/salida/`).

## Cómo abrirlo

1. Instalar **Code::Blocks 25.03 con MinGW** (el instalador `codeblocks-25.03mingw-setup.exe`).
   No hace falta configurar nada más: SDL 2 ya viene dentro del proyecto.
2. Abrir `TPI-P2.cbp`.
3. **Build and run** (F9). Se abre el menú del juego; se maneja con las flechas, Enter y Esc.

## Estructura

| Carpeta | Qué hay | Regla |
|---|---|---|
| `dominio/` | Las reglas del juego: `Entidad` y `Item` con sus hijas, `Laberinto`, `Nivel`, `Combate`, `Desafio`… y `Enumeradores.h` con **todos** los enums | **Nunca incluye `SDL.h`** |
| `persistencia/` | Los `Registro*` (lo que se graba) y los `Archivo*` (los únicos con `fopen`/`fread`/`fwrite`) | Registros planos: `char[]`, sin punteros, sin virtuales |
| `presentacion/` | `Pantalla`, `Sprite`, `Fuente`, `Menu`, `MenuAdministracion`, `Validador`, `Juego` | Lo único que dibuja o lee el teclado |

**Todas las clases ya existen**, con su `.h` y su `.cpp`, y ya están en `TPI-P2.cbp`. Cada uno
implementa los `.cpp` que tiene asignados (los que dicen `TODO`). Los `.h` son el acuerdo entre
nosotros: **si necesitás cambiar un `.h` ajeno, avisá antes** (en el issue o al líder), porque
otro puede estar usándolo.

## Cómo colaborar

1. Tomá un issue de la pestaña *Issues* (están por semana, en *Milestones*).
2. Trabajá en **una rama propia** (o en un fork del repositorio), nunca directo en `main`.
3. Cuando compile sin errores, abrí un **Pull Request** hacia `main` y nombrá el issue
   (`Cierra #12`). Solo el líder del proyecto (@IEchaburu) mergea a `main`.

Si nunca usaste git, instalá **GitHub Desktop**: clonar, crear rama, commitear y abrir el PR
se hace con botones.

## Reglas para trabajar en el proyecto

- **Cada `.cpp` o `.h` nuevo hay que agregarlo al proyecto** (*Project → Add files…*),
  si no Code::Blocks no lo compila. Debería hacer falta poco: las clases ya están creadas.
- Imágenes en `images/` (PNG o BMP) y fuentes en `fuentes/`. Se cargan con rutas relativas
  a la carpeta del proyecto (`"images/UTN.bmp"`), que es desde donde Code::Blocks ejecuta.
- **No tocar `SDL2/`** ni las DLL de la raíz: son la biblioteca tal cual la publica SDL.
- `bin/` y `obj/` los genera Code::Blocks; no se suben al repositorio.
- Estilo de la cátedra: atributos privados `_camelCase`, getters y setters, `enum class`,
  `nullptr`, `using namespace std;` solo en los `.cpp`, `#pragma once` en los `.h`. Todo
  `new` tiene su `delete` en el destructor. Sin `std::vector` (la memoria dinámica se
  demuestra con `new`/`delete[]`).
- Para ver cómo se usa SDL 2 (cargar una imagen, escribir texto), mirá el `main.cpp` del
  primer commit del repositorio.

## Para entregar o ejecutar fuera de Code::Blocks

El `.exe` necesita al lado: `SDL2.dll`, `SDL2_image.dll`, `SDL2_ttf.dll`, las carpetas
`images/` y `fuentes/`, y los `.dat`.

## Versiones y licencias

- SDL 2.32.10, SDL_image 2.8.12, SDL_ttf 2.24.0 (64 bits, MinGW). Licencia zlib, en
  `SDL2/licencias/`.
- Fuente *Press Start 2P* (SIL Open Font License, en `fuentes/OFL.txt`).
- Versión web: Emscripten 7.0.1, con sus propias SDL 2.32.10, SDL_image 2.6.0 y SDL_ttf 2.20.2.

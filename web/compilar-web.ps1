# Compila la version web del juego con Emscripten (em++) y la deja en web/salida/:
# index.html (la pagina), index.js y index.wasm (el juego) e index.data (images/, fuentes/
# y los .dat de contenido, que el navegador carga como si fueran archivos).
#
# Hace falta el SDK de Emscripten (emsdk) instalado y activado, FUERA del repo:
#   git clone https://github.com/emscripten-core/emsdk.git
#   cd emsdk;  py emsdk.py install latest;  py emsdk.py activate latest
#
# Uso (desde cualquier carpeta):
#   .\web\compilar-web.ps1 -Emsdk C:\ruta\a\emsdk
# Para probarla hace falta un servidor (abrir el .html con doble clic no anda):
#   py -m http.server 8000 --directory web\salida     y abrir http://localhost:8000
#
# El codigo es el mismo que en Windows: lo distinto de la web esta en presentacion/, con
# #ifdef __EMSCRIPTEN__. SDL 2, SDL_image y SDL_ttf los trae Emscripten ("ports"): la carpeta
# SDL2/ del repo es solo para Windows. -lidbfs.js suma IDBFS, con el que Juego.cpp guarda
# Jugadores.dat y Partidas.dat en el navegador (IndexedDB). Va entre comillas: PowerShell parte
# en dos un argumento que empieza con - y tiene un punto.
param(
    [string]$Emsdk = $env:EMSDK
)

if ($Emsdk -eq "" -or -not (Test-Path (Join-Path $Emsdk "emsdk_env.ps1"))) {
    Write-Host "No se encontro emsdk. Pasar la carpeta: .\web\compilar-web.ps1 -Emsdk C:\ruta\a\emsdk"
    exit 1
}

# deja em++ en el PATH de esta sesion
. (Join-Path $Emsdk "emsdk_env.ps1") | Out-Null

$repo = Split-Path $PSScriptRoot
Push-Location $repo
try {
    New-Item -ItemType Directory -Force "web\salida" | Out-Null

    $fuentes = @("main.cpp") + (Get-ChildItem "dominio\*.cpp", "persistencia\*.cpp", "presentacion\*.cpp" |
               ForEach-Object { Resolve-Path -Relative $_.FullName })

    # los .dat de contenido; Jugadores.dat y Partidas.dat los crea el juego al jugar
    $datos = @()
    foreach ($dat in "Niveles.dat", "Enemigos.dat", "Items.dat", "Acertijos.dat") {
        $datos += "--preload-file"
        $datos += "$dat@/$dat"
    }

    & em++ -std=c++17 -O2 -Wall -Wextra -Idominio -Ipersistencia -Ipresentacion $fuentes `
        -sUSE_SDL=2 -sUSE_SDL_IMAGE=2 -sSDL2_IMAGE_FORMATS=png -sUSE_SDL_TTF=2 `
        -sALLOW_MEMORY_GROWTH=1 "-lidbfs.js" `
        --preload-file "images@/images" --preload-file "fuentes@/fuentes" $datos `
        --shell-file "web\index.html" -o "web\salida\index.html"

    if ($LASTEXITCODE -ne 0) {
        Write-Host "NO COMPILA"
        exit 1
    }
    Write-Host "Listo: web\salida\"
    Get-ChildItem "web\salida" | ForEach-Object { "  {0,-12} {1,8:N0} KB" -f $_.Name, ($_.Length / 1KB) }
}
finally {
    Pop-Location
}

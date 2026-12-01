# Ecos

Videojuego de terror y exploración con vista cenital 3D y el sonido como mecánica principal.
Proyecto académico en C++17 con SFML y OpenGL. La simulación usa la cuadrícula
del mapa y la cámara ortográfica sigue al jugador.

## Compilar

    cmake -S . -B build
    cmake --build build

## Ejecutar

    ./build/ecos            (Linux/macOS)
    .\build\ecos.exe        (Windows con Ninja)
    .\build\Debug\ecos.exe  (Windows con Visual Studio, configuración Debug)

## Controles

- WASD o flechas para moverse.
- E para emitir el eco.
- F para recoger la llave o accionar un interruptor.
- Escape para salir.

## Pruebas

    ctest --test-dir build --output-on-failure

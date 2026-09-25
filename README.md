# Ecos

Videojuego de terror y exploración 2D donde el sonido es la mecánica principal.
Proyecto académico en C++17 con SFML.

## Compilar

    cmake -S . -B build
    cmake --build build

## Ejecutar

    ./build/ecos            (Linux/macOS)
    build\Debug\ecos.exe    (Windows con Visual Studio)

## Pruebas

    ctest --test-dir build --output-on-failure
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

## Menú y controles

- Escribe tu nombre al abrir el juego y confirma con Enter.
- En la clasificación, usa las flechas izquierda y derecha para ver otro nivel y arriba
  o abajo para cambiar de página. Enter abre la selección de niveles.
- En la selección, usa las flechas arriba y abajo o W y S para elegir un nivel.
  Enter inicia la partida y Retroceso vuelve a la clasificación.
- WASD o flechas para caminar. Mantén Shift para correr.
- E emite un eco y F interactúa.
- Correr hace más ruido y facilita que las criaturas te encuentren.
  Las criaturas caminan al patrullar y corren durante la persecución.
- El eco revela las paredes y puertas cerradas cuando la onda las alcanza.
  Las revela temporalmente hasta seis casillas. La criatura también puede oír el eco.
- Desde **Túneles** (nivel 5), las llaves y los botones aparecen temporalmente cuando
  los alcanza el eco emitido con E.
- La niebla limita la visión normal a un radio de seis casillas. La criatura aparece brevemente cuando la
  alcanza el eco y está a cinco casillas o menos del jugador.
- Las trampas sonoras son invisibles y se activan al pasar por encima.
  Al salir de su zona se rearma.
- Esc pausa o reanuda la partida. En la pausa, usa las flechas arriba y abajo (o W y S) para elegir entre reanudar y volver al menú principal. Confirma con Enter.
  La pausa detiene el cronómetro. Volver al menú abandona el intento actual.
- Enter vuelve al menú desde la pantalla de resultado. Fuera de una partida, Esc cierra el juego.

Cada vez que abres el juego, solo **Sala de prueba** está desbloqueada. Es un tutorial con indicaciones
en pantalla. La llave abre la primera puerta y los tres botones abren la segunda.
Al llegar a la salida se desbloquea **Archivo subterráneo**. La derrota permite volver al menú
para intentarlo de nuevo. En Archivo subterráneo, la llave abre el sector de
patrulla y los interruptores I, II y III abren el paso hacia la salida.
Completa Archivo subterráneo para desbloquear **Subestación**, donde la criatura
detecta antes al jugador, persigue más rápido y busca durante más tiempo.
Los niveles 4 a 6 son **Bodega**, **Túneles** y **Reactor**, con dos criaturas.
**Cisterna**, **Fundición** y **Nexo** cierran la campaña con tres criaturas.
A partir de Bodega, las criaturas corren más rápido, detectan al jugador desde
más lejos y prolongan la búsqueda a medida que avanzas.
La llave y los botones abren dos puertas distintas en cada mapa nuevo.
Nexo tiene cuatro habitaciones y una salida fija. La llave y los cinco botones
(I a V) se redistribuyen al iniciar cada partida, y los muros interiores cambian
cada doce segundos. Una de las dos puertas de la primera habitación es falsa:
si intentas abrirla con F, atraerá a las criaturas cinco segundos después.
La visión y el eco de Nexo alcanzan dos casillas y media.

La clasificación conserva el mejor tiempo de cada nombre por nivel y solo registra
victorias. Usa el mismo nombre para actualizar tus marcas. En Windows, la
clasificación se guarda en C:/Users/Lenovo/Desktop/Proyecto Uni/tiempos.tsv.
En Linux y macOS se guarda en Ecos/tiempos.tsv dentro de XDG_DATA_HOME
(por defecto, ~/.local/share).

## Audio

Great Fairy Fountain (pista 40) se reproduce en bucle en el menú principal
(assets/audio/menu.wav). Sorrow de Until Then suena en bucle durante los
niveles (assets/audio/ambiente.wav). Small Item Catch (pista 9) suena una vez
al llegar a la salida (assets/audio/victoria.wav). La pantalla de Game Over
reproduce el sonido de Super Mario World (assets/audio/game_over.wav) cuando
la criatura te atrapa. Al pulsar E suena el eco (assets/audio/eco.wav).
Los efectos de pasos del jugador y de la criatura son originales provisionales.
Para sustituirlos, usa pasos_jugador.wav y pasos_enemigo.wav (mono para audio
espacial) en assets/audio.

## Pruebas

    ctest --test-dir build --output-on-failure

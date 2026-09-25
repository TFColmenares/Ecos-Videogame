cmake_minimum_required(VERSION 3.24)
project(Ecos VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Algunas dependencias de terceros (p. ej. FreeType, usada por SFML) declaran
# una version minima de CMake muy antigua, incompatible con CMake 4+.
# Esto le dice a CMake que las trate como si pidieran al menos la 3.5.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

# --- Dependencias ---------------------------------------------------------
include(FetchContent)

set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG        3.0.0
    GIT_SHALLOW    ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(SFML)

# --- Utilidades -----------------------------------------------------------
function(ecos_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

# En Windows, copia las DLLs de terceros junto al ejecutable tras compilar.
# Si el target no depende de ninguna DLL, el comando no hace nada en vez de
# fallar por falta de archivos de origen.
function(ecos_copy_runtime_dlls target)
    if(WIN32)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E
                    "$<IF:$<BOOL:$<TARGET_RUNTIME_DLLS:${target}>>,copy_if_different,true>"
                    $<TARGET_RUNTIME_DLLS:${target}>
                    $<TARGET_FILE_DIR:${target}>
            COMMAND_EXPAND_LISTS
            VERBATIM)
    endif()
endfunction()

# --- Biblioteca con toda la lógica del juego ------------------------------
# Todo lo que esté en src/ (menos main.cpp) se compila aquí.
file(GLOB_RECURSE ECOS_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.cpp")
list(REMOVE_ITEM ECOS_SOURCES "${CMAKE_SOURCE_DIR}/src/main.cpp")

add_library(ecos_lib STATIC ${ECOS_SOURCES})
target_include_directories(ecos_lib PUBLIC "${CMAKE_SOURCE_DIR}/include")
target_link_libraries(ecos_lib PUBLIC SFML::Graphics SFML::Audio)
ecos_enable_warnings(ecos_lib)

# Con MinGW (g++ de MSYS2), el ejecutable depende por defecto de las DLLs
# del runtime de C++ (libstdc++-6.dll, libgcc_s_seh-1.dll,
# libwinpthread-1.dll). Enlazarlas de forma estatica evita depender de que
# esas DLLs esten en el PATH del sistema: el .exe queda autocontenido y
# corre en cualquier maquina, tenga o no MSYS2 instalado.
# PUBLIC para que ecos y ecos_tests, que enlazan con ecos_lib, lo hereden.
if(MINGW)
    target_link_options(ecos_lib PUBLIC -static-libgcc -static-libstdc++ -static)
endif()

# --- Ejecutable -----------------------------------------------------------
add_executable(ecos src/main.cpp)
target_link_libraries(ecos PRIVATE ecos_lib)
ecos_enable_warnings(ecos)
ecos_copy_runtime_dlls(ecos)

# --- Pruebas --------------------------------------------------------------
option(ECOS_BUILD_TESTS "Compilar las pruebas" ON)
if(ECOS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
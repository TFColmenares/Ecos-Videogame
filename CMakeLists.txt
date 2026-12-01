cmake_minimum_required(VERSION 3.24)
project(Ecos VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

include(FetchContent)
find_package(OpenGL REQUIRED)

set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG        3.0.0
    GIT_SHALLOW    ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(SFML)

function(ecos_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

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

file(GLOB_RECURSE ECOS_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.cpp")
list(REMOVE_ITEM ECOS_SOURCES "${CMAKE_SOURCE_DIR}/src/main.cpp")

add_library(ecos_lib STATIC ${ECOS_SOURCES})
target_include_directories(ecos_lib PUBLIC "${CMAKE_SOURCE_DIR}/include")
target_link_libraries(ecos_lib PUBLIC SFML::Graphics SFML::Audio PRIVATE OpenGL::GL)
ecos_enable_warnings(ecos_lib)

# Ruta absoluta a assets/, para cargar mapas y otros recursos sin
# depender de copiar archivos al directorio de build. Suficiente para
# desarrollo; la Etapa de pulido revisara esto para la version final
# distribuible del juego.
target_compile_definitions(ecos_lib PRIVATE "ECOS_ASSETS_DIR=\"${CMAKE_SOURCE_DIR}/assets\"")

if(MINGW)
    target_link_options(ecos_lib PUBLIC -static-libgcc -static-libstdc++ -static)
endif()

add_executable(ecos src/main.cpp)
target_link_libraries(ecos PRIVATE ecos_lib)
ecos_enable_warnings(ecos)
ecos_copy_runtime_dlls(ecos)

option(ECOS_BUILD_TESTS "Compilar las pruebas" ON)
if(ECOS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

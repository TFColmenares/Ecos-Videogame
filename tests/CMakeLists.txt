include(FetchContent)

FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.5.2
    GIT_SHALLOW    ON)
FetchContent_MakeAvailable(Catch2)
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)

file(GLOB_RECURSE ECOS_TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")

add_executable(ecos_tests ${ECOS_TEST_SOURCES})
target_link_libraries(ecos_tests PRIVATE ecos_lib Catch2::Catch2WithMain)
ecos_enable_warnings(ecos_tests)

# Importante: debe ir ANTES de catch_discover_tests, para que las DLLs
# ya estén copiadas cuando Catch2 ejecute el binario para descubrir pruebas.
ecos_copy_runtime_dlls(ecos_tests)

include(CTest)
include(Catch)
catch_discover_tests(ecos_tests)
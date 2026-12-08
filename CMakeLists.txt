cmake_minimum_required(VERSION 3.16)
project(SistemaDeliveryRutas VERSION 1.0.0 LANGUAGES CXX)

# Estándar C++17 moderno requerido
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Opciones de compilación según compilador
if (MSVC)
    add_compile_options(/W4 /EHsc /O2 /MD /utf-8)
else()
    add_compile_options(-Wall -Wextra -O3)
endif()

# Inclusión de cabeceras propias del proyecto
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# ==============================================================================
# Configuración y Detección de la Librería Raylib
# ==============================================================================
# Opción 1: Revisar si existe la carpeta local precompilada en el proyecto
set(RAYLIB_LOCAL_MSVC "${CMAKE_CURRENT_SOURCE_DIR}/raylib/raylib-6.0_win64_msvc16")

if (MSVC AND EXISTS "${RAYLIB_LOCAL_MSVC}")
    message(STATUS "[Raylib] Utilizando version precompilada local para MSVC: ${RAYLIB_LOCAL_MSVC}")
    include_directories("${RAYLIB_LOCAL_MSVC}/include")
    link_directories("${RAYLIB_LOCAL_MSVC}/lib")
    set(RAYLIB_LIBRARIES raylib gdi32 user32 shell32 winmm opengl32)
else()
    # Opción 2: Buscar raylib instalada en el sistema (vcpkg, pacman, apt, etc.)
    find_package(raylib 5.0 QUIET)

    if (raylib_FOUND)
        message(STATUS "[Raylib] Encontrada en el sistema mediante find_package.")
        set(RAYLIB_LIBRARIES raylib)
    else()
        # Opción 3: Descarga y compilación automática mediante CMake FetchContent
        message(STATUS "[Raylib] No encontrada en el sistema. Descargando automaticamente via FetchContent...")
        include(FetchContent)
        FetchContent_Declare(
            raylib
            GIT_REPOSITORY https://github.com/raysan5/raylib.git
            GIT_TAG 5.5
        )
        set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(raylib)
        set(RAYLIB_LIBRARIES raylib)
    endif()
endif()

# ==============================================================================
# Definición del Ejecutable del Proyecto
# ==============================================================================
set(SOURCES
    src/main.cpp
    src/Grafo.cpp
    src/Visualizador.cpp
)

set(HEADERS
    include/Grafo.h
    include/Visualizador.h
)

add_executable(SistemaDelivery ${SOURCES} ${HEADERS})
target_link_libraries(SistemaDelivery PRIVATE ${RAYLIB_LIBRARIES})

# Copiar DLL en Windows si existe
if (MSVC AND EXISTS "${RAYLIB_LOCAL_MSVC}/lib/raylib.dll")
    add_custom_command(TARGET SistemaDelivery POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${RAYLIB_LOCAL_MSVC}/lib/raylib.dll"
        $<TARGET_FILE_DIR:SistemaDelivery>
    )
endif()

add_executable(sapo_boxeador
    Engine/Vector2D.cpp
    Engine/Matrix3x3.cpp
    Engine/AABB.cpp
    Engine/ResourceManager.cpp
    Engine/Camera2D.cpp
    Game/Entity.cpp
    Game/Sapo.cpp
    Game/Villano.cpp
    Game/Cucaracha.cpp
    Game/Gargola.cpp
    Game/LoboSegador.cpp
    Game/Proyectil.cpp
    Game/Coleccionable.cpp
    Game/TileMap.cpp
    Game/Game.cpp
    Game/main.cpp
)

target_include_directories(sapo_boxeador PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries(sapo_boxeador PRIVATE course_sdl)

include(FetchContent)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "" FORCE)

# 1. SDL2_image: usa instalacion local (MSYS2/vcpkg/sistema) o descarga oficial
find_package(SDL2_image CONFIG QUIET)
if(NOT SDL2_image_FOUND)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_SAMPLES OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_TESTS OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_INSTALL OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_VENDORED OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_BACKEND_STB ON CACHE BOOL "" FORCE)
    set(SDL2IMAGE_PNG ON CACHE BOOL "" FORCE)
    set(SDL2IMAGE_AVIF OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_GIF OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_JPG OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_JXL OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_LBM OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_PCX OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_PNM OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_QOI OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_SVG OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_TGA OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_TIF OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_WEBP OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_XCF OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_XPM OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_XV OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SDL2_image
        URL https://github.com/libsdl-org/SDL_image/releases/download/release-2.8.2/SDL2_image-2.8.2.tar.gz
    )
    FetchContent_MakeAvailable(SDL2_image)
endif()

if(TARGET SDL2_image::SDL2_image)
    target_link_libraries(sapo_boxeador PRIVATE SDL2_image::SDL2_image)
elseif(TARGET SDL2_image::SDL2_image-static)
    target_link_libraries(sapo_boxeador PRIVATE SDL2_image::SDL2_image-static)
elseif(TARGET SDL2_image)
    target_link_libraries(sapo_boxeador PRIVATE SDL2_image)
endif()

# 2. SDL2_ttf: usa instalacion local o descarga oficial
find_package(SDL2_ttf CONFIG QUIET)
if(NOT SDL2_ttf_FOUND)
    set(SDL2TTF_SAMPLES OFF CACHE BOOL "" FORCE)
    set(SDL2TTF_VENDORED ON CACHE BOOL "" FORCE)
    set(SDL2TTF_HARFBUZZ OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SDL2_ttf
        URL https://github.com/libsdl-org/SDL_ttf/releases/download/release-2.22.0/SDL2_ttf-2.22.0.tar.gz
    )
    FetchContent_MakeAvailable(SDL2_ttf)
endif()

if(TARGET SDL2_ttf::SDL2_ttf)
    target_link_libraries(sapo_boxeador PRIVATE SDL2_ttf::SDL2_ttf)
elseif(TARGET SDL2_ttf::SDL2_ttf-static)
    target_link_libraries(sapo_boxeador PRIVATE SDL2_ttf::SDL2_ttf-static)
elseif(TARGET SDL2_ttf)
    target_link_libraries(sapo_boxeador PRIVATE SDL2_ttf)
endif()

# Advertencias estrictas del curso
course_warnings(sapo_boxeador)

# Copiar carpeta assets junto al ejecutable en cada compilacion
add_custom_command(TARGET sapo_boxeador POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:sapo_boxeador>/assets"
)
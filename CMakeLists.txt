cmake_minimum_required(VERSION 3.16)

project(shadow_heist VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -pedantic)
endif()

add_subdirectory(deps/lightfeather-engine)

add_executable(ShadowHeist WIN32
    include/game_config.h
    include/stealth_game.h
    include/audio.h
    src/main.cpp
    src/stealth_game.cpp
    src/game_config.cpp
    src/game_simulation.cpp
    src/game_render.cpp
    src/game_ui.cpp
    src/audio.cpp
)

target_include_directories(ShadowHeist PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ShadowHeist PRIVATE lightfeather_engine winmm)


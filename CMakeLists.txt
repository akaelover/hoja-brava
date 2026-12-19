cmake_minimum_required(VERSION 3.20)
project(HojaBrava C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

set(NESRECOMP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/nesrecomp")
# El juego no se distribuye: cada uno pone su copia como mario3.nes
set(NESRECOMP_ROM "${CMAKE_CURRENT_SOURCE_DIR}/mario3.nes" CACHE FILEPATH "Copia propia del juego")

include("${NESRECOMP_ROOT}/runner/cyc/project.cmake")

# PAL: la copia europea a su velocidad original, 50 Hz.
nesrecomp_add_cycle_game(hojabrava
    ROM "${NESRECOMP_ROM}"
    GAME_CONFIG "${CMAKE_CURRENT_SOURCE_DIR}/game.toml"
    REGION PAL
    PLAYERS 2
    HOST_EXTRAS src/mario3_extras.c)

# Los logos de las consolas no se reparten con el port.
add_custom_command(TARGET hojabrava POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E rm -f
        "$<TARGET_FILE_DIR:hojabrava>/assets/img/brand_nes.tga"
        "$<TARGET_FILE_DIR:hojabrava>/assets/img/brand_mark.tga"
    VERBATIM)

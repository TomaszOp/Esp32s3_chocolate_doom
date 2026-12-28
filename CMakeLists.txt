cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# Gre wybiera srodowisko w platformio.ini, przekazujac zmienna GAME.
# Zmienna GAME staje sie definicja, np. GAME_HEXEN albo GAME_DOOM2, widoczna w calym programie: w silniku i w
# katalogu src. Doom II, TNT, Plutonia, Freedoom i Hacx maja tez GAME_DOOM, bo uzywaja silnika Dooma.
if(NOT GAME)
    set(GAME hexen)
endif()
string(TOUPPER "GAME_${GAME}" GAME_DEFINE)
idf_build_set_property(COMPILE_DEFINITIONS "${GAME_DEFINE}=1" APPEND)
if(GAME MATCHES "^(doom2|tnt|plutonia|freedoom1|freedoom2|hacx)$")
    idf_build_set_property(COMPILE_DEFINITIONS "GAME_DOOM=1" APPEND)
endif()
if(GAME STREQUAL "multiloader")
    # Menu ma wlasny podzial flash i ustawienia programu startowego.
    set(SDKCONFIG_DEFAULTS "${CMAKE_CURRENT_LIST_DIR}/sdkconfig.defaults;${CMAKE_CURRENT_LIST_DIR}/sdkconfig.multi.defaults")
endif()

project(esp32s3_hexen)

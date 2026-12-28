set(SOURCES "port.c" "lcd.c" "sdcard.c" "wad.c" "wadpack.c" "wadflash.c" "title.c" "buttons.c"
    "wifi.c" "webpad.c" "language.c" "cpuload.c" "memlog.c")

# Program multiloader ma menu zamiast gry i nie gra dzwieku.
if(GAME STREQUAL "multiloader")
    list(APPEND SOURCES "menu.c" "slot.c" "text.c" "qr.c" "qrcard.c")
else()
    list(APPEND SOURCES "main.c" "audio.c" "es8311.c")
endif()

idf_component_register(
    SRCS ${SOURCES}
    INCLUDE_DIRS "." "../include"
    EMBED_TXTFILES "web/index.html")

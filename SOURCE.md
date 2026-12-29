# Hexen, Heretic, Doom, Strife and other games for ESP32-S3: technical description

**English** | [Polski](SOURCE.pl.md) | What the program does and how to use it: [README.md](README.md)

Contents: [Overview](#overview) · [Changes](#changes-compared-with-chocolate-doom) · [Games](#games-in-one-project) · [Multiloader](#multiloader) · [Modules](#logical-modules) · [Tasks and memory](#tasks-and-memory) · [Startup](#startup) · [Files](#files) · [config.h](#config-en) · [Web interface](#web-interface-api) · [Development](#development)

## Overview

- Engine: Chocolate Doom 3.1.1, only the parts needed by the engines of Hexen, Heretic, Doom and Strife.
- Framework: ESP-IDF 6.1.1 through PlatformIO (`platformio/espressif32@9.0.0`), without Arduino.
- **The engine sources are not modified.** Only Freedoom, Hacx and Strife are compiled with a changed copy of one file, see [Games](#games-in-one-project). The files that depend on a PC and the SDL2 library are replaced with new ones in `components/chocolate_doom/port`.
- The engine talks to the hardware only through the functions in `game_port.h`. Functions starting with `port_` are provided by the program in `src`, those starting with `game_` by the engine.

```
buttons, web page, console
            |
            v
  src/  (hardware, Wi-Fi, startup)
            |   game_port.h
            v
  components/chocolate_doom/port  (replacements of the i_*.c files)
            |
            v
  chocolate-doom-chocolate-doom-3.1.1  (unmodified game engine)
```

## Changes compared with Chocolate Doom

| Area | Chocolate Doom on a PC | This port |
|---|---|---|
| Picture | SDL2 window with scaling | The 320x200 frame is copied and sent through SPI and DMA by a separate task. With `LCD_SCALING` 0 the picture is not scaled and there are 20 black lines above and below it. With 1 it is scaled to `LCD_PICTURE_WIDTH` x `LCD_PICTURE_HEIGHT`. |
| Sound effects | SDL2_mixer | Own mixer with 16 channels, mono, 22,050 Hz, output through I2S. |
| Music | Accurate OPL3 emulator (Nuked) | The faster DBOPL emulator (OPL2). Nuked would take a whole core. The song player of the engine is unchanged. |
| Temporary music files | Files on disk | Kept in memory. CMake replaces the file functions of the player. |
| WAD file | Read from disk | Sprites, textures, floors, sounds and other often used data are copied once to flash and read directly from there. The rest is read from the SD card. Freedoom does not fit completely, so most of its sounds stay on the card. In Strife the voices and portraits stay there. |
| Input | Keyboard, mouse, gamepad | Buttons and the web pad pretend to be a joystick, which the menu of every game fully supports. Characters from the console are turned into keys. |
| Settings | Saved when quitting the game | Also saved 1.5 seconds after a change in the menu, because the board is usually just switched off. |
| Engine memory | Allocated by the system | One large block in PSRAM. Most engine variables are also in PSRAM, and the code that draws the picture is in fast internal RAM. |
| Quitting and errors | Return to the system | Quitting restarts the board. After an error the message is repeated in the console. |
| Text screens of Heretic at the start and of Heretic, Doom and Strife at the end | PC text mode | Skipped. The title picture with the progress bar is shown at the start. |
| Network game, 640x480 startup screen of Hexen, mouse, PNG screenshots | Available | Left out. |

How the replacement works without changing the engine:

- `components/chocolate_doom/CMakeLists.txt` lists the engine files to compile. The PC versions of `i_video.c`, `i_sound.c`, `i_system.c`, `i_input.c`, `net_sdl.c`, `opl.c`, `w_file_stdc.c` and others are not on the list.
- `components/chocolate_doom/shim` contains minimal SDL2 headers, so the engine compiles without SDL2.
- The linker option `--wrap=W_AddFile` lets the port point the engine to the data in flash.
- `linker.lf` decides which engine code and variables go to internal RAM, PSRAM or flash.

## Games in one project

The project contains ten games on four engines. The game is chosen when the program is built. Each PlatformIO environment (`hexen`, `heretic`, `doom`, `doom2`, `tnt`, `plutonia`, `freedoom1`, `freedoom2`, `hacx`, `strife`) passes its name to CMake as the `GAME` variable.

| Element | How it depends on the game |
|---|---|
| Engine | `components/chocolate_doom/CMakeLists.txt` compiles the shared files of Chocolate Doom and the `src/hexen`, `src/heretic`, `src/doom` or `src/strife` directory. Doom II, TNT, Plutonia, Freedoom and Hacx use the `src/doom` engine. |
| Freedoom | Its levels are larger than the original Doom allows. `CMakeLists.txt` compiles a copy of `r_plane.c` with `MAXVISPLANES` raised from 128 to 384, and `doom_esp.c` turns off the size limit of saved games. |
| Hacx | Its changes to Doom II are in the `DEHACKED` lump in the WAD file. The engine loads it by itself when the file is named `hacx.wad` and changes the tables copied to PSRAM. Hacx gets the same higher limits as Freedoom, because saved games of MAP08 and MAP12 can exceed the Doom limit and views have up to 120 of 128 visplanes. |
| Strife | Views have up to 169 of 200 visplanes, so it gets the limit of 384 too. The engine frees conversation scripts with `Z_Free()`, also those read from flash, and never frees the pictures of the transition between screens. `CMakeLists.txt` replaces these calls with functions from `strife_esp.c`, without changing the engine. `voices.wad` is loaded by the engine from the directory of `strife1.wad` and always read from the card. |
| `GAME_HEXEN`, `GAME_HERETIC`, `GAME_DOOM`, `GAME_STRIFE` | Defined in the main `CMakeLists.txt`, visible in the whole program. Doom II has both `GAME_DOOM` and `GAME_DOOM2`, and in the same way TNT, Plutonia, Freedoom and Hacx, for example `GAME_DOOM` and `GAME_TNT`. |
| `GAME_NAME` | Name of the game in `game_port.h`, used in the log and on the web page. |
| Data and saved games | Separate files and directories on the card, set in `config.h`. The copy in flash belongs to the game that ran last. |
| Buttons | Button 6 is jump in Hexen and Strife and fly up in Heretic. Button 12 is fly down in Heretic and the current mission in Strife. Strife reads the mission and the inventory only from the keyboard, so `i_input_esp.c` turns these buttons into keys. It also types the name of the character, without which a new game does not start. In the games on the Doom engine button 9 is the previous weapon, and buttons 6 and 10 are not used. |
| Title picture | Raw pixels in Hexen and Heretic, the column format in Strife and the games on the Doom engine. `title.c` reads both. |
| Sounds | The sound lumps of Strife and the games on the Doom engine have the prefix `ds`, see `i_sound_esp.c`. |
| `heretic_esp.c`, `doom_esp.c`, `strife_esp.c` | Compiled only for the given engine. The engine changes some tables (`mobjinfo`, in Doom and Strife also `states`), so they are copied from flash to PSRAM. |

The other modules, the display, sound, SD card and Wi-Fi, are the same in all games.

## Multiloader

The `multiloader` environment builds a menu (`menu.c`) instead of a game. It uses the same display, card, buttons and Wi-Fi modules, but has no game engine and no sound. `GAME_MULTILOADER` is defined instead of the name of a game. The menu knows all ten games (the `games` table in `menu.c`) and shows those whose WAD files are on the card.

| Flash partition (`partitions_multi.csv`) | Size | Contents |
|---|---|---|
| `nvs`, `phy_init` | 28 KB | the same as for a single game |
| `factory` | 1.25 MB | menu |
| `ota_0` | 2 MB | program of the selected game, copied from the card |
| `otadata` | 8 KB | which program to start |
| `wad` | 12.6 MB | copy of the data from the WAD of the game |

- **One game program for both modes.** A game finds its `wad` partition by name, and an ESP32-S3 program runs from any place in flash. The `.bin` file for the card is therefore the ordinary `firmware.bin`, saved in `sdcard/HellBox/bin` by `copy_game_bin.py`.
- **Copying.** `slot.c` compares the checksum at the end of the file with the program in `ota_0` and copies the file only when they differ. The checksum is also verified after copying.
- **Return to the menu.** The bootloader is built with `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`. It starts the selected game once and waits for the game to confirm that it works. The games never do that, so after every restart the bootloader returns to `factory`, the menu. No code in the games is needed, so it also works when a game hangs.
- **Last game.** Before running a game the menu saves its name in NVS (group `menu`, key `last`) and selects it at the next start.
- **Card with the QR code.** When `MULTILOADER_QR_CARD` is `true` and the web page is running, the menu starts with `qrcard.c`. The card checks the network every half a second and is drawn again when it changes. It is drawn in the pixels of the display (`lcd_show_screen()`), without scaling, so that all modules of the code are equal. The code is made by `qr.c`: always version 2-M, which fits every IPv4 address.
- **Pictures.** The menu reads the title pictures from the WAD files (`title.c`), so no game graphics are built into the program.
- **Web page.** The page asks for the name of the running program every second (an empty message on `/ws`) and arranges the buttons for it.
- **Settings.** `sdkconfig.multi.defaults` adds the partition table and the bootloader option to `sdkconfig.defaults`.

## Logical modules

| Module | Files | Responsibility |
|---|---|---|
| Startup | `main.c`, `title.c` | Starts the hardware in the right order, shows the title picture and progress, runs the game. |
| Game menu | `menu.c`, `qrcard.c`, `qr.c`, `slot.c`, `text.c` | The multiloader: QR code with the pad address, selecting a game, copying its program to flash and running it. |
| Engine interface | `port.c`, `game_port.h` | Connects the engine with the other modules. |
| Display | `lcd.c`, `i_video_esp.c` | Frames, palette, sending the picture to the display. |
| Sound and music | `audio.c`, `i_sound_esp.c`, `i_music_esp.c`, `opl_esp.c`, `dbopl` | Mixing effects, OPL2 emulation, output to the MAX98357 or ES8311. |
| Game data | `sdcard.c`, `wad.c`, `wadpack.c`, `wadflash.c`, `w_file_esp.c`, `file_read.c` | SD card, reading the WAD and its copy in flash. |
| Input | `buttons.c`, `webpad.c`, `i_input_esp.c` | Buttons, web pad and console turned into game events. |
| Wi-Fi | `wifi.c` | Home network, own network, settings saved in NVS. |
| Web server | `webpad.c`, `web/index.html`, `language.c`, `lang` | Page with the pad and Wi-Fi settings, page languages. |
| Game settings | `i_settings_esp.c` | Saving menu settings on the card by itself. |
| System | `i_system_esp.c`, `net_esp.c`, `heretic_esp.c`, `doom_esp.c`, `strife_esp.c` | Game memory, quitting, errors, switched off network game. |
| Diagnostics | `cpuload.c`, `memlog.c` | Core load and memory in the console. |
| Configuration | `include/config.h` | All settings of the board and the program. |
| Game engine | `chocolate-doom-chocolate-doom-3.1.1` | Rules of the games, levels, drawing, menu. |

## Tasks and memory

| Task | Core | Priority | Work |
|---|---|---|---|
| `game` | 0 | 4 | the whole game: rules and drawing |
| `audio` | 1 | 10 | mixing sound and sending it to I2S |
| web server | 1 | 6 | page and pad |
| `display` | 1 | 5 | converting colors and sending the frame |
| `music` | 1 | 4 | computing music about 190 ms in advance |
| Wi-Fi and network | 1 | set by ESP-IDF | radio and TCP/IP |

| Flash partition | Size | Contents |
|---|---|---|
| `nvs` | 24 KB | Wi-Fi settings |
| `phy_init` | 4 KB | radio data |
| `factory` | 2 MB | program (Hexen uses about 1.6 MB, the other games 1.5 MB) |
| `wad` | 13.9 MB | copy of the data from the WAD of the game |

The header of the `wad` partition contains checksums of the WAD directory and of the data layout. When either changes, for example after changing the game or replacing the WAD with a different version, the copy is made again.

Internal RAM holds the frame buffer, DMA buffers, task stacks and the variables used while drawing. PSRAM holds the game data, engine variables, the music supply and part of the Wi-Fi buffers. 1 MB of PSRAM is left outside the game memory (`PSRAM_RESERVE` in `port.c`).

## Startup

1. `app_main()` creates the game task on core 0.
2. Display, buttons (if enabled) and SD card start. An error here stops the program and is shown in the console.
3. The WAD directory is read and the title picture appears.
4. The WAD copy in flash is checked and, if needed, created again.
5. Sound, Wi-Fi and the web server start. The game also works when any of them fails.
6. The engine takes the remaining memory and the game begins.

## Files

### Main directory

| File | Contents |
|---|---|
| `README.md`, `README.pl.md` | Functional description in English and in Polish: wiring, controls, upload. |
| `SOURCE.md`, `SOURCE.pl.md` | This description in English and in Polish. |
| `CHANGELOG.md`, `CHANGELOG.PL.md` | Changes in each version, in English and in Polish. |
| `platformio.ini` | PlatformIO settings: games, board, framework, flash size, monitor. |
| `partitions.csv`, `partitions_multi.csv` | Division of the flash memory: for a single game and for the multiloader. |
| `sdkconfig.defaults` | ESP-IDF settings: PSRAM, cache, Wi-Fi buffers. |
| `sdkconfig.multi.defaults` | Additional ESP-IDF settings of the multiloader. |
| `copy_game_bin.py` | Reads `MAIN_DIR` from `config.h`, creates `sdcard/readme.txt` and the card directories, and after building a game saves its program in `sdcard/HellBox/bin`. |
| `refresh_sdkconfig.py` | Creates the ESP-IDF configuration again after a change in `sdkconfig.defaults`. |
| `CMakeLists.txt` | Main build file of the ESP-IDF project. |
| `Doxyfile` | Settings of the code documentation. |
| `images` | Pictures for the README. |
| `LICENSE` | License of the project: GNU GPL version 2. |
| `licenses` | License texts of the DejaVu font and of Freedoom. |
| `include/config.h` | Settings, described [below](#config-en). |
| `include/version.h` | Program version, shown at the bottom of the web page. |

### `src`: hardware and startup

| File | Contents |
|---|---|
| `main.c` | Hexen, Heretic, Doom, Strife and other games on the ESP32-S3: hardware startup and start of the game. |
| `audio.c`, `audio.h` | Tasks that mix sound and music and send them to the amplifier or codec (core 1). |
| `es8311.c`, `es8311.h` | Configuration of the ES8311 codec, only for boards that have it. |
| `buttons.c`, `buttons.h` | Reading of physical buttons with contact debouncing. |
| `cpuload.c`, `cpuload.h` | Core load computed from the FreeRTOS run time counters. |
| `language.c`, `language.h` | Texts in the language selected in config.h. |
| `lcd.c`, `lcd.h` | Display (ILI9341 or ST7789): a task that converts frames and sends them through DMA (core 1). |
| `memlog.c`, `memlog.h` | Free memory statistics of the three kinds of memory. |
| `menu.c` | Multiloader: menu that runs the games from the SD card. |
| `port.c` | The port functions that the engine uses to talk to the hardware. They are described in game_port.h. |
| `qr.c`, `qr.h` | QR code generator for short texts. |
| `qrcard.c`, `qrcard.h` | Start card of the multiloader: QR code with the address of the web pad. |
| `sdcard.c`, `sdcard.h` | Mounting of the SD card on the SPI3 bus. |
| `slot.c`, `slot.h` | Copying the program of a game from the card to flash and running it. |
| `text.c`, `text.h` | Drawing of text with the font from font.h. |
| `title.c`, `title.h` | Reading of the title picture from a WAD. |
| `wad.c`, `wad.h` | Reading of the WAD directory and lumps. |
| `wadflash.c`, `wadflash.h` | Creating, checking and mapping the WAD copy in flash. |
| `wadpack.c`, `wadpack.h` | Data layout of the WAD copy in flash. |
| `webpad.c`, `webpad.h` | Web server with the virtual pad and Wi-Fi settings. |
| `wifi.c`, `wifi.h` | Wi-Fi control: connecting, own network and settings in NVS. |
| `web/index.html` | The whole web page: HTML, styles and scripts. It is embedded in the program. |
| `lang/PL.h`, `EN.h`, `ES.h`, `CS.h`, `FR.h`, `DE.h`, `RU.h` | Texts of the web page and of the multiloader menu, one file per language. |
| `font.h` | Font of the multiloader menu. |
| `CMakeLists.txt` | List of the program files. |

### `components/chocolate_doom/port`: engine parts written for the ESP32

| File | Contents |
|---|---|
| `game_port.h` | Boundary between the game engine (Hexen, Heretic, Doom or Strife) and the hardware. |
| `doom_esp.c`, `doom_esp.h` | Parts needed only by the games on the Doom engine. Not compiled for Hexen, Heretic and Strife. |
| `file_read.c` | Fast reading from the SD card into any memory. Used by the games and by the multiloader. |
| `heretic_esp.c`, `heretic_esp.h` | Parts needed only by Heretic. Not compiled for the other games. |
| `i_input_esp.c`, `i_input_esp.h` | Buttons and terminal keyboard. Replaces i_input.c and i_joystick.c of the engine. |
| `i_music_esp.c` | Music: the OPL player of the engine (i_oplmusic.c) connected to the game. |
| `i_settings_esp.c`, `i_settings_esp.h` | Saves the settings by itself when they change in the menu. |
| `i_sound_esp.c` | Sound effects. Replaces i_sound.c of the engine. Music is in i_music_esp.c. |
| `i_system_esp.c` | Startup, memory and ending of the game. Replaces i_system.c and i_main.c of the engine. |
| `i_video_esp.c` | Picture. Replaces i_video.c and i_videohr.c of the engine. |
| `net_esp.c` | Network game switched off. Replaces net_sdl.c and net_gui.c of the engine. |
| `opl_esp.c` | OPL2 chip emulated by DBOPL. Replaces opl/opl.c and opl/opl_sdl.c. |
| `strife_esp.c`, `strife_esp.h` | Parts needed only by Strife. Not compiled for the other games. |
| `w_file_esp.c` | WAD file on the SD card and lumps in flash. Replaces w_file_stdc.c. |

### `components/chocolate_doom/shim`: replacements of SDL2 and text screen headers

| File | Contents |
|---|---|
| `SDL.h` | Minimal replacement of the main SDL2 header. |
| `SDL_endian.h` | Byte order: replacement of the SDL2 header. The ESP32-S3 is little-endian. |
| `SDL_filesystem.h` | File paths: replacement of the SDL2 header. |
| `SDL_gamecontroller.h` | Gamepads: replacement of the SDL2 header. |
| `SDL_stdinc.h` | Basic SDL2 types and functions: only what the compiled engine files use. |
| `config.h` | Configuration of the chocolate-doom engine for the ESP32, instead of the file generated by CMake. |
| `txt_io.h` | Replaces text drawing of the textscreen library, see txt_main.h. |
| `txt_main.h` | Replaces the text screen library of the engine (textscreen). |

### Other parts

| File | Contents |
|---|---|
| `components/chocolate_doom/CMakeLists.txt` | List of the compiled engine files and the function replacements. |
| `components/chocolate_doom/linker.lf` | Placement of the engine in memory. |
| `components/chocolate_doom/dbopl` | DBOPL emulator from DOSBox, in the version converted to C for Chocolate Doom. |
| `components/esp_lcd_ili9341` | ILI9341 driver by Espressif, version 2.1.0. The ST7789 driver is a part of ESP-IDF. |
| `chocolate-doom-chocolate-doom-3.1.1` | Unmodified Chocolate Doom sources. |

<a id="config-en"></a>

## Description of config.h

The file is [`include/config.h`](include/config.h). After a change, build and upload the program again. The "Default" column shows the values from the time this description was written.

Do not use these GPIOs on an N16R8 module: 26-32 (flash), 33-37 (octal PSRAM), 19 and 20 (USB), 43 and 44 (serial port). 0, 3, 45 and 46 are read by the chip at startup, so be careful with them.

#### Board

| Field | Default | Meaning |
|---|---|---|
| `BOARD` | `ESP32S3N16R8` | Board model: `ESP32S3N16R8` (separate modules) or `ESP32S3_TOUCH_LCD_1_54` (Waveshare ESP32-S3-Touch-LCD-1.54). After changing it, build all games and the multiloader again. |

The Waveshare board has its own blocks for the display (ST7789 240x240, picture scaled to 240x180), the SD card and the sound (ES8311 codec). Its three built-in buttons are LEFT (BOOT, GPIO 0), FIRE (PLUS, GPIO 4) and MENU (PWR, GPIO 5). The other `BTN_PIN_...` are `-1`, which means no button, so the rest of the controls is on the web pad.

#### Display (SPI2)

The tables below, also those for the SD card and sound, describe the `ESP32S3N16R8` board.

| Field | Default | Meaning |
|---|---|---|
| `LCD_DRIVER` | `LCD_ILI9341` | Display type: `LCD_ILI9341` or `LCD_ST7789`. |
| `LCD_PIN_SCLK` | `12` | SPI clock. |
| `LCD_PIN_MOSI` | `11` | SPI data to the display. |
| `LCD_PIN_CS` | `10` | Display chip select. |
| `LCD_PIN_DC` | `9` | Data or command select. |
| `LCD_PIN_RST` | `14` | Display reset, -1 if RST is wired permanently. |
| `LCD_PIN_BL` | `21` | Backlight, -1 if wired to 3V3. |
| `LCD_BL_ON_LEVEL` | `1` | Level that turns the backlight on. |
| `LCD_SPI_HZ` | `(40 * 1000 * 1000)` | SPI clock frequency in Hz. If the picture has glitches, lower it to 20 MHz. |
| `LCD_ROTATION` | `LCD_ROTATE_180` | Picture rotation, clockwise: `LCD_ROTATE_0`, `LCD_ROTATE_90`, `LCD_ROTATE_180` or `LCD_ROTATE_270`. On a 320x240 display 90 and 270 give a vertical screen and need `LCD_SCALING` 1 and a picture such as 240x180. |
| `LCD_SCALING` | `0` | 1 = picture scaled to the size below; 0 = no scaling, the scaling code is not compiled. |
| `LCD_PICTURE_WIDTH`, `LCD_PICTURE_HEIGHT` | `320`, `240` | Size of the picture on the display. Used only when `LCD_SCALING` is 1. |
| `LCD_GAP_X`, `LCD_GAP_Y` | `0` | Offset of the picture in the memory of the display, for `LCD_ROTATE_0`. Used only when `LCD_SCALING` is 1. |

Each display type has its own block with the settings below. Only the block chosen in `LCD_DRIVER` is used.

| Field | ILI9341 | ST7789 | Meaning |
|---|---|---|---|
| `LCD_WIDTH`, `LCD_HEIGHT` | `320`, `240` | `320`, `240` | Display size in landscape. |
| `LCD_SWAP_XY` | `true` | `true` | true = landscape. |
| `LCD_MIRROR_X` | `false` | `true` | Mirror the picture left to right. |
| `LCD_MIRROR_Y` | `false` | `false` | Mirror the picture top to bottom. |
| `LCD_COLOR_BGR` | `true` | `false` | Color order. Change it if red and blue are swapped. |
| `LCD_INVERT_COLORS` | `false` | `true` | Change it if the picture looks like a negative. |

**Another display.** The program always draws a 320x240 picture (the game itself is 320x200). A display of another size needs `LCD_SCALING` 1, otherwise the build stops with an error. `lcd.c` then also compiles the `send_scaled()` function, which scales the picture to `LCD_PICTURE_WIDTH` x `LCD_PICTURE_HEIGHT` and centers it. The original proportions are 4:3, for example 240x180. With `LCD_SCALING` 0 this code is not in the program. To add a display type:

1. In `config.h` add its number next to `LCD_ST7789` and its own block of settings.
2. In `lcd.c` include the header of its driver and create the driver in `new_panel()`.

The driver must accept 16-bit colors (RGB565). The ILI9488 on SPI accepts only 3 bytes per pixel, so it would also need a color conversion.

#### Wi-Fi and web pad

| Field | Default | Meaning |
|---|---|---|
| `WIFI_ENABLED` | `true` | true = Wi-Fi and the web pad page; false = no Wi-Fi, more free memory. The monitor prints the page address. The network can also be set up on the page (WIFI tab). Settings saved there take precedence until you change one of the parameters below: then `config.h` applies again. |
| `WIFI_SSID` | `""` | Name of your home network, 2.4 GHz only. Empty = the ESP32 creates its own network. The ESP32 also creates its own network when it cannot connect within 15 seconds. |
| `WIFI_PASSWORD` | `""` | Home network password, 8-63 characters. Empty = open network. |
| `WIFI_DEVICE_NAME` | `"HellBox"` | Device name shown in the router, 1-32 characters. Characters other than letters a-z and A-Z and digits are replaced with hyphens. |
| `WIFI_OWN_SSID` | `"HellBox"` | Name (SSID) of the ESP32's own network, 1-32 characters. |
| `WIFI_OWN_PASSWORD` | `""` | Password of the ESP32's own network, 8-63 characters. Empty = open network. |
| `WIFI_COUNTRY` | `"PL"` | Country code, selects the allowed radio channels (1-13 in Poland). It is not the page language, see WEB_LANGUAGE. |
| `WEB_LANGUAGE` | `EN` | Language of the web pad and Wi-Fi settings page and of the multiloader menu, without quotes: PL (Polish), EN (English), ES (Spanish), CS (Czech), FR (French), DE (German), RU (Russian). Each language is one file in src/lang. PL.h explains how to add another one. |
| `WEB_PAD_ANALOG` | `true` | `true` = analog stick on the web pad: a slight tilt turns slowly, a full tilt fast; `false` = every tilt turns at the same speed. The turn speed slider on the page works in both cases. |
| `MULTILOADER_QR_CARD` | `true` | true = the multiloader starts with a card with a QR code of the web pad address; false = it starts with the games. Needs `WIFI_ENABLED` true. |

#### Diagnostics

| Field | Default | Meaning |
|---|---|---|
| `LOG_MEMORY` | `true` | true = print the memory state every 5 seconds. Internal memory (SRAM) is needed by Wi-Fi and others, PSRAM by the game data. |
| `LOG_CPU` | `true` | true = print the load of both cores and the share of each task every 5 seconds. |

#### SD card (SPI3, separate bus)

| Field | Default | Meaning |
|---|---|---|
| `SD_PIN_SCLK` | `7` | SPI clock. |
| `SD_PIN_MOSI` | `38` | Data to the card. |
| `SD_PIN_MISO` | `13` | Data from the card. |
| `SD_PIN_CS` | `3` | Card chip select. |
| `SD_SPI_KHZ` | `20000` | SPI clock frequency in kHz. If the card has read errors, lower it, for example to 10000. |
| `SD_MOUNT_POINT` | `"/sdcard"` | Directory under which the program sees the card. |
| `MAIN_DIR` | `"HellBox"` | Directory on the card with all files of the program. 1-32 characters: letters a-z and A-Z, digits, `_` and `-`. After a change build all games and the multiloader again and rename the directory on the card. |
| `SD_BIN_DIR` | `SD_MOUNT_POINT "/" MAIN_DIR "/bin"` | Directory with the game programs, used only by the multiloader. |
| `SD_WAD_DIR` | `SD_MOUNT_POINT "/" MAIN_DIR "/wad"` | Directory with the WAD files. |
| `SD_SAVE_DIR` | `SD_MOUNT_POINT "/" MAIN_DIR "/save"` | Directory with the saved games and settings, a separate one inside for each game. |
| `HEXEN_WAD_PATH` | `SD_WAD_DIR "/hexen.wad"` | Hexen data file on the card. |
| `HEXEN_SAVE_DIR` | `SD_SAVE_DIR "/hexen"` | Directory for the saved games and settings of Hexen. |
| `HEXEN_BIN_PATH` | `SD_BIN_DIR "/hexen.bin"` | Hexen program on the card, used only by the multiloader. |
| `HERETIC_WAD_PATH` | `SD_WAD_DIR "/heretic.wad"` | Heretic data file on the card. |
| `HERETIC_SAVE_DIR` | `SD_SAVE_DIR "/heretic"` | Directory for the saved games and settings of Heretic. |
| `HERETIC_BIN_PATH` | `SD_BIN_DIR "/heretic.bin"` | Heretic program on the card, used only by the multiloader. |
| `DOOM_WAD_PATH` | `SD_WAD_DIR "/doom.wad"` | Doom data file on the card. Keep the original file name, because the game recognizes its version by it. |
| `DOOM_SAVE_DIR` | `SD_SAVE_DIR "/doom"` | Directory for the saved games and settings of Doom. |
| `DOOM_BIN_PATH` | `SD_BIN_DIR "/doom.bin"` | Doom program on the card, used only by the multiloader. |
| `DOOM2_WAD_PATH` | `SD_WAD_DIR "/doom2.wad"` | Doom II data file on the card. Keep the original file name here too. |
| `DOOM2_SAVE_DIR` | `SD_SAVE_DIR "/doom2"` | Directory for the saved games and settings of Doom II. |
| `DOOM2_BIN_PATH` | `SD_BIN_DIR "/doom2.bin"` | Doom II program on the card, used only by the multiloader. |
| `TNT_WAD_PATH` | `SD_WAD_DIR "/tnt.wad"` | TNT: Evilution data file on the card. Keep the original file name here too. |
| `TNT_SAVE_DIR` | `SD_SAVE_DIR "/tnt"` | Directory for the saved games and settings of TNT: Evilution. |
| `TNT_BIN_PATH` | `SD_BIN_DIR "/tnt.bin"` | TNT: Evilution program on the card, used only by the multiloader. |
| `PLUTONIA_WAD_PATH` | `SD_WAD_DIR "/plutonia.wad"` | The Plutonia Experiment data file on the card. Keep the original file name here too. |
| `PLUTONIA_SAVE_DIR` | `SD_SAVE_DIR "/plutonia"` | Directory for the saved games and settings of The Plutonia Experiment. |
| `PLUTONIA_BIN_PATH` | `SD_BIN_DIR "/plutonia.bin"` | The Plutonia Experiment program on the card, used only by the multiloader. |
| `FREEDOOM1_WAD_PATH` | `SD_WAD_DIR "/freedoom1.wad"` | Freedoom: Phase 1 data file on the card. Keep the original file name here too. |
| `FREEDOOM1_SAVE_DIR` | `SD_SAVE_DIR "/freedoom1"` | Directory for the saved games and settings of Freedoom: Phase 1. |
| `FREEDOOM1_BIN_PATH` | `SD_BIN_DIR "/freedoom1.bin"` | Freedoom: Phase 1 program on the card, used only by the multiloader. |
| `FREEDOOM2_WAD_PATH` | `SD_WAD_DIR "/freedoom2.wad"` | Freedoom: Phase 2 data file on the card. Keep the original file name here too. |
| `FREEDOOM2_SAVE_DIR` | `SD_SAVE_DIR "/freedoom2"` | Directory for the saved games and settings of Freedoom: Phase 2. |
| `FREEDOOM2_BIN_PATH` | `SD_BIN_DIR "/freedoom2.bin"` | Freedoom: Phase 2 program on the card, used only by the multiloader. |
| `HACX_WAD_PATH` | `SD_WAD_DIR "/hacx.wad"` | Hacx data file on the card, version 1.2. Keep the original file name here too. |
| `HACX_SAVE_DIR` | `SD_SAVE_DIR "/hacx"` | Directory for the saved games and settings of Hacx. |
| `HACX_BIN_PATH` | `SD_BIN_DIR "/hacx.bin"` | Hacx program on the card, used only by the multiloader. |
| `STRIFE_WAD_PATH` | `SD_WAD_DIR "/strife1.wad"` | Strife data file on the card. Keep the original file name here too. The recorded voices are in `voices.wad` in the same directory. The game also works without it. |
| `STRIFE_SAVE_DIR` | `SD_SAVE_DIR "/strife"` | Directory for the saved games and settings of Strife. |
| `STRIFE_BIN_PATH` | `SD_BIN_DIR "/strife.bin"` | Strife program on the card, used only by the multiloader. |

#### Sound (I2S)

| Field | Default | Meaning |
|---|---|---|
| `SOUND_DRIVER` | `SOUND_MAX98357` | Sound chip: `SOUND_MAX98357` or `SOUND_ES8311`. The ES8311 also needs `I2S_PIN_MCLK`, `I2C_PIN_SDA`, `I2C_PIN_SCL` and `SOUND_PIN_AMP` (amplifier switch). |
| `I2S_PIN_BCLK` | `5` | Bit clock (BCLK). |
| `I2S_PIN_LRC` | `6` | Left/right channel clock (LRC). |
| `I2S_PIN_DIN` | `4` | Audio data to the amplifier (DIN). |
| `SOUND_VOLUME` | `60` | Overall volume, 0-100. |
| `MUSIC_ENABLED` | `true` | true = music and sound effects; false = effects only, more free memory and CPU time. Music comes from an emulated AdLib card, computed on core 1. |

#### Buttons

| Field | Default | Meaning |
|---|---|---|
| `BUTTONS_ENABLED` | `true` | true = buttons connected to the pins below; false = no buttons, these pins stay free. |
| `BTN_PIN_UP` | `1` | Forward; in the menu: up. |
| `BTN_PIN_DOWN` | `2` | Backward; in the menu: down. |
| `BTN_PIN_LEFT` | `42` | Turn left. |
| `BTN_PIN_RIGHT` | `41` | Turn right. |
| `BTN_PIN_FIRE` | `40` | Fire; in the menu: select. |
| `BTN_PIN_USE` | `39` | Open doors; in the menu: back. |
| `BTN_PIN_JUMP` | `47` | Jump. In Heretic: fly up, together with STRAFE: fly down. In Strife together with STRAFE: current mission. |
| `BTN_PIN_STRAFE` | `8` | While held, left/right step sideways. |
| `BTN_PIN_WEAPON` | `18` | Next weapon. |
| `BTN_PIN_INV_NEXT` | `17` | Next inventory item. In Doom: previous weapon. |
| `BTN_PIN_INV_USE` | `16` | Use the selected item. |
| `BTN_PIN_MENU` | `15` | Menu; together with STRAFE: map. |

## Web interface (API)

| Address | Method | Purpose |
|---|---|---|
| `/`, `/wifi` | GET | the page: pad or Wi-Fi settings |
| `/ws` | WebSocket | pressed buttons as a decimal number, bit n = button n from `game_port.h`; while the stick is used also the turning speed from -100 (left) to 100 (right), for example `1 -35` |
| `/api/wifi` | GET | settings and connection status as JSON, without passwords |
| `/api/wifi` | POST | new settings: `own`, `name`, `ssid`, `own_ssid`, `password`, `open` |
| `/api/scan` | GET | list of networks: `ssid`, `rssi`, `open` |
| `/api/restart` | POST | restart of the device |

The page repeats the pressed buttons every 250 ms. When nothing arrives for a second, the program releases them. Every second it also sends an empty message, and the program answers with the name of the running game, `Multiloader` for the menu. Without an answer for 4 seconds the page connects again. Errors are returned as keys from the language files, for example `errPassShort`.

## Development

- **New page language:** copy `src/lang/PL.h`, for example as `IT.h`, translate the texts on the right and set `WEB_LANGUAGE` to `IT`. Do not change the keys. For the multiloader menu the letters of the language must be in `src/font.h`.
- **New game in the multiloader menu:** add its WAD and program paths to `include/config.h` and an entry to the `games` table in `src/menu.c`, and increase `NUM_GAMES` there.
- **New source file in `src`:** add it to `src/CMakeLists.txt`.
- **ESP-IDF settings:** change `sdkconfig.defaults`, not files such as `sdkconfig.hexen` or `sdkconfig.doom2`, which are generated.
- **Code documentation:** run `doxygen` in the project directory and open `docs/html/index.html`. The descriptions in the code are in English and Polish.
- **Build:** `pio run -e doom`. **Upload and monitor:** `pio run -e doom -t upload -t monitor`. The other games are `hexen`, `heretic`, `doom2`, `tnt`, `plutonia`, `freedoom1`, `freedoom2`, `hacx` and `strife`, and the menu is `multiloader`.

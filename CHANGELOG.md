# Changelog

**English** | [Polski](CHANGELOG.PL.md)

The program version is in [`include/version.h`](include/version.h). The web page shows it at the bottom.

## 1.3.2

**Build all games and the multiloader again** and copy the new `.bin` files to the card. The new programs ignore Wi-Fi settings saved earlier on the web page and use `config.h`, so enter the home network on the page again.

Added:

- **A separate name for the device's own network.** `WIFI_OWN_SSID` in `config.h` sets the name (SSID) of the network created by the device, and `WIFI_DEVICE_NAME` only the name shown in the router. The WIFI tab shows the name that belongs to the selected mode.

Changed:

- **The default name is `HellBox`** instead of `Hexen`, both in the router and for the device's own network.

## 1.3.1

Fixed:

- **Web pad in Safari.** The page no longer zooms on a two-finger gesture or a double tap. On iPhone, where Safari does not allow full screen, the full screen button shows how to add the pad to the Home Screen. Full screen also works on iPads with a system older than 16.4.

## 1.3.0

Added:

- **Strife, the tenth game.** A new `strife` environment, an entry in the multiloader menu and the fourth engine of Chocolate Doom. It needs `strife1.wad` from your own copy of the game in the `HellBox/wad` directory, and the voices need `voices.wad` in the same place. For the game to appear in the menu, build and upload the multiloader again. The other games work without building them again.
- **The web pad in Strife** has JUMP and a MISSION button, which shows the current mission. The same works with physical buttons.
- **A new game in Strife without a keyboard.** The program enters the name of the character by itself.

## 1.2.0

Added:

- **Hacx, the ninth game.** A new `hacx` environment and an entry in the multiloader menu. It needs `hacx.wad` from the free [release 1.2](https://www.doomworld.com/idgames/themes/hacx/hacx12), in the `HellBox/wad` directory. For the game to appear in the menu, build and upload the multiloader again. The other games work without building them again.

## 1.1.0

**The layout of the SD card has changed.** Build all games and the multiloader again and move the WAD files to `HellBox/wad`. The program does not look in the old places. To keep old saved games, move their directories, for example `doom`, to `HellBox/save`.

Added:

- **One directory for all files on the card.** `MAIN_DIR` in `config.h` sets its name, `HellBox` by default. Programs are in `bin`, WAD files in `wad`, saved games and settings in `save`.
- **Card directory ready to copy.** The build saves the programs in `sdcard/HellBox/bin` and creates `sdcard/readme.txt` with a description. A wrong `MAIN_DIR` stops the build with an explanation.
- **The multiloader shows the directory it searched** when it finds no WAD files.

## 1.0.2

Added:

- **QR code with the pad address in the multiloader.** The first card after power-on is a QR code with the address of the web pad, and left and right go from it to the games. The size of the code follows the display selected in `config.h`. To turn the card off, set `MULTILOADER_QR_CARD` to `false`: the multiloader then works as in version 1.0.1.

## 1.0.1

Support for the **Waveshare ESP32-S3-Touch-LCD-1.54** board. It has the display, microSD card reader, sound and buttons built in, so it needs no wiring. How to use it: [README](README.md#waveshare-esp32-s3-touch-lcd-154).

Added:

- **Board selection.** `BOARD` in `config.h` selects `ESP32S3N16R8` or `ESP32S3_TOUCH_LCD_1_54`, together with the pins, display, sound and buttons of that board.
- **Display of the new board.** ST7789, 240x240 pixels.
- **Picture scaling.** `LCD_SCALING` fits the picture to a display other than 320x240. On the new board it is 240x180, in the middle of the display. When scaling is off, its code is not in the program.
- **Picture rotation.** `LCD_ROTATION` rotates the picture by 0, 90, 180 or 270 degrees, separately for each board. It replaces the earlier setting, which could only turn the picture upside down.
- **SD card of the new board.** The built-in microSD card reader works through SPI.
- **Sound through the ES8311 codec.** `SOUND_DRIVER` selects the sound chip: MAX98357 or ES8311.
- **Built-in buttons.** On the new board BOOT is LEFT, PLUS is FIRE and PWR is MENU.
- **Buttons can be left out one by one.** A button with its pin set to `-1` is not used.
- **Program version** in `include/version.h` and at the bottom of the web page.

Fixed:

- The MENU button, both the physical one and the one on the web pad, opened the game menu but did not close it.

The settings of the ESP32-S3 N16R8 board stay as they were.

## 1.0.0

First version, for the **ESP32-S3 N16R8** board with separate modules.

- Eight games on the Chocolate Doom 3.1.1 engines: Hexen, Heretic, Doom, Doom II, TNT: Evilution, The Plutonia Experiment and Freedoom (Phase 1 and Phase 2).
- Multiloader: a menu that runs the games from the SD card, without a computer.
- Picture on an ILI9341 or ST7789 display, 320x240.
- Sound effects and music (emulated AdLib card) through a MAX98357 amplifier.
- Control from a web page on a phone, with up to 12 physical buttons and from the serial console.
- Saved games and settings on the SD card.
- Home Wi-Fi network or the device's own network, set up on the web page. The page is available in seven languages.
- Frame rate, core load and free memory in the console.

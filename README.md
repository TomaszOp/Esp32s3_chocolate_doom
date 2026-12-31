# Hexen, Heretic, Doom, Strife and other games for ESP32-S3

**A port of [Chocolate Doom](https://www.chocolate-doom.org/) 3.1.1 (its Hexen, Heretic, Doom and Strife engines) to the ESP32-S3 microcontroller.**
Play the original Doom from 1993, Doom II or Heretic from 1994, Hexen from 1995, Strife or both parts of Final Doom from 1996 (TNT: Evilution and The Plutonia Experiment) or the free Freedoom and Hacx on a small board with an LCD, sound and a phone as the gamepad.

<img src="images/freedoom1-title.png" width="280" alt="Freedoom: Phase 1 title screen"> <img src="images/freedoom2-title.png" width="280" alt="Freedoom: Phase 2 title screen">

**English** | [Polski](README.pl.md) | Technical description: [SOURCE.md](SOURCE.md) | [Changelog](CHANGELOG.md)

## Videos

See the games running on real hardware in the [YouTube playlist](https://www.youtube.com/playlist?list=PLM8YhFpBUAbg). Click the picture to start watching:

<a href="https://www.youtube.com/watch?v=gu9Ce9Dg7fY&amp;list=PLM8YhFpBUAbg"><img src="images/video-hexen.jpg" width="560" alt="Video: Hexen running on a tiny ESP32-S3 board with a 1.54-inch screen"></a>

## What it does

- Runs the full games Hexen, Heretic, Doom, Doom II, TNT: Evilution, The Plutonia Experiment, Freedoom (Phase 1 and Phase 2), Hacx and Strife at the original resolution of 320x200. Hexen and Heretic reach about 34 frames per second (all games are limited to 35).
- One project contains all ten games. You [choose the game](#choosing-the-game) when uploading the program.
- The optional [multiloader](#multiloader) shows a menu after power-on and runs any of the ten games from the SD card, without a computer.
- Runs on [two boards](#choosing-the-board): an ESP32-S3 N16R8 with separate modules or the Waveshare ESP32-S3-Touch-LCD-1.54, which has everything built in.
- Shows the picture on an ILI9341 or ST7789 display. [Scales and rotates it](#picture-scaling-and-rotation) for displays of another size or position.
- Plays sound effects and music through a MAX98357 amplifier or an ES8311 codec. The music comes from an emulated AdLib (OPL2) card.
- Can be controlled in three ways, also at the same time: from a web page on a phone, with physical buttons and from the serial console.
- Keeps saved games and settings on the SD card. Settings changed in the menu are saved by themselves.
- Connects to your home Wi-Fi network or creates its own.
- Prints the frame rate, core load and free memory to the console.

Freedoom: Phase 1:

| | | |
|---|---|---|
| ![Freedoom: Phase 1, picture 1](images/freedoom1-game-1.png) | ![Freedoom: Phase 1, picture 2](images/freedoom1-game-2.png) | ![Freedoom: Phase 1, picture 3](images/freedoom1-game-3.png) |

Freedoom: Phase 2:

| | | |
|---|---|---|
| ![Freedoom: Phase 2, picture 1](images/freedoom2-game-1.png) | ![Freedoom: Phase 2, picture 2](images/freedoom2-game-2.png) | ![Freedoom: Phase 2, picture 3](images/freedoom2-game-3.png) |

Network game is not supported.

## What you need

One of two sets of hardware:

**Waveshare ESP32-S3-Touch-LCD-1.54:** the board with a speaker connected. The display, microSD card reader, sound and three buttons are built in, so there is no soldering.

**An ESP32-S3 with separate modules:**

- An ESP32-S3 **N16R8** board: 16 MB of flash and 8 MB of octal PSRAM. Smaller versions will not work.
- An ILI9341 or ST7789 display with a 4-wire SPI interface, 320x240 (often described as 240x320).
- An SD card reader with an SPI interface.
- A MAX98357 I2S amplifier and a speaker.
- Up to 12 push buttons, optional.

In both cases also:

- An SD card formatted as FAT32 (exFAT does not work).
- The data file from your own copy of the game: `hexen.wad` (tested with version 1.1, 20,083,672 bytes), `heretic.wad` (tested with Shadow of the Serpent Riders, 14,189,976 bytes), `doom.wad` (tested with The Ultimate Doom, 12,408,292 bytes), `doom2.wad` (tested with version 1.666, 14,943,400 bytes), `tnt.wad` (tested on a computer with version 1.9, 18,195,736 bytes) or `plutonia.wad` (tested on a computer with version 1.9, 17,420,824 bytes). The files are not part of this project.
- For Freedoom: `freedoom1.wad` (Phase 1) or `freedoom2.wad` (Phase 2) from the free [Freedoom 0.13.0](https://github.com/freedoom/freedoom/releases/tag/v0.13.0) package. Tested on a computer. Older versions may not work.
- For Hacx: `hacx.wad` from the free [release 1.2](https://www.doomworld.com/idgames/themes/hacx/hacx12) (tested on a computer, 19,321,722 bytes). It must be version 1.2, the standalone game. Older releases need the Doom II file and do not work here.
- For Strife: `strife1.wad` from your own copy of the game (tested on a computer, 28,377,364 bytes). Put `voices.wad` with the recorded voices next to it (27,319,149 bytes). Without it the game works, and conversations have only text. The demo version `strife0.wad` does not work.

## Choosing the board

One setting at the beginning of [`include/config.h`](include/config.h) selects the board:

```c
#define BOARD                       ESP32S3_TOUCH_LCD_1_54
```

| | `ESP32S3N16R8` (default) | `ESP32S3_TOUCH_LCD_1_54` |
|---|---|---|
| Hardware | N16R8 board and separate modules | Waveshare ESP32-S3-Touch-LCD-1.54 |
| Display | ILI9341 or ST7789, 320x240 | ST7789, 240x240 |
| Picture | not scaled | scaled to 240x180 |
| Sound | MAX98357 | ES8311 codec |
| Buttons | up to 12, connected to pins | 3 built in |
| Wiring | [see the tables below](#wiring) | not needed |

The board setting also selects its pins, display, sound and buttons. It is built into every program, so after changing it build all games and the multiloader again. Do not mix `.bin` files built for different boards on one card, because their pins differ. The WAD files and saved games are shared.

### Waveshare ESP32-S3-Touch-LCD-1.54

1. Set `BOARD` as above.
2. Connect the speaker to the connector on the board, if it is not connected yet.
3. Insert a microSD card with the WAD files and connect the board with a USB cable.
4. [Upload the program](#uploading-the-program) and open the [web pad](#web-page). It is the main way to control the games on this board.

Three built-in buttons add to the pad:

| Button | GPIO | Setting | In the game | In the game menu | In the multiloader |
|---|---|---|---|---|---|
| BOOT | 0 | `BTN_PIN_LEFT` | turn left | left | previous game |
| PLUS | 4 | `BTN_PIN_FIRE` | attack | select | run the game |
| PWR | 5 | `BTN_PIN_MENU` | open the menu | close the menu | |

- The other `BTN_PIN_...` are `-1`, which means no button. To change what the buttons do, put the numbers 0, 4 and 5 at other functions and `-1` at the unused ones. The other pins of this board are taken.
- These buttons are enough to choose a game in the multiloader, because the list of games wraps around. In the game menu, up and down need the web pad.
- Do not hold BOOT during power-on or reset, because the upload mode starts instead of the game.
- The touch panel, microphones, motion sensor and battery power are not supported. Power the board through USB.

### Picture scaling and rotation

Each board has its own picture settings in `config.h`.

**Scaling.** `LCD_SCALING` set to `1` scales the picture to `LCD_PICTURE_WIDTH` x `LCD_PICTURE_HEIGHT` and puts it in the middle of the display. The original proportions are 4:3, for example 240x180. With `0` the picture is not scaled and the scaling code is not in the program at all. A display other than 320x240 needs `1`.

**Rotation.** `LCD_ROTATION` rotates the picture clockwise:

| Value | Picture |
|---|---|
| `LCD_ROTATE_0` | not rotated |
| `LCD_ROTATE_90` | quarter turn right |
| `LCD_ROTATE_180` | upside down |
| `LCD_ROTATE_270` | quarter turn left |

On a 320x240 display the rotations 90 and 270 give a vertical screen. They need `LCD_SCALING` set to `1` and a narrower picture, for example 240x180.

## Wiring

This part is about the `ESP32S3N16R8` board with separate modules. These are the default pins. All of them can be changed in [`include/config.h`](include/config.h). Connect the grounds (GND) of all modules together.

### ILI9341 or ST7789 display

| Display | ESP32-S3 |
|---|---|
| SCK / CLK / SCL | GPIO 12 |
| SDI / MOSI / SDA | GPIO 11 |
| CS | GPIO 10 |
| DC / RS | GPIO 9 |
| RESET / RST | GPIO 14 |
| LED / BL | GPIO 21 |
| SDO / MISO | not connected |
| VCC, GND | 3V3, GND |

If the LED input of your module draws the backlight current directly, connect it through a transistor or to 3V3 and set `LCD_PIN_BL` to `-1`. The touch panel (T_ pins) is not used.

Choose the display type with `LCD_DRIVER` in [`include/config.h`](include/config.h): `LCD_ILI9341` or `LCD_ST7789`. The type is built into every program, so after changing it build all games and the multiloader again:

```
pio run -e hexen -e heretic -e doom -e doom2 -e tnt -e plutonia -e freedoom1 -e freedoom2 -e hacx -e strife -e multiloader
```

Then upload the program again and, if you use the multiloader, copy the new `.bin` files from the `sdcard/HellBox/bin` directory to `HellBox/bin` on the card.

### SD card reader

| Reader | ESP32-S3 |
|---|---|
| SCK / CLK | GPIO 7 |
| MOSI / DI | GPIO 38 |
| MISO / DO | GPIO 13 |
| CS | GPIO 3 |
| VCC, GND | 3V3, GND (some readers with their own regulator need 5V) |

On some boards GPIO 38 is also used by the RGB LED. GPIO 3 is read by the chip at startup, so use another pin if the board has trouble starting.

### MAX98357 amplifier (DAC)

| Amplifier | ESP32-S3 |
|---|---|
| BCLK | GPIO 5 |
| LRC | GPIO 6 |
| DIN | GPIO 4 |
| VIN, GND | 5V, GND |
| GAIN, SD | not connected on typical modules |

### Buttons

Each button connects its GPIO to GND. No resistors are needed.

| Button | GPIO | In the game | In the menu |
|---|---|---|---|
| UP | 1 | forward | up |
| DOWN | 2 | backward | down |
| LEFT | 42 | turn left | left |
| RIGHT | 41 | turn right | right |
| FIRE | 40 | attack | select |
| USE | 39 | open doors, use | back |
| JUMP | 47 | Hexen, Strife: jump; Heretic: fly up; Doom: not used | |
| STRAFE | 8 | while held, left and right step sideways | |
| WEAPON | 18 | next weapon | |
| INV_NEXT | 17 | next inventory item; Doom: previous weapon | |
| INV_USE | 16 | use the selected item; Doom: not used | |
| MENU | 15 | open the menu | close the menu |

- "Doom" in the tables of this description also means the other games on its engine: Doom II, TNT: Evilution, The Plutonia Experiment, Freedoom and Hacx.
- STRAFE + MENU shows the map.
- In Heretic STRAFE + JUMP flies down. Flying works after using the Wings of Wrath.
- In Strife STRAFE + JUMP shows the current mission for as long as you hold the buttons.
- On the title screen and during the demo any button opens the menu.
- If you do not have buttons, set `BUTTONS_ENABLED` to `false`. If you do not have one of them, set its pin to `-1`.

## Configuration

All settings are in [`include/config.h`](include/config.h). Upload the program again after a change. The most important ones:

| Setting | Meaning |
|---|---|
| `BOARD` | [board model](#choosing-the-board): `ESP32S3N16R8` (default) or `ESP32S3_TOUCH_LCD_1_54` |
| `LCD_PIN_...`, `SD_PIN_...`, `I2S_PIN_...`, `BTN_PIN_...` | pin numbers, `BTN_PIN_...` set to `-1` = no button |
| `LCD_DRIVER` | display type: `LCD_ILI9341` or `LCD_ST7789` |
| `LCD_SCALING`, `LCD_PICTURE_WIDTH`, `LCD_PICTURE_HEIGHT`, `LCD_ROTATION` | [picture scaling and rotation](#picture-scaling-and-rotation) |
| `LCD_COLOR_BGR`, `LCD_INVERT_COLORS` | change them if the colors are wrong |
| `WIFI_ENABLED`, `WIFI_SSID`, `WIFI_PASSWORD` | Wi-Fi and your home network |
| `WIFI_DEVICE_NAME` | device name shown in the router, `HellBox` by default |
| `WIFI_OWN_SSID`, `WIFI_OWN_PASSWORD` | name (SSID) and password of the network created by the device, by default `HellBox` without a password |
| `WEB_LANGUAGE` | language of the web page and of the multiloader menu: `PL` (Polish), `EN` (English), `ES` (Spanish), `CS` (Czech), `FR` (French), `DE` (German) or `RU` (Russian). The console always prints in English |
| `WEB_PAD_ANALOG` | `true` = analog stick on the web pad: a slight tilt turns slowly, a full tilt fast; `false` = every tilt turns at the same speed. The turn speed slider on the page works in both cases. |
| `MULTILOADER_QR_CARD` | `true` = the multiloader starts with a [card with a QR code](#multiloader) of the web pad address; `false` = it starts with the games. Needs `WIFI_ENABLED` `true`. |
| `BUTTONS_ENABLED` | physical buttons |
| `SOUND_DRIVER` | sound chip: `SOUND_MAX98357` or `SOUND_ES8311`, set together with the board |
| `SOUND_VOLUME`, `MUSIC_ENABLED` | overall volume and music |
| `MAIN_DIR` | directory on the card with all files of the program, `HellBox` by default. After changing it build all games and the multiloader again and rename the directory on the card. |
| `HEXEN_WAD_PATH`, `HERETIC_WAD_PATH`, `DOOM_WAD_PATH`, `DOOM2_WAD_PATH`, `TNT_WAD_PATH`, `PLUTONIA_WAD_PATH`, `FREEDOOM1_WAD_PATH`, `FREEDOOM2_WAD_PATH`, `HACX_WAD_PATH`, `STRIFE_WAD_PATH` | data files on the card |
| `LOG_MEMORY`, `LOG_CPU` | statistics in the console |

Every field is described in [SOURCE.md](SOURCE.md#config-en). Do not publish `config.h` with your Wi-Fi password in it.

## Uploading the program

1. Install [Visual Studio Code](https://code.visualstudio.com/) with the [PlatformIO](https://platformio.org/install/ide?install=vscode) extension.
2. Open the project directory. The Chocolate Doom sources must be in the `chocolate-doom-chocolate-doom-3.1.1` directory inside it. If they are missing, download the [3.1.1 release sources](https://github.com/chocolate-doom/chocolate-doom/releases/tag/chocolate-doom-3.1.1) and unpack them there.
3. In `include/config.h` set [your board](#choosing-the-board) and check the other settings.
4. Copy the WAD files of the games you want, for example `hexen.wad` or `freedoom1.wad`, to the `HellBox/wad` directory on the SD card and insert the card. The name `HellBox` is set by `MAIN_DIR` in `config.h`.
5. Connect the board with a USB cable, [choose the game](#choosing-the-game) and click **Upload** in PlatformIO, or run one of these commands:

   ```
   pio run -e hexen -t upload -t monitor
   pio run -e heretic -t upload -t monitor
   pio run -e doom -t upload -t monitor
   pio run -e doom2 -t upload -t monitor
   pio run -e tnt -t upload -t monitor
   pio run -e plutonia -t upload -t monitor
   pio run -e freedoom1 -t upload -t monitor
   pio run -e freedoom2 -t upload -t monitor
   pio run -e hacx -t upload -t monitor
   pio run -e strife -t upload -t monitor
   ```

   The first build takes longer, because PlatformIO downloads ESP-IDF.
6. If the upload does not start, hold the BOOT button, press RESET, release BOOT and try again. On the Waveshare board unplug the USB cable and plug it in again while holding BOOT.

On the first start the program copies graphics and sounds from the card to flash. This takes about 1-3 minutes, and a bar at the bottom of the title picture shows the progress. Later starts skip this step. The card must stay in the reader during the game.

### Choosing the game

Each game is a separate PlatformIO environment: `hexen`, `heretic`, `doom`, `doom2`, `tnt`, `plutonia`, `freedoom1`, `freedoom2`, `hacx` or `strife`. In Visual Studio Code click the environment name on the blue bar at the bottom (for example `env:hexen`) and select another one, then click **Upload**. Without a selection, `hexen` is used.

- The flash holds one game at a time, so after changing the game the first start copies its data from the card again.
- Saved games and settings are kept separately, in a directory with the name of the environment on the card, for example `doom2`.
- The Wi-Fi settings are shared by all games.
- In `tnt.wad` with the size of 18,195,736 bytes the yellow key on the secret level MAP31 appears only in a network game. This is an error of that edition of the game.
- Freedoom does not fit in flash completely. Most sounds, and in Phase 2 also some of the floor pictures, are read from the card when first needed, so the game may stutter briefly.
- Hacx fits in flash completely when uploaded as a single game. In the multiloader most of the music, two sounds and the full screen pictures are read from the card.
- Strife does not fit in flash completely. The voices, the portraits of the characters and the full screen pictures are read from the card, in the multiloader also some of the music and the largest sounds, so the game may stutter briefly, for example at the start of a conversation.
- A new game in Strife starts with choosing a place for the saved game and naming the character. The program enters a name such as `PLAYER 1` by itself, so it is enough to press FIRE once more. You can change the name from the [console](#console).
- Strife shows the text of all conversations. To hear only the voice where there is one, set `show_talk` to `0` in `HellBox/save/strife/strife.cfg` on the card. The file appears after you change any setting in the menu.
- The engine also knows `doom1.wad` (the shareware version of Doom, set it in `DOOM_WAD_PATH`). This file has not been tested here. Set a separate directory for its saved games, because they do not fit the other games.

### Multiloader

The `multiloader` environment replaces the single game with a menu of all ten games. Each game is a program file and a WAD file on the SD card, so you change the game without a computer. The menu shows only the games whose WAD files are on the card.

1. Build the games. Each build saves its program in the `sdcard/HellBox/bin` directory of the project, for example `sdcard/HellBox/bin/doom.bin`. All games at once (leave out the ones you do not have):

   ```
   pio run -e hexen -e heretic -e doom -e doom2 -e tnt -e plutonia -e freedoom1 -e freedoom2 -e hacx -e strife
   ```
2. Copy the whole `sdcard/HellBox` directory to the main directory of the SD card and put the WAD files in `HellBox/wad`. Do not change the file names. The card then looks like this:

   ```
   HellBox/
     bin/    doom.bin, hexen.bin, ...
     wad/    doom.wad, hexen.wad, ...
     save/   saved games and settings, created by the games
   ```
3. Upload the menu: `pio run -e multiloader -t upload -t monitor`, or select `env:multiloader` in Visual Studio Code.

The menu shows one game at a time. RIGHT or DOWN goes to the next game, LEFT or UP to the previous one, and FIRE runs the game. In the serial console use the arrows and Enter.

The first card after power-on is a QR code with the address of the web pad. Scan it with a phone connected to the network whose name is above the code. Left and right go to the games, and the card with the code is between the last and the first game. While the device is connecting to the home network, a message is shown instead of the code. The code has the largest size that fits on the display selected in `config.h`. To turn the card off, set `MULTILOADER_QR_CARD` to `false`.

- The menu always appears after power-on, after RESET and after **Quit Game** in the game menu. If a game hangs, press RESET.
- After power-on the game run last is selected, so FIRE is enough to run it again. When the card with the QR code is on, press left or right first: the first press after power-on shows this game.
- After changing the game its program is copied to flash first, and then the game copies its data. Running the same game again copies nothing.
- After changing the source code or `config.h`, build the games again and copy the new `.bin` files to the card. The Wi-Fi settings saved on the web page are shared by the menu and the games.
- Uploading a single game over USB replaces the multiloader, and the other way round. Saved games stay on the card.

## Web page

The page works in any modern browser on a phone, tablet or computer. The console prints its address after connecting, for example `web pad: http://192.168.1.50`. You can also find the device in your router under the name `HellBox`.

When no home network is set, or the device cannot connect to it within 15 seconds, it creates its own open network called `HellBox`. Connect the phone to it and open <http://192.168.4.1>.

### PAD tab

Stick:

<img src="images/web-pad-en.png" width="780" alt="Web pad">

D-pad (the "d-pad" button at the top):

<img src="images/web-pad-cross-en.png" width="780" alt="Web pad with a d-pad">

In Heretic the pad has two flying buttons instead of JUMP:

<img src="images/web-pad-heretic-en.png" width="780" alt="Web pad in Heretic">

In Strife the pad has JUMP and next to it the MISSION button, which shows the current mission while you hold it.

Doom and the other games on its engine have no jumping, flying or inventory. Their pad has a button for the previous weapon instead:

<img src="images/web-pad-doom-en.png" width="780" alt="Web pad in Doom">

| Control | Action |
|---|---|
| Stick | walking, smooth turning (a slight tilt turns slowly, a full tilt fast), moving through the menu |
| D-pad | movement and turning in 8 directions, moving through the menu |
| TURN SPEED | slider from 30 to 100%: how fast a full tilt of the stick turns |
| FIRE | attack, select in the menu |
| USE | open doors, in Strife also start a conversation, back in the menu |
| JUMP | jump (only in Hexen and Strife) |
| FLY up / down | fly with the Wings of Wrath (only in Heretic) |
| MISSION | show the current mission while held (only in Strife) |
| STRAFE | tap to switch stepping sideways on or off |
| WEAPON | next weapon, in Doom also the previous one |
| ITEM next / use | choose and use an inventory item (not in Doom) |
| MAP | show or hide the map |
| MENU | open or close the menu |

- Several buttons can be held at the same time, so you can walk and fight.
- The buttons at the top switch between stick and d-pad, swap the sides and turn on full screen. The browser remembers the layout.
- Safari on iPhone does not let a page turn on full screen. Add the pad to the Home Screen (Share, in newer Safari tap ••• first) and open it from that icon: the browser bars are then gone. The full screen button reminds you of this. The icon works as long as the device keeps the same address.
- The TURN SPEED slider changes only turning with the stick. Walking, stepping sideways, the d-pad and physical buttons keep their speed. The browser remembers the setting, 70% at first. 100% is the full running turn speed of the game.
- The page arranges its buttons for the running game by itself, also when the multiloader starts another game or returns to the menu. This takes a few seconds. The &#8635; button connects to the device again at once.
- The bottom of the page shows the program version.
- "online" means that the page is connected to the device. If the phone loses the connection, the buttons are released after one second.
- On a computer the page also reads the keyboard: arrows, Ctrl or Enter = FIRE, Space or Backspace = USE, J = JUMP (in Heretic J = FLY up, K = FLY down, in Strife K = MISSION), Shift (held) = STRAFE, W = WEAPON, E = ITEM next (in Doom previous weapon), Q = ITEM use, Tab = MAP, Esc = MENU.

### WIFI tab

<img src="images/web-wifi-en.png" width="293" alt="Wi-Fi settings">

- Shows the current network, address and signal strength.
- Searches for networks and connects to the selected one, or creates the device's own network.
- Changes the password, the device name and the name of the device's own network, and restarts the device.
- Settings are saved in the device and take precedence over `config.h` until you change the network values in `config.h`.
- Only 2.4 GHz networks work.

The page has no login. Anyone in the same network can open it, so use it only in a network you trust.

## Console

Open the serial monitor (115200 baud) in PlatformIO or run `pio device monitor`. You can play from the keyboard there:

| Key | Action |
|---|---|
| Arrows | movement and turning, moving through the menu |
| Enter | select in the menu; in the game: use the selected item |
| Esc | open or close the menu |
| Backspace | back in the menu; in the game: use one of each item (Hexen) or the Tome of Power (Heretic), drop the selected item (Strife) |
| F | attack |
| Space | open doors, use |
| J | jump (Hexen, Strife) or fly up (Heretic) |
| K | fly down (Heretic) or the list of keys (Strife) |
| W, Z, Q, H | only in Strife: mission, weapons and statistics, name of the selected item, use a medical item |
| `,` and `.` | step left and right |
| `1` - `4` (Hexen), `1` - `7` (Heretic, Doom), `1` - `8` (Strife) | choose a weapon |
| `[` and `]` | choose an inventory item |
| Tab | map |
| Y / N | answer to the game's questions |

A terminal does not report released keys, so every key is held for 0.2 seconds. This is enough for testing, but the web pad or buttons are better for playing.

Every 5 seconds the console shows the state of the program, for example:

```
Game: 34.2 fps, free game memory: 4375 KB
  Core 0: 85% (game 85%)
  Core 1: 30% (display 14%, music 10%, audio 2%, wifi 1%)
  SRAM : free 42 KB, largest block 31 KB, minimum: recent 42 KB, since start 42 KB
```

The lines show the frame rate and free game memory, the load of cores 0 and 1 divided into tasks, and the free internal memory.

## Troubleshooting

| Problem | What to do |
|---|---|
| `SD card: ...` in the console | check the wiring and the FAT32 format, lower `SD_SPI_KHZ` |
| `File /sdcard/HellBox/wad/hexen.wad: ...` (or `heretic.wad`, `doom.wad`, `doom2.wad` and so on) | the file must be in the `HellBox/wad` directory on the card (`MAIN_DIR` in `config.h`) and must have exactly this name |
| `files missing` in the multiloader menu | the program of the game, for example `tnt.bin`, is not in `HellBox/bin` on the card |
| A game is not in the multiloader menu | its WAD file must be in the `HellBox/wad` directory on the card and must have the name from `config.h` |
| `The program file is damaged` | build the game again and copy its `.bin` file to the card once more |
| `libhexen.a: No such file` or a similar error after an update of the project | delete the `.pio/build` directory and build again |
| White or black screen | check `BOARD`, `LCD_DRIVER`, the display wiring and the RESET pin |
| A game from the card does not start after changing the board | its `.bin` file is for the other board, build it again and copy it to the card |
| The build stops with the error `needs LCD_SCALING 1` | the size or rotation of the display needs [scaling](#picture-scaling-and-rotation) |
| There is no sound and the console shows `Sound disabled` | the sound chip did not start, check `BOARD` and `SOUND_DRIVER` |
| The picture is upside down or on its side | change `LCD_ROTATION` |
| The picture is a mirror image | change `LCD_MIRROR_X` in the block of your display |
| Red and blue are swapped | change `LCD_COLOR_BGR` in the block of your display |
| The picture looks like a negative | change `LCD_INVERT_COLORS` in the block of your display |
| Glitches in the picture | lower `LCD_SPI_HZ` to 20 MHz, use shorter wires |
| `GPIO ... is low at startup` | the button is pressed, or its pin is shorted to ground |
| `check the password` | wrong Wi-Fi password |
| The page does not open | the phone must be in the same network as the device |

## Rights and licenses

- The code of this project (the `src`, `include`, `components/chocolate_doom/port` and `components/chocolate_doom/shim` directories, and the build files): GNU GPL version 2 or later, text in [LICENSE](LICENSE). Some files in `port` are based on Chocolate Doom, copyright by id Software, Raven Software, Simon Howard and other authors.
- [Chocolate Doom](https://github.com/chocolate-doom/chocolate-doom) and the DBOPL emulator from DOSBox: GNU GPL version 2 or later. The program contains their code. This project provides only the sources, without ready-made programs (`.bin`).
- The `esp_lcd_ili9341` driver by Espressif: Apache 2.0, text in [license.txt](components/esp_lcd_ili9341/license.txt).
- [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32/COPYRIGHT.html) by Espressif: mostly Apache 2.0. It is not part of this project, PlatformIO downloads it.
- The font of the multiloader menu (`src/font.h`) was made from DejaVu Sans Bold. License text: [licenses/DejaVu.txt](licenses/DejaVu.txt).
- Doom (1993) and Doom II (1994) were created by id Software. TNT: Evilution (1996) was created by TeamTNT and The Plutonia Experiment (1996) by Dario and Milo Casali; both were published by id Software. Heretic (1994) and Hexen: Beyond Heretic (1995) were created by Raven Software and published by id Software. The games, their data and names belong to their owners. This project is not affiliated with or endorsed by id Software, Raven Software or the owners of these games.
- [Freedoom](https://freedoom.github.io/) is made by the Freedoom project contributors and is available under the BSD license. The pictures from Freedoom shown here contain its graphics: Copyright © 2001-2024 Contributors to the Freedoom project. License text: [licenses/Freedoom.txt](licenses/Freedoom.txt).
- Hacx: Twitch 'n Kill (1997) was created by Banjo Software, and the standalone [release 1.2](https://www.doomworld.com/idgames/themes/hacx/hacx12) was prepared by Xaser and Blzut3. According to its description it can be distributed freely, but may not be used to make money. This project does not contain `hacx.wad`.
- Strife: Quest for the Sigil (1996) was created by Rogue Entertainment and published by Velocity. The game, its data and name belong to their owners. This project is not affiliated with or endorsed by them and does not contain `strife1.wad` or `voices.wad`.

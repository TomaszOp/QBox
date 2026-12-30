# Quake for ESP32-S3

**A port of the original [WinQuake](https://github.com/id-Software/Quake) to the ESP32-S3 microcontroller.**
Quake on a small board with an LCD, sound and a phone as the gamepad.

**English** | [Polski](README.PL.md) | Technical description: [SOURCE.md](SOURCE.md)

![Web pad opened on a phone](docs/pad.png)

## What it does

- Runs the original Quake with its own software renderer at 320x200. In logs from the board with the ILI9341 display and Wi-Fi on, it reached about 25-45 frames per second, depending on the scene.
- Plays the shareware version (`pak0.pak`) and the full version (`pak0.pak` and `pak1.pak`). The files need no conversion.
- Runs on [two boards](#choosing-the-board): an ESP32-S3 N16R8 with separate modules or the Waveshare ESP32-S3-Touch-LCD-1.54, which has everything built in.
- Shows the picture on an ILI9341 or ST7789 display. [Scales and rotates it](#picture-scaling-and-rotation) for displays of another size or position.
- Plays stereo sound effects through a MAX98357 amplifier, a PCM5102A DAC or an ES8311 codec.
- Can be controlled from a web page on a phone and with physical buttons, also at the same time. The serial monitor accepts Quake console commands.
- Keeps saved games and settings on the SD card. Settings changed in the options menu are saved when you leave it.
- Connects to your home Wi-Fi network or creates its own.
- Prints the frame rate, core load and free memory in the console.

There is no music, because Quake played it from the CD and the PAK files do not contain it. Network games are not supported.

### What has been tested

| Part | State |
|---|---|
| N16R8 board, ILI9341 display with scaling and rotation, sound, SD card, Wi-Fi and web pad | work on the real board |
| Waveshare ESP32-S3-Touch-LCD-1.54: ST7789 picture with scaling and rotation, sound, built-in buttons, Wi-Fi and web pad | work on the real board |
| Waveshare: battery power | not confirmed on this board yet |
| Separate buttons connected to the N16R8 board | not confirmed on the board yet |
| Separate ST7789 320x240 display with the N16R8 board | only built, not run on a real display |

## What you need

One of two sets of hardware:

**Waveshare ESP32-S3-Touch-LCD-1.54:** the board with a speaker connected. The display, microSD card slot, sound and three buttons are built in, so there is nothing to solder.

**ESP32-S3 with separate modules:**

- An ESP32-S3 **N16R8** board: 16 MB of flash and 8 MB of octal PSRAM. Smaller versions will not work.
- An ILI9341 or ST7789 display with a 4-wire SPI interface, 320x240 (often described as 240x320).
- An SD card reader.
- A MAX98357 I2S amplifier and a speaker, or a PCM5102A DAC with an amplifier.
- Up to 12 buttons, optional.

In both cases also:

- An SD card formatted as FAT32 (exFAT does not work).
- The `pak0.pak` file from the shareware version 1.06 or from your own copy of the game, and `pak1.pak` for the full version. They are not part of this project.
- A good power supply. When it is too weak, the board restarts, see [Troubleshooting](#troubleshooting).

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
| Sound | MAX98357 or PCM5102A | ES8311 codec |
| Buttons | up to 12, connected to pins | 3 built in |
| Wiring | [see the tables below](#wiring) | not needed |

The board setting also selects its pins, display, sound and buttons. After changing it, build and upload the program again. The SD card works in both boards without changes.

### Waveshare ESP32-S3-Touch-LCD-1.54

1. Set `BOARD` as above.
2. Connect the speaker to the connector on the board, if it is not connected yet.
3. Insert a microSD card with the [game files](#sd-card) and connect the board with a USB cable.
4. [Upload the program](#uploading-the-program) and open the [web pad](#web-page). It is the main way to control the game on this board.

Three built-in buttons add to the pad:

| Button | GPIO | Setting | In the game | In the menu |
|---|---|---|---|---|
| BOOT | 0 | `BTN_PIN_LEFT` | turn left | left |
| PLUS | 4 | `BTN_PIN_FIRE` | fire | select |
| PWR | 5 | `BTN_PIN_MENU` | open the menu | back, close the menu |

- The other `BTN_PIN_...` are `-1`, which means no button. To change what the buttons do, put the numbers 0, 4 and 5 at other functions and `-1` at the unused ones. The other pins of this board are taken.
- In the menu, up and down need the web pad.
- Do not hold BOOT during power-on or reset, because the upload mode starts instead of the game.
- If the picture is on its side, change `LCD_ROTATION` in the block of this board. The default is `LCD_ROTATE_90`, while the examples of the manufacturer use the position of `LCD_ROTATE_0`.
- On battery power the program keeps the board on after you release PWR. Hold PWR for 3 seconds to switch it off. With a USB cable connected it keeps running.
- The touch panel, microphones, motion sensor and battery level are not supported.

### Picture scaling and rotation

Each board has its own picture settings in `config.h`.

**Scaling.** `LCD_SCALING` set to `1` scales the picture to `LCD_PICTURE_WIDTH` x `LCD_PICTURE_HEIGHT` and puts it in the middle of the display. The original proportions are 4:3, for example 240x180. With `0` the picture is not scaled. A display other than 320x240 needs `1`.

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

If the LED input of your module takes the backlight current directly, connect it through a transistor or to 3V3 and set `LCD_PIN_BL` to `-1`. The touch panel (T_ pins) is not used.

`LCD_DRIVER` in `config.h` selects the display type: `LCD_ILI9341` or `LCD_ST7789`. After changing it, build and upload the program again.

### SD card reader

| Reader | ESP32-S3 |
|---|---|
| SCK / CLK | GPIO 7 |
| MOSI / DI / CMD | GPIO 38 |
| MISO / DO / D0 | GPIO 13 |
| CS / D3 | GPIO 3 |
| VCC, GND | 3V3, GND (some readers with their own regulator need 5V) |

By default the card works in the SDMMC mode with one data line, on the same four wires. It is faster than SPI, but CMD and D0 need pull-up resistors of about 10k to 3.3 V, which many readers already have. If the card does not start, set `SD_USE_SDMMC` to `0` (SPI) or lower `SD_SPI_KHZ`.

On some boards GPIO 38 is also used by the RGB LED. GPIO 3 is read by the chip at startup, so choose another pin if the board has trouble starting.

### MAX98357 amplifier or PCM5102A DAC

| Module | ESP32-S3 |
|---|---|
| BCLK / BCK | GPIO 5 |
| LRC / LCK | GPIO 6 |
| DIN | GPIO 4 |
| VIN, GND | 5V, GND |
| GAIN, SD (MAX98357) | not connected on typical modules |
| SCK (PCM5102A) | GND |

### Buttons

Each button connects its GPIO to GND. No resistors are needed.

| Button | GPIO | In the game | In the menu |
|---|---|---|---|
| UP | 1 | forward | up |
| DOWN | 2 | backward | down |
| LEFT | 42 | turn left | left |
| RIGHT | 41 | turn right | right |
| FIRE | 40 | fire | select |
| USE | 39 | show the scores | back |
| JUMP | 47 | jump, swim up | answer "yes" |
| STRAFE | 8 | while held, left and right step sideways | |
| WEAPON | 18 | next weapon | |
| STRAFE_R | 17 | step right | right |
| STRAFE_L | 16 | step left | left |
| MENU | 15 | open the menu | back, close the menu |

- STRAFE + JUMP swims down.
- Doors in Quake open by themselves or after a shot, so there is no button for them.
- During the demo most buttons open the menu, but not FIRE and STRAFE.
- The previous weapon and looking up and down are only on the web page.
- If you do not have buttons, set `BUTTONS_ENABLED` to `false`. If you do not have one of them, set its pin to `-1`.

## SD card

Copy the `sdcard/QBox` directory from this project to the card and add the PAK files. The card then looks like this:

```
QBox/
  pak/      pak0.pak, for the full version also pak1.pak
  config/   autoexec.cfg, and config.cfg created by the game
  save/     saved games
```

- The names must be `pak0.pak`, `pak1.pak` and so on, in lower case and without gaps in the numbers.
- The name `QBox` is set by `MAIN_DIR` in `config.h`. The game creates `config` and `save` by itself if they are missing.
- `config.cfg` holds the settings from the options menu. `autoexec.cfg` is for your own console commands. It runs after `config.cfg` at every start, so its values win over the menu.
- The card must stay in the reader during the game.

## Configuration

All settings are in [`include/config.h`](include/config.h). Upload the program again after a change. The most important ones:

| Setting | Meaning |
|---|---|
| `BOARD` | [board model](#choosing-the-board): `ESP32S3N16R8` (default) or `ESP32S3_TOUCH_LCD_1_54` |
| `LCD_PIN_...`, `SD_PIN_...`, `I2S_PIN_...`, `BTN_PIN_...` | pin numbers, `BTN_PIN_...` set to `-1` = no button |
| `LCD_DRIVER` | display type: `LCD_ILI9341` or `LCD_ST7789` |
| `LCD_SCALING`, `LCD_PICTURE_WIDTH`, `LCD_PICTURE_HEIGHT`, `LCD_ROTATION` | [picture scaling and rotation](#picture-scaling-and-rotation) |
| `LCD_COLOR_BGR`, `LCD_INVERT_COLORS` | change them if the colors are wrong |
| `QUAKE_HEIGHT` | height of the game picture: `200` (faster, black bars on a 320x240 display) or `240` (full screen) |
| `WIFI_ENABLED`, `WIFI_SSID`, `WIFI_PASSWORD` | Wi-Fi and your home network |
| `WIFI_DEVICE_NAME` | device name in the router, `QBox` by default |
| `WIFI_OWN_SSID`, `WIFI_OWN_PASSWORD` | name (SSID) and password of the network created by the device. By default the name is the same as `WIFI_DEVICE_NAME` and there is no password |
| `WEB_LANGUAGE` | language of the web page: `PL` (Polish), `EN` (English), `ES` (Spanish), `CS` (Czech), `FR` (French), `DE` (German) or `RU` (Russian). The game is in English, and the statistics in the console are in Polish |
| `WEB_PAD_ANALOG` | `true` = analog stick on the web pad: a slight tilt turns slowly, a full tilt fast; `false` = every tilt turns at the same speed |
| `BUTTONS_ENABLED` | physical buttons |
| `SOUND_VOLUME` | overall volume, 0-100. It scales the whole volume slider of the game |
| `SD_USE_SDMMC`, `SD_SPI_KHZ` | mode and speed of the SD card |
| `MAIN_DIR` | directory on the card with all files of the program, `QBox` by default. After changing it, also rename the directory on the card |
| `LOG_UART`, `LOG_USB` | which connectors show the console |
| `LOG_MEMORY`, `LOG_CPU` | statistics in the console |

Every field is described in [SOURCE.md](SOURCE.md#config-en). Do not publish `config.h` with your Wi-Fi password in it.

## Uploading the program

1. Install [Visual Studio Code](https://code.visualstudio.com/) with the [PlatformIO](https://platformio.org/install/ide?install=vscode) extension.
2. Open the project directory. The engine sources are already in it.
3. In `include/config.h` set [your board](#choosing-the-board) and check the other settings.
4. Prepare the [SD card](#sd-card) and insert it.
5. Connect the board with a USB cable and click **Upload** in PlatformIO, or run:

   ```
   pio run -t upload -t monitor
   ```

   The first build takes longer, because PlatformIO downloads ESP-IDF.
6. If the upload does not start, hold the BOOT button, press RESET, release BOOT and try again. On the Waveshare board unplug the USB cable and plug it in again while holding BOOT.

After the start the display is black for a few seconds, and then the first demo begins. Press MENU to open the menu.

## Saving the game

Saving needs no typing. The menu has 12 places, and the game describes each one with the name of the level and the number of killed monsters.

Saved games are in the `QBox/save` directory on the card. Settings are saved when you leave the options menu. Quitting the game in the menu restarts the board. The question before quitting is answered with JUMP ("yes").

## Web page

The page works in any modern browser on a phone, tablet or computer. The console prints its address after connecting, for example `web pad: http://192.168.1.50`. You can also find the device in your router under the name `QBox`.

When no home network is set, or the device cannot connect to it within 15 seconds, it creates its own open network called `QBox`. Connect the phone to it and open <http://192.168.4.1>.

### PAD tab

| Control | Action |
|---|---|
| Stick | walking, smooth turning (a slight tilt turns slowly, a full tilt fast), moving through the menu |
| D-pad | movement and turning in 8 directions, moving through the menu |
| FIRE | fire, select in the menu |
| JUMP | jump, swim up; "yes" in the questions of the game |
| DOWN | swim down |
| SCORES | while held: show the scores; back in the menu |
| WEAPON previous / next | change the weapon |
| STEP left / right | while held: step sideways |
| LOOK up / down | while held: look up or down |
| STRAFE | tap to switch stepping sideways with the stick on or off |
| MENU | open or close the menu |

- Several buttons can be held at the same time, so you can walk and shoot.
- The button at the top turns on full screen.
- Safari on iPhone does not let a page turn on full screen. Add the pad to the Home Screen (Share, in newer Safari tap ••• first) and open it from that icon: the browser bar then disappears. The full screen button reminds you of this.
- "online" means that the page is connected to the device. If the phone loses the connection, the buttons are released after one second. The &#8635; button connects to the device again at once.
- The bottom of the page shows the program version. After uploading a new program, an open page reloads by itself.
- On a computer the page also reads the keyboard: arrows, Ctrl or Enter = FIRE, Space or J = JUMP, K = DOWN, Tab or Backspace = SCORES, W and S = WEAPON next and previous, Q and E = STEP left and right, Page Up and Page Down = LOOK, Shift (held) = STRAFE, Esc = MENU.

### SETTINGS tab

<img src="docs/settings.png" alt="SETTINGS tab" width="300">

| Setting | Action |
|---|---|
| Moving | analog stick or d-pad |
| Sides | moving on the left and buttons on the right, or the other way round |
| TURN SPEED | from 30 to 100%, 70% at first: how fast a full tilt of the stick turns. Not shown for the d-pad |

The settings work at once. The browser remembers them, so every phone can have its own.

### WIFI tab

<img src="docs/wifi.png" alt="WIFI tab with a sample network" width="300">

- Shows the current network, address and signal strength.
- Searches for networks and connects to the selected one, or creates the device's own network.
- Changes the password, the device name and the name of the device's own network, and restarts the device.
- Settings are saved in the device and take precedence over `config.h` until you change the network values in `config.h`.
- Only 2.4 GHz networks work.

The page has no login. Anyone in the same network can open it, so use it only in a network you trust.

## Console

Open the serial monitor (115200 baud) in PlatformIO or run `pio device monitor`. The console works on the UART connector and on the built-in USB. The built-in USB disappears for a moment at every reset, so use UART to see the log from the very beginning.

Type Quake commands and press Enter, for example:

| Command | Action |
|---|---|
| `map e1m1` | start a level |
| `save name`, `load name` | save and load a game |
| `skill 2` | difficulty from 0 to 3, works from the next level start |
| `volume 0.5` | volume slider, from 0 to 1 |
| `viewsize 100` | size of the game window |
| `timedemo demo1` | play a demo at full speed and show the average frame rate |

Every 5 seconds the console shows the state of the program in lines starting with `[diag]`: frame rate, time spent on each part of the frame, sound level, core load, free memory and Wi-Fi status. They are explained in [SOURCE.md](SOURCE.md#en-diag).

## How the game was sped up

These solutions were made for this port. Some of them are known techniques, written here from scratch. All of them are on by default.

| Solution | What it does | What it gives |
|---|---|---|
| Sending only what changed | Each frame is compared with the previous one, and unchanged lines at the bottom, usually the status bar, are not sent to the display | Measured in two moments of demo1 with Wi-Fi on: 36.2 instead of 32.7 fps and 30.7 instead of 27.9 fps |
| Drawing and sending at the same time | One core sends the finished frame to the display while the other already draws the next one | The game waits for the display less. Gain not measured |
| Skipping light that does not reach | Flashes from shots and explosions make the game light the nearby walls again. Walls that the light does not reach are skipped | Less work in fights, the same picture. Gain in fps not measured |
| Hottest code in fast memory | The code that draws walls and characters runs from the internal memory of the chip instead of the slower flash | Gain not measured |
| Calculations matched to the chip | `float` numbers instead of `double`, because the ESP32-S3 computes only `float` in hardware | Gain not measured |
| Faster loading from the card | The card is read in blocks of up to 16 KB, by default in the faster SDMMC mode | Measured on the N16R8 board: a level loads in about 1.6 s instead of 2.8 s after changing from SPI at 20 MHz to SDMMC at 40 MHz |

The results come from the `[diag]` lines in the console and depend on the scene. Solutions taken from other projects, such as drawing walls on two cores, are listed in [Rights and licenses](#rights-and-licenses), and the switches in [SOURCE.md](SOURCE.md#en-opt).

## Troubleshooting

| Problem | What to do |
|---|---|
| `Brownout detector` and restarts | the power supply is too weak: use another cable, USB port or a stronger supply |
| `Spadek napiecia zasilania: Wi-Fi wylaczone...` | after a voltage drop Wi-Fi is off so that the game can start. Improve the power supply and switch the board on again |
| `Karta SD: ...` in the console | the card did not start: check the wiring and the FAT32 format, lower `SD_SPI_KHZ` or set `SD_USE_SDMMC` to `0` |
| `*** Sys_Error: W_LoadWadFile: couldn't load gfx.wad` | there is no card, or no `pak0.pak` in `QBox/pak` (`MAIN_DIR` in `config.h`) |
| White or black screen | check `BOARD`, `LCD_DRIVER`, the display wiring and the RESET pin |
| The build stops with an error about `LCD_SCALING 1` | the size or rotation of the display needs [scaling](#picture-scaling-and-rotation) |
| The picture is upside down or on its side | change `LCD_ROTATION` |
| The picture is a mirror image | change `LCD_MIRROR_X` in the block of your display |
| Red and blue are swapped | change `LCD_COLOR_BGR` in the block of your display |
| The picture looks like a negative | change `LCD_INVERT_COLORS` in the block of your display |
| Glitches in the picture | lower `LCD_SPI_HZ` to 20 MHz, use shorter wires |
| The sound is too loud or too quiet | change `SOUND_VOLUME` |
| A setting from the menu comes back after a restart | the same setting is in `QBox/config/autoexec.cfg`, remove it from there |
| The game hangs or walls have errors | set `OPT_DUAL_CORE` to `0` in `components/winquake/port/quake_opt.h` |
| `GPIO ... is low at startup` | the button is pressed, or its pin is shorted to ground |
| The page does not open | the phone must be in the same network as the device |

## Rights and licenses

| Part | License |
|---|---|
| Quake engine (`components/winquake/src`), Copyright (C) 1996-1997 Id Software, Inc. Files changed for this port have a note with the date after the license header | [GNU GPL version 2](LICENSE) or later |
| Code of this port (the rest of the project, except the parts below), Copyright (C) 2026 tomaszop | [GNU GPL version 2](LICENSE) or later |
| Register values and start sequence of the ES8311 codec (`components/board/es8311.c`) from the [es8311 driver](https://github.com/espressif/esp-bsp/tree/master/components/es8311) by Espressif Systems | Apache 2.0 |
| Start values of the ILI9341 display (`components/board/lcd.c`), the same as in the [Adafruit_ILI9341](https://github.com/adafruit/Adafruit_ILI9341) library, written by Limor "ladyada" Fried for Adafruit Industries | BSD, according to the header of the library file kept in `lcd.c` |
| Code fragments (fast 1/x, splitting the work between two cores) from [Quake-ESP32S3](https://github.com/recrof/Quake-ESP32S3) (recrof, Nicola Wrachien). Speed-up ideas from [MG24Quake](https://github.com/next-hack/MG24Quake) (Nicola Wrachien, next-hack) | GPL version 2 or later according to the file headers. The MG24Quake page on GitHub states GPL-3.0 |

- [ESP-IDF](https://github.com/espressif/esp-idf) by Espressif is mostly under Apache 2.0. It is not part of this project, PlatformIO downloads it.
- The PAK files are not covered by the GPL. Do not publish them together with this project.
- Quake (1996) was created by id Software. The game, its data and name belong to their owners. This project is not affiliated with or endorsed by them.

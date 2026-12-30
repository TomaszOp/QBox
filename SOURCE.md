# Quake for ESP32-S3: technical description

**English** | [Polski](SOURCE.PL.md) | What the program does and how to use it: [README.md](README.md)

Contents: [Basics](#basics) · [Changes](#en-changes) · [Modules](#en-modules) · [Tasks and memory](#en-tasks) · [Startup](#startup) · [Files](#files) · [config.h](#config-en) · [Engine switches](#en-opt) · [Web interface](#web-interface-api) · [Diagnostics](#en-diag) · [Developing the program](#developing-the-program)

## Basics

- Engine: the original WinQuake by id Software, with its software renderer.
- Framework: ESP-IDF 5.5.0 through PlatformIO (`platformio/espressif32@6.12.0`), without Arduino.
- The engine sources are in `components/winquake/src`. They are part of the project and are changed directly. Files that depend on a PC are replaced by `components/winquake/port`.
- The engine talks to the hardware only through the functions in `board.h`, which start with `board_`. Engine files never include ESP-IDF headers, because their types collide with those of Quake (`false`, `true`, `byte`). They may include only `board.h`, `config.h` and `quake_main.h`.

```
buttons, web page, console
            |
            v
  components/board  (display, sound, SD card, buttons, Wi-Fi)
            |   board.h
            v
  components/winquake/port  (sys, vid, snd, in: replacements of PC-dependent files)
            |
            v
  components/winquake/src  (WinQuake engine)
```

<a id="en-changes"></a>

## Changes compared to WinQuake

| Area | WinQuake on a PC | This port |
|---|---|---|
| Picture | DirectDraw window | The 320x200 frame is copied and sent through SPI and DMA by a separate task. With `LCD_SCALING` 1 it is scaled to `LCD_PICTURE_WIDTH` x `LCD_PICTURE_HEIGHT`. Lines at the bottom that did not change, usually the status bar, are not sent. |
| Drawing walls | One core, x86 assembly | C code on two cores: core 1 draws the even lines of a wall and core 0 the odd ones. |
| Perspective correction | Every 8 pixels | Every 32 pixels (`OPT_SPAN_SHIFT`). |
| Dynamic lights | Every wall marked by a light is lit again | Walls that the light does not reach are skipped. The picture stays the same. |
| Floating point | `double` in many places | `float`, because the FPU of the ESP32-S3 computes only `float` (`compat.h`). |
| Sound effects | Sound card with DMA, up to 128 channels | A task plays the mixer buffer through I2S and raises the rate from 11,025 to 44,100 Hz. At most 8 audible sounds are mixed at a time. |
| Music | CD | Left out (`cd_null.c`). |
| Input | Keyboard, mouse, joystick | Buttons and the web pad pretend to be keys from `default.cfg`. The stick changes the view angle directly. |
| Game directory | `id1` | `MAIN_DIR` on the card, with the subdirectories `pak`, `config` and `save`. |
| Settings | Saved when the game is closed | Also saved when the options menu is left, because the board is usually just switched off. |
| Volume | Slider in the menu | The slider is additionally scaled by `SOUND_VOLUME`. |
| Memory | Allocated by the system | Engine variables, the hunk and the surface cache are in PSRAM. The most used buffers go to internal RAM when there is space. |
| Quitting and errors | Return to the system | Quitting restarts the board. After an error the message repeats in the console every 5 seconds. |
| Network game | Available | Left out, only the local loop remains. |

How the engine is built:

- `components/winquake/CMakeLists.txt` lists the compiled files and the compiler options. The code from 1996 needs `-std=gnu89`, `-fcommon`, `-fwrapv`, `-fno-strict-aliasing`, `-fsigned-char` and others. `d_scan.c` and `d_polyse.c` are compiled with `-O3`.
- `compat.h` is included before every engine file and replaces the `double` functions with their `float` versions. It also includes `quake_opt.h`.
- `linker.lf` puts the engine variables into PSRAM and the hottest drawing code into internal RAM.

<a id="en-modules"></a>

## Logical modules

| Module | Files | What it does |
|---|---|---|
| Startup | `main.c`, `board.c` | Starts the hardware in the right order and then the engine task. |
| Engine interface | `board.h`, `sys_esp32.c` | Files, time, errors, console and the main loop. |
| Display | `vid_esp32.c`, `lcd.c` | Frame, palette, scaling, rotation, sending the picture to the display. |
| Drawing on two cores | `parallel.c`, `d_scan.c`, `d_edge.c` | Splitting walls between the cores. |
| Sound | `snd_esp32.c`, `audio_i2s.c`, `es8311.c` | Ring buffer of the mixer, output to the DAC, amplifier or codec. |
| SD card | `sdcard.c`, `sys_esp32.c` | Mounting the card (SDMMC or SPI) and reading whole sectors through a 16 KB buffer. |
| Input | `buttons.c`, `webpad.c`, `in_esp32.c` | Buttons and web pad turned into keys of the game. |
| Wi-Fi | `wifi.c` | Home network, own network, settings saved in NVS. |
| Web server | `webpad.c`, `web/index.html`, `language.c`, `lang` | Page with the pad and Wi-Fi settings, page languages. |
| Battery power | `power.c` | Keeps the Waveshare board on and switches it off after a long press of PWR. |
| Diagnostics | `diag.c`, `sys_esp32.c` | Times of the frame, core load and memory in the console. |
| Configuration | `include/config.h` | All settings of the board and the program. |
| Game engine | `components/winquake/src` | Rules of the game, levels, drawing, menu. |

<a id="en-tasks"></a>

## Tasks and memory

| Task | Core | Priority | Work |
|---|---|---|---|
| `quake` | 1 | 5 | the whole game: rules, drawing, mixing sound |
| `audio` | 0 | 10 | sending the sound to I2S |
| `httpd` | 0 | 6 | page and pad |
| `lcd` | 0 | 5 | converting colors, scaling and sending the frame |
| `spans` | 0 | 1 | the odd lines of walls (`OPT_DUAL_CORE`) |
| Wi-Fi and network | 0 | set by ESP-IDF | radio and TCP/IP |

The `spans` task waits for work in a loop only while walls are drawn, because one job lasts only tens of microseconds. If it has not started a job in time, core 1 does the job itself. Its share of the core load in the console therefore also includes the waiting.

| Flash partition | Size | Contents |
|---|---|---|
| `nvs` | 24 KB | Wi-Fi settings |
| `phy_init` | 4 KB | radio data |
| `factory` | 4 MB | program (about 1.2 MB) |

The game data is not copied to flash. The engine reads it from the card when a level is loaded.

| Data | Place |
|---|---|
| Stack of the engine task, 320 KB | PSRAM, because WinQuake keeps large tables on the stack |
| Hunk (levels, models, sounds) | PSRAM, all that is left after 1060 KB is reserved, at most 7 MB. On the board it had 6108 KB. |
| Engine variables, surface cache, copy of the frame for the display, sound buffer | PSRAM |
| Frame, brightness table (colormap), edge, wall and span lists, z-buffer | internal RAM in this order, as long as 56 KB stays free (`INTERNAL_RESERVE` in `board.c`), otherwise PSRAM |
| Stripes for the display, buffer of the SD card | internal RAM for DMA |

With Wi-Fi on, only the frame and the colormap fit in internal RAM. The `[diag] bufory` line in the console shows where each buffer is.

## Startup

1. `app_main()` calls `board_init()` on core 0.
2. Battery power, console, buttons (if enabled) and display start. An error of the buttons or the display restarts the board.
3. The SD card is mounted. An error is shown in the console, and the engine then stops because it cannot find `gfx.wad`.
4. Wi-Fi and the web server start. The game also works without them. After a restart caused by a voltage drop, Wi-Fi stays off. Connecting to the network continues in the background.
5. The engine task starts on core 1, takes the remaining PSRAM, creates the `config` and `save` directories if they are missing, adds the PAK files and runs `quake.rc`: `default.cfg`, `config.cfg`, `autoexec.cfg` and the demos.
6. Sound starts together with the engine. The game also works when it fails.

## Files

### Main directory

| File | Contents |
|---|---|
| `README.md`, `README.PL.md` | Functional description in English and in Polish: wiring, controls, upload. |
| `SOURCE.md`, `SOURCE.PL.md` | This description in English and in Polish. |
| `docs` | Pictures of the web page for the README files. |
| `platformio.ini` | PlatformIO settings: board, framework, flash size, monitor. |
| `partitions.csv` | Layout of the flash memory. |
| `sdkconfig.defaults` | ESP-IDF settings: PSRAM, cache, Wi-Fi buffers. |
| `refresh_sdkconfig.py` | Creates the ESP-IDF configuration again after a change of `sdkconfig.defaults`. |
| `CMakeLists.txt` | Main build file of the ESP-IDF project. |
| `LICENSE` | GNU GPL version 2. |
| `sdcard/QBox` | Files to copy to the SD card, with a description in `readme.txt`. |
| `include/config.h` | Settings, described [below](#config-en). |
| `include/version.h` | Name of the game and program version, shown on the web page. |
| `main/main.c` | Start of the hardware and of the engine task. |

### `components/board`: hardware

| File | Contents |
|---|---|
| `include/board.h` | Boundary between the engine and ESP-IDF. |
| `board_priv.h` | Functions used only inside this component. |
| `board.c` | Hardware startup, console, memory allocation. |
| `lcd.c` | Display (ILI9341 or ST7789): a task that converts frames and sends them through DMA. |
| `parallel.c` | Drawing walls on two cores. |
| `audio_i2s.c` | Task that sends the sound to I2S. |
| `es8311.c`, `es8311.h` | Configuration of the ES8311 codec, only for boards that have it. |
| `sdcard.c` | Mounting of the SD card. |
| `buttons.c` | Reading of physical buttons with contact debouncing. |
| `power.c` | Battery power of the Waveshare board. |
| `diag.c` | Core load, free memory and Wi-Fi status for the console. |
| `net/wifi.c`, `net/wifi.h` | Wi-Fi control: connecting, own network and settings in NVS. |
| `net/webpad.c`, `net/webpad.h` | Web server with the virtual pad and Wi-Fi settings. |
| `net/language.c`, `net/language.h` | Texts in the language selected in config.h. |
| `net/web/index.html` | The whole web page: HTML, styles and scripts. It is embedded in the program. |
| `net/lang/PL.h`, `EN.h`, `ES.h`, `CS.h`, `FR.h`, `DE.h`, `RU.h` | Texts of the web page, one file per language. |

### `components/winquake`: engine

| File | Contents |
|---|---|
| `src` | WinQuake sources with the changes described above. |
| `include/quake_main.h` | The function that starts the engine. |
| `port/sys_esp32.c` | Files, time, errors, console, main loop and the `[diag]` lines. Replaces `sys_win.c`. |
| `port/vid_esp32.c` | Picture buffers and palette. Replaces `vid_win.c`. |
| `port/snd_esp32.c` | Sound buffer for the original mixer. Replaces `snd_win.c`. |
| `port/in_esp32.c` | Buttons and the stick as input of the game. Replaces `in_win.c`. |
| `port/compat.h` | Included before every engine file, `float` versions of the mathematical functions. |
| `port/quake_opt.h` | [Switches of the optimizations](#en-opt). |
| `linker.lf` | Placement of the engine in memory. |
| `CMakeLists.txt` | List of the compiled files and compiler options. |

<a id="config-en"></a>

## Description of config.h

The file is [`include/config.h`](include/config.h). After a change, build and upload the program again. The "Default" column shows the values from the time when this description was written.

Do not use these GPIOs on an N16R8 module: 26-32 (flash), 33-37 (octal PSRAM), 19 and 20 (USB), 43 and 44 (serial port). The chip reads pins 0, 3, 45 and 46 at startup, so use them with care.

#### Board

| Field | Default | Meaning |
|---|---|---|
| `BOARD` | `ESP32S3N16R8` | Board model: `ESP32S3N16R8` (separate modules) or `ESP32S3_TOUCH_LCD_1_54` (Waveshare ESP32-S3-Touch-LCD-1.54). |

The Waveshare board has its own blocks for the display (ST7789 240x240, picture scaled to 240x180, `LCD_ROTATE_90`), SD card (SDMMC with four data lines, 20 MHz), sound (ES8311 codec) and buttons: LEFT (BOOT, GPIO 0), FIRE (PLUS, GPIO 4) and MENU (PWR, GPIO 5). Only this board has the fields `POWER_PIN_HOLD` (2, must stay high on battery power), `POWER_PIN_BUTTON` (5) and `POWER_OFF_MS` (3000, how long to hold PWR to switch the board off). The tables below describe the `ESP32S3N16R8` board.

#### Buttons

| Field | Default | Meaning |
|---|---|---|
| `BUTTONS_ENABLED` | `true` | true = buttons connected to the pins below; false = no buttons, these pins stay free. |
| `BTN_PIN_UP` | `1` | Forward; in the menu: up. |
| `BTN_PIN_DOWN` | `2` | Backward; in the menu: down. |
| `BTN_PIN_LEFT` | `42` | Turn left. |
| `BTN_PIN_RIGHT` | `41` | Turn right. |
| `BTN_PIN_FIRE` | `40` | Fire; in the menu: select. |
| `BTN_PIN_USE` | `39` | Scores; in the menu: back. |
| `BTN_PIN_JUMP` | `47` | Jump, together with STRAFE: swim down; in the menu: "yes". |
| `BTN_PIN_STRAFE` | `8` | While held, left/right step sideways. |
| `BTN_PIN_WEAPON` | `18` | Next weapon. |
| `BTN_PIN_STRAFE_R` | `17` | Step right. |
| `BTN_PIN_STRAFE_L` | `16` | Step left. |
| `BTN_PIN_MENU` | `15` | Menu. |

#### Wi-Fi and web pad

| Field | Default | Meaning |
|---|---|---|
| `WIFI_ENABLED` | `true` | true = Wi-Fi and the web pad; false = no Wi-Fi, more free memory. Values saved on the page (WIFI tab) take precedence until you change one of the network parameters below. |
| `WIFI_SSID` | `""` | Name of your home network, 2.4 GHz only. Empty = the ESP32 creates its own network. It also does so when it cannot connect within 15 seconds. |
| `WIFI_PASSWORD` | `""` | Home network password, 8-63 characters. Empty = open network. |
| `WIFI_DEVICE_NAME` | `"QBox"` | Device name shown in the router, 1-32 characters. |
| `WIFI_OWN_SSID` | `WIFI_DEVICE_NAME` | Name (SSID) of the ESP32's own network, 1-32 characters. |
| `WIFI_OWN_PASSWORD` | `""` | Password of the ESP32's own network, 8-63 characters. Empty = open network. |
| `WIFI_COUNTRY` | `"PL"` | Country code, selects the allowed radio channels (1-13 in Poland). |
| `WEB_LANGUAGE` | `EN` | Language of the page, without quotes: PL, EN, ES, CS, FR, DE or RU. |
| `WEB_PAD_ANALOG` | `true` | `true` = analog stick on the page; `false` = every tilt turns at the same speed. |

#### Display (SPI2)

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
| `LCD_SPI_HZ` | `(40 * 1000 * 1000)` | SPI clock frequency in Hz. At 40 MHz sending a full 320x200 frame takes about 26 ms, which limits scenes that change the whole picture to about 38 frames per second. |
| `LCD_ROTATION` | `LCD_ROTATE_180` | Picture rotation, clockwise. On a 320x240 display the rotations 90 and 270 need `LCD_SCALING` 1 and a picture of for example 240x180. |
| `LCD_SCALING` | `0` | 1 = the picture is scaled to the size below; 0 = no scaling, the scaling code is not compiled. |
| `LCD_PICTURE_WIDTH`, `LCD_PICTURE_HEIGHT` | `320`, `240` | Size of the picture on the display. Used only when `LCD_SCALING` is 1. |
| `LCD_GAP_X`, `LCD_GAP_Y` | `0` | Offset of the picture in the memory of the display, for `LCD_ROTATE_0`. Used only when `LCD_SCALING` is 1. |
| `QUAKE_HEIGHT` | `200` | Height of the game picture: 200 (faster) or 240. Common to both boards. |

Each display type has its own block with the settings below. Only the block selected in `LCD_DRIVER` is used.

| Field | ILI9341 | ST7789 | Meaning |
|---|---|---|---|
| `LCD_WIDTH`, `LCD_HEIGHT` | `320`, `240` | `320`, `240` | Display size in landscape. |
| `LCD_SWAP_XY` | `true` | `true` | true = landscape. |
| `LCD_MIRROR_X` | `false` | `true` | Mirror the picture left to right. |
| `LCD_MIRROR_Y` | `false` | `false` | Mirror the picture top to bottom. |
| `LCD_COLOR_BGR` | `true` | `false` | Color order. Change it if red and blue are swapped. |
| `LCD_INVERT_COLORS` | `false` | `true` | Change it if the picture looks like a negative. |

#### SD card (SDMMC or SPI3)

| Field | Default | Meaning |
|---|---|---|
| `SD_USE_SDMMC` | `1` | 1 = SDMMC with one data line on the same four wires, faster, needs pull-ups of about 10k on CMD and D0; 0 = SPI. |
| `SD_PIN_SCLK` | `7` | Clock (SDMMC: CLK). |
| `SD_PIN_MOSI` | `38` | Data to the card (SDMMC: CMD). |
| `SD_PIN_MISO` | `13` | Data from the card (SDMMC: D0). |
| `SD_PIN_CS` | `3` | Card select (SDMMC: D3). |
| `SD_SPI_KHZ` | `40000` | Clock frequency in kHz, in both modes. If the card has read errors, lower it, for example to 10000. |
| `MAIN_DIR` | `"QBox"` | Directory on the card with all files of the program. 1-32 characters: letters a-z and A-Z, digits, `_` and `-`. |

The names of the subdirectories `save` and `config` are `SAVE_DIR` and `CONFIG_DIR` in `quakedef.h`. The name `pak` is in `common.c`.

#### Sound (I2S)

| Field | Default | Meaning |
|---|---|---|
| `SOUND_DRIVER` | `SOUND_MAX98357` | Sound chip: `SOUND_MAX98357` (also for the PCM5102A) or `SOUND_ES8311`. The ES8311 also needs `I2S_PIN_MCLK`, `I2C_PIN_SDA`, `I2C_PIN_SCL` and `SOUND_PIN_AMP` (amplifier switch). |
| `I2S_PIN_BCLK` | `5` | Bit clock (BCLK). |
| `I2S_PIN_LRC` | `6` | Left/right channel clock (LRC). |
| `I2S_PIN_DIN` | `4` | Audio data to the amplifier (DIN). |
| `I2S_PIN_MCLK` | `-1` | Main clock, needed only by some DACs. |
| `AUDIO_MIX_RATE` | `11025` | Sampling rate of the mixer: 11025 or 22050. |
| `AUDIO_OUT_RATE` | `44100` | Sampling rate of I2S, a multiple of `AUDIO_MIX_RATE`. |
| `SOUND_VOLUME` | `30` | Overall volume, 0-100. At 30 the highest position of the slider gives 30% of full power, and one step 3%. |

#### Diagnostics

| Field | Default | Meaning |
|---|---|---|
| `LOG_UART` | `true` | true = console on the UART connector (UART0, 115200 baud). |
| `LOG_USB` | `true` | true = console on the built-in USB. The first few lines after the start always go to both connectors. |
| `LOG_MEMORY` | `true` | true = print the state of the memory. |
| `LOG_CPU` | `true` | true = print the frame rate, times of the frame and the load of both cores. |
| `LOG_PERIOD_S` | `5` | How often to print them, in seconds. |

<a id="en-opt"></a>

## Engine switches

The file `components/winquake/port/quake_opt.h`. `OPT_ALL 0` turns all of them off, for comparisons with the original.

| Switch | Default | Original | Meaning |
|---|---|---|---|
| `OPT_SPAN_SHIFT` | 5 | 3 | Perspective correction every 2^n pixels. Set 4 if textures ripple too much. |
| `OPT_MAX_SOUNDS` | 8 | no limit | Largest number of sounds mixed at a time. |
| `OPT_MAX_PARTICLES` | 512 | 2048 | Largest number of particles. |
| `OPT_FAST_EDGES` | 1 | 0 | Edge and wall lists outside the stack, in internal RAM if there is space. |
| `OPT_NUM_EDGES` | 1600 | 2400 | Limit of edges. When it is too low, parts of walls disappear in complex places. |
| `OPT_NUM_SURFS` | 600 | 800 | Limit of walls. |
| `OPT_FAST_COLORMAP` | 1 | 0 | Brightness table (16 KB) in internal RAM. |
| `OPT_FAST_RECIP` | 1 | 0 | 1/x computed with FPU instructions. |
| `OPT_DUAL_CORE` | 1 | 0 | Walls drawn on two cores. |

## Web interface (API)

| Address | Method | Purpose |
|---|---|---|
| `/`, `/settings`, `/wifi` | GET | the page: pad, its settings or Wi-Fi settings |
| `/ws` | WebSocket | pressed buttons as a decimal number, bit n = button n from `board.h`; when the stick is used, also the turning speed from -100 (left) to 100 (right), for example `1 -35` |
| `/api/wifi` | GET | settings and connection state as JSON, without passwords |
| `/api/wifi` | POST | new network settings |
| `/api/scan` | GET | list of networks: `ssid`, `rssi`, `open` |
| `/api/restart` | POST | restart of the device |

The page repeats the pressed buttons every 250 ms. When nothing arrives for a second, the program releases them. An empty message is answered with the build mark of the program. When the mark changes, the page reloads. Errors are returned as keys from the language files, for example `errPassShort`.

<a id="en-diag"></a>

## Diagnostics

The lines starting with `[diag]` appear every `LOG_PERIOD_S` seconds and are in Polish. Times are averages per frame, in milliseconds.

| Text | Meaning |
|---|---|
| `fps, najdluzsza klatka` | frame rate and the longest frame |
| `logika`, `w tym QuakeC` | rules of the game, and the part of it spent in QuakeC |
| `rysowanie` | drawing on core 1 |
| `czekanie na ekran` | waiting until the previous frame is sent. When it is large, the display is the limit |
| `dzwiek` (time) | mixing sound |
| `wysylanie obrazu (linii ...)` | sending the picture on core 0 and the number of lines sent. It runs in parallel, so it does not add to the time of the frame |
| `krawedzie`, `sciany`, `postacie`, `bron`, `czasteczki`, `reszta` | parts of drawing: edges, walls, characters, weapon, particles, the rest |
| `w tym sciany dzielone` | walls split between the cores: work of core 1, of core 0 and waiting for core 0 |
| `dzwiek: suwak ..., najglosniej` | volume slider, `SOUND_VOLUME` and the loudest sample |
| `rdzen 0`, `rdzen 1` | core load. On core 0: display, sound, walls and network |
| `wolne KB` | free internal RAM and PSRAM: now, the lowest since the start and the largest block |
| `bufory` | where each buffer is, `wewn.` = internal RAM |
| `pamiec gry KB` | size of the hunk, used part and the part left for the cache of models and sounds |
| `Wi-Fi` | state of the network, address and signal |

## Developing the program

- **New page language:** copy `components/board/net/lang/PL.h`, for example as `IT.h`, translate the texts on the right and set `WEB_LANGUAGE` to `IT`. Do not change the keys.
- **New source file:** add it to the `CMakeLists.txt` of its component. PlatformIO does not notice this change by itself, so run `pio run -t fullclean` before building.
- **Change in the engine:** change `components/winquake/src` directly. Use only `board.h` to reach the hardware. In every changed file, write what was changed and when after the license header, because the GPL requires it.
- **New button:** the order in `board.h` must match the `data-b` numbers in `index.html`. The keys are in the table in `in_esp32.c`.
- **ESP-IDF settings:** change `sdkconfig.defaults`, not `sdkconfig.quake`, which is created automatically.
- **Version:** `PROGRAM_VERSION` in `include/version.h`.
- **Measuring speed:** type `timedemo demo1` in the console. Change one thing at a time.
- **Build:** `pio run`. **Upload and monitor:** `pio run -t upload -t monitor`.

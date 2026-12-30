/**
 * @file config.h
 * @brief EN: All settings of the board and the program.
 *        PL: Wszystkie ustawienia płytki i programu.
 *
 * EN: Change the GPIO numbers to yours. Do not use these GPIOs on the N16R8 module:
 *     - 26-32: flash
 *     - 33-37: octal PSRAM
 *     - 19, 20: USB
 *     - 43, 44: serial port (UART0)
 *     - 0, 3, 45, 46: strapping pins, read by the chip at startup
 *     GPIO 38 or 48 may be used by the RGB LED on the board.
 *     The engine switches are separate, in components/winquake/port/quake_opt.h.
 * PL: Zmień numery GPIO na swoje. Tych GPIO nie używaj na module N16R8:
 *     - 26-32: flash
 *     - 33-37: oktalny PSRAM
 *     - 19, 20: USB
 *     - 43, 44: port szeregowy (UART0)
 *     - 0, 3, 45, 46: piny startowe (strapping), czytane przez układ przy starcie
 *     GPIO 38 lub 48 bywa zajęte przez diodę RGB na płytce.
 *     Przełączniki silnika są osobno, w components/winquake/port/quake_opt.h.
 */

#pragma once

// ---------- Board / Płytka ----------

// EN: Board models for BOARD.
// PL: Modele płytek dla BOARD.
/** EN: ESP32-S3 N16R8 with separate modules.
 *  PL: ESP32-S3 N16R8 z osobnymi modułami. */
#define ESP32S3N16R8                1
/** EN: Waveshare ESP32-S3-Touch-LCD-1.54.
 *  PL: Waveshare ESP32-S3-Touch-LCD-1.54. */
#define ESP32S3_TOUCH_LCD_1_54      2

/** EN: Board model: ESP32S3N16R8 or ESP32S3_TOUCH_LCD_1_54. Build the program again after a change.
 *      Below, the pins, display, card, sound and buttons have separate blocks for each board.
 *  PL: Model płytki: ESP32S3N16R8 albo ESP32S3_TOUCH_LCD_1_54. Po zmianie skompiluj program od nowa.
 *      Piny, ekran, karta, dźwięk i przyciski mają niżej osobne bloki dla każdej płytki. */
#define BOARD                       ESP32S3N16R8

#if BOARD != ESP32S3N16R8 && BOARD != ESP32S3_TOUCH_LCD_1_54
#error "Nieznana BOARD"
#endif

// ---------- Controls / Sterowanie ----------

// EN: Both ways can work at the same time.
// PL: Oba sposoby mogą działać naraz.

/** EN: true = physical buttons connected to the BTN_PIN_... pins; false = no buttons, these pins stay
 *      free.
 *  PL: true = fizyczne przyciski podłączone do pinów BTN_PIN_...; false = bez przycisków, te piny zostają
 *      wolne. */
#define BUTTONS_ENABLED     true

/** EN: true = Wi-Fi and the page with the virtual pad; false = no Wi-Fi, more free memory. The monitor
 *      shows the address of the page.
 *  PL: true = Wi-Fi i strona z wirtualnym padem; false = bez Wi-Fi, więcej wolnej pamięci. Adres strony
 *      wypisuje monitor. */
#define WIFI_ENABLED        true

// ---------- Buttons / Przyciski ----------

// EN: Each button connects a GPIO to GND, resistors are not needed. -1 = no button. STRAFE and JUMP
//     together = swimming down.
// PL: Każdy przycisk łączy GPIO z GND, rezystory nie są potrzebne. -1 = nie ma przycisku. STRAFE i JUMP
//     razem = pływanie w dół.

#if BOARD == ESP32S3_TOUCH_LCD_1_54
// EN: Built-in buttons: BOOT = GPIO 0, PLUS = GPIO 4, PWR = GPIO 5. Use only these numbers or -1, because
//     the display, card and sound take the other pins. BOOT held at startup turns on the upload mode. The
//     meaning of each button is described in the block of the other board.
// PL: Wbudowane przyciski: BOOT = GPIO 0, PLUS = GPIO 4, PWR = GPIO 5. Używaj tylko tych numerów albo -1,
//     bo inne piny zajmują ekran, karta i dźwięk. BOOT trzymany przy starcie włącza tryb wgrywania
//     programu. Znaczenie przycisków opisuje blok drugiej płytki.
#define BTN_PIN_UP          -1
#define BTN_PIN_DOWN        -1
#define BTN_PIN_LEFT        0       // BOOT
#define BTN_PIN_RIGHT       -1
#define BTN_PIN_FIRE        4       // PLUS
#define BTN_PIN_USE         -1
#define BTN_PIN_JUMP        -1
#define BTN_PIN_STRAFE      -1
#define BTN_PIN_WEAPON      -1
#define BTN_PIN_STRAFE_R    -1
#define BTN_PIN_STRAFE_L    -1
#define BTN_PIN_MENU        5       // PWR

/** EN: Battery power: the program has to keep POWER_PIN_HOLD high, otherwise the board goes off when PWR
 *      is released.
 *  PL: Zasilanie z baterii: program musi trzymać POWER_PIN_HOLD w stanie wysokim, inaczej płytka zgaśnie
 *      po puszczeniu PWR. */
#define POWER_PIN_HOLD      2
/** EN: Pin of the PWR button.
 *  PL: Pin przycisku PWR. */
#define POWER_PIN_BUTTON    5
/** EN: Holding PWR for this many milliseconds turns the board off (on a USB cable it keeps running).
 *  PL: Przytrzymanie PWR przez tyle milisekund wyłącza płytkę (na kablu USB działa dalej). */
#define POWER_OFF_MS        3000
#else
/** EN: Forward, in the menu: up.
 *  PL: Naprzód, w menu: w górę. */
#define BTN_PIN_UP          1
/** EN: Backward, in the menu: down.
 *  PL: Do tyłu, w menu: w dół. */
#define BTN_PIN_DOWN        2
/** EN: Turn left.
 *  PL: Obrót w lewo. */
#define BTN_PIN_LEFT        42
/** EN: Turn right.
 *  PL: Obrót w prawo. */
#define BTN_PIN_RIGHT       41
/** EN: Fire, in the menu: select.
 *  PL: Strzał, w menu: wybór. */
#define BTN_PIN_FIRE        40
/** EN: Score table, in the menu: back.
 *  PL: Tabela wyników, w menu: cofnij. */
#define BTN_PIN_USE         39
/** EN: Jump, in the menu: the answer "y" (yes).
 *  PL: Skok, w menu: odpowiedź "y" (tak). */
#define BTN_PIN_JUMP        47
/** EN: Held: left/right are side steps.
 *  PL: Trzymany: lewo/prawo to krok w bok. */
#define BTN_PIN_STRAFE      8
/** EN: Next weapon.
 *  PL: Następna broń. */
#define BTN_PIN_WEAPON      18
/** EN: Step right.
 *  PL: Krok w prawo. */
#define BTN_PIN_STRAFE_R    17
/** EN: Step left.
 *  PL: Krok w lewo. */
#define BTN_PIN_STRAFE_L    16
/** EN: Menu.
 *  PL: Menu. */
#define BTN_PIN_MENU        15
#endif

// ---------- Wi-Fi and the web page with the virtual pad / Wi-Fi i strona z wirtualnym padem ----------

// EN: The network can also be set on the page (the WIFI tab). The values saved there go first until you
//     change one of the network settings in this file: then this file applies again.
// PL: Sieć można też ustawić na stronie (zakładka WIFI). Zapisane tam wartości mają pierwszeństwo, dopóki
//     nie zmienisz któregoś z parametrów sieci w tym pliku: wtedy znów obowiązuje ten plik.

/** EN: Name of your home network, only 2.4 GHz. Empty = the ESP32 creates its own network. Its own
 *      network also starts when it cannot connect within 15 seconds.
 *  PL: Nazwa Twojej sieci domowej, tylko 2,4 GHz. Pusta = ESP32 tworzy własną sieć. Własna sieć powstaje
 *      też wtedy, gdy nie uda się połączyć przez 15 sekund. */
#define WIFI_SSID           ""

/** EN: Home network password, 8-63 characters. Empty = open network.
 *  PL: Hasło sieci domowej, 8-63 znaki. Puste = sieć otwarta. */
#define WIFI_PASSWORD       ""

/** EN: Device name shown in the router, 1-32 characters. Characters other than the letters a-z and A-Z
 *      and digits become hyphens.
 *  PL: Nazwa urządzenia widoczna w routerze, 1-32 znaki. Znaki inne niż litery a-z i A-Z oraz cyfry są
 *      zamieniane na myślniki. */
#define WIFI_DEVICE_NAME    "QBox"

/** EN: Name (SSID) of the ESP32's own network, 1-32 characters.
 *  PL: Nazwa (SSID) własnej sieci ESP32, 1-32 znaki. */
#define WIFI_OWN_SSID       WIFI_DEVICE_NAME

/** EN: Password of the ESP32's own network, 8-63 characters. Empty = open network.
 *  PL: Hasło własnej sieci ESP32, 8-63 znaki. Puste = sieć otwarta. */
#define WIFI_OWN_PASSWORD   ""

/** EN: Country code, it decides which radio channels are allowed (1-13 in Poland).
 *  PL: Kod kraju, decyduje o dozwolonych kanałach radia (w Polsce 1-13). */
#define WIFI_COUNTRY        "PL"

/** EN: Language of the page, without quotes: PL, EN, ES, CS, FR, DE or RU. Each language is one file in
 *      components/board/net/lang.
 *  PL: Język strony, bez cudzysłowu: PL, EN, ES, CS, FR, DE albo RU. Każdy język to jeden plik w
 *      components/board/net/lang. */
#define WEB_LANGUAGE        EN

/** EN: Stick of the pad on the page: true = analog, a slight tilt turns slowly and a full one fast; false
 *      = every tilt turns at the same speed.
 *  PL: Gałka pada na stronie: true = analogowa, lekkie wychylenie obraca powoli, a pełne szybko; false =
 *      każde wychylenie obraca tak samo szybko. */
#define WEB_PAD_ANALOG      true

// ---------- Display (SPI2) / Ekran (SPI2) ----------

// EN: Display types for LCD_DRIVER.
// PL: Typy ekranu dla LCD_DRIVER.
/** EN: ILI9341, 320x240.
 *  PL: ILI9341, 320x240. */
#define LCD_ILI9341         1
/** EN: ST7789, 320x240 or other, for example 240x240.
 *  PL: ST7789, 320x240 albo inny, np. 240x240. */
#define LCD_ST7789          2

// EN: Picture rotation for LCD_ROTATION, clockwise.
// PL: Obrót obrazu dla LCD_ROTATION, w prawo.
/** EN: Normal position.
 *  PL: Normalne położenie. */
#define LCD_ROTATE_0        0
/** EN: Quarter turn to the right.
 *  PL: Ćwierć obrotu w prawo. */
#define LCD_ROTATE_90       90
/** EN: Upside down.
 *  PL: Do góry nogami. */
#define LCD_ROTATE_180      180
/** EN: Quarter turn to the left.
 *  PL: Ćwierć obrotu w lewo. */
#define LCD_ROTATE_270      270

#if BOARD == ESP32S3N16R8

/** EN: Display type: LCD_ILI9341 or LCD_ST7789. Build the program again after a change.
 *  PL: Typ ekranu: LCD_ILI9341 albo LCD_ST7789. Po zmianie skompiluj program od nowa. */
#define LCD_DRIVER          LCD_ILI9341

/** EN: SPI clock.
 *  PL: Zegar SPI. */
#define LCD_PIN_SCLK        12
/** EN: SPI data to the display.
 *  PL: Dane SPI do ekranu. */
#define LCD_PIN_MOSI        11
/** EN: Chip select of the display.
 *  PL: Wybór układu ekranu. */
#define LCD_PIN_CS          10
/** EN: Selects data or command.
 *  PL: Wybór: dane albo polecenie. */
#define LCD_PIN_DC          9
/** EN: Display reset, -1 if RST is connected permanently.
 *  PL: Reset ekranu, -1, jeśli RST jest podłączony na stałe. */
#define LCD_PIN_RST         14
/** EN: Backlight, -1 if it is connected to 3V3.
 *  PL: Podświetlenie, -1, jeśli jest podłączone do 3V3. */
#define LCD_PIN_BL          21
/** EN: Level that turns the backlight on.
 *  PL: Stan, który włącza podświetlenie. */
#define LCD_BL_ON_LEVEL     1

/** EN: SPI clock frequency in Hz. 40 MHz is safe. With short wires many modules work at 80 MHz, which
 *      halves the time of sending a frame.
 *  PL: Częstotliwość zegara SPI w Hz. 40 MHz jest bezpieczne. Przy krótkich przewodach wiele modułów
 *      działa na 80 MHz, co skraca wysyłanie klatki o połowę. */
#define LCD_SPI_HZ          (40 * 1000 * 1000)

/** EN: Picture rotation: LCD_ROTATE_0, LCD_ROTATE_90, LCD_ROTATE_180 or LCD_ROTATE_270. On a 320x240
 *      display a rotation by 90 and 270 gives a vertical screen 240 pixels wide. It needs LCD_SCALING 1
 *      and a narrower picture, for example 240x180.
 *  PL: Obrót obrazu: LCD_ROTATE_0, LCD_ROTATE_90, LCD_ROTATE_180 albo LCD_ROTATE_270. Na ekranie 320x240
 *      obrót o 90 i 270 daje ekran pionowy o szerokości 240 pikseli. Wymaga LCD_SCALING 1 i węższego
 *      obrazu, np. 240x180. */
#define LCD_ROTATION        LCD_ROTATE_180

/** EN: 1 = the picture is scaled to LCD_PICTURE_WIDTH x LCD_PICTURE_HEIGHT and lies in the middle of the
 *      display; 0 = no scaling. Set 0 for a horizontal 320x240 display and 1 for any other size.
 *  PL: 1 = obraz jest skalowany do LCD_PICTURE_WIDTH x LCD_PICTURE_HEIGHT i leży na środku ekranu; 0 =
 *      bez skalowania. Ustaw 0 dla ekranu 320x240 w poziomie, a 1 dla każdego innego rozmiaru. */
#define LCD_SCALING         0

/** EN: Size of the picture on the display in pixels, used only with LCD_SCALING 1. The original
 *      proportions are 4:3.
 *  PL: Rozmiar obrazu na ekranie w pikselach, działa tylko przy LCD_SCALING 1. Oryginalne proporcje to
 *      4:3. */
#define LCD_PICTURE_WIDTH   320
#define LCD_PICTURE_HEIGHT  240

/** EN: Offset of the picture in the display memory, in pixels. Some small modules need it, for example
 *      240x280. Give the value for LCD_ROTATE_0, the program converts it for other rotations. Only with
 *      LCD_SCALING 1.
 *  PL: Przesunięcie obrazu w pamięci ekranu, w pikselach. Potrzebują go niektóre małe moduły, np.
 *      240x280. Podaj wartość dla LCD_ROTATE_0, program przelicza ją dla innych obrotów. Tylko przy
 *      LCD_SCALING 1. */
#define LCD_GAP_X           0
#define LCD_GAP_Y           0

// EN: Only the block of the display selected in LCD_DRIVER is used. If the picture is wrong, change the
//     values in that block, because modules differ from each other.
// PL: Działa tylko blok ekranu wybranego w LCD_DRIVER. Jeśli obraz jest zły, zmień wartości w tym bloku,
//     bo moduły różnią się między sobą.

#if LCD_DRIVER == LCD_ILI9341

/** EN: Display size in pixels, horizontally. Other than 320x240 needs LCD_SCALING 1.
 *  PL: Rozmiar ekranu w pikselach, w poziomie. Inny niż 320x240 wymaga LCD_SCALING 1. */
#define LCD_WIDTH           320
#define LCD_HEIGHT          240

/** EN: true = horizontal.
 *  PL: true = poziomo. */
#define LCD_SWAP_XY         true

/** EN: Mirrors the picture left to right. If it mirrors top to bottom, use LCD_MIRROR_Y.
 *  PL: Odbicie obrazu lewo-prawo. Jeśli odbija góra-dół, użyj LCD_MIRROR_Y. */
#define LCD_MIRROR_X        false

/** EN: Mirrors the picture top to bottom.
 *  PL: Odbicie obrazu góra-dół. */
#define LCD_MIRROR_Y        false

/** EN: Order of colours. Change it if red and blue are swapped.
 *  PL: Kolejność kolorów. Zmień, jeśli czerwony i niebieski są zamienione. */
#define LCD_COLOR_BGR       true

/** EN: Change it if the picture is a negative.
 *  PL: Zmień, jeśli obraz jest negatywem. */
#define LCD_INVERT_COLORS   false

#elif LCD_DRIVER == LCD_ST7789

// EN: The same settings as above, with values for a typical 240x320 IPS module.
// PL: Te same ustawienia co wyżej, z wartościami dla typowego modułu IPS 240x320.
#define LCD_WIDTH           320
#define LCD_HEIGHT          240
#define LCD_SWAP_XY         true
#define LCD_MIRROR_X        true
#define LCD_MIRROR_Y        false
#define LCD_COLOR_BGR       false
#define LCD_INVERT_COLORS   true

#else
#error "Nieznany LCD_DRIVER"
#endif

#elif BOARD == ESP32S3_TOUCH_LCD_1_54

// EN: Built-in ST7789 IPS display, 240x240. The settings mean the same as above. The pins are fixed on
//     the board, so do not change them.
// PL: Wbudowany ekran IPS ST7789, 240x240. Ustawienia znaczą to samo co wyżej. Piny są stałe na płytce,
//     więc ich nie zmieniaj.
#define LCD_DRIVER          LCD_ST7789
#define LCD_PIN_SCLK        38
#define LCD_PIN_MOSI        39
#define LCD_PIN_CS          21
#define LCD_PIN_DC          45
#define LCD_PIN_RST         40
#define LCD_PIN_BL          46
#define LCD_BL_ON_LEVEL     1
#define LCD_SPI_HZ          (40 * 1000 * 1000)
/** EN: LCD_ROTATE_0, _90, _180 or _270: each one works on this display.
 *  PL: LCD_ROTATE_0, _90, _180 albo _270: każdy działa na tym ekranie. */
#define LCD_ROTATION        LCD_ROTATE_90
#define LCD_SCALING         1
#define LCD_PICTURE_WIDTH   240
#define LCD_PICTURE_HEIGHT  180
#define LCD_GAP_X           0
#define LCD_GAP_Y           0
#define LCD_WIDTH           240
#define LCD_HEIGHT          240
#define LCD_SWAP_XY         false
#define LCD_MIRROR_X        false
#define LCD_MIRROR_Y        false
#define LCD_COLOR_BGR       false
#define LCD_INVERT_COLORS   true

#endif

/** EN: Height of the game picture: 200 (faster, has black bars without scaling) or 240.
 *  PL: Wysokość obrazu gry: 200 (szybciej, bez skalowania ma czarne pasy) albo 240. */
#define QUAKE_HEIGHT        200

// ---------- SD card (SPI3 or SDMMC, separate bus) / Karta SD (SPI3 albo SDMMC, osobna magistrala) ----------

#if BOARD == ESP32S3_TOUCH_LCD_1_54
// EN: Built-in microSD slot. The pins are fixed on the board, so do not change them.
// PL: Wbudowane gniazdo microSD. Piny są stałe na płytce, więc ich nie zmieniaj.
#define SD_USE_SDMMC        1
#define SD_PIN_SCLK         16      // SD_CLK
#define SD_PIN_MOSI         15      // SD_CMD
#define SD_PIN_MISO         17      // SD_D0
/** EN: With D1 and D2 the card works on 4 data lines, as in the Waveshare examples.
 *  PL: Z D1 i D2 karta pracuje na 4 liniach danych, jak w przykładach Waveshare. */
#define SD_PIN_D1           18
#define SD_PIN_D2           13
#define SD_PIN_CS           14      // SD_D3
/** EN: Clock frequency in kHz. The Waveshare examples use this value, you can try 40000.
 *  PL: Częstotliwość zegara w kHz. Tyle mają przykłady Waveshare, można spróbować 40000. */
#define SD_SPI_KHZ          20000
#else
/** EN: 0 = SPI, 1 = 1-bit SDMMC on the same four wires (faster, but CMD and D0 must have pull-ups of
 *      about 10k to 3.3 V).
 *  PL: 0 = SPI, 1 = SDMMC 1-bit na tych samych czterech przewodach (szybciej, ale CMD i D0 muszą mieć
 *      podciągnięcie ok. 10k do 3,3 V). */
#define SD_USE_SDMMC        1

/** EN: SPI clock (SDMMC: CLK).
 *  PL: Zegar SPI (SDMMC: CLK). */
#define SD_PIN_SCLK         7
/** EN: Data to the card (SDMMC: CMD).
 *  PL: Dane do karty (SDMMC: CMD). */
#define SD_PIN_MOSI         38
/** EN: Data from the card (SDMMC: D0).
 *  PL: Dane z karty (SDMMC: D0). */
#define SD_PIN_MISO         13
/** EN: Card select (SDMMC: D3).
 *  PL: Wybór karty (SDMMC: D3). */
#define SD_PIN_CS           3

/** EN: Clock frequency in kHz. If the card has read errors, lower it, for example to 10000.
 *  PL: Częstotliwość zegara w kHz. Przy błędach odczytu karty zmniejsz ją, np. do 10000. */
#define SD_SPI_KHZ          40000
#endif

/** EN: Name of the directory on the card with all the game files, 1-32 characters: letters a-z and A-Z,
 *      digits, _ and -. After a change also rename the directory on the card. Inside are:
 *      - pak: game files pak0.pak, pak1.pak
 *      - config: autoexec.cfg and config.cfg
 *      - save: saved games
 *  PL: Nazwa katalogu na karcie ze wszystkimi plikami gry, 1-32 znaki: litery a-z i A-Z, cyfry, _ i -.
 *      Po zmianie zmień też nazwę katalogu na karcie. W środku są:
 *      - pak: pliki gry pak0.pak, pak1.pak
 *      - config: autoexec.cfg i config.cfg
 *      - save: zapisy gry */
#define MAIN_DIR            "QBox"

// ---------- Sound (I2S) / Dźwięk (I2S) ----------

// EN: Sound chips for SOUND_DRIVER.
// PL: Układy dźwięku dla SOUND_DRIVER.
/** EN: MAX98357 amplifier or PCM5102A DAC, without configuration.
 *  PL: Wzmacniacz MAX98357 albo DAC PCM5102A, bez konfiguracji. */
#define SOUND_MAX98357      1
/** EN: ES8311 codec, configured through I2C.
 *  PL: Kodek ES8311, konfigurowany przez I2C. */
#define SOUND_ES8311        2

#if BOARD == ESP32S3_TOUCH_LCD_1_54
// EN: Built-in ES8311 codec with an amplifier. The pins are fixed on the board, so do not change them.
// PL: Wbudowany kodek ES8311 ze wzmacniaczem. Piny są stałe na płytce, więc ich nie zmieniaj.
#define SOUND_DRIVER        SOUND_ES8311
/** EN: Clock of the codec.
 *  PL: Zegar kodeka. */
#define I2S_PIN_MCLK        8
#define I2S_PIN_BCLK        9
#define I2S_PIN_LRC         10
#define I2S_PIN_DIN         12
/** EN: Data and clock of I2C, used to configure the codec.
 *  PL: Dane i zegar I2C, którym konfigurowany jest kodek. */
#define I2C_PIN_SDA         42
#define I2C_PIN_SCL         41
/** EN: Amplifier switch.
 *  PL: Włącznik wzmacniacza. */
#define SOUND_PIN_AMP       7
#else
/** EN: Sound chip.
 *  PL: Układ dźwięku. */
#define SOUND_DRIVER        SOUND_MAX98357
// EN: PCM5102A: connect the SCK pin of the module to GND.
// PL: PCM5102A: pin SCK modułu połącz z GND.
/** EN: Bit clock (BCLK).
 *  PL: Zegar bitów (BCLK). */
#define I2S_PIN_BCLK        5
/** EN: Left/right channel clock (LRC).
 *  PL: Zegar kanałów lewy/prawy (LRC). */
#define I2S_PIN_LRC         6
/** EN: Sound data to the amplifier (DIN).
 *  PL: Dane dźwięku do wzmacniacza (DIN). */
#define I2S_PIN_DIN         4
/** EN: Needed only by some DACs.
 *  PL: Potrzebny tylko niektórym DAC-om. */
#define I2S_PIN_MCLK        -1
#endif

/** EN: Mixer frequency: 11025 or 22050.
 *  PL: Częstotliwość miksera: 11025 albo 22050. */
#define AUDIO_MIX_RATE      11025
/** EN: I2S frequency, a multiple of AUDIO_MIX_RATE.
 *  PL: Częstotliwość I2S, wielokrotność AUDIO_MIX_RATE. */
#define AUDIO_OUT_RATE      44100

/** EN: Overall volume, 0-100. It turns down the whole "Sound Volume" slider in the game menu: at 30 the
 *      highest position of the slider is 30% of full power and one step is 3%.
 *  PL: Ogólna głośność, 0-100. Ścisza cały suwak "Sound Volume" w menu gry: przy 30 najwyższa pozycja
 *      suwaka to 30% pełnej mocy, a jedna kreska to 3%. */
#define SOUND_VOLUME        30

// ---------- Diagnostics / Diagnostyka ----------

/** EN: true = logs and commands through the UART/COM connector (UART0, 115200 baud). This port does not
 *      disappear on reset, so the log is visible from the very beginning. Printing is slow and may
 *      briefly stutter the picture.
 *  PL: true = logi i komendy przez złącze UART/COM (UART0, 115200 bodów). Ten port nie znika przy
 *      resecie, więc widać log od samego początku. Wypisywanie jest wolne i może na chwilę przyciąć
 *      obraz. */
#define LOG_UART            true

/** EN: true = logs and commands through the built-in USB of the chip. This port disappears for a moment
 *      on reset. Turning UART or USB off works from the start of the program: the first few lines always
 *      go to both connectors.
 *  PL: true = logi i komendy przez wbudowane USB układu. Ten port znika na chwilę przy resecie.
 *      Wyłączenie UART albo USB działa od startu programu: kilka pierwszych linii idzie zawsze na oba
 *      złącza. */
#define LOG_USB             true

/** EN: true = prints the free memory from time to time.
 *  PL: true = okresowo wypisuje wolną pamięć. */
#define LOG_MEMORY          true

/** EN: true = prints fps, frame times and the load of both cores from time to time.
 *  PL: true = okresowo wypisuje fps, czasy klatki i obciążenie obu rdzeni. */
#define LOG_CPU             true

/** EN: How often to print the above, in seconds.
 *  PL: Co ile sekund wypisywać powyższe. */
#define LOG_PERIOD_S        5

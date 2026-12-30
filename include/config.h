/**
 * @file
 * @brief Wszystkie ustawienia płytki i programu.
 *
 * Zmień numery GPIO na swoje. Tych GPIO nie używaj na module N16R8:
 * - 26-32: flash
 * - 33-37: oktalny PSRAM
 * - 19, 20: USB
 * - 43, 44: port szeregowy (UART0)
 * - 0, 3, 45, 46: piny startowe (strapping), czytane przez układ przy starcie
 *
 * GPIO 38 lub 48 bywa zajęte przez diodę RGB na płytce.
 *
 * Przełączniki silnika są osobno, w components/winquake/port/quake_opt.h.
 */

#pragma once

// ---------- Płytka ----------

// Modele płytek dla BOARD.
#define ESP32S3N16R8                1   ///< ESP32-S3 N16R8 z osobnymi modułami.
#define ESP32S3_TOUCH_LCD_1_54      2   ///< Waveshare ESP32-S3-Touch-LCD-1.54.

/// Model płytki: ESP32S3N16R8 albo ESP32S3_TOUCH_LCD_1_54. Po zmianie skompiluj program od nowa.
/// Piny, ekran, karta, dźwięk i przyciski mają niżej osobne bloki dla każdej płytki.
#define BOARD                       ESP32S3N16R8

#if BOARD != ESP32S3N16R8 && BOARD != ESP32S3_TOUCH_LCD_1_54
#error "Nieznana BOARD"
#endif

// ---------- Sterowanie ----------
//
// Oba sposoby mogą działać naraz.

/// true = fizyczne przyciski podłączone do pinów BTN_PIN_...; false = bez przycisków, te piny zostają wolne.
#define BUTTONS_ENABLED     true

/// true = Wi-Fi i strona z wirtualnym padem; false = bez Wi-Fi, więcej wolnej pamięci.
/// Adres strony wypisuje monitor.
#define WIFI_ENABLED        true

// ---------- Przyciski ----------

// Każdy przycisk łączy GPIO z GND, rezystory nie są potrzebne. -1 = nie ma przycisku.
// STRAFE i JUMP razem = pływanie w dół.

#if BOARD == ESP32S3_TOUCH_LCD_1_54
// Wbudowane przyciski: BOOT = GPIO 0, PLUS = GPIO 4, PWR = GPIO 5. Używaj tylko tych numerów albo -1, bo
// inne piny zajmują ekran, karta i dźwięk. BOOT trzymany przy starcie włącza tryb wgrywania programu.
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

// Zasilanie z baterii: program musi trzymać POWER_PIN_HOLD w stanie wysokim, inaczej płytka zgaśnie po
// puszczeniu PWR. Przytrzymanie PWR przez POWER_OFF_MS wyłącza płytkę (na kablu USB działa dalej).
#define POWER_PIN_HOLD      2
#define POWER_PIN_BUTTON    5       // PWR
#define POWER_OFF_MS        3000
#else
#define BTN_PIN_UP          1       ///< Naprzód, w menu: w górę.
#define BTN_PIN_DOWN        2       ///< Do tyłu, w menu: w dół.
#define BTN_PIN_LEFT        42      ///< Obrót w lewo.
#define BTN_PIN_RIGHT       41      ///< Obrót w prawo.
#define BTN_PIN_FIRE        40      ///< Strzał, w menu: wybór.
#define BTN_PIN_USE         39      ///< Tabela wyników, w menu: cofnij.
#define BTN_PIN_JUMP        47      ///< Skok, w menu: odpowiedź "y" (tak).
#define BTN_PIN_STRAFE      8       ///< Trzymany: lewo/prawo to krok w bok.
#define BTN_PIN_WEAPON      18      ///< Następna broń.
#define BTN_PIN_STRAFE_R    17      ///< Krok w prawo.
#define BTN_PIN_STRAFE_L    16      ///< Krok w lewo.
#define BTN_PIN_MENU        15      ///< Menu.
#endif

// ---------- Wi-Fi i strona z wirtualnym padem ----------
//
// Sieć można też ustawić na stronie (zakładka WIFI). Zapisane tam wartości mają pierwszeństwo,
// dopóki nie zmienisz któregoś z parametrów sieci w tym pliku: wtedy znów obowiązuje ten plik.

/// Nazwa Twojej sieci domowej, tylko 2,4 GHz. Pusta = ESP32 tworzy własną sieć.
/// Własna sieć powstaje też wtedy, gdy nie uda się połączyć przez 15 sekund.
#define WIFI_SSID           ""

/// Hasło sieci domowej, 8-63 znaki. Puste = sieć otwarta.
#define WIFI_PASSWORD       ""

/// Nazwa urządzenia widoczna w routerze, 1-32 znaki. Znaki inne niż litery a-z i A-Z oraz cyfry są
/// zamieniane na myślniki.
#define WIFI_DEVICE_NAME    "QBox"

/// Nazwa (SSID) własnej sieci ESP32, 1-32 znaki.
#define WIFI_OWN_SSID       WIFI_DEVICE_NAME

/// Hasło własnej sieci ESP32, 8-63 znaki. Puste = sieć otwarta.
#define WIFI_OWN_PASSWORD   ""

/// Kod kraju, decyduje o dozwolonych kanałach radia (w Polsce 1-13).
#define WIFI_COUNTRY        "PL"

/// Język strony, bez cudzysłowu: PL, EN, ES, CS, FR, DE albo RU.
/// Każdy język to jeden plik w components/board/net/lang.
#define WEB_LANGUAGE        EN

/// Gałka pada na stronie: true = analogowa, lekkie wychylenie obraca powoli, a pełne szybko;
/// false = każde wychylenie obraca tak samo szybko.
#define WEB_PAD_ANALOG      true

// ---------- Ekran (SPI2) ----------

// Typy ekranu dla LCD_DRIVER.
#define LCD_ILI9341         1       ///< ILI9341, 320x240.
#define LCD_ST7789          2       ///< ST7789, 320x240 albo inny, np. 240x240.

// Obrót obrazu dla LCD_ROTATION, w prawo.
#define LCD_ROTATE_0        0       ///< Normalne położenie.
#define LCD_ROTATE_90       90      ///< Ćwierć obrotu w prawo.
#define LCD_ROTATE_180      180     ///< Do góry nogami.
#define LCD_ROTATE_270      270     ///< Ćwierć obrotu w lewo.

#if BOARD == ESP32S3N16R8

/// Typ ekranu: LCD_ILI9341 albo LCD_ST7789. Po zmianie skompiluj program od nowa.
#define LCD_DRIVER          LCD_ILI9341

#define LCD_PIN_SCLK        12      ///< Zegar SPI.
#define LCD_PIN_MOSI        11      ///< Dane SPI do ekranu.
#define LCD_PIN_CS          10      ///< Wybór układu ekranu.
#define LCD_PIN_DC          9       ///< Wybór: dane albo polecenie.
#define LCD_PIN_RST         14      ///< Reset ekranu, -1, jeśli RST jest podłączony na stałe.
#define LCD_PIN_BL          21      ///< Podświetlenie, -1, jeśli jest podłączone do 3V3.
#define LCD_BL_ON_LEVEL     1       ///< Stan, który włącza podświetlenie.

/// Częstotliwość zegara SPI w Hz. 40 MHz jest bezpieczne. Przy krótkich przewodach wiele modułów działa
/// na 80 MHz, co skraca wysyłanie klatki o połowę.
#define LCD_SPI_HZ          (40 * 1000 * 1000)

/// Obrót obrazu: LCD_ROTATE_0, LCD_ROTATE_90, LCD_ROTATE_180 albo LCD_ROTATE_270.
/// Na ekranie 320x240 obrót o 90 i 270 daje ekran pionowy o szerokości 240 pikseli. Wymaga LCD_SCALING 1
/// i węższego obrazu, np. 240x180.
#define LCD_ROTATION        LCD_ROTATE_180

/// 1 = obraz jest skalowany do LCD_PICTURE_WIDTH x LCD_PICTURE_HEIGHT i leży na środku ekranu;
/// 0 = bez skalowania. Ustaw 0 dla ekranu 320x240 w poziomie, a 1 dla każdego innego rozmiaru.
#define LCD_SCALING         0

/// Rozmiar obrazu na ekranie w pikselach, działa tylko przy LCD_SCALING 1. Oryginalne proporcje to 4:3.
#define LCD_PICTURE_WIDTH   320
#define LCD_PICTURE_HEIGHT  240

/// Przesunięcie obrazu w pamięci ekranu, w pikselach. Potrzebują go niektóre małe moduły, np. 240x280.
/// Podaj wartość dla LCD_ROTATE_0, program przelicza ją dla innych obrotów. Tylko przy LCD_SCALING 1.
#define LCD_GAP_X           0
#define LCD_GAP_Y           0

// Działa tylko blok ekranu wybranego w LCD_DRIVER. Jeśli obraz jest zły, zmień wartości w tym
// bloku, bo moduły różnią się między sobą.

#if LCD_DRIVER == LCD_ILI9341

/// Rozmiar ekranu w pikselach, w poziomie. Inny niż 320x240 wymaga LCD_SCALING 1.
#define LCD_WIDTH           320
#define LCD_HEIGHT          240

/// true = poziomo.
#define LCD_SWAP_XY         true

/// Odbicie obrazu lewo-prawo. Jeśli odbija góra-dół, użyj LCD_MIRROR_Y.
#define LCD_MIRROR_X        false

/// Odbicie obrazu góra-dół.
#define LCD_MIRROR_Y        false

/// Kolejność kolorów. Zmień, jeśli czerwony i niebieski są zamienione.
#define LCD_COLOR_BGR       true

/// Zmień, jeśli obraz jest negatywem.
#define LCD_INVERT_COLORS   false

#elif LCD_DRIVER == LCD_ST7789

// Te same ustawienia co wyżej, z wartościami dla typowego modułu IPS 240x320.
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

// Wbudowany ekran IPS ST7789, 240x240. Ustawienia znaczą to samo co wyżej. Piny są stałe na płytce,
// więc ich nie zmieniaj.
#define LCD_DRIVER          LCD_ST7789
#define LCD_PIN_SCLK        38
#define LCD_PIN_MOSI        39
#define LCD_PIN_CS          21
#define LCD_PIN_DC          45
#define LCD_PIN_RST         40
#define LCD_PIN_BL          46
#define LCD_BL_ON_LEVEL     1
#define LCD_SPI_HZ          (40 * 1000 * 1000)
#define LCD_ROTATION        LCD_ROTATE_90   // LCD_ROTATE_0, _90, _180 albo _270: każdy działa na tym ekranie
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

/// Wysokość obrazu gry: 200 (szybciej, bez skalowania ma czarne pasy) albo 240.
#define QUAKE_HEIGHT        200

// ---------- Karta SD (SPI3 albo SDMMC, osobna magistrala) ----------

#if BOARD == ESP32S3_TOUCH_LCD_1_54
// Wbudowane gniazdo microSD. Piny są stałe na płytce, więc ich nie zmieniaj.
#define SD_USE_SDMMC        1
#define SD_PIN_SCLK         16      // SD_CLK
#define SD_PIN_MOSI         15      // SD_CMD
#define SD_PIN_MISO         17      // SD_D0
#define SD_PIN_D1           18      // z D1 i D2 karta pracuje na 4 liniach danych, jak w przykładach Waveshare
#define SD_PIN_D2           13
#define SD_PIN_CS           14      // SD_D3
#define SD_SPI_KHZ          20000   // tyle mają przykłady Waveshare, można spróbować 40000
#else
/// 0 = SPI, 1 = SDMMC 1-bit na tych samych czterech przewodach (szybciej, ale CMD i D0 muszą mieć
/// podciągnięcie ok. 10k do 3,3 V).
#define SD_USE_SDMMC        1

#define SD_PIN_SCLK         7       ///< Zegar SPI (SDMMC: CLK).
#define SD_PIN_MOSI         38      ///< Dane do karty (SDMMC: CMD).
#define SD_PIN_MISO         13      ///< Dane z karty (SDMMC: D0).
#define SD_PIN_CS           3       ///< Wybór karty (SDMMC: D3).

/// Częstotliwość zegara w kHz. Przy błędach odczytu karty zmniejsz ją, np. do 10000.
#define SD_SPI_KHZ          40000
#endif

/// Nazwa katalogu na karcie ze wszystkimi plikami gry, 1-32 znaki: litery a-z i A-Z, cyfry, _ i -.
/// Po zmianie zmień też nazwę katalogu na karcie. W środku są:
/// - pak: pliki gry pak0.pak, pak1.pak
/// - config: autoexec.cfg i config.cfg
/// - save: zapisy gry
#define MAIN_DIR            "QBox"

// ---------- Dźwięk (I2S) ----------

// Układy dźwięku dla SOUND_DRIVER.
#define SOUND_MAX98357      1       ///< Wzmacniacz MAX98357 albo DAC PCM5102A, bez konfiguracji.
#define SOUND_ES8311        2       ///< Kodek ES8311, konfigurowany przez I2C.

#if BOARD == ESP32S3_TOUCH_LCD_1_54
// Wbudowany kodek ES8311 ze wzmacniaczem. Piny są stałe na płytce, więc ich nie zmieniaj.
#define SOUND_DRIVER        SOUND_ES8311
#define I2S_PIN_MCLK        8       // zegar kodeka
#define I2S_PIN_BCLK        9
#define I2S_PIN_LRC         10
#define I2S_PIN_DIN         12
#define I2C_PIN_SDA         42
#define I2C_PIN_SCL         41
#define SOUND_PIN_AMP       7       // włącznik wzmacniacza
#else
#define SOUND_DRIVER        SOUND_MAX98357  ///< Układ dźwięku.
// PCM5102A: pin SCK modułu połącz z GND.
#define I2S_PIN_BCLK        5       ///< Zegar bitów (BCLK).
#define I2S_PIN_LRC         6       ///< Zegar kanałów lewy/prawy (LRC).
#define I2S_PIN_DIN         4       ///< Dane dźwięku do wzmacniacza (DIN).
#define I2S_PIN_MCLK        -1      ///< Potrzebny tylko niektórym DAC-om.
#endif

#define AUDIO_MIX_RATE      11025   ///< Częstotliwość miksera: 11025 albo 22050.
#define AUDIO_OUT_RATE      44100   ///< Częstotliwość I2S, wielokrotność AUDIO_MIX_RATE.

/// Ogólna głośność, 0-100. Ścisza cały suwak "Sound Volume" w menu gry: przy 30 najwyższa
/// pozycja suwaka to 30% pełnej mocy, a jedna kreska to 3%.
#define SOUND_VOLUME        30

// ---------- Diagnostyka ----------

/// true = logi i komendy przez złącze UART/COM (UART0, 115200 bodów). Ten port nie znika przy resecie,
/// więc widać log od samego początku. Wypisywanie jest wolne i może na chwilę przyciąć obraz.
#define LOG_UART            true

/// true = logi i komendy przez wbudowane USB układu. Ten port znika na chwilę przy resecie.
/// Wyłączenie UART albo USB działa od startu programu: kilka pierwszych linii idzie zawsze na oba złącza.
#define LOG_USB             true

/// true = okresowo wypisuje wolną pamięć.
#define LOG_MEMORY          true

/// true = okresowo wypisuje fps, czasy klatki i obciążenie obu rdzeni.
#define LOG_CPU             true

/// Co ile sekund wypisywać powyższe.
#define LOG_PERIOD_S        5

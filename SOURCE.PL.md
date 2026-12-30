# Quake na ESP32-S3: opis techniczny

[English](SOURCE.md) | **Polski** | Co program robi i jak go używać: [README.PL.md](README.PL.md)

Spis treści: [Podstawy](#podstawy) · [Zmiany](#pl-changes) · [Moduły](#pl-modules) · [Zadania i pamięć](#pl-tasks) · [Start programu](#start-programu) · [Pliki](#pliki) · [config.h](#config-pl) · [Przełączniki silnika](#pl-opt) · [Interfejs WWW](#interfejs-www-api) · [Diagnostyka](#pl-diag) · [Rozwijanie programu](#rozwijanie-programu)

## Podstawy

- Silnik: oryginalny WinQuake firmy id Software z programowym rendererem.
- Środowisko: ESP-IDF 5.5.0 przez PlatformIO (`platformio/espressif32@6.12.0`), bez Arduino.
- Źródła silnika są w `components/winquake/src`. Są częścią projektu i zmienia się je bezpośrednio. Pliki zależne od PC zastępuje `components/winquake/port`.
- Silnik korzysta ze sprzętu tylko przez funkcje z `board.h`, które zaczynają się od `board_`. Pliki silnika nigdy nie dołączają nagłówków ESP-IDF, bo ich typy kolidują z typami Quake'a (`false`, `true`, `byte`). Mogą dołączać tylko `board.h`, `config.h` i `quake_main.h`.

```
przyciski, strona WWW, konsola
            |
            v
  components/board  (ekran, dźwięk, karta SD, przyciski, Wi-Fi)
            |   board.h
            v
  components/winquake/port  (sys, vid, snd, in: zamienniki plików zależnych od PC)
            |
            v
  components/winquake/src  (silnik WinQuake)
```

<a id="pl-changes"></a>

## Zmiany względem WinQuake

| Obszar | WinQuake na PC | Ten port |
|---|---|---|
| Obraz | okno DirectDraw | Klatka 320x200 jest kopiowana i wysyłana przez SPI i DMA w osobnym zadaniu. Przy `LCD_SCALING` 1 jest skalowana do `LCD_PICTURE_WIDTH` x `LCD_PICTURE_HEIGHT`. Linie na dole, które się nie zmieniły (zwykle pasek stanu), nie są wysyłane. |
| Rysowanie ścian | jeden rdzeń, asembler x86 | Kod C na dwóch rdzeniach: rdzeń 1 rysuje parzyste linie ściany, a rdzeń 0 nieparzyste. |
| Korekcja perspektywy | co 8 pikseli | Co 32 piksele (`OPT_SPAN_SHIFT`). |
| Światła dynamiczne | każda ściana oznaczona przez światło jest oświetlana od nowa | Ściany, do których światło nie sięga, są pomijane. Obraz się nie zmienia. |
| Liczby zmiennoprzecinkowe | w wielu miejscach `double` | `float`, bo FPU w ESP32-S3 liczy tylko `float` (`compat.h`). |
| Efekty dźwiękowe | karta dźwiękowa z DMA, do 128 kanałów | Zadanie odtwarza bufor miksera przez I2S i podnosi próbkowanie z 11 025 do 44 100 Hz. Naraz miksowanych jest najwyżej 8 słyszalnych dźwięków. |
| Muzyka | CD | Pominięta (`cd_null.c`). |
| Sterowanie | klawiatura, mysz, joystick | Przyciski i pad WWW udają klawisze z `default.cfg`. Gałka zmienia kąt patrzenia bezpośrednio. |
| Katalog gry | `id1` | `MAIN_DIR` na karcie, z podkatalogami `pak`, `config` i `save`. |
| Ustawienia | zapisywane przy zamykaniu gry | Zapisywane także przy wyjściu z menu opcji, bo płytkę zwykle po prostu się wyłącza. |
| Głośność | suwak w menu | Suwak jest dodatkowo skalowany przez `SOUND_VOLUME`. |
| Pamięć | przydziela ją system | Zmienne silnika, pamięć gry (hunk) i cache powierzchni są w PSRAM. Najczęściej używane bufory trafiają do pamięci wewnętrznej, gdy jest w niej miejsce. |
| Wyjście i błędy | powrót do systemu | Wyjście restartuje płytkę. Po błędzie komunikat powtarza się w konsoli co 5 sekund. |
| Gra sieciowa | dostępna | Pominięta, została tylko pętla lokalna. |

Jak budowany jest silnik:

- `components/winquake/CMakeLists.txt` zawiera listę kompilowanych plików i opcje kompilatora. Kod z 1996 roku wymaga między innymi `-std=gnu89`, `-fcommon`, `-fwrapv`, `-fno-strict-aliasing` i `-fsigned-char`. `d_scan.c` i `d_polyse.c` są kompilowane z `-O3`.
- `compat.h` jest dołączany przed każdym plikiem silnika i zastępuje funkcje `double` wersjami `float`. Dołącza też `quake_opt.h`.
- `linker.lf` umieszcza zmienne silnika w PSRAM, a najważniejszy kod rysowania w pamięci wewnętrznej.

<a id="pl-modules"></a>

## Moduły logiczne

| Moduł | Pliki | Co robi |
|---|---|---|
| Start | `main.c`, `board.c` | Uruchamia sprzęt we właściwej kolejności, a potem zadanie silnika. |
| Połączenie z silnikiem | `board.h`, `sys_esp32.c` | Pliki, czas, błędy, konsola i pętla główna. |
| Ekran | `vid_esp32.c`, `lcd.c` | Klatka, paleta, skalowanie, obrót, wysyłanie obrazu na ekran. |
| Rysowanie na dwóch rdzeniach | `parallel.c`, `d_scan.c`, `d_edge.c` | Podział ścian między rdzenie. |
| Dźwięk | `snd_esp32.c`, `audio_i2s.c`, `es8311.c` | Bufor kołowy miksera, wyjście na DAC, wzmacniacz albo kodek. |
| Karta SD | `sdcard.c`, `sys_esp32.c` | Montowanie karty (SDMMC lub SPI) i czytanie całych sektorów przez bufor 16 KB. |
| Sterowanie | `buttons.c`, `webpad.c`, `in_esp32.c` | Przyciski i pad WWW zamieniane na klawisze gry. |
| Wi-Fi | `wifi.c` | Sieć domowa, własna sieć, ustawienia zapisane w NVS. |
| Serwer WWW | `webpad.c`, `web/index.html`, `language.c`, `lang` | Strona z padem i ustawieniami Wi-Fi, języki strony. |
| Zasilanie z baterii | `power.c` | Podtrzymuje zasilanie płytki Waveshare i wyłącza ją po długim naciśnięciu PWR. |
| Diagnostyka | `diag.c`, `sys_esp32.c` | Czasy klatki, obciążenie rdzeni i pamięć w konsoli. |
| Konfiguracja | `include/config.h` | Wszystkie ustawienia płytki i programu. |
| Silnik gry | `components/winquake/src` | Zasady gry, poziomy, rysowanie, menu. |

<a id="pl-tasks"></a>

## Zadania i pamięć

| Zadanie | Rdzeń | Priorytet | Praca |
|---|---|---|---|
| `quake` | 1 | 5 | cała gra: zasady, rysowanie, miksowanie dźwięku |
| `audio` | 0 | 10 | wysyłanie dźwięku do I2S |
| `httpd` | 0 | 6 | strona i pad |
| `lcd` | 0 | 5 | zamiana kolorów, skalowanie i wysyłanie klatki |
| `spans` | 0 | 1 | nieparzyste linie ścian (`OPT_DUAL_CORE`) |
| Wi-Fi i sieć | 0 | ustawia ESP-IDF | radio i TCP/IP |

Zadanie `spans` czeka na pracę w pętli tylko podczas rysowania ścian, bo jedno zlecenie trwa zaledwie dziesiątki mikrosekund. Jeśli nie zdąży zacząć zlecenia, rdzeń 1 wykonuje je sam. Jego udział w obciążeniu rdzenia w konsoli obejmuje więc także czekanie.

| Partycja flash | Rozmiar | Zawartość |
|---|---|---|
| `nvs` | 24 KB | ustawienia Wi-Fi |
| `phy_init` | 4 KB | dane radia |
| `factory` | 4 MB | program (ok. 1,2 MB) |

Dane gry nie są kopiowane do flash. Silnik czyta je z karty przy wczytywaniu poziomu.

| Dane | Miejsce |
|---|---|
| Stos zadania silnika, 320 KB | PSRAM, bo WinQuake trzyma na stosie duże tablice |
| Pamięć gry, hunk (poziomy, modele, dźwięki) | PSRAM, wszystko, co zostaje po zarezerwowaniu 1060 KB, najwyżej 7 MB. Na płytce miała 6108 KB. |
| Zmienne silnika, cache powierzchni, kopia klatki dla ekranu, bufor dźwięku | PSRAM |
| Klatka, tablica jasności (colormap), listy krawędzi, ścian i odcinków, z-bufor | pamięć wewnętrzna w tej kolejności, dopóki zostaje w niej wolne 56 KB (`INTERNAL_RESERVE` w `board.c`), a potem PSRAM |
| Paski obrazu dla ekranu, bufor karty SD | pamięć wewnętrzna dla DMA |

Przy włączonym Wi-Fi w pamięci wewnętrznej mieszczą się tylko klatka i colormap. Linia `[diag] bufory` w konsoli pokazuje, gdzie jest każdy bufor.

## Start programu

1. `app_main()` wywołuje `board_init()` na rdzeniu 0.
2. Startują zasilanie z baterii, konsola, przyciski (jeśli są włączone) i ekran. Błąd przycisków albo ekranu restartuje płytkę.
3. Montowana jest karta SD. Błąd widać w konsoli, a silnik potem się zatrzymuje, bo nie znajduje `gfx.wad`.
4. Startują Wi-Fi i serwer WWW. Gra działa też bez nich. Po restarcie z powodu spadku napięcia Wi-Fi pozostaje wyłączone. Łączenie z siecią trwa dalej w tle.
5. Zadanie silnika startuje na rdzeniu 1, zajmuje pozostały PSRAM, tworzy brakujące katalogi `config` i `save`, dodaje pliki PAK i wykonuje `quake.rc`: `default.cfg`, `config.cfg`, `autoexec.cfg` i dema.
6. Dźwięk startuje razem z silnikiem. Gra działa też, gdy się to nie uda.

## Pliki

### Katalog główny

| Plik | Zawartość |
|---|---|
| `README.md`, `README.PL.md` | Opis działania po angielsku i po polsku: podłączenie, sterowanie, wgrywanie. |
| `SOURCE.md`, `SOURCE.PL.md` | Ten opis po angielsku i po polsku. |
| `docs` | Zrzuty strony WWW do plików README. |
| `platformio.ini` | Ustawienia PlatformIO: płytka, framework, rozmiar flash, monitor. |
| `partitions.csv` | Podział pamięci flash. |
| `sdkconfig.defaults` | Ustawienia ESP-IDF: PSRAM, cache, bufory Wi-Fi. |
| `refresh_sdkconfig.py` | Tworzy konfigurację ESP-IDF od nowa po zmianie `sdkconfig.defaults`. |
| `CMakeLists.txt` | Główny plik budowania projektu ESP-IDF. |
| `LICENSE` | GNU GPL w wersji 2. |
| `sdcard/QBox` | Pliki do skopiowania na kartę SD, z opisem w `readme.txt`. |
| `include/config.h` | Ustawienia, opisane [niżej](#config-pl). |
| `include/version.h` | Nazwa gry i wersja programu, widoczna na stronie WWW. |
| `main/main.c` | Start sprzętu i zadania silnika. |

### `components/board`: sprzęt

| Plik | Zawartość |
|---|---|
| `include/board.h` | Granica między silnikiem a ESP-IDF. |
| `board_priv.h` | Funkcje używane tylko wewnątrz tego komponentu. |
| `board.c` | Start sprzętu, konsola, przydział pamięci. |
| `lcd.c` | Ekran (ILI9341 lub ST7789): zadanie, które zamienia klatki i wysyła je przez DMA. |
| `parallel.c` | Rysowanie ścian na dwóch rdzeniach. |
| `audio_i2s.c` | Zadanie wysyłające dźwięk do I2S. |
| `es8311.c`, `es8311.h` | Konfiguracja kodeka ES8311, tylko dla płytek, które go mają. |
| `sdcard.c` | Montowanie karty SD. |
| `buttons.c` | Odczyt fizycznych przycisków z eliminacją drgań styków. |
| `power.c` | Zasilanie płytki Waveshare z baterii. |
| `diag.c` | Obciążenie rdzeni, wolna pamięć i stan Wi-Fi dla konsoli. |
| `net/wifi.c`, `net/wifi.h` | Obsługa Wi-Fi: łączenie, własna sieć i ustawienia w NVS. |
| `net/webpad.c`, `net/webpad.h` | Serwer WWW z wirtualnym padem i ustawieniami Wi-Fi. |
| `net/language.c`, `net/language.h` | Napisy w języku wybranym w config.h. |
| `net/web/index.html` | Cała strona WWW: HTML, style i skrypty. Jest wbudowana w program. |
| `net/lang/PL.h`, `EN.h`, `ES.h`, `CS.h`, `FR.h`, `DE.h`, `RU.h` | Napisy strony WWW, jeden plik na język. |

### `components/winquake`: silnik

| Plik | Zawartość |
|---|---|
| `src` | Źródła WinQuake ze zmianami opisanymi wyżej. |
| `include/quake_main.h` | Funkcja uruchamiająca silnik. |
| `port/sys_esp32.c` | Pliki, czas, błędy, konsola, pętla główna i linie `[diag]`. Zastępuje `sys_win.c`. |
| `port/vid_esp32.c` | Bufory obrazu i paleta. Zastępuje `vid_win.c`. |
| `port/snd_esp32.c` | Bufor dźwięku dla oryginalnego miksera. Zastępuje `snd_win.c`. |
| `port/in_esp32.c` | Przyciski i gałka jako sterowanie gry. Zastępuje `in_win.c`. |
| `port/compat.h` | Dołączany przed każdym plikiem silnika, funkcje matematyczne w wersji `float`. |
| `port/quake_opt.h` | [Przełączniki optymalizacji](#pl-opt). |
| `linker.lf` | Rozmieszczenie silnika w pamięci. |
| `CMakeLists.txt` | Lista kompilowanych plików i opcje kompilatora. |

<a id="config-pl"></a>

## Opis config.h

To plik [`include/config.h`](include/config.h). Po zmianie skompiluj i wgraj program ponownie. Kolumna „Domyślnie” pokazuje wartości z chwili pisania tego opisu.

Na module N16R8 nie używaj GPIO: 26-32 (flash), 33-37 (oktalny PSRAM), 19 i 20 (USB), 43 i 44 (port szeregowy). Piny 0, 3, 45 i 46 układ czyta przy starcie, więc używaj ich ostrożnie.

#### Płytka

| Pole | Domyślnie | Znaczenie |
|---|---|---|
| `BOARD` | `ESP32S3N16R8` | Model płytki: `ESP32S3N16R8` (osobne moduły) albo `ESP32S3_TOUCH_LCD_1_54` (Waveshare ESP32-S3-Touch-LCD-1.54). |

Płytka Waveshare ma własne bloki dla ekranu (ST7789 240x240, obraz skalowany do 240x180, `LCD_ROTATE_90`), karty SD (SDMMC z czterema liniami danych, 20 MHz), dźwięku (kodek ES8311) i przycisków: LEFT (BOOT, GPIO 0), FIRE (PLUS, GPIO 4) i MENU (PWR, GPIO 5). Tylko ona ma pola `POWER_PIN_HOLD` (2, na baterii musi mieć stan wysoki), `POWER_PIN_BUTTON` (5) i `POWER_OFF_MS` (3000, jak długo trzymać PWR, żeby wyłączyć płytkę). Tabele poniżej opisują płytkę `ESP32S3N16R8`.

#### Przyciski

| Pole | Domyślnie | Znaczenie |
|---|---|---|
| `BUTTONS_ENABLED` | `true` | true = przyciski podłączone do pinów poniżej; false = brak przycisków, piny zostają wolne. |
| `BTN_PIN_UP` | `1` | Naprzód; w menu: w górę. |
| `BTN_PIN_DOWN` | `2` | Do tyłu; w menu: w dół. |
| `BTN_PIN_LEFT` | `42` | Obrót w lewo. |
| `BTN_PIN_RIGHT` | `41` | Obrót w prawo. |
| `BTN_PIN_FIRE` | `40` | Strzał; w menu: wybór. |
| `BTN_PIN_USE` | `39` | Tabela wyników; w menu: cofnij. |
| `BTN_PIN_JUMP` | `47` | Skok, razem ze STRAFE: pływanie w dół; w menu: „tak”. |
| `BTN_PIN_STRAFE` | `8` | Trzymany: lewo i prawo to krok w bok. |
| `BTN_PIN_WEAPON` | `18` | Następna broń. |
| `BTN_PIN_STRAFE_R` | `17` | Krok w prawo. |
| `BTN_PIN_STRAFE_L` | `16` | Krok w lewo. |
| `BTN_PIN_MENU` | `15` | Menu. |

#### Wi-Fi i pad WWW

| Pole | Domyślnie | Znaczenie |
|---|---|---|
| `WIFI_ENABLED` | `true` | true = Wi-Fi i pad WWW; false = bez Wi-Fi, więcej wolnej pamięci. Wartości zapisane na stronie (zakładka WIFI) mają pierwszeństwo, dopóki nie zmienisz jednego z parametrów sieci poniżej. |
| `WIFI_SSID` | `""` | Nazwa sieci domowej, tylko 2,4 GHz. Pusta = ESP32 tworzy własną sieć. Robi to też, gdy nie połączy się przez 15 sekund. |
| `WIFI_PASSWORD` | `""` | Hasło sieci domowej, 8-63 znaki. Puste = sieć otwarta. |
| `WIFI_DEVICE_NAME` | `"QBox"` | Nazwa urządzenia widoczna w routerze, 1-32 znaki. |
| `WIFI_OWN_SSID` | `WIFI_DEVICE_NAME` | Nazwa (SSID) własnej sieci ESP32, 1-32 znaki. |
| `WIFI_OWN_PASSWORD` | `""` | Hasło własnej sieci ESP32, 8-63 znaki. Puste = sieć otwarta. |
| `WIFI_COUNTRY` | `"PL"` | Kod kraju, wybiera dozwolone kanały radiowe (w Polsce 1-13). |
| `WEB_LANGUAGE` | `EN` | Język strony, bez cudzysłowu: PL, EN, ES, CS, FR, DE albo RU. |
| `WEB_PAD_ANALOG` | `true` | `true` = analogowa gałka na stronie; `false` = każde wychylenie obraca tak samo szybko. |

#### Ekran (SPI2)

| Pole | Domyślnie | Znaczenie |
|---|---|---|
| `LCD_DRIVER` | `LCD_ILI9341` | Typ ekranu: `LCD_ILI9341` albo `LCD_ST7789`. |
| `LCD_PIN_SCLK` | `12` | Zegar SPI. |
| `LCD_PIN_MOSI` | `11` | Dane SPI do ekranu. |
| `LCD_PIN_CS` | `10` | Wybór ekranu. |
| `LCD_PIN_DC` | `9` | Wybór: dane albo komenda. |
| `LCD_PIN_RST` | `14` | Reset ekranu, -1 jeśli RST jest podłączony na stałe. |
| `LCD_PIN_BL` | `21` | Podświetlenie, -1 jeśli jest podłączone do 3V3. |
| `LCD_BL_ON_LEVEL` | `1` | Stan, który włącza podświetlenie. |
| `LCD_SPI_HZ` | `(40 * 1000 * 1000)` | Częstotliwość zegara SPI w Hz. Przy 40 MHz wysłanie całej klatki 320x200 trwa ok. 26 ms, co ogranicza sceny zmieniające cały obraz do ok. 38 klatek na sekundę. |
| `LCD_ROTATION` | `LCD_ROTATE_180` | Obrót obrazu w prawo. Na ekranie 320x240 obrót o 90 i 270 wymaga `LCD_SCALING` 1 i obrazu np. 240x180. |
| `LCD_SCALING` | `0` | 1 = obraz jest skalowany do rozmiaru poniżej; 0 = bez skalowania, jego kod nie jest kompilowany. |
| `LCD_PICTURE_WIDTH`, `LCD_PICTURE_HEIGHT` | `320`, `240` | Rozmiar obrazu na ekranie. Używany tylko przy `LCD_SCALING` 1. |
| `LCD_GAP_X`, `LCD_GAP_Y` | `0` | Przesunięcie obrazu w pamięci ekranu, dla `LCD_ROTATE_0`. Używane tylko przy `LCD_SCALING` 1. |
| `QUAKE_HEIGHT` | `200` | Wysokość obrazu gry: 200 (szybciej) albo 240. Wspólna dla obu płytek. |

Każdy typ ekranu ma własny blok z ustawieniami poniżej. Używany jest tylko blok wybrany w `LCD_DRIVER`.

| Pole | ILI9341 | ST7789 | Znaczenie |
|---|---|---|---|
| `LCD_WIDTH`, `LCD_HEIGHT` | `320`, `240` | `320`, `240` | Rozmiar ekranu w poziomie. |
| `LCD_SWAP_XY` | `true` | `true` | true = ekran poziomo. |
| `LCD_MIRROR_X` | `false` | `true` | Odbicie obrazu w poziomie. |
| `LCD_MIRROR_Y` | `false` | `false` | Odbicie obrazu w pionie. |
| `LCD_COLOR_BGR` | `true` | `false` | Kolejność kolorów. Zmień, jeśli czerwony i niebieski są zamienione. |
| `LCD_INVERT_COLORS` | `false` | `true` | Zmień, jeśli obraz wygląda jak negatyw. |

#### Karta SD (SDMMC albo SPI3)

| Pole | Domyślnie | Znaczenie |
|---|---|---|
| `SD_USE_SDMMC` | `1` | 1 = SDMMC z jedną linią danych na tych samych czterech przewodach, szybszy, wymaga rezystorów podciągających ok. 10k na CMD i D0; 0 = SPI. |
| `SD_PIN_SCLK` | `7` | Zegar (SDMMC: CLK). |
| `SD_PIN_MOSI` | `38` | Dane do karty (SDMMC: CMD). |
| `SD_PIN_MISO` | `13` | Dane z karty (SDMMC: D0). |
| `SD_PIN_CS` | `3` | Wybór karty (SDMMC: D3). |
| `SD_SPI_KHZ` | `40000` | Częstotliwość zegara w kHz, w obu trybach. Przy błędach odczytu karty zmniejsz ją, np. do 10000. |
| `MAIN_DIR` | `"QBox"` | Katalog na karcie ze wszystkimi plikami programu. 1-32 znaki: litery a-z i A-Z, cyfry, `_` i `-`. |

Nazwy podkatalogów `save` i `config` to `SAVE_DIR` i `CONFIG_DIR` w `quakedef.h`. Nazwa `pak` jest w `common.c`.

#### Dźwięk (I2S)

| Pole | Domyślnie | Znaczenie |
|---|---|---|
| `SOUND_DRIVER` | `SOUND_MAX98357` | Układ dźwiękowy: `SOUND_MAX98357` (także dla PCM5102A) albo `SOUND_ES8311`. ES8311 wymaga też `I2S_PIN_MCLK`, `I2C_PIN_SDA`, `I2C_PIN_SCL` i `SOUND_PIN_AMP` (włącznik wzmacniacza). |
| `I2S_PIN_BCLK` | `5` | Zegar bitów (BCLK). |
| `I2S_PIN_LRC` | `6` | Zegar kanału lewego i prawego (LRC). |
| `I2S_PIN_DIN` | `4` | Dane dźwięku do wzmacniacza (DIN). |
| `I2S_PIN_MCLK` | `-1` | Zegar główny, potrzebny tylko niektórym układom DAC. |
| `AUDIO_MIX_RATE` | `11025` | Częstotliwość próbkowania miksera: 11025 albo 22050. |
| `AUDIO_OUT_RATE` | `44100` | Częstotliwość próbkowania I2S, wielokrotność `AUDIO_MIX_RATE`. |
| `SOUND_VOLUME` | `30` | Ogólna głośność, 0-100. Przy 30 najwyższe położenie suwaka daje 30% pełnej mocy, a jeden krok 3%. |

#### Diagnostyka

| Pole | Domyślnie | Znaczenie |
|---|---|---|
| `LOG_UART` | `true` | true = konsola na złączu UART (UART0, 115200 bodów). |
| `LOG_USB` | `true` | true = konsola na wbudowanym USB. Kilka pierwszych linii po starcie zawsze trafia na oba złącza. |
| `LOG_MEMORY` | `true` | true = wypisuj stan pamięci. |
| `LOG_CPU` | `true` | true = wypisuj liczbę klatek na sekundę, czasy klatki i obciążenie obu rdzeni. |
| `LOG_PERIOD_S` | `5` | Co ile sekund je wypisywać. |

<a id="pl-opt"></a>

## Przełączniki silnika

Są w pliku `components/winquake/port/quake_opt.h`. `OPT_ALL 0` wyłącza je wszystkie, do porównań z oryginałem.

| Przełącznik | Domyślnie | Oryginał | Znaczenie |
|---|---|---|---|
| `OPT_SPAN_SHIFT` | 5 | 3 | Korekcja perspektywy co 2^n pikseli. Ustaw 4, jeśli tekstury za bardzo falują. |
| `OPT_MAX_SOUNDS` | 8 | bez limitu | Największa liczba dźwięków miksowanych naraz. |
| `OPT_MAX_PARTICLES` | 512 | 2048 | Największa liczba cząsteczek. |
| `OPT_FAST_EDGES` | 1 | 0 | Listy krawędzi i ścian poza stosem, w pamięci wewnętrznej, jeśli jest miejsce. |
| `OPT_NUM_EDGES` | 1600 | 2400 | Limit krawędzi. Gdy jest za mały, w złożonych miejscach znikają fragmenty ścian. |
| `OPT_NUM_SURFS` | 600 | 800 | Limit ścian. |
| `OPT_FAST_COLORMAP` | 1 | 0 | Tablica jasności (16 KB) w pamięci wewnętrznej. |
| `OPT_FAST_RECIP` | 1 | 0 | 1/x liczone instrukcjami FPU. |
| `OPT_DUAL_CORE` | 1 | 0 | Ściany rysowane na dwóch rdzeniach. |

## Interfejs WWW (API)

| Adres | Metoda | Zastosowanie |
|---|---|---|
| `/`, `/settings`, `/wifi` | GET | strona: pad, jego ustawienia albo ustawienia Wi-Fi |
| `/ws` | WebSocket | wciśnięte przyciski jako liczba dziesiętna, bit n = przycisk n z `board.h`; przy używaniu gałki także prędkość obrotu od -100 (w lewo) do 100 (w prawo), np. `1 -35` |
| `/api/wifi` | GET | ustawienia i stan połączenia jako JSON, bez haseł |
| `/api/wifi` | POST | nowe ustawienia sieci |
| `/api/scan` | GET | lista sieci: `ssid`, `rssi`, `open` |
| `/api/restart` | POST | restart urządzenia |

Strona powtarza wciśnięte przyciski co 250 ms. Gdy przez sekundę nic nie przyjdzie, program je puszcza. Na pustą wiadomość odpowiedzią jest znacznik wersji programu. Gdy się zmieni, strona się odświeża. Błędy są zwracane jako klucze z plików językowych, np. `errPassShort`.

<a id="pl-diag"></a>

## Diagnostyka

Linie zaczynające się od `[diag]` pojawiają się co `LOG_PERIOD_S` sekund. Czasy to średnie na klatkę, w milisekundach.

| Napis | Znaczenie |
|---|---|
| `fps, najdluzsza klatka` | liczba klatek na sekundę i najdłuższa klatka |
| `logika`, `w tym QuakeC` | zasady gry i ich część wykonywana w QuakeC |
| `rysowanie` | rysowanie na rdzeniu 1 |
| `czekanie na ekran` | czekanie na wysłanie poprzedniej klatki. Gdy jest duże, ogranicza nas ekran |
| `dzwiek` (czas) | miksowanie dźwięku |
| `wysylanie obrazu (linii ...)` | wysyłanie obrazu na rdzeniu 0 i liczba wysłanych linii. Trwa równolegle, więc nie dodaje się do czasu klatki |
| `krawedzie`, `sciany`, `postacie`, `bron`, `czasteczki`, `reszta` | części rysowania |
| `w tym sciany dzielone` | ściany dzielone między rdzenie: praca rdzenia 1, rdzenia 0 i czekanie na rdzeń 0 |
| `dzwiek: suwak ..., najglosniej` | suwak głośności, `SOUND_VOLUME` i najgłośniejsza próbka |
| `rdzen 0`, `rdzen 1` | obciążenie rdzeni. Na rdzeniu 0: ekran, dźwięk, ściany i sieć |
| `wolne KB` | wolna pamięć wewnętrzna i PSRAM: teraz, najmniej od startu i największy blok |
| `bufory` | miejsce każdego bufora, `wewn.` = pamięć wewnętrzna |
| `pamiec gry KB` | rozmiar pamięci gry, część zajęta i część na cache modeli i dźwięków |
| `Wi-Fi` | stan sieci, adres i sygnał |

## Rozwijanie programu

- **Nowy język strony:** skopiuj `components/board/net/lang/PL.h`, np. jako `IT.h`, przetłumacz napisy po prawej i ustaw `WEB_LANGUAGE` na `IT`. Kluczy nie zmieniaj.
- **Nowy plik źródłowy:** dopisz go do `CMakeLists.txt` jego komponentu. PlatformIO samo nie zauważa tej zmiany, więc przed kompilacją wykonaj `pio run -t fullclean`.
- **Zmiana w silniku:** zmieniaj `components/winquake/src` bezpośrednio. Ze sprzętu korzystaj tylko przez `board.h`. W każdym zmienionym pliku dopisz po nagłówku licencji, co i kiedy zmieniono, bo wymaga tego GPL.
- **Nowy przycisk:** kolejność w `board.h` musi się zgadzać z numerami `data-b` w `index.html`. Klawisze są w tabeli w `in_esp32.c`.
- **Ustawienia ESP-IDF:** zmieniaj `sdkconfig.defaults`, a nie `sdkconfig.quake`, który powstaje automatycznie.
- **Wersja:** `PROGRAM_VERSION` w `include/version.h`.
- **Pomiar szybkości:** wpisz `timedemo demo1` w konsoli. Zmieniaj jedną rzecz naraz.
- **Kompilacja:** `pio run`. **Wgrywanie i monitor:** `pio run -t upload -t monitor`.

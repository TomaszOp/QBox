# Quake na ESP32-S3

**Port oryginalnego [WinQuake](https://github.com/id-Software/Quake) na mikrokontroler ESP32-S3.**
Quake na małej płytce z ekranem LCD, dźwiękiem i telefonem w roli pada.

[English](README.md) | **Polski** | Opis techniczny: [SOURCE.PL.md](SOURCE.PL.md)

![Pad na stronie WWW otwarty na telefonie](docs/pad.pl.png)

## Co potrafi

- Uruchamia oryginalnego Quake'a z jego programowym rendererem w rozdzielczości 320x200. W logach z płytki z ekranem ILI9341 i włączonym Wi-Fi osiągał ok. 25-45 klatek na sekundę, zależnie od sceny.
- Działa z wersją shareware (`pak0.pak`) i pełną (`pak0.pak` i `pak1.pak`). Plików nie trzeba konwertować.
- Działa na [dwóch płytkach](#wybór-płytki): ESP32-S3 N16R8 z osobnymi modułami albo Waveshare ESP32-S3-Touch-LCD-1.54, która ma wszystko wbudowane.
- Pokazuje obraz na ekranie ILI9341 albo ST7789. [Skaluje i obraca go](#skalowanie-i-obrót-obrazu) dla ekranów o innym rozmiarze lub położeniu.
- Odtwarza efekty dźwiękowe stereo przez wzmacniacz MAX98357, DAC PCM5102A albo kodek ES8311.
- Steruje się nim ze strony WWW na telefonie i fizycznymi przyciskami, także jednocześnie. Monitor szeregowy przyjmuje komendy konsoli Quake'a.
- Trzyma zapisy gry i ustawienia na karcie SD. Ustawienia z menu opcji zapisują się przy wyjściu z niego.
- Łączy się z domową siecią Wi-Fi albo tworzy własną.
- Wypisuje w konsoli liczbę klatek na sekundę, obciążenie rdzeni i wolną pamięć.

Muzyki nie ma, bo Quake odtwarzał ją z płyty CD i pliki PAK jej nie zawierają. Gra sieciowa nie jest obsługiwana.

### Co zostało sprawdzone

| Część | Stan |
|---|---|
| Płytka N16R8, ekran ILI9341 ze skalowaniem i obrotem, dźwięk, karta SD, Wi-Fi i pad na stronie | działają na prawdziwej płytce |
| Waveshare ESP32-S3-Touch-LCD-1.54: obraz ST7789 ze skalowaniem i obrotem, dźwięk, wbudowane przyciski, Wi-Fi i pad na stronie | działają na prawdziwej płytce |
| Waveshare: zasilanie z baterii | jeszcze niepotwierdzone na tej płytce |
| Osobne przyciski podłączone do płytki N16R8 | jeszcze niepotwierdzone na płytce |
| Osobny ekran ST7789 320x240 z płytką N16R8 | sprawdzona tylko kompilacja, nie był uruchamiany |

## Czego potrzebujesz

Jednego z dwóch zestawów:

**Waveshare ESP32-S3-Touch-LCD-1.54:** płytka z podłączonym głośnikiem. Ekran, gniazdo kart microSD, dźwięk i trzy przyciski są wbudowane, więc nic się nie lutuje.

**ESP32-S3 z osobnymi modułami:**

- Płytka ESP32-S3 **N16R8**: 16 MB flash i 8 MB oktalnego PSRAM. Mniejsze wersje nie zadziałają.
- Ekran ILI9341 albo ST7789 z 4-przewodowym interfejsem SPI, 320x240 (często opisywany jako 240x320).
- Czytnik kart SD.
- Wzmacniacz I2S MAX98357 i głośnik albo DAC PCM5102A ze wzmacniaczem.
- Do 12 przycisków, opcjonalnie.

W obu przypadkach także:

- Karta SD sformatowana jako FAT32 (exFAT nie działa).
- Plik `pak0.pak` z wersji shareware 1.06 albo z własnej kopii gry, a do pełnej wersji także `pak1.pak`. Nie są częścią tego projektu.
- Dobre zasilanie. Gdy jest za słabe, płytka się restartuje, patrz [Rozwiązywanie problemów](#rozwiązywanie-problemów).

## Wybór płytki

Płytkę wybiera jedno ustawienie na początku pliku [`include/config.h`](include/config.h):

```c
#define BOARD                       ESP32S3_TOUCH_LCD_1_54
```

| | `ESP32S3N16R8` (domyślnie) | `ESP32S3_TOUCH_LCD_1_54` |
|---|---|---|
| Sprzęt | płytka N16R8 i osobne moduły | Waveshare ESP32-S3-Touch-LCD-1.54 |
| Ekran | ILI9341 lub ST7789, 320x240 | ST7789, 240x240 |
| Obraz | bez skalowania | skalowany do 240x180 |
| Dźwięk | MAX98357 lub PCM5102A | kodek ES8311 |
| Przyciski | do 12, podłączane do pinów | 3 wbudowane |
| Podłączanie | [tabele poniżej](#podłączenie) | niepotrzebne |

Wybór płytki ustawia też jej piny, ekran, dźwięk i przyciski. Po zmianie skompiluj i wgraj program ponownie. Karta SD działa w obu płytkach bez zmian.

### Waveshare ESP32-S3-Touch-LCD-1.54

1. Ustaw `BOARD` jak wyżej.
2. Podłącz głośnik do złącza na płytce, jeśli nie jest jeszcze podłączony.
3. Włóż kartę microSD z [plikami gry](#karta-sd) i podłącz płytkę kablem USB.
4. [Wgraj program](#wgrywanie-programu) i otwórz [pad na stronie WWW](#strona-www). To główny sposób sterowania na tej płytce.

Pad uzupełniają trzy wbudowane przyciski:

| Przycisk | GPIO | Ustawienie | W grze | W menu |
|---|---|---|---|---|
| BOOT | 0 | `BTN_PIN_LEFT` | obrót w lewo | w lewo |
| PLUS | 4 | `BTN_PIN_FIRE` | strzał | wybór |
| PWR | 5 | `BTN_PIN_MENU` | otwarcie menu | cofnij, zamknij menu |

- Pozostałe `BTN_PIN_...` mają wartość `-1`, czyli brak przycisku. Aby zmienić działanie przycisków, wpisz numery 0, 4 i 5 przy innych funkcjach, a `-1` przy nieużywanych. Inne piny tej płytki są zajęte.
- Ruch w górę i w dół w menu wymaga pada na stronie.
- Nie trzymaj BOOT podczas włączania ani resetu, bo zamiast gry uruchomi się tryb wgrywania.
- Jeśli obraz jest obrócony bokiem, zmień `LCD_ROTATION` w bloku tej płytki. Domyślnie jest `LCD_ROTATE_90`, a przykłady producenta używają położenia `LCD_ROTATE_0`.
- Na baterii program podtrzymuje zasilanie po puszczeniu PWR. Aby wyłączyć płytkę, przytrzymaj PWR przez 3 sekundy. Z podłączonym kablem USB działa ona dalej.
- Panel dotykowy, mikrofony, czujnik ruchu i pomiar baterii nie są obsługiwane.

### Skalowanie i obrót obrazu

Każda płytka ma w `config.h` własne ustawienia obrazu.

**Skalowanie.** `LCD_SCALING` ustawione na `1` skaluje obraz do `LCD_PICTURE_WIDTH` x `LCD_PICTURE_HEIGHT` i umieszcza go na środku ekranu. Oryginalne proporcje to 4:3, np. 240x180. Przy `0` obraz nie jest skalowany. Ekran inny niż 320x240 wymaga `1`.

**Obrót.** `LCD_ROTATION` obraca obraz w prawo:

| Wartość | Obraz |
|---|---|
| `LCD_ROTATE_0` | bez obrotu |
| `LCD_ROTATE_90` | ćwierć obrotu w prawo |
| `LCD_ROTATE_180` | do góry nogami |
| `LCD_ROTATE_270` | ćwierć obrotu w lewo |

Na ekranie 320x240 obrót o 90 i 270 daje ekran pionowy. Wymaga wtedy `LCD_SCALING` ustawionego na `1` i węższego obrazu, np. 240x180.

## Podłączenie

Ta część dotyczy płytki `ESP32S3N16R8` z osobnymi modułami. To domyślne piny. Wszystkie można zmienić w [`include/config.h`](include/config.h). Połącz ze sobą masy (GND) wszystkich modułów.

### Ekran ILI9341 albo ST7789

| Ekran | ESP32-S3 |
|---|---|
| SCK / CLK / SCL | GPIO 12 |
| SDI / MOSI / SDA | GPIO 11 |
| CS | GPIO 10 |
| DC / RS | GPIO 9 |
| RESET / RST | GPIO 14 |
| LED / BL | GPIO 21 |
| SDO / MISO | niepodłączony |
| VCC, GND | 3V3, GND |

Jeśli wejście LED Twojego modułu pobiera prąd podświetlenia bezpośrednio, podłącz je przez tranzystor albo do 3V3 i ustaw `LCD_PIN_BL` na `-1`. Panel dotykowy (piny T_) nie jest używany.

`LCD_DRIVER` w `config.h` wybiera typ ekranu: `LCD_ILI9341` albo `LCD_ST7789`. Po zmianie skompiluj i wgraj program ponownie.

### Czytnik kart SD

| Czytnik | ESP32-S3 |
|---|---|
| SCK / CLK | GPIO 7 |
| MOSI / DI / CMD | GPIO 38 |
| MISO / DO / D0 | GPIO 13 |
| CS / D3 | GPIO 3 |
| VCC, GND | 3V3, GND (niektóre czytniki z własnym stabilizatorem wymagają 5V) |

Domyślnie karta pracuje w trybie SDMMC z jedną linią danych, na tych samych czterech przewodach. Jest on szybszy niż SPI, ale CMD i D0 muszą mieć rezystory podciągające ok. 10k do 3,3 V. Wiele czytników już je ma. Jeśli karta nie startuje, ustaw `SD_USE_SDMMC` na `0` (SPI) albo zmniejsz `SD_SPI_KHZ`.

Na niektórych płytkach GPIO 38 zajmuje też dioda RGB. GPIO 3 jest czytany przez układ przy starcie, więc wybierz inny pin, jeśli płytka ma kłopoty z uruchomieniem.

### Wzmacniacz MAX98357 albo DAC PCM5102A

| Moduł | ESP32-S3 |
|---|---|
| BCLK / BCK | GPIO 5 |
| LRC / LCK | GPIO 6 |
| DIN | GPIO 4 |
| VIN, GND | 5V, GND |
| GAIN, SD (MAX98357) | niepodłączone w typowych modułach |
| SCK (PCM5102A) | GND |

### Przyciski

Każdy przycisk łączy swój GPIO z GND. Rezystory nie są potrzebne.

| Przycisk | GPIO | W grze | W menu |
|---|---|---|---|
| UP | 1 | naprzód | w górę |
| DOWN | 2 | do tyłu | w dół |
| LEFT | 42 | obrót w lewo | w lewo |
| RIGHT | 41 | obrót w prawo | w prawo |
| FIRE | 40 | strzał | wybór |
| USE | 39 | tabela wyników | cofnij |
| JUMP | 47 | skok, pływanie w górę | odpowiedź „tak” |
| STRAFE | 8 | trzymany: lewo i prawo to krok w bok | |
| WEAPON | 18 | następna broń | |
| STRAFE_R | 17 | krok w prawo | w prawo |
| STRAFE_L | 16 | krok w lewo | w lewo |
| MENU | 15 | otwarcie menu | cofnij, zamknij menu |

- STRAFE + JUMP to pływanie w dół.
- Drzwi w Quake'u otwierają się same albo po strzale, więc nie ma do nich przycisku.
- Podczas demo większość przycisków otwiera menu, ale nie FIRE i STRAFE.
- Poprzednia broń oraz patrzenie w górę i w dół są tylko na stronie WWW.
- Jeśli nie masz przycisków, ustaw `BUTTONS_ENABLED` na `false`. Jeśli nie masz któregoś z nich, ustaw jego pin na `-1`.

## Karta SD

Skopiuj na kartę katalog `sdcard/QBox` z tego projektu i dodaj pliki PAK. Karta wygląda wtedy tak:

```
QBox/
  pak/      pak0.pak, w pełnej wersji także pak1.pak
  config/   autoexec.cfg oraz config.cfg tworzony przez grę
  save/     zapisy gry
```

- Pliki muszą się nazywać `pak0.pak`, `pak1.pak` i tak dalej, małymi literami i bez przerw w numeracji.
- Nazwę `QBox` ustawia `MAIN_DIR` w `config.h`. Katalogi `config` i `save` gra tworzy sama, jeśli ich brakuje.
- `config.cfg` zawiera ustawienia z menu opcji. `autoexec.cfg` jest na własne komendy konsoli. Wykonuje się przy każdym starcie po `config.cfg`, więc jego wartości są ważniejsze niż menu.
- Karta musi zostać w czytniku podczas gry.

## Konfiguracja

Wszystkie ustawienia są w pliku [`include/config.h`](include/config.h). Po zmianie wgraj program ponownie. Najważniejsze:

| Ustawienie | Znaczenie |
|---|---|
| `BOARD` | [model płytki](#wybór-płytki): `ESP32S3N16R8` (domyślny) albo `ESP32S3_TOUCH_LCD_1_54` |
| `LCD_PIN_...`, `SD_PIN_...`, `I2S_PIN_...`, `BTN_PIN_...` | numery pinów, `BTN_PIN_...` równe `-1` = brak przycisku |
| `LCD_DRIVER` | typ ekranu: `LCD_ILI9341` albo `LCD_ST7789` |
| `LCD_SCALING`, `LCD_PICTURE_WIDTH`, `LCD_PICTURE_HEIGHT`, `LCD_ROTATION` | [skalowanie i obrót obrazu](#skalowanie-i-obrót-obrazu) |
| `LCD_COLOR_BGR`, `LCD_INVERT_COLORS` | zmień je, jeśli kolory są złe |
| `QUAKE_HEIGHT` | wysokość obrazu gry: `200` (szybciej, na ekranie 320x240 z czarnymi pasami) albo `240` (cały ekran) |
| `WIFI_ENABLED`, `WIFI_SSID`, `WIFI_PASSWORD` | Wi-Fi i Twoja sieć domowa |
| `WIFI_DEVICE_NAME` | nazwa urządzenia w routerze, domyślnie `QBox` |
| `WIFI_OWN_SSID`, `WIFI_OWN_PASSWORD` | nazwa (SSID) i hasło sieci tworzonej przez urządzenie. Domyślnie nazwa jest taka sama jak `WIFI_DEVICE_NAME`, a hasła nie ma |
| `WEB_LANGUAGE` | język strony WWW: `PL` (polski), `EN` (angielski), `ES` (hiszpański), `CS` (czeski), `FR` (francuski), `DE` (niemiecki) albo `RU` (rosyjski). Gra jest po angielsku, a statystyki w konsoli po polsku |
| `WEB_PAD_ANALOG` | `true` = analogowa gałka na stronie: lekkie wychylenie obraca powoli, a pełne szybko; `false` = każde wychylenie obraca tak samo szybko |
| `BUTTONS_ENABLED` | fizyczne przyciski |
| `SOUND_VOLUME` | ogólna głośność, 0-100. Ścisza cały suwak głośności w grze |
| `SD_USE_SDMMC`, `SD_SPI_KHZ` | tryb i szybkość karty SD |
| `MAIN_DIR` | katalog na karcie ze wszystkimi plikami programu, domyślnie `QBox`. Po zmianie zmień też nazwę katalogu na karcie |
| `LOG_UART`, `LOG_USB` | na których złączach działa konsola |
| `LOG_MEMORY`, `LOG_CPU` | statystyki w konsoli |

Każde pole opisuje [SOURCE.PL.md](SOURCE.PL.md#config-pl). Nie publikuj pliku `config.h` z hasłem do Twojego Wi-Fi.

## Wgrywanie programu

1. Zainstaluj [Visual Studio Code](https://code.visualstudio.com/) z rozszerzeniem [PlatformIO](https://platformio.org/install/ide?install=vscode).
2. Otwórz katalog projektu. Źródła silnika już w nim są.
3. W `include/config.h` ustaw [swoją płytkę](#wybór-płytki) i sprawdź pozostałe ustawienia.
4. Przygotuj [kartę SD](#karta-sd) i włóż ją.
5. Podłącz płytkę kablem USB i kliknij **Upload** w PlatformIO albo wpisz:

   ```
   pio run -t upload -t monitor
   ```

   Pierwsza kompilacja trwa dłużej, bo PlatformIO pobiera ESP-IDF.
6. Jeśli wgrywanie się nie zaczyna, przytrzymaj przycisk BOOT, naciśnij RESET, puść BOOT i spróbuj jeszcze raz. Na płytce Waveshare odłącz kabel USB i podłącz go ponownie, trzymając BOOT.

Po starcie ekran jest przez kilka sekund czarny, a potem zaczyna się pierwsze demo. Menu otwiera przycisk MENU.

## Zapisywanie gry

Zapis nie wymaga pisania. W menu jest 12 miejsc, a gra opisuje każde nazwą poziomu i liczbą zabitych potworów.

Zapisy są na karcie w katalogu `QBox/save`. Ustawienia zapisują się przy wyjściu z menu opcji. Wyjście z gry w menu restartuje płytkę. Na pytanie przed wyjściem odpowiada przycisk JUMP („tak”).

## Strona WWW

Strona działa w każdej nowoczesnej przeglądarce na telefonie, tablecie i komputerze. Po połączeniu konsola wypisuje jej adres, np. `web pad: http://192.168.1.50`. Urządzenie znajdziesz też w routerze pod nazwą `QBox`.

Gdy sieć domowa nie jest ustawiona albo urządzenie nie połączy się z nią przez 15 sekund, tworzy własną otwartą sieć `QBox`. Połącz z nią telefon i otwórz <http://192.168.4.1>.

### Zakładka PAD

| Element | Działanie |
|---|---|
| Gałka | chodzenie, płynny obrót (lekkie wychylenie obraca powoli, pełne szybko), poruszanie się po menu |
| Krzyżak | ruch i obrót w 8 kierunkach, poruszanie się po menu |
| STRZAŁ | strzał, wybór w menu |
| SKOK | skok, pływanie w górę; „tak” w pytaniach gry |
| W DÓŁ | pływanie w dół |
| WYNIKI | trzymany: tabela wyników; w menu cofnij |
| BROŃ poprzednia / następna | zmiana broni |
| KROK w lewo / w prawo | trzymany: krok w bok |
| PATRZ w górę / w dół | trzymany: patrzenie w górę lub w dół |
| KROK W BOK | dotknięcie włącza lub wyłącza chodzenie bokiem gałką |
| MENU | otwarcie lub zamknięcie menu |

- Można trzymać kilka przycisków naraz, więc da się iść i strzelać.
- Przycisk u góry włącza pełny ekran.
- Safari na iPhonie nie pozwala stronie włączyć pełnego ekranu. Dodaj pad do ekranu początkowego (Udostępnij, w nowszym Safari najpierw •••) i otwieraj go z tej ikony: pasek przeglądarki wtedy znika. Przypomina o tym przycisk pełnego ekranu.
- „online” oznacza, że strona jest połączona z urządzeniem. Gdy telefon straci połączenie, przyciski są puszczane po sekundzie. Przycisk &#8635; od razu łączy ponownie.
- Na dole strony jest wersja programu. Po wgraniu nowego programu otwarta strona odświeża się sama.
- Na komputerze strona czyta też klawiaturę: strzałki, Ctrl lub Enter = STRZAŁ, spacja lub J = SKOK, K = W DÓŁ, Tab lub Backspace = WYNIKI, W i S = BROŃ następna i poprzednia, Q i E = KROK w lewo i w prawo, Page Up i Page Down = PATRZ, Shift (trzymany) = KROK W BOK, Esc = MENU.

### Zakładka USTAWIENIA

<img src="docs/settings.pl.png" alt="Zakładka USTAWIENIA" width="300">

| Ustawienie | Działanie |
|---|---|
| Poruszanie się | gałka analogowa albo krzyżak |
| Strony | poruszanie po lewej i przyciski po prawej albo odwrotnie |
| CZUŁOŚĆ OBROTU | od 30 do 100%, na początku 70%: jak szybko obraca pełne wychylenie gałki. Niewidoczne przy krzyżaku |

Ustawienia działają od razu. Pamięta je przeglądarka, więc każdy telefon może mieć własne.

### Zakładka WIFI

<img src="docs/wifi.pl.png" alt="Zakładka WIFI z przykładową siecią" width="300">

- Pokazuje obecną sieć, adres i siłę sygnału.
- Szuka sieci i łączy się z wybraną albo tworzy własną sieć urządzenia.
- Zmienia hasło, nazwę urządzenia i nazwę jego własnej sieci oraz restartuje urządzenie.
- Ustawienia zapisują się w urządzeniu i mają pierwszeństwo przed `config.h`, dopóki nie zmienisz w nim wartości sieci.
- Działają tylko sieci 2,4 GHz.

Strona nie ma logowania. Może ją otworzyć każdy w tej samej sieci, więc używaj jej tylko w sieci, której ufasz.

## Konsola

Otwórz monitor szeregowy (115200 bodów) w PlatformIO albo wpisz `pio device monitor`. Konsola działa na złączu UART i na wbudowanym USB. Wbudowane USB znika na chwilę przy każdym resecie, więc aby zobaczyć log od samego początku, użyj UART.

Wpisz komendę Quake'a i naciśnij Enter, na przykład:

| Komenda | Działanie |
|---|---|
| `map e1m1` | uruchamia poziom |
| `save nazwa`, `load nazwa` | zapisuje i wczytuje grę |
| `skill 2` | poziom trudności od 0 do 3, działa od następnego startu poziomu |
| `volume 0.5` | suwak głośności, od 0 do 1 |
| `viewsize 100` | rozmiar okna gry |
| `timedemo demo1` | odtwarza demo z pełną szybkością i podaje średnią liczbę klatek na sekundę |

Co 5 sekund konsola pokazuje stan programu w liniach zaczynających się od `[diag]`: liczbę klatek na sekundę, czas poszczególnych części klatki, poziom dźwięku, obciążenie rdzeni, wolną pamięć i stan Wi-Fi. Opisuje je [SOURCE.PL.md](SOURCE.PL.md#pl-diag).

## Jak przyspieszono grę

Te rozwiązania powstały na potrzeby tego portu. Część z nich to znane sposoby, napisane tu od zera. Wszystkie są domyślnie włączone.

| Rozwiązanie | Co robi | Co daje |
|---|---|---|
| Wysyłanie tylko zmian | Każda klatka jest porównywana z poprzednią, a niezmienione linie na dole, zwykle pasek stanu, nie są wysyłane do ekranu | Zmierzone w dwóch momentach demo1 z włączonym Wi-Fi: 36,2 zamiast 32,7 fps i 30,7 zamiast 27,9 fps |
| Rysowanie i wysyłanie jednocześnie | Jeden rdzeń wysyła gotową klatkę do ekranu, a drugi rysuje już następną | Gra krócej czeka na ekran. Zysku nie zmierzono |
| Pomijanie światła, które nie dociera | Przy błyskach strzałów i wybuchów gra na nowo oświetla pobliskie ściany. Te, do których światło nie dociera, są pomijane | Mniej pracy w walce, obraz bez zmian. Zysku w fps nie zmierzono |
| Najważniejszy kod w szybkiej pamięci | Kod rysujący ściany i postacie działa z pamięci wewnętrznej układu zamiast z wolniejszej pamięci flash | Zysku nie zmierzono |
| Obliczenia dopasowane do układu | Liczby `float` zamiast `double`, bo ESP32-S3 sprzętowo liczy tylko `float` | Zysku nie zmierzono |
| Szybsze wczytywanie z karty | Karta jest czytana blokami do 16 KB, domyślnie w szybszym trybie SDMMC | Zmierzone na płytce N16R8: poziom wczytuje się ok. 1,6 s zamiast 2,8 s po zmianie z SPI 20 MHz na SDMMC 40 MHz |

Wyniki pochodzą z linii `[diag]` w konsoli i zależą od sceny. Rozwiązania z innych projektów, na przykład rysowanie ścian na dwóch rdzeniach, wymienia część [Prawa i licencje](#prawa-i-licencje), a przełączniki opisuje [SOURCE.PL.md](SOURCE.PL.md#pl-opt).

## Rozwiązywanie problemów

| Problem | Co zrobić |
|---|---|
| `Brownout detector` i restarty | zasilanie jest za słabe: użyj innego kabla, portu USB albo mocniejszego zasilacza |
| `Spadek napiecia zasilania: Wi-Fi wylaczone...` | po spadku napięcia Wi-Fi jest wyłączone, żeby gra mogła wystartować. Popraw zasilanie i włącz płytkę ponownie |
| `Karta SD: ...` w konsoli | karta nie wystartowała: sprawdź przewody i format FAT32, zmniejsz `SD_SPI_KHZ` albo ustaw `SD_USE_SDMMC` na `0` |
| `*** Sys_Error: W_LoadWadFile: couldn't load gfx.wad` | nie ma karty albo pliku `pak0.pak` w `QBox/pak` (`MAIN_DIR` w `config.h`) |
| Biały albo czarny ekran | sprawdź `BOARD`, `LCD_DRIVER`, przewody ekranu i pin RESET |
| Kompilacja kończy się błędem o `LCD_SCALING 1` | rozmiar albo obrót ekranu wymaga [skalowania](#skalowanie-i-obrót-obrazu) |
| Obraz jest do góry nogami albo bokiem | zmień `LCD_ROTATION` |
| Obraz jest odbity jak w lustrze | zmień `LCD_MIRROR_X` w bloku swojego ekranu |
| Czerwony i niebieski są zamienione | zmień `LCD_COLOR_BGR` w bloku swojego ekranu |
| Obraz wygląda jak negatyw | zmień `LCD_INVERT_COLORS` w bloku swojego ekranu |
| Zakłócenia obrazu | zmniejsz `LCD_SPI_HZ` do 20 MHz, użyj krótszych przewodów |
| Dźwięk jest za głośny albo za cichy | zmień `SOUND_VOLUME` |
| Ustawienie z menu wraca po restarcie | to samo ustawienie jest w `QBox/config/autoexec.cfg`, usuń je stamtąd |
| Gra się zawiesza albo na ścianach widać błędy | ustaw `OPT_DUAL_CORE` na `0` w `components/winquake/port/quake_opt.h` |
| `GPIO ... is low at startup` | przycisk jest wciśnięty albo jego pin ma zwarcie do masy |
| Strona się nie otwiera | telefon musi być w tej samej sieci co urządzenie |

## Prawa i licencje

| Część | Licencja |
|---|---|
| Silnik Quake (`components/winquake/src`), Copyright (C) 1996-1997 Id Software, Inc. Pliki zmienione na potrzeby portu mają po nagłówku licencji notatkę z datą | [GNU GPL w wersji 2](LICENSE) lub nowszej |
| Kod tego portu (reszta projektu poza częściami poniżej), Copyright (C) 2026 tomaszop | [GNU GPL w wersji 2](LICENSE) lub nowszej |
| Wartości rejestrów i kolejność uruchamiania kodeka ES8311 (`components/board/es8311.c`) ze [sterownika es8311](https://github.com/espressif/esp-bsp/tree/master/components/es8311) firmy Espressif Systems | Apache 2.0 |
| Wartości startowe ekranu ILI9341 (`components/board/lcd.c`), takie same jak w bibliotece [Adafruit_ILI9341](https://github.com/adafruit/Adafruit_ILI9341), autorka: Limor „ladyada” Fried dla Adafruit Industries | BSD, według nagłówka pliku biblioteki zachowanego w `lcd.c` |
| Fragmenty kodu (szybkie 1/x, podział pracy na dwa rdzenie) z [Quake-ESP32S3](https://github.com/recrof/Quake-ESP32S3) (recrof, Nicola Wrachien). Pomysły na przyspieszenie z [MG24Quake](https://github.com/next-hack/MG24Quake) (Nicola Wrachien, next-hack) | GPL w wersji 2 lub nowszej według nagłówków plików. Strona MG24Quake na GitHubie podaje GPL-3.0 |

- [ESP-IDF](https://github.com/espressif/esp-idf) firmy Espressif jest głównie na licencji Apache 2.0. Nie jest częścią tego projektu, pobiera go PlatformIO.
- Pliki PAK nie są objęte GPL. Nie publikuj ich razem z tym projektem.
- Quake'a (1996) stworzyła firma id Software. Gra, jej dane i nazwa należą do właścicieli. Projekt nie jest z nimi powiązany ani przez nich wspierany.

# Hexen, Heretic, Doom, Strife i inne gry na ESP32-S3

**Port [Chocolate Doom](https://www.chocolate-doom.org/) 3.1.1 (jego silników Hexen, Heretic, Doom i Strife) na mikrokontroler ESP32-S3.**
Oryginalny Doom z 1993, Doom II lub Heretic z 1994, Hexen z 1995, Strife lub obie części Final Doom z 1996 roku (TNT: Evilution i The Plutonia Experiment) albo darmowe Freedoom i Hacx na małej płytce z ekranem LCD, dźwiękiem i telefonem w roli pada.

<img src="images/freedoom1-title.png" width="280" alt="Ekran tytułowy Freedoom: Phase 1"> <img src="images/freedoom2-title.png" width="280" alt="Ekran tytułowy Freedoom: Phase 2">

[English](README.md) | **Polski** | Opis techniczny: [SOURCE.pl.md](SOURCE.pl.md) | [Historia zmian](CHANGELOG.PL.md)

## Filmy

Działanie gier na prawdziwym sprzęcie można obejrzeć na [playliście w YouTube](https://www.youtube.com/playlist?list=PLM8YhFpBUAbg). Kliknij obrazek, żeby zacząć oglądać:

<a href="https://www.youtube.com/watch?v=gu9Ce9Dg7fY&amp;list=PLM8YhFpBUAbg"><img src="images/video-hexen.jpg" width="560" alt="Film: Hexen na małej płytce ESP32-S3 z ekranem 1,54 cala"></a>

## Co umożliwia program

- Uruchamia pełne gry Hexen, Heretic, Doom, Doom II, TNT: Evilution, The Plutonia Experiment, Freedoom (Phase 1 i Phase 2), Hacx i Strife w oryginalnej rozdzielczości 320x200. Hexen i Heretic osiągają około 34 klatki na sekundę (wszystkie gry mają limit 35).
- Jeden projekt zawiera wszystkie dziesięć gier. [Grę wybiera się](#wybór-gry) przy wgrywaniu programu.
- Dodatkowy program [multiloader](#multiloader-menu-gier) pokazuje po włączeniu menu i uruchamia z karty SD każdą z dziesięciu gier, bez komputera.
- Działa na [dwóch płytkach](#wybór-płytki): ESP32-S3 N16R8 z osobnymi modułami albo Waveshare ESP32-S3-Touch-LCD-1.54, która ma wszystko wbudowane.
- Pokazuje obraz na ekranie ILI9341 albo ST7789. [Skaluje go i obraca](#skalowanie-i-obrót-obrazu) dla ekranów o innym rozmiarze i ustawieniu.
- Odtwarza efekty dźwiękowe i muzykę przez wzmacniacz MAX98357 albo kodek ES8311. Muzykę tworzy emulowana karta AdLib (OPL2).
- Pozwala sterować na trzy sposoby, także jednocześnie: ze strony WWW w telefonie, fizycznymi przyciskami i z konsoli portu szeregowego.
- Trzyma zapisy gry i ustawienia na karcie SD. Ustawienia zmienione w menu zapisują się same.
- Łączy się z domową siecią Wi-Fi albo tworzy własną.
- Wypisuje w konsoli liczbę klatek, obciążenie rdzeni i wolną pamięć.

Freedoom: Phase 1:

| | | |
|---|---|---|
| ![Freedoom: Phase 1, obraz 1](images/freedoom1-game-1.png) | ![Freedoom: Phase 1, obraz 2](images/freedoom1-game-2.png) | ![Freedoom: Phase 1, obraz 3](images/freedoom1-game-3.png) |

Freedoom: Phase 2:

| | | |
|---|---|---|
| ![Freedoom: Phase 2, obraz 1](images/freedoom2-game-1.png) | ![Freedoom: Phase 2, obraz 2](images/freedoom2-game-2.png) | ![Freedoom: Phase 2, obraz 3](images/freedoom2-game-3.png) |

Gra sieciowa nie jest obsługiwana.

## Co jest potrzebne

Jeden z dwóch zestawów sprzętu:

**Waveshare ESP32-S3-Touch-LCD-1.54:** płytka z podłączonym głośnikiem. Ekran, czytnik kart microSD, dźwięk i trzy przyciski są wbudowane, więc nic się nie lutuje.

**ESP32-S3 z osobnymi modułami:**

- Płytka ESP32-S3 **N16R8**: 16 MB flash i 8 MB oktalnego PSRAM. Mniejsze wersje nie zadziałają.
- Ekran ILI9341 albo ST7789 z 4-przewodowym złączem SPI, 320x240 (często opisywany jako 240x320).
- Czytnik kart SD ze złączem SPI.
- Wzmacniacz I2S MAX98357 i głośnik.
- Do 12 przycisków, opcjonalnie.

W obu przypadkach także:

- Karta SD sformatowana jako FAT32 (exFAT nie działa).
- Plik z danymi z własnej kopii gry: `hexen.wad` (sprawdzany w wersji 1.1, 20 083 672 bajty), `heretic.wad` (sprawdzany w wersji Shadow of the Serpent Riders, 14 189 976 bajtów), `doom.wad` (sprawdzany w wersji The Ultimate Doom, 12 408 292 bajty), `doom2.wad` (sprawdzany w wersji 1.666, 14 943 400 bajtów), `tnt.wad` (sprawdzany na komputerze w wersji 1.9, 18 195 736 bajtów) albo `plutonia.wad` (sprawdzany na komputerze w wersji 1.9, 17 420 824 bajty). Pliki nie są częścią projektu.
- Dla Freedoom: `freedoom1.wad` (Phase 1) albo `freedoom2.wad` (Phase 2) z darmowej paczki [Freedoom 0.13.0](https://github.com/freedoom/freedoom/releases/tag/v0.13.0). Sprawdzane na komputerze. Starsze wersje mogą nie działać.
- Dla Hacx: `hacx.wad` z darmowego [wydania 1.2](https://www.doomworld.com/idgames/themes/hacx/hacx12) (sprawdzany na komputerze, 19 321 722 bajty). Musi to być wersja 1.2, samodzielna gra. Starsze wydania wymagają pliku Dooma II i tu nie działają.
- Dla Strife: `strife1.wad` z własnej kopii gry (sprawdzany na komputerze, 28 377 364 bajty). Obok niego włóż `voices.wad` z nagranymi głosami (27 319 149 bajtów). Bez niego gra też działa, a rozmowy mają sam tekst. Wersja demonstracyjna `strife0.wad` nie działa.

## Wybór płytki

Płytkę wybiera jedno ustawienie na początku pliku [`include/config.h`](include/config.h):

```c
#define BOARD                       ESP32S3_TOUCH_LCD_1_54
```

| | `ESP32S3N16R8` (domyślnie) | `ESP32S3_TOUCH_LCD_1_54` |
|---|---|---|
| Sprzęt | płytka N16R8 i osobne moduły | Waveshare ESP32-S3-Touch-LCD-1.54 |
| Ekran | ILI9341 albo ST7789, 320x240 | ST7789, 240x240 |
| Obraz | bez skalowania | skalowany do 240x180 |
| Dźwięk | MAX98357 | kodek ES8311 |
| Przyciski | do 12, podłączane do pinów | 3 wbudowane |
| Podłączenie | [według tabel poniżej](#podłączenie) | niepotrzebne |

Wybór płytki ustawia od razu jej piny, ekran, dźwięk i przyciski. Jest wbudowany w każdy program, więc po jego zmianie skompiluj od nowa wszystkie gry i multiloader. Na karcie nie mieszaj plików `.bin` skompilowanych dla różnych płytek, bo mają one inne piny. Pliki WAD i zapisy gier są wspólne.

### Waveshare ESP32-S3-Touch-LCD-1.54

1. Ustaw `BOARD` jak wyżej.
2. Podłącz głośnik do złącza na płytce, jeśli nie jest podłączony.
3. Włóż kartę microSD z plikami WAD i podłącz płytkę kablem USB.
4. [Wgraj program](#wgrywanie-programu) i otwórz [pad na stronie WWW](#strona-www). To główne sterowanie na tej płytce.

Trzy wbudowane przyciski uzupełniają pad:

| Przycisk | GPIO | Ustawienie | W grze | W menu gry | W programie multiloader |
|---|---|---|---|---|---|
| BOOT | 0 | `BTN_PIN_LEFT` | obrót w lewo | w lewo | poprzednia gra |
| PLUS | 4 | `BTN_PIN_FIRE` | atak | wybór | uruchomienie gry |
| PWR | 5 | `BTN_PIN_MENU` | otwarcie menu | zamknięcie menu | |

- Pozostałe `BTN_PIN_...` mają wartość `-1`, czyli brak przycisku. Żeby zmienić działanie przycisków, wpisz numery 0, 4 i 5 przy innych funkcjach, a przy nieużywanych `-1`. Inne piny tej płytki są zajęte.
- Do wyboru gry w programie multiloader wystarczą te przyciski, bo lista gier przewija się w kółko. W menu gry góra i dół wymagają pada na stronie.
- Nie trzymaj BOOT przy włączaniu ani resecie, bo zamiast gry uruchomi się tryb wgrywania.
- Panel dotykowy, mikrofony, czujnik ruchu i zasilanie z baterii nie są obsługiwane. Zasilaj płytkę przez USB.

### Skalowanie i obrót obrazu

Każda płytka ma w `config.h` własne ustawienia obrazu.

**Skalowanie.** `LCD_SCALING` o wartości `1` skaluje obraz do rozmiaru `LCD_PICTURE_WIDTH` x `LCD_PICTURE_HEIGHT` i ustawia go na środku ekranu. Oryginalne proporcje to 4:3, na przykład 240x180. Przy `0` obraz nie jest skalowany, a kodu skalowania w ogóle nie ma w programie. Ekran inny niż 320x240 wymaga wartości `1`.

**Obrót.** `LCD_ROTATION` obraca obraz w prawo:

| Wartość | Obraz |
|---|---|
| `LCD_ROTATE_0` | bez obrotu |
| `LCD_ROTATE_90` | ćwierć obrotu w prawo |
| `LCD_ROTATE_180` | do góry nogami |
| `LCD_ROTATE_270` | ćwierć obrotu w lewo |

Na ekranie 320x240 obroty 90 i 270 dają ekran pionowy. Wymagają `LCD_SCALING` o wartości `1` i węższego obrazu, na przykład 240x180.

## Podłączenie

Ta część dotyczy płytki `ESP32S3N16R8` z osobnymi modułami. To są domyślne piny. Wszystkie można zmienić w [`include/config.h`](include/config.h). Połącz ze sobą masy (GND) wszystkich modułów.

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

Jeśli wejście LED w Twoim module pobiera bezpośrednio prąd podświetlenia, podłącz je przez tranzystor albo do 3V3 i ustaw `LCD_PIN_BL` na `-1`. Panel dotykowy (piny T_) nie jest używany.

Typ ekranu wybiera `LCD_DRIVER` w [`include/config.h`](include/config.h): `LCD_ILI9341` albo `LCD_ST7789`. Typ jest wbudowany w każdy program, więc po jego zmianie skompiluj od nowa wszystkie gry i multiloader:

```
pio run -e hexen -e heretic -e doom -e doom2 -e tnt -e plutonia -e freedoom1 -e freedoom2 -e hacx -e strife -e multiloader
```

Potem wgraj program ponownie, a jeśli używasz multiloadera, skopiuj nowe pliki `.bin` z katalogu `sdcard/HellBox/bin` do `HellBox/bin` na karcie.

### Czytnik kart SD

| Czytnik | ESP32-S3 |
|---|---|
| SCK / CLK | GPIO 7 |
| MOSI / DI | GPIO 38 |
| MISO / DO | GPIO 13 |
| CS | GPIO 3 |
| VCC, GND | 3V3, GND (niektóre czytniki z własnym stabilizatorem wymagają 5V) |

Na niektórych płytkach GPIO 38 zajmuje też dioda RGB. GPIO 3 jest czytany przez układ przy starcie, więc wybierz inny pin, jeśli płytka ma kłopoty z uruchomieniem.

### Wzmacniacz MAX98357 (DAC)

| Wzmacniacz | ESP32-S3 |
|---|---|
| BCLK | GPIO 5 |
| LRC | GPIO 6 |
| DIN | GPIO 4 |
| VIN, GND | 5V, GND |
| GAIN, SD | niepodłączone w typowych modułach |

### Przyciski

Każdy przycisk łączy swój GPIO z GND. Rezystory nie są potrzebne.

| Przycisk | GPIO | W grze | W menu |
|---|---|---|---|
| UP | 1 | naprzód | w górę |
| DOWN | 2 | do tyłu | w dół |
| LEFT | 42 | obrót w lewo | w lewo |
| RIGHT | 41 | obrót w prawo | w prawo |
| FIRE | 40 | atak | wybór |
| USE | 39 | otwieranie drzwi, użycie | cofnij |
| JUMP | 47 | Hexen, Strife: skok, Heretic: lot w górę, Doom: nieużywany | |
| STRAFE | 8 | trzymany: lewo i prawo to krok w bok | |
| WEAPON | 18 | następna broń | |
| INV_NEXT | 17 | następny przedmiot, Doom: poprzednia broń | |
| INV_USE | 16 | użycie wybranego przedmiotu, Doom: nieużywany | |
| MENU | 15 | otwarcie menu | zamknięcie menu |

- „Doom” w tabelach tego opisu oznacza też inne gry na jego silniku: Doom II, TNT: Evilution, The Plutonia Experiment, Freedoom i Hacx.
- STRAFE + MENU pokazuje mapę.
- W Hereticu STRAFE + JUMP to lot w dół. Lot działa po użyciu skrzydeł (Wings of Wrath).
- W Strife STRAFE + JUMP pokazuje bieżącą misję, dopóki trzymasz przyciski.
- Na ekranie tytułowym i podczas pokazu dowolny przycisk otwiera menu.
- Jeśli nie masz przycisków, ustaw `BUTTONS_ENABLED` na `false`. Jeśli nie masz któregoś z nich, ustaw jego pin na `-1`.

## Konfiguracja

Wszystkie ustawienia są w pliku [`include/config.h`](include/config.h). Po zmianie wgraj program ponownie. Najważniejsze z nich:

| Ustawienie | Znaczenie |
|---|---|
| `BOARD` | [model płytki](#wybór-płytki): `ESP32S3N16R8` (domyślny) albo `ESP32S3_TOUCH_LCD_1_54` |
| `LCD_PIN_...`, `SD_PIN_...`, `I2S_PIN_...`, `BTN_PIN_...` | numery pinów, `BTN_PIN_...` o wartości `-1` = brak przycisku |
| `LCD_DRIVER` | typ ekranu: `LCD_ILI9341` albo `LCD_ST7789` |
| `LCD_SCALING`, `LCD_PICTURE_WIDTH`, `LCD_PICTURE_HEIGHT`, `LCD_ROTATION` | [skalowanie i obrót obrazu](#skalowanie-i-obrót-obrazu) |
| `LCD_COLOR_BGR`, `LCD_INVERT_COLORS` | zmień je, jeśli kolory są złe |
| `WIFI_ENABLED`, `WIFI_SSID`, `WIFI_PASSWORD` | Wi-Fi i Twoja sieć domowa |
| `WIFI_DEVICE_NAME` | nazwa urządzenia widoczna w routerze, domyślnie `HellBox` |
| `WIFI_OWN_SSID`, `WIFI_OWN_PASSWORD` | nazwa (SSID) i hasło sieci tworzonej przez urządzenie, domyślnie `HellBox` bez hasła |
| `WEB_LANGUAGE` | język strony WWW i menu programu multiloader: `PL` (polski), `EN` (angielski), `ES` (hiszpański), `CS` (czeski), `FR` (francuski), `DE` (niemiecki) albo `RU` (rosyjski). Konsola zawsze pisze po angielsku |
| `WEB_PAD_ANALOG` | `true` = analogowa gałka na stronie: lekkie wychylenie obraca powoli, pełne szybko; `false` = każde wychylenie obraca tak samo szybko. Suwak czułości obrotu działa w obu przypadkach. |
| `MULTILOADER_QR_CARD` | `true` = multiloader zaczyna od [karty z kodem QR](#multiloader-menu-gier) adresu pada; `false` = zaczyna od gier. Wymaga `WIFI_ENABLED` `true`. |
| `BUTTONS_ENABLED` | fizyczne przyciski |
| `SOUND_DRIVER` | układ dźwięku: `SOUND_MAX98357` albo `SOUND_ES8311`, ustawiany razem z płytką |
| `SOUND_VOLUME`, `MUSIC_ENABLED` | ogólna głośność i muzyka |
| `MAIN_DIR` | katalog na karcie ze wszystkimi plikami programu, domyślnie `HellBox`. Po zmianie skompiluj od nowa wszystkie gry i multiloader i zmień nazwę katalogu na karcie. |
| `HEXEN_WAD_PATH`, `HERETIC_WAD_PATH`, `DOOM_WAD_PATH`, `DOOM2_WAD_PATH`, `TNT_WAD_PATH`, `PLUTONIA_WAD_PATH`, `FREEDOOM1_WAD_PATH`, `FREEDOOM2_WAD_PATH`, `HACX_WAD_PATH`, `STRIFE_WAD_PATH` | pliki z danymi gier na karcie |
| `LOG_MEMORY`, `LOG_CPU` | statystyki w konsoli |

Opis każdego pola jest w [SOURCE.pl.md](SOURCE.pl.md#config-pl). Nie publikuj pliku `config.h` z hasłem do swojej sieci Wi-Fi.

## Wgrywanie programu

1. Zainstaluj [Visual Studio Code](https://code.visualstudio.com/) z dodatkiem [PlatformIO](https://platformio.org/install/ide?install=vscode).
2. Otwórz katalog projektu. Źródła Chocolate Doom muszą być w nim w katalogu `chocolate-doom-chocolate-doom-3.1.1`. Jeśli ich nie ma, pobierz [źródła wydania 3.1.1](https://github.com/chocolate-doom/chocolate-doom/releases/tag/chocolate-doom-3.1.1) i rozpakuj je tam.
3. W `include/config.h` ustaw [swoją płytkę](#wybór-płytki) i sprawdź pozostałe ustawienia.
4. Skopiuj pliki WAD wybranych gier, na przykład `hexen.wad` albo `freedoom1.wad`, do katalogu `HellBox/wad` na karcie SD i włóż kartę. Nazwę `HellBox` ustawia `MAIN_DIR` w `config.h`.
5. Podłącz płytkę kablem USB, [wybierz grę](#wybór-gry) i kliknij **Upload** w PlatformIO albo uruchom jedno z tych poleceń:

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

   Pierwsza kompilacja trwa dłużej, bo PlatformIO pobiera ESP-IDF.
6. Jeśli wgrywanie się nie zaczyna, przytrzymaj przycisk BOOT, naciśnij RESET, puść BOOT i spróbuj jeszcze raz. Na płytce Waveshare odłącz kabel USB i podłącz go ponownie, trzymając BOOT.

Przy pierwszym uruchomieniu program kopiuje grafikę i dźwięki z karty do pamięci flash. Trwa to około 1-3 minut, a postęp pokazuje pasek na dole obrazu tytułowego. Następne uruchomienia pomijają ten krok. Karta musi zostać w czytniku podczas gry.

### Wybór gry

Każda gra to osobne środowisko PlatformIO: `hexen`, `heretic`, `doom`, `doom2`, `tnt`, `plutonia`, `freedoom1`, `freedoom2`, `hacx` albo `strife`. W Visual Studio Code kliknij nazwę środowiska na niebieskim pasku na dole (na przykład `env:hexen`) i wybierz inne, a potem kliknij **Upload**. Bez wyboru używane jest `hexen`.

- We flash mieści się jedna gra naraz, dlatego po zmianie gry pierwsze uruchomienie znowu kopiuje jej dane z karty.
- Zapisy i ustawienia gier są osobno, na karcie w katalogu o nazwie środowiska, na przykład `doom2`.
- Ustawienia Wi-Fi są wspólne dla wszystkich gier.
- W pliku `tnt.wad` o rozmiarze 18 195 736 bajtów żółty klucz na tajnym poziomie MAP31 pojawia się tylko w grze sieciowej. To błąd tego wydania gry.
- Freedoom nie mieści się w całości we flash. Większość dźwięków, a w Phase 2 także część obrazów podłóg, jest czytana z karty przy pierwszym użyciu, więc gra może na chwilę przyciąć.
- Hacx mieści się we flash w całości, gdy jest wgrany jako pojedyncza gra. W programie multiloader z karty są czytane większość utworów muzyki, dwa dźwięki i obrazy na cały ekran.
- Strife nie mieści się w całości we flash. Z karty są czytane głosy, portrety postaci i obrazy na cały ekran, a w programie multiloader także część muzyki i największe dźwięki, więc gra może na chwilę przyciąć, na przykład na początku rozmowy.
- Nowa gra w Strife zaczyna się od wyboru miejsca na zapis i nazwania postaci. Program sam wpisuje nazwę, na przykład `PLAYER 1`, więc wystarczy jeszcze raz nacisnąć STRZAŁ. Nazwę można zmienić z [konsoli](#konsola).
- Strife pokazuje tekst wszystkich rozmów. Aby tam, gdzie jest nagrany głos, słyszeć sam głos, ustaw `show_talk` na `0` w pliku `HellBox/save/strife/strife.cfg` na karcie. Plik pojawia się po zmianie dowolnego ustawienia w menu.
- Silnik zna też `doom1.wad` (wersja demonstracyjna Dooma, ustaw go w `DOOM_WAD_PATH`). Ten plik nie był tu sprawdzany. Dla jego zapisów ustaw osobny katalog, bo nie pasują do innych gier.

### Multiloader: menu gier

Środowisko `multiloader` zamiast jednej gry wgrywa menu wszystkich dziesięciu gier. Każda gra to plik programu i plik WAD na karcie SD, więc grę zmienia się bez komputera. Menu pokazuje tylko te gry, których pliki WAD są na karcie.

1. Skompiluj gry. Każda kompilacja zapisuje program w katalogu `sdcard/HellBox/bin` projektu, na przykład `sdcard/HellBox/bin/doom.bin`. Wszystkie gry naraz (pomiń te, których nie masz):

   ```
   pio run -e hexen -e heretic -e doom -e doom2 -e tnt -e plutonia -e freedoom1 -e freedoom2 -e hacx -e strife
   ```
2. Skopiuj cały katalog `sdcard/HellBox` do głównego katalogu karty SD i włóż pliki WAD do `HellBox/wad`. Nie zmieniaj nazw plików. Karta wygląda wtedy tak:

   ```
   HellBox/
     bin/    doom.bin, hexen.bin, ...
     wad/    doom.wad, hexen.wad, ...
     save/   zapisy i ustawienia, tworzą je gry
   ```
3. Wgraj menu: `pio run -e multiloader -t upload -t monitor` albo wybierz `env:multiloader` w Visual Studio Code.

Menu pokazuje jedną grę naraz. PRAWO albo DÓŁ to następna gra, LEWO albo GÓRA poprzednia, a STRZAŁ uruchamia grę. W konsoli portu szeregowego służą do tego strzałki i Enter.

Pierwszą kartą po włączeniu jest kod QR z adresem strony z padem. Zeskanuj go telefonem połączonym z siecią, której nazwa jest nad kodem. Przyciski lewo i prawo przechodzą do gier, a karta z kodem jest między ostatnią a pierwszą grą. Gdy urządzenie łączy się z siecią domową, zamiast kodu jest komunikat. Kod ma największy rozmiar, jaki mieści się na ekranie wybranym w `config.h`. Kartę wyłącza `MULTILOADER_QR_CARD` ustawione na `false`.

- Menu pojawia się zawsze po włączeniu zasilania, po RESET i po wybraniu **Quit Game** w menu gry. Gdy gra się zawiesi, naciśnij RESET.
- Po włączeniu zaznaczona jest ostatnio uruchomiona gra, więc aby zagrać w nią znowu, wystarczy STRZAŁ. Gdy włączona jest karta z kodem QR, najpierw naciśnij lewo albo prawo: pierwsze naciśnięcie po włączeniu pokazuje tę grę.
- Po zmianie gry najpierw kopiuje się do flash jej program, a potem gra kopiuje swoje dane. Ponowne uruchomienie tej samej gry niczego nie kopiuje.
- Po zmianie kodu albo `config.h` skompiluj gry ponownie i skopiuj nowe pliki `.bin` na kartę. Ustawienia Wi-Fi zapisane na stronie WWW są wspólne dla menu i gier.
- Wgranie pojedynczej gry przez USB zastępuje multiloader i odwrotnie. Zapisy gier zostają na karcie.

## Strona WWW

Strona działa w każdej nowej przeglądarce na telefonie, tablecie i komputerze. Jej adres wypisuje konsola po połączeniu, na przykład `web pad: http://192.168.1.50`. Urządzenie znajdziesz też w routerze pod nazwą `HellBox`.

Gdy sieć domowa nie jest ustawiona albo nie uda się z nią połączyć przez 15 sekund, urządzenie tworzy własną otwartą sieć `HellBox`. Połącz z nią telefon i otwórz <http://192.168.4.1>.

### Zakładka PAD

Gałka:

<img src="images/web-pad-pl.png" width="780" alt="Pad na stronie WWW">

Krzyżak (przycisk „krzyżak” na górze):

<img src="images/web-pad-cross-pl.png" width="780" alt="Pad na stronie WWW z krzyżakiem">

W Hereticu zamiast SKOKU pad ma dwa przyciski lotu:

<img src="images/web-pad-heretic-pl.png" width="780" alt="Pad na stronie WWW w Hereticu">

W Strife pad ma SKOK, a obok niego przycisk MISJA, który pokazuje bieżącą misję, dopóki go trzymasz.

Doom i inne gry na jego silniku nie mają skoku, lotu ani przedmiotów. Ich pad ma za to przycisk poprzedniej broni:

<img src="images/web-pad-doom-pl.png" width="780" alt="Pad na stronie WWW w Doomie">

| Element | Działanie |
|---|---|
| Gałka | chodzenie, płynny obrót (lekkie wychylenie obraca powoli, pełne szybko), poruszanie się po menu |
| Krzyżak | ruch i obrót w 8 kierunkach, poruszanie się po menu |
| CZUŁOŚĆ OBROTU | suwak od 30 do 100%: jak szybko obraca pełne wychylenie gałki |
| STRZAŁ | atak, w menu wybór |
| UŻYJ | otwieranie drzwi, w Strife także rozpoczęcie rozmowy, w menu cofnij |
| SKOK | skok (tylko w Hexenie i Strife) |
| LOT w górę / w dół | lot na skrzydłach (tylko w Hereticu) |
| MISJA | trzymany pokazuje bieżącą misję (tylko w Strife) |
| KROK W BOK | dotknięcie włącza albo wyłącza krok w bok |
| BROŃ | następna broń, w Doomie także poprzednia |
| PRZEDMIOT następny / użyj | wybór i użycie przedmiotu (nie w Doomie) |
| MAPA | pokazanie albo ukrycie mapy |
| MENU | otwarcie albo zamknięcie menu |

- Można trzymać kilka przycisków naraz, więc da się jednocześnie iść i walczyć.
- Przyciski na górze przełączają gałkę i krzyżak, zamieniają strony i włączają pełny ekran. Przeglądarka pamięta układ.
- Safari na iPhonie nie pozwala stronie włączyć pełnego ekranu. Dodaj pad do ekranu początkowego (Udostępnij, w nowszym Safari najpierw przycisk •••) i otwieraj go z tej ikony: znika wtedy pasek przeglądarki. Przycisk pełnego ekranu przypomina o tym. Ikona działa, dopóki urządzenie ma ten sam adres.
- Suwak CZUŁOŚĆ OBROTU zmienia tylko obrót gałką. Chodzenie, krok w bok, krzyżak i fizyczne przyciski mają stałą prędkość. Przeglądarka pamięta ustawienie, na początku jest to 70%. 100% to pełna prędkość obrotu w biegu z gry.
- Strona sama układa przyciski dla działającej gry, także wtedy, gdy multiloader uruchomi inną grę albo wróci menu. Trwa to kilka sekund. Przycisk &#8635; od razu łączy się z urządzeniem ponownie.
- Na dole strony jest numer wersji programu.
- Napis „online” oznacza, że strona ma połączenie z urządzeniem. Gdy telefon straci połączenie, przyciski są puszczane po sekundzie.
- Na komputerze strona czyta też klawiaturę: strzałki, Ctrl lub Enter = STRZAŁ, Spacja lub Backspace = UŻYJ, J = SKOK (w Hereticu J = LOT w górę, K = LOT w dół, w Strife K = MISJA), Shift (trzymany) = KROK W BOK, W = BROŃ, E = PRZEDMIOT następny (w Doomie poprzednia broń), Q = PRZEDMIOT użyj, Tab = MAPA, Esc = MENU.

### Zakładka WIFI

<img src="images/web-wifi-pl.png" width="293" alt="Ustawienia Wi-Fi">

- Pokazuje bieżącą sieć, adres i siłę sygnału.
- Szuka sieci i łączy się z wybraną albo tworzy własną sieć urządzenia.
- Zmienia hasło, nazwę urządzenia i nazwę jego własnej sieci oraz restartuje urządzenie.
- Ustawienia są zapisywane w urządzeniu i mają pierwszeństwo przed `config.h`, dopóki nie zmienisz w nim wartości dotyczących sieci.
- Działają tylko sieci 2,4 GHz.

Strona nie ma logowania. Może ją otworzyć każdy w tej samej sieci, więc używaj jej tylko w sieci, której ufasz.

## Konsola

Otwórz monitor portu szeregowego (115200 bodów) w PlatformIO albo uruchom `pio device monitor`. Można w nim grać z klawiatury:

| Klawisz | Działanie |
|---|---|
| Strzałki | ruch i obrót, poruszanie się po menu |
| Enter | wybór w menu; w grze: użycie wybranego przedmiotu |
| Esc | otwarcie albo zamknięcie menu |
| Backspace | cofnij w menu; w grze: użycie po jednej sztuce każdego przedmiotu (Hexen) albo Księgi Mocy (Heretic), wyrzucenie wybranego przedmiotu (Strife) |
| F | atak |
| Spacja | otwieranie drzwi, użycie |
| J | skok (Hexen, Strife) albo lot w górę (Heretic) |
| K | lot w dół (Heretic) albo lista kluczy (Strife) |
| W, Z, Q, H | tylko w Strife: misja, broń i statystyki, nazwa wybranego przedmiotu, użycie apteczki |
| `,` i `.` | krok w lewo i w prawo |
| `1` - `4` (Hexen), `1` - `7` (Heretic, Doom), `1` - `8` (Strife) | wybór broni |
| `[` i `]` | wybór przedmiotu |
| Tab | mapa |
| Y / N | odpowiedź na pytania gry |

Terminal nie informuje o puszczeniu klawisza, dlatego każdy klawisz jest trzymany przez 0,2 sekundy. Do prób to wystarcza, ale do grania lepszy jest pad na stronie albo przyciski.

Co 5 sekund konsola pokazuje stan programu, na przykład:

```
Game: 34.2 fps, free game memory: 4375 KB
  Core 0: 85% (game 85%)
  Core 1: 30% (display 14%, music 10%, audio 2%, wifi 1%)
  SRAM : free 42 KB, largest block 31 KB, minimum: recent 42 KB, since start 42 KB
```

Kolejne linie to: liczba klatek i wolna pamięć gry, obciążenie rdzenia 0 i 1 z podziałem na zadania oraz wolna pamięć wewnętrzna.

## Rozwiązywanie problemów

| Problem | Co zrobić |
|---|---|
| `SD card: ...` w konsoli | sprawdź połączenia i format FAT32, zmniejsz `SD_SPI_KHZ` |
| `File /sdcard/HellBox/wad/hexen.wad: ...` (albo `heretic.wad`, `doom.wad`, `doom2.wad` i tak dalej) | plik musi być w katalogu `HellBox/wad` na karcie (`MAIN_DIR` w `config.h`) i mieć dokładnie taką nazwę |
| `brak plików` w menu programu multiloader | w `HellBox/bin` na karcie nie ma programu tej gry, na przykład `tnt.bin` |
| Gry nie ma w menu programu multiloader | jej plik WAD musi być w katalogu `HellBox/wad` na karcie i mieć nazwę z `config.h` |
| `Plik programu jest uszkodzony` | skompiluj grę ponownie i jeszcze raz skopiuj jej plik `.bin` na kartę |
| `libhexen.a: No such file` albo podobny błąd po aktualizacji projektu | usuń katalog `.pio/build` i skompiluj ponownie |
| Biały albo czarny ekran | sprawdź `BOARD`, `LCD_DRIVER`, połączenia ekranu i pin RESET |
| Gra z karty nie rusza po zmianie płytki | jej plik `.bin` jest dla innej płytki, skompiluj go ponownie i skopiuj na kartę |
| Kompilacja kończy się błędem `needs LCD_SCALING 1` | rozmiar albo obrót ekranu wymaga [skalowania](#skalowanie-i-obrót-obrazu) |
| Nie ma dźwięku, a w konsoli jest `Sound disabled` | układ dźwięku się nie uruchomił, sprawdź `BOARD` i `SOUND_DRIVER` |
| Obraz jest do góry nogami albo bokiem | zmień `LCD_ROTATION` |
| Obraz jest odbiciem lustrzanym | zmień `LCD_MIRROR_X` w bloku swojego ekranu |
| Czerwony i niebieski są zamienione | zmień `LCD_COLOR_BGR` w bloku swojego ekranu |
| Obraz wygląda jak negatyw | zmień `LCD_INVERT_COLORS` w bloku swojego ekranu |
| Zakłócenia obrazu | zmniejsz `LCD_SPI_HZ` do 20 MHz, użyj krótszych przewodów |
| `GPIO ... is low at startup` | przycisk jest wciśnięty albo jego pin jest zwarty do masy |
| `check the password` | złe hasło Wi-Fi |
| Strona się nie otwiera | telefon musi być w tej samej sieci co urządzenie |

## Prawa i licencje

- Kod tego projektu (katalogi `src`, `include`, `components/chocolate_doom/port` i `components/chocolate_doom/shim` oraz pliki budowania): GNU GPL w wersji 2 lub nowszej, tekst w pliku [LICENSE](LICENSE). Część plików w `port` powstała na podstawie Chocolate Doom, do którego prawa mają id Software, Raven Software, Simon Howard i inni autorzy.
- [Chocolate Doom](https://github.com/chocolate-doom/chocolate-doom) i emulator DBOPL z DOSBoxa: GNU GPL w wersji 2 lub nowszej. Program zawiera ich kod. Projekt udostępnia tylko źródła, bez gotowych programów (`.bin`).
- Sterownik `esp_lcd_ili9341` firmy Espressif: Apache 2.0, tekst w pliku [license.txt](components/esp_lcd_ili9341/license.txt).
- [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32/COPYRIGHT.html) firmy Espressif: głównie Apache 2.0. Nie jest częścią projektu, pobiera go PlatformIO.
- Czcionka menu programu multiloader (`src/font.h`) powstała z DejaVu Sans Bold. Tekst licencji: [licenses/DejaVu.txt](licenses/DejaVu.txt).
- Gry Doom (1993) i Doom II (1994) stworzyło id Software. Grę TNT: Evilution (1996) stworzył TeamTNT, a The Plutonia Experiment (1996) Dario i Milo Casali; obie wydało id Software. Gry Heretic (1994) i Hexen: Beyond Heretic (1995) stworzyło Raven Software, a wydało id Software. Gry, ich dane i nazwy należą do ich właścicieli. Projekt nie jest powiązany z id Software, Raven Software ani właścicielami tych gier i nie jest przez nich wspierany.
- [Freedoom](https://freedoom.github.io/) tworzą autorzy projektu Freedoom, jest dostępny na licencji BSD. Pokazane tu obrazy z Freedoom zawierają jego grafikę: Copyright © 2001-2024 Contributors to the Freedoom project. Tekst licencji: [licenses/Freedoom.txt](licenses/Freedoom.txt).
- Hacx: Twitch 'n Kill (1997) stworzyło Banjo Software, a samodzielne [wydanie 1.2](https://www.doomworld.com/idgames/themes/hacx/hacx12) przygotowali Xaser i Blzut3. Według opisu wydania można je swobodnie rozpowszechniać, ale nie wolno na nim zarabiać. Projekt nie zawiera pliku `hacx.wad`.
- Grę Strife: Quest for the Sigil (1996) stworzyło Rogue Entertainment, a wydało Velocity. Gra, jej dane i nazwa należą do ich właścicieli. Projekt nie jest z nimi powiązany ani przez nich wspierany i nie zawiera plików `strife1.wad` i `voices.wad`.

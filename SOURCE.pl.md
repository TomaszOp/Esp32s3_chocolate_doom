# Hexen, Heretic, Doom, Strife i inne gry na ESP32-S3: opis techniczny

[English](SOURCE.md) | **Polski** | Co umożliwia program i jak go używać: [README.pl.md](README.pl.md)

Spis treści: [Podstawy](#podstawy) · [Zmiany](#pl-changes) · [Gry](#gry-w-jednym-projekcie) · [Multiloader](#pl-multiloader) · [Moduły](#pl-modules) · [Zadania i pamięć](#pl-tasks) · [Uruchamianie](#uruchamianie) · [Pliki](#pliki) · [config.h](#config-pl) · [Interfejs WWW](#interfejs-www-api) · [Rozwijanie programu](#rozwijanie-programu)

## Podstawy

- Silnik: Chocolate Doom 3.1.1, tylko części potrzebne dla silników gier Hexen, Heretic, Doom i Strife.
- Framework: ESP-IDF 6.1.1 przez PlatformIO (`platformio/espressif32@9.0.0`), bez Arduino.
- **Źródła silnika nie są zmienione.** Tylko Freedoom, Hacx i Strife są kompilowane ze zmienioną kopią jednego pliku, patrz [Gry](#gry-w-jednym-projekcie). Pliki zależne od komputera PC i biblioteki SDL2 zastępują nowe, z katalogu `components/chocolate_doom/port`.
- Silnik rozmawia ze sprzętem tylko przez funkcje z `game_port.h`. Funkcje zaczynające się od `port_` dostarcza program z katalogu `src`, a od `game_` silnik.

```
przyciski, strona WWW, konsola
            |
            v
  src/  (sprzęt, Wi-Fi, uruchamianie)
            |   game_port.h
            v
  components/chocolate_doom/port  (zamienniki plików i_*.c)
            |
            v
  chocolate-doom-chocolate-doom-3.1.1  (niezmieniony silnik gry)
```

<a id="pl-changes"></a>

## Zmiany w stosunku do Chocolate Doom

| Obszar | Chocolate Doom na PC | Ten port |
|---|---|---|
| Obraz | Okno SDL2 ze skalowaniem | Klatka 320x200 jest kopiowana i wysyłana przez SPI i DMA w osobnym zadaniu. Przy `LCD_SCALING` 0 obraz nie jest skalowany, a nad i pod nim jest po 20 czarnych linii. Przy 1 jest skalowany do `LCD_PICTURE_WIDTH` x `LCD_PICTURE_HEIGHT`. |
| Efekty dźwiękowe | SDL2_mixer | Własny mikser z 16 kanałami, mono, 22 050 Hz, wyjście przez I2S. |
| Muzyka | Dokładny emulator OPL3 (Nuked) | Szybszy emulator DBOPL (OPL2). Nuked zająłby cały rdzeń. Odtwarzacz utworów z silnika jest niezmieniony. |
| Tymczasowe pliki muzyki | Pliki na dysku | Trzymane w pamięci. CMake podmienia odtwarzaczowi funkcje plikowe. |
| Plik WAD | Czytany z dysku | Duszki, tekstury, podłogi, dźwięki i inne często używane dane są raz kopiowane do flash i czytane wprost stamtąd. Reszta jest czytana z karty SD. Freedoom nie mieści się w całości, więc większość jego dźwięków zostaje na karcie. W Strife zostają na niej głosy i portrety. |
| Wejście | Klawiatura, mysz, pad | Przyciski i pad WWW udają joystick, który menu każdej gry w pełni obsługuje. Znaki z konsoli są zamieniane na klawisze. |
| Ustawienia | Zapis przy wyjściu z gry | Także 1,5 sekundy po zmianie w menu, bo płytkę zwykle po prostu się wyłącza. |
| Pamięć silnika | Przydzielana przez system | Jeden duży blok w PSRAM. Większość zmiennych silnika też jest w PSRAM, a kod rysujący obraz w szybkim wewnętrznym RAM-ie. |
| Wyjście i błędy | Powrót do systemu | Wyjście z gry restartuje płytkę. Po błędzie komunikat powtarza się w konsoli. |
| Ekrany tekstowe Heretica na początku oraz Heretica, Dooma i Strife na końcu | Tryb tekstowy PC | Pominięte. Na początku widać obraz tytułowy z paskiem postępu. |
| Gra sieciowa, ekran startowy Hexena 640x480, mysz, zrzuty ekranu PNG | Dostępne | Pominięte. |

Jak działa podmiana bez zmieniania silnika:

- `components/chocolate_doom/CMakeLists.txt` wymienia kompilowane pliki silnika. Nie ma wśród nich wersji dla PC, m.in. `i_video.c`, `i_sound.c`, `i_system.c`, `i_input.c`, `net_sdl.c`, `opl.c` i `w_file_stdc.c`.
- `components/chocolate_doom/shim` zawiera minimalne nagłówki SDL2, dzięki którym silnik kompiluje się bez SDL2.
- Opcja linkera `--wrap=W_AddFile` pozwala wskazać silnikowi dane we flash.
- `linker.lf` decyduje, który kod i które zmienne silnika trafiają do wewnętrznego RAM-u, PSRAM albo flash.

## Gry w jednym projekcie

Projekt zawiera dziesięć gier na czterech silnikach. Grę wybiera się przy budowaniu programu. Każde środowisko PlatformIO (`hexen`, `heretic`, `doom`, `doom2`, `tnt`, `plutonia`, `freedoom1`, `freedoom2`, `hacx`, `strife`) przekazuje swoją nazwę do CMake w zmiennej `GAME`.

| Element | Jak zależy od gry |
|---|---|
| Silnik | `components/chocolate_doom/CMakeLists.txt` kompiluje wspólne pliki Chocolate Doom i katalog `src/hexen`, `src/heretic`, `src/doom` albo `src/strife`. Doom II, TNT, Plutonia, Freedoom i Hacx używają silnika `src/doom`. |
| Freedoom | Jego poziomy są większe, niż pozwala oryginalny Doom. `CMakeLists.txt` kompiluje kopię `r_plane.c` z `MAXVISPLANES` podniesionym ze 128 do 384, a `doom_esp.c` wyłącza limit rozmiaru zapisu gry. |
| Hacx | Zmiany względem Dooma II są w lumpie `DEHACKED` w pliku WAD. Silnik wczytuje go sam, gdy plik nazywa się `hacx.wad`, i zmienia tabele skopiowane do PSRAM. Hacx dostaje te same wyższe limity co Freedoom, bo zapisy MAP08 i MAP12 mogą przekroczyć limit Dooma, a płaszczyzn bywa do 120 na 128. |
| Strife | Płaszczyzn bywa do 169 na 200, więc też dostaje limit 384. Silnik zwalnia skrypty rozmów przez `Z_Free()`, także te czytane z flash, a obrazów przejścia między ekranami nie zwalnia nigdy. `CMakeLists.txt` podmienia te wywołania na funkcje z `strife_esp.c`, bez zmieniania silnika. Plik `voices.wad` silnik wczytuje sam z katalogu pliku `strife1.wad` i zawsze czyta go z karty. |
| `GAME_HEXEN`, `GAME_HERETIC`, `GAME_DOOM`, `GAME_STRIFE` | Definiuje je główny `CMakeLists.txt`, są widoczne w całym programie. Doom II ma jednocześnie `GAME_DOOM` i `GAME_DOOM2`, a podobnie TNT, Plutonia, Freedoom i Hacx, na przykład `GAME_DOOM` i `GAME_TNT`. |
| `GAME_NAME` | Nazwa gry w `game_port.h`, używana w logu i na stronie WWW. |
| Dane i zapisy | Osobne pliki i katalogi na karcie, ustawiane w `config.h`. Kopia we flash należy do gry uruchomionej jako ostatnia. |
| Przyciski | Przycisk 6 to skok w Hexenie i Strife oraz lot w górę w Hereticu. Przycisk 12 to lot w dół w Hereticu i bieżąca misja w Strife. Strife czyta misję i przedmioty tylko z klawiatury, więc `i_input_esp.c` zamienia te przyciski na klawisze. Wpisuje też nazwę postaci, bez której nowa gra się nie zaczyna. W grach na silniku Dooma przycisk 9 to poprzednia broń, a przyciski 6 i 10 są nieużywane. |
| Obraz tytułowy | W Hexenie i Hereticu same piksele, w Strife i grach na silniku Dooma format kolumnowy. `title.c` czyta oba. |
| Dźwięki | Lumpy z dźwiękami Strife i gier na silniku Dooma mają przedrostek `ds`, patrz `i_sound_esp.c`. |
| `heretic_esp.c`, `doom_esp.c`, `strife_esp.c` | Kompilowane tylko dla danego silnika. Silnik zmienia niektóre tabele (`mobjinfo`, w Doomie i Strife także `states`), więc są kopiowane z flash do PSRAM. |

Pozostałe moduły, czyli ekran, dźwięk, karta SD i Wi-Fi, są takie same we wszystkich grach.

<a id="pl-multiloader"></a>

## Multiloader (menu gier)

Środowisko `multiloader` buduje menu (`menu.c`) zamiast gry. Używa tych samych modułów ekranu, karty, przycisków i Wi-Fi, ale nie ma silnika gry ani dźwięku. Zamiast nazwy gry zdefiniowane jest `GAME_MULTILOADER`. Menu zna wszystkie dziesięć gier (tabela `games` w `menu.c`) i pokazuje te, których pliki WAD są na karcie.

| Partycja flash (`partitions_multi.csv`) | Rozmiar | Zawartość |
|---|---|---|
| `nvs`, `phy_init` | 28 KB | to samo co przy pojedynczej grze |
| `factory` | 1,25 MB | menu |
| `ota_0` | 2 MB | program wybranej gry, kopiowany z karty |
| `otadata` | 8 KB | który program uruchomić |
| `wad` | 12,6 MB | kopia danych z WAD-u gry |

- **Jeden program gry dla obu trybów.** Gra znajduje partycję `wad` po nazwie, a program ESP32-S3 działa z dowolnego miejsca we flash. Plik `.bin` na kartę to więc zwykły `firmware.bin`, zapisywany w `sdcard/HellBox/bin` przez `copy_game_bin.py`.
- **Kopiowanie.** `slot.c` porównuje sumę kontrolną z końca pliku z programem w `ota_0` i kopiuje plik tylko wtedy, gdy są różne. Po skopiowaniu suma jest też sprawdzana.
- **Powrót do menu.** Program startowy (bootloader) jest zbudowany z `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`. Uruchamia wybraną grę raz i czeka, aż ta potwierdzi, że działa. Gry nigdy tego nie robią, więc po każdym restarcie wraca program z `factory`, czyli menu. Nie wymaga to kodu w grach, dlatego działa też wtedy, gdy gra się zawiesi.
- **Ostatnia gra.** Przed uruchomieniem gry menu zapisuje jej nazwę w NVS (grupa `menu`, klucz `last`), a przy następnym starcie ją zaznacza.
- **Karta z kodem QR.** Gdy `MULTILOADER_QR_CARD` ma wartość `true` i działa strona WWW, menu zaczyna od `qrcard.c`. Karta co pół sekundy sprawdza stan sieci i rysuje się od nowa po jego zmianie. Rysuje w pikselach ekranu (`lcd_show_screen()`), bez skalowania, żeby wszystkie moduły kodu były równe. Kod tworzy `qr.c`: zawsze wersja 2-M, w której mieści się każdy adres IPv4.
- **Obrazy.** Menu czyta obrazy tytułowe z plików WAD (`title.c`), więc w programie nie ma grafiki z gier.
- **Strona WWW.** Strona co sekundę pyta o nazwę działającego programu (pusta wiadomość na `/ws`) i układa dla niego przyciski.
- **Ustawienia.** `sdkconfig.multi.defaults` dodaje do `sdkconfig.defaults` podział flash i opcję programu startowego.

<a id="pl-modules"></a>

## Moduły logiczne

| Moduł | Pliki | Za co odpowiada |
|---|---|---|
| Uruchamianie | `main.c`, `title.c` | Uruchamia sprzęt we właściwej kolejności, pokazuje obraz tytułowy i postęp, uruchamia grę. |
| Menu gier | `menu.c`, `qrcard.c`, `qr.c`, `slot.c`, `text.c` | Multiloader: kod QR z adresem pada, wybór gry, kopiowanie jej programu do flash i uruchamianie. |
| Połączenie z silnikiem | `port.c`, `game_port.h` | Łączy silnik z pozostałymi modułami. |
| Ekran | `lcd.c`, `i_video_esp.c` | Klatki, paleta, wysyłanie obrazu do ekranu. |
| Dźwięk i muzyka | `audio.c`, `i_sound_esp.c`, `i_music_esp.c`, `opl_esp.c`, `dbopl` | Miksowanie efektów, emulacja OPL2, wyjście do MAX98357 albo ES8311. |
| Dane gry | `sdcard.c`, `wad.c`, `wadpack.c`, `wadflash.c`, `w_file_esp.c`, `file_read.c` | Karta SD, odczyt WAD-u i jego kopia we flash. |
| Wejście | `buttons.c`, `webpad.c`, `i_input_esp.c` | Przyciski, pad WWW i konsola zamieniane na zdarzenia gry. |
| Wi-Fi | `wifi.c` | Sieć domowa, własna sieć, ustawienia zapisane w NVS. |
| Serwer WWW | `webpad.c`, `web/index.html`, `language.c`, `lang` | Strona z padem i ustawieniami Wi-Fi, języki strony. |
| Ustawienia gry | `i_settings_esp.c` | Samoczynny zapis ustawień z menu na karcie. |
| System | `i_system_esp.c`, `net_esp.c`, `heretic_esp.c`, `doom_esp.c`, `strife_esp.c` | Pamięć gry, wyjście, błędy, wyłączona gra sieciowa. |
| Diagnostyka | `cpuload.c`, `memlog.c` | Obciążenie rdzeni i pamięć w konsoli. |
| Konfiguracja | `include/config.h` | Wszystkie ustawienia płytki i programu. |
| Silnik gry | `chocolate-doom-chocolate-doom-3.1.1` | Zasady gier, poziomy, rysowanie, menu. |

<a id="pl-tasks"></a>

## Zadania i pamięć

| Zadanie | Rdzeń | Priorytet | Praca |
|---|---|---|---|
| `game` | 0 | 4 | cała gra: zasady i rysowanie |
| `audio` | 1 | 10 | miksowanie dźwięku i wysyłanie do I2S |
| serwer WWW | 1 | 6 | strona i pad |
| `display` | 1 | 5 | przeliczanie kolorów i wysyłanie klatki |
| `music` | 1 | 4 | liczenie muzyki z zapasem ok. 190 ms |
| Wi-Fi i sieć | 1 | ustala ESP-IDF | radio i TCP/IP |

| Partycja flash | Rozmiar | Zawartość |
|---|---|---|
| `nvs` | 24 KB | ustawienia Wi-Fi |
| `phy_init` | 4 KB | dane radia |
| `factory` | 2 MB | program (Hexen zajmuje ok. 1,6 MB, pozostałe gry 1,5 MB) |
| `wad` | 13,9 MB | kopia danych z WAD-u gry |

Nagłówek partycji `wad` zawiera sumy kontrolne katalogu WAD-u i układu danych. Gdy któraś się zmieni, na przykład po zmianie gry albo zamianie WAD-u na inną wersję, kopia powstaje od nowa.

W wewnętrznym RAM-ie są: bufor obrazu, bufory DMA, stosy zadań i zmienne używane przy rysowaniu. W PSRAM są: dane gry, zmienne silnika, zapas muzyki i część buforów Wi-Fi. Poza pamięcią gry zostaje 1 MB PSRAM (`PSRAM_RESERVE` w `port.c`).

## Uruchamianie

1. `app_main()` tworzy zadanie gry na rdzeniu 0.
2. Startują ekran, przyciski (jeśli są włączone) i karta SD. Błąd na tym etapie zatrzymuje program i jest widoczny w konsoli.
3. Program czyta katalog WAD-u i pokazuje obraz tytułowy.
4. Sprawdza kopię WAD-u we flash i w razie potrzeby tworzy ją od nowa.
5. Startują dźwięk, Wi-Fi i serwer WWW. Gra działa także wtedy, gdy któryś z nich zawiedzie.
6. Silnik zajmuje pozostałą pamięć i zaczyna się gra.

## Pliki

### Katalog główny

| Plik | Zawartość |
|---|---|
| `README.md`, `README.pl.md` | Opis funkcjonalny po angielsku i po polsku: podłączenie, sterowanie, wgrywanie. |
| `SOURCE.md`, `SOURCE.pl.md` | Ten opis po angielsku i po polsku. |
| `CHANGELOG.md`, `CHANGELOG.PL.md` | Zmiany w kolejnych wersjach, po angielsku i po polsku. |
| `platformio.ini` | Ustawienia PlatformIO: gry, płytka, framework, rozmiar flash, monitor. |
| `partitions.csv`, `partitions_multi.csv` | Podział pamięci flash: dla pojedynczej gry i dla programu multiloader. |
| `sdkconfig.defaults` | Ustawienia ESP-IDF: PSRAM, cache, bufory Wi-Fi. |
| `sdkconfig.multi.defaults` | Dodatkowe ustawienia ESP-IDF programu multiloader. |
| `copy_game_bin.py` | Odczytuje `MAIN_DIR` z `config.h`, tworzy `sdcard/readme.txt` i katalogi na kartę, a po kompilacji gry zapisuje jej program w `sdcard/HellBox/bin`. |
| `refresh_sdkconfig.py` | Tworzy konfigurację ESP-IDF od nowa po zmianie `sdkconfig.defaults`. |
| `CMakeLists.txt` | Główny plik budowania projektu ESP-IDF. |
| `Doxyfile` | Ustawienia dokumentacji kodu. |
| `images` | Obrazy do README. |
| `LICENSE` | Licencja projektu: GNU GPL w wersji 2. |
| `licenses` | Teksty licencji czcionki DejaVu i Freedooma. |
| `include/config.h` | Ustawienia, opisane [niżej](#config-pl). |
| `include/version.h` | Wersja programu, pokazywana na dole strony WWW. |

### `src`: sprzęt i uruchamianie

| Plik | Zawartość |
|---|---|
| `main.c` | Hexen, Heretic, Doom, Strife i inne gry na ESP32-S3: uruchomienie sprzętu i start gry. |
| `audio.c`, `audio.h` | Zadania, które miksują dźwięk z muzyką i wysyłają je do wzmacniacza lub kodeka (rdzeń 1). |
| `es8311.c`, `es8311.h` | Konfiguracja kodeka ES8311, tylko dla płytek, które go mają. |
| `buttons.c`, `buttons.h` | Odczyt fizycznych przycisków z eliminacją drgań styków. |
| `cpuload.c`, `cpuload.h` | Obciążenie rdzeni liczone z liczników czasu pracy FreeRTOS. |
| `language.c`, `language.h` | Napisy w języku wybranym w config.h. |
| `lcd.c`, `lcd.h` | Ekran (ILI9341 albo ST7789): zadanie, które przelicza klatki i wysyła je przez DMA (rdzeń 1). |
| `memlog.c`, `memlog.h` | Statystyki wolnej pamięci dla trzech jej rodzajów. |
| `menu.c` | Multiloader: menu, które uruchamia gry z karty SD. |
| `port.c` | Funkcje port, których silnik używa do rozmowy ze sprzętem. Ich opisy są w game_port.h. |
| `qr.c`, `qr.h` | Generator kodów QR dla krótkich tekstów. |
| `qrcard.c`, `qrcard.h` | Karta startowa programu multiloader: kod QR z adresem strony z padem. |
| `sdcard.c`, `sdcard.h` | Montowanie karty SD na magistrali SPI3. |
| `slot.c`, `slot.h` | Kopiowanie programu gry z karty do flash i jego uruchamianie. |
| `text.c`, `text.h` | Rysowanie napisów czcionką z font.h. |
| `title.c`, `title.h` | Odczyt obrazu tytułowego z pliku WAD. |
| `wad.c`, `wad.h` | Odczyt katalogu i lumpów z pliku WAD. |
| `wadflash.c`, `wadflash.h` | Tworzenie, sprawdzanie i mapowanie kopii WAD-u we flash. |
| `wadpack.c`, `wadpack.h` | Układ danych kopii WAD-u we flash. |
| `webpad.c`, `webpad.h` | Serwer WWW z wirtualnym padem i ustawieniami Wi-Fi. |
| `wifi.c`, `wifi.h` | Obsługa Wi-Fi: łączenie, własna sieć i ustawienia w NVS. |
| `web/index.html` | Cała strona WWW: HTML, style i skrypty. Jest wbudowana w program. |
| `lang/PL.h`, `EN.h`, `ES.h`, `CS.h`, `FR.h`, `DE.h`, `RU.h` | Napisy strony WWW i menu programu multiloader, jeden plik na język. |
| `font.h` | Czcionka menu programu multiloader. |
| `CMakeLists.txt` | Lista plików programu. |

### `components/chocolate_doom/port`: części silnika napisane dla ESP32

| Plik | Zawartość |
|---|---|
| `game_port.h` | Granica między silnikiem gry (Hexen, Heretic, Doom albo Strife) a sprzętem. |
| `doom_esp.c`, `doom_esp.h` | Części potrzebne tylko grom na silniku Dooma. Dla Hexena, Heretica i Strife niekompilowane. |
| `file_read.c` | Szybki odczyt z karty SD do dowolnej pamięci. Używają go gry i program multiloader. |
| `heretic_esp.c`, `heretic_esp.h` | Części potrzebne tylko Hereticowi. Dla innych gier niekompilowane. |
| `i_input_esp.c`, `i_input_esp.h` | Przyciski i klawiatura terminala. Zamiennik i_input.c i i_joystick.c silnika. |
| `i_music_esp.c` | Muzyka: odtwarzacz OPL z silnika (i_oplmusic.c) podłączony do gry. |
| `i_settings_esp.c`, `i_settings_esp.h` | Samoczynny zapis ustawień po zmianie w menu. |
| `i_sound_esp.c` | Efekty dźwiękowe. Zamiennik i_sound.c silnika. Muzyka jest w i_music_esp.c. |
| `i_system_esp.c` | Start, pamięć i koniec gry. Zamiennik i_system.c i i_main.c silnika. |
| `i_video_esp.c` | Obraz. Zamiennik i_video.c i i_videohr.c silnika. |
| `net_esp.c` | Wyłączona gra sieciowa. Zamiennik net_sdl.c i net_gui.c silnika. |
| `opl_esp.c` | Układ OPL2 emulowany przez DBOPL. Zamiennik opl/opl.c i opl/opl_sdl.c. |
| `strife_esp.c`, `strife_esp.h` | Części potrzebne tylko grze Strife. Dla innych gier niekompilowane. |
| `w_file_esp.c` | Plik WAD na karcie SD i lumpy w pamięci flash. Zamiennik w_file_stdc.c. |

### `components/chocolate_doom/shim`: zamienniki nagłówków SDL2 i ekranu tekstowego

| Plik | Zawartość |
|---|---|
| `SDL.h` | Minimalny zamiennik głównego nagłówka SDL2. |
| `SDL_endian.h` | Kolejność bajtów: zamiennik nagłówka SDL2. ESP32-S3 ma młodszy bajt jako pierwszy (little-endian). |
| `SDL_filesystem.h` | Ścieżki plików: zamiennik nagłówka SDL2. |
| `SDL_gamecontroller.h` | Pady: zamiennik nagłówka SDL2. |
| `SDL_stdinc.h` | Podstawowe typy i funkcje SDL2: tylko to, czego używają kompilowane pliki silnika. |
| `config.h` | Konfiguracja silnika chocolate-doom dla ESP32, zamiast pliku tworzonego przez CMake. |
| `txt_io.h` | Zastępuje pisanie po ekranie z biblioteki textscreen, patrz txt_main.h. |
| `txt_main.h` | Zastępuje bibliotekę ekranu tekstowego silnika (textscreen). |

### Pozostałe części

| Plik | Zawartość |
|---|---|
| `components/chocolate_doom/CMakeLists.txt` | Lista kompilowanych plików silnika i podmieniane funkcje. |
| `components/chocolate_doom/linker.lf` | Rozmieszczenie silnika w pamięci. |
| `components/chocolate_doom/dbopl` | Emulator DBOPL z DOSBoxa, w wersji przepisanej na C dla Chocolate Doom. |
| `components/esp_lcd_ili9341` | Sterownik ILI9341 firmy Espressif, wersja 2.1.0. Sterownik ST7789 jest częścią ESP-IDF. |
| `chocolate-doom-chocolate-doom-3.1.1` | Niezmienione źródła Chocolate Doom. |

<a id="config-pl"></a>

## Opis pliku config.h

Plik to [`include/config.h`](include/config.h). Po zmianie skompiluj i wgraj program ponownie. Kolumna „Domyślnie” pokazuje wartości z chwili powstania tego opisu.

Tych GPIO nie używaj na module N16R8: 26-32 (flash), 33-37 (oktalny PSRAM), 19 i 20 (USB), 43 i 44 (port szeregowy). Piny 0, 3, 45 i 46 układ czyta przy starcie, więc trzeba z nimi uważać.

#### Płytka

| Pole | Domyślnie | Znaczenie |
|---|---|---|
| `BOARD` | `ESP32S3N16R8` | Model płytki: `ESP32S3N16R8` (osobne moduły) albo `ESP32S3_TOUCH_LCD_1_54` (Waveshare ESP32-S3-Touch-LCD-1.54). Po zmianie skompiluj od nowa wszystkie gry i multiloader. |

Płytka Waveshare ma własne bloki dla ekranu (ST7789 240x240, obraz skalowany do 240x180), karty SD i dźwięku (kodek ES8311). Trzy wbudowane przyciski to LEFT (BOOT, GPIO 0), FIRE (PLUS, GPIO 4) i MENU (PWR, GPIO 5). Pozostałe `BTN_PIN_...` mają wartość `-1`, czyli brak przycisku, więc reszta sterowania jest na padzie na stronie.

#### Ekran (SPI2)

Tabele poniżej, także te o karcie SD i dźwięku, opisują płytkę `ESP32S3N16R8`.

| Pole | Domyślnie | Znaczenie |
|---|---|---|
| `LCD_DRIVER` | `LCD_ILI9341` | Typ ekranu: `LCD_ILI9341` albo `LCD_ST7789`. |
| `LCD_PIN_SCLK` | `12` | Zegar SPI. |
| `LCD_PIN_MOSI` | `11` | Dane SPI do ekranu. |
| `LCD_PIN_CS` | `10` | Wybór układu ekranu. |
| `LCD_PIN_DC` | `9` | Wybór: dane albo polecenie. |
| `LCD_PIN_RST` | `14` | Reset ekranu, -1, jeśli RST jest podłączony na stałe. |
| `LCD_PIN_BL` | `21` | Podświetlenie, -1, jeśli jest podłączone do 3V3. |
| `LCD_BL_ON_LEVEL` | `1` | Stan, który włącza podświetlenie. |
| `LCD_SPI_HZ` | `(40 * 1000 * 1000)` | Częstotliwość zegara SPI w Hz. Przy zakłóceniach obrazu zmniejsz ją do 20 MHz. |
| `LCD_ROTATION` | `LCD_ROTATE_180` | Obrót obrazu w prawo: `LCD_ROTATE_0`, `LCD_ROTATE_90`, `LCD_ROTATE_180` albo `LCD_ROTATE_270`. Na ekranie 320x240 obroty 90 i 270 dają ekran pionowy i wymagają `LCD_SCALING` 1 oraz obrazu np. 240x180. |
| `LCD_SCALING` | `0` | 1 = obraz skalowany do rozmiaru poniżej; 0 = bez skalowania, kod skalowania nie jest kompilowany. |
| `LCD_PICTURE_WIDTH`, `LCD_PICTURE_HEIGHT` | `320`, `240` | Rozmiar obrazu na ekranie. Działa tylko, gdy `LCD_SCALING` ma wartość 1. |
| `LCD_GAP_X`, `LCD_GAP_Y` | `0` | Przesunięcie obrazu w pamięci ekranu, dla `LCD_ROTATE_0`. Działa tylko, gdy `LCD_SCALING` ma wartość 1. |

Każdy typ ekranu ma własny blok z poniższymi ustawieniami. Działa tylko blok wybrany w `LCD_DRIVER`.

| Pole | ILI9341 | ST7789 | Znaczenie |
|---|---|---|---|
| `LCD_WIDTH`, `LCD_HEIGHT` | `320`, `240` | `320`, `240` | Rozmiar ekranu w poziomie. |
| `LCD_SWAP_XY` | `true` | `true` | true = poziomo. |
| `LCD_MIRROR_X` | `false` | `true` | Odbicie obrazu lewo-prawo. |
| `LCD_MIRROR_Y` | `false` | `false` | Odbicie obrazu góra-dół. |
| `LCD_COLOR_BGR` | `true` | `false` | Kolejność kolorów. Zmień, jeśli czerwony i niebieski są zamienione. |
| `LCD_INVERT_COLORS` | `false` | `true` | Zmień, jeśli obraz jest negatywem. |

**Inny ekran.** Program zawsze rysuje obraz 320x240 (sama gra ma 320x200). Ekran o innym rozmiarze wymaga `LCD_SCALING` 1, inaczej kompilacja kończy się błędem. W `lcd.c` kompiluje się wtedy też funkcja `send_scaled()`, która skaluje obraz do `LCD_PICTURE_WIDTH` x `LCD_PICTURE_HEIGHT` i ustawia go na środku. Oryginalne proporcje to 4:3, np. 240x180. Przy `LCD_SCALING` 0 tego kodu nie ma w programie. Żeby dodać typ ekranu:

1. W `config.h` dodaj jego numer obok `LCD_ST7789` i jego blok ustawień.
2. W `lcd.c` dołącz nagłówek jego sterownika i utwórz sterownik w `new_panel()`.

Sterownik musi przyjmować kolory 16-bitowe (RGB565). ILI9488 po SPI przyjmuje tylko 3 bajty na piksel, więc wymagałby jeszcze przeliczania kolorów.

#### Wi-Fi i strona z wirtualnym padem

| Pole | Domyślnie | Znaczenie |
|---|---|---|
| `WIFI_ENABLED` | `true` | true = Wi-Fi i strona z padem; false = bez Wi-Fi, więcej wolnej pamięci. Adres strony wypisuje monitor. Sieć można też ustawić na stronie (zakładka WIFI). Zapisane tam wartości mają pierwszeństwo, dopóki nie zmienisz któregoś z poniższych parametrów: wtedy znów obowiązuje `config.h`. |
| `WIFI_SSID` | `""` | Nazwa Twojej sieci domowej, tylko 2,4 GHz. Pusta = ESP32 tworzy własną sieć. Własna sieć powstaje też wtedy, gdy nie uda się połączyć przez 15 sekund. |
| `WIFI_PASSWORD` | `""` | Hasło sieci domowej, 8-63 znaki. Puste = sieć otwarta. |
| `WIFI_DEVICE_NAME` | `"HellBox"` | Nazwa urządzenia widoczna w routerze, 1-32 znaki. Znaki inne niż litery a-z i A-Z oraz cyfry są zamieniane na myślniki. |
| `WIFI_OWN_SSID` | `"HellBox"` | Nazwa (SSID) własnej sieci ESP32, 1-32 znaki. |
| `WIFI_OWN_PASSWORD` | `""` | Hasło własnej sieci ESP32, 8-63 znaki. Puste = sieć otwarta. |
| `WIFI_COUNTRY` | `"PL"` | Kod kraju, decyduje o dozwolonych kanałach radia (w Polsce 1-13). To nie jest język strony, ten ustawia WEB_LANGUAGE. |
| `WEB_LANGUAGE` | `EN` | Język strony z padem i ustawieniami Wi-Fi oraz menu programu multiloader, bez cudzysłowu: PL (polski), EN (angielski), ES (hiszpański), CS (czeski), FR (francuski), DE (niemiecki), RU (rosyjski). Każdy język to jeden plik w src/lang. W PL.h jest opis, jak dodać następny. |
| `WEB_PAD_ANALOG` | `true` | `true` = analogowa gałka na stronie: lekkie wychylenie obraca powoli, pełne szybko; `false` = każde wychylenie obraca tak samo szybko. Suwak czułości obrotu działa w obu przypadkach. |
| `MULTILOADER_QR_CARD` | `true` | true = multiloader zaczyna od karty z kodem QR adresu pada; false = zaczyna od gier. Wymaga `WIFI_ENABLED` true. |

#### Diagnostyka

| Pole | Domyślnie | Znaczenie |
|---|---|---|
| `LOG_MEMORY` | `true` | true = co 5 sekund wypisuje stan pamięci. Pamięć wewnętrzna (SRAM) jest potrzebna m.in. dla Wi-Fi, a PSRAM dla danych gry. |
| `LOG_CPU` | `true` | true = co 5 sekund wypisuje obciążenie obu rdzeni i udział poszczególnych zadań. |

#### Karta SD (SPI3, osobna magistrala)

| Pole | Domyślnie | Znaczenie |
|---|---|---|
| `SD_PIN_SCLK` | `7` | Zegar SPI. |
| `SD_PIN_MOSI` | `38` | Dane do karty. |
| `SD_PIN_MISO` | `13` | Dane z karty. |
| `SD_PIN_CS` | `3` | Wybór karty. |
| `SD_SPI_KHZ` | `20000` | Częstotliwość zegara SPI w kHz. Przy błędach odczytu karty zmniejsz ją, np. do 10000. |
| `SD_MOUNT_POINT` | `"/sdcard"` | Katalog, pod którym program widzi kartę. |
| `MAIN_DIR` | `"HellBox"` | Katalog na karcie ze wszystkimi plikami programu. 1-32 znaki: litery a-z i A-Z, cyfry, `_` i `-`. Po zmianie skompiluj od nowa wszystkie gry i multiloader i zmień nazwę katalogu na karcie. |
| `SD_BIN_DIR` | `SD_MOUNT_POINT "/" MAIN_DIR "/bin"` | Katalog z programami gier, używany tylko przez multiloader. |
| `SD_WAD_DIR` | `SD_MOUNT_POINT "/" MAIN_DIR "/wad"` | Katalog z plikami WAD. |
| `SD_SAVE_DIR` | `SD_MOUNT_POINT "/" MAIN_DIR "/save"` | Katalog z zapisami gry i ustawieniami, w nim osobny dla każdej gry. |
| `HEXEN_WAD_PATH` | `SD_WAD_DIR "/hexen.wad"` | Plik z danymi Hexena na karcie. |
| `HEXEN_SAVE_DIR` | `SD_SAVE_DIR "/hexen"` | Katalog na zapisy gry i ustawienia Hexena. |
| `HEXEN_BIN_PATH` | `SD_BIN_DIR "/hexen.bin"` | Program Hexena na karcie, używany tylko przez multiloader. |
| `HERETIC_WAD_PATH` | `SD_WAD_DIR "/heretic.wad"` | Plik z danymi Heretica na karcie. |
| `HERETIC_SAVE_DIR` | `SD_SAVE_DIR "/heretic"` | Katalog na zapisy gry i ustawienia Heretica. |
| `HERETIC_BIN_PATH` | `SD_BIN_DIR "/heretic.bin"` | Program Heretica na karcie, używany tylko przez multiloader. |
| `DOOM_WAD_PATH` | `SD_WAD_DIR "/doom.wad"` | Plik z danymi Dooma na karcie. Zostaw oryginalną nazwę pliku, bo gra rozpoznaje po niej swoją wersję. |
| `DOOM_SAVE_DIR` | `SD_SAVE_DIR "/doom"` | Katalog na zapisy gry i ustawienia Dooma. |
| `DOOM_BIN_PATH` | `SD_BIN_DIR "/doom.bin"` | Program Dooma na karcie, używany tylko przez multiloader. |
| `DOOM2_WAD_PATH` | `SD_WAD_DIR "/doom2.wad"` | Plik z danymi Dooma II na karcie. Tu też zostaw oryginalną nazwę pliku. |
| `DOOM2_SAVE_DIR` | `SD_SAVE_DIR "/doom2"` | Katalog na zapisy gry i ustawienia Dooma II. |
| `DOOM2_BIN_PATH` | `SD_BIN_DIR "/doom2.bin"` | Program Dooma II na karcie, używany tylko przez multiloader. |
| `TNT_WAD_PATH` | `SD_WAD_DIR "/tnt.wad"` | Plik z danymi gry TNT: Evilution na karcie. Tu też zostaw oryginalną nazwę pliku. |
| `TNT_SAVE_DIR` | `SD_SAVE_DIR "/tnt"` | Katalog na zapisy gry i ustawienia TNT: Evilution. |
| `TNT_BIN_PATH` | `SD_BIN_DIR "/tnt.bin"` | Program gry TNT: Evilution na karcie, używany tylko przez multiloader. |
| `PLUTONIA_WAD_PATH` | `SD_WAD_DIR "/plutonia.wad"` | Plik z danymi gry The Plutonia Experiment na karcie. Tu też zostaw oryginalną nazwę pliku. |
| `PLUTONIA_SAVE_DIR` | `SD_SAVE_DIR "/plutonia"` | Katalog na zapisy gry i ustawienia The Plutonia Experiment. |
| `PLUTONIA_BIN_PATH` | `SD_BIN_DIR "/plutonia.bin"` | Program gry The Plutonia Experiment na karcie, używany tylko przez multiloader. |
| `FREEDOOM1_WAD_PATH` | `SD_WAD_DIR "/freedoom1.wad"` | Plik z danymi gry Freedoom: Phase 1 na karcie. Tu też zostaw oryginalną nazwę pliku. |
| `FREEDOOM1_SAVE_DIR` | `SD_SAVE_DIR "/freedoom1"` | Katalog na zapisy gry i ustawienia Freedoom: Phase 1. |
| `FREEDOOM1_BIN_PATH` | `SD_BIN_DIR "/freedoom1.bin"` | Program gry Freedoom: Phase 1 na karcie, używany tylko przez multiloader. |
| `FREEDOOM2_WAD_PATH` | `SD_WAD_DIR "/freedoom2.wad"` | Plik z danymi gry Freedoom: Phase 2 na karcie. Tu też zostaw oryginalną nazwę pliku. |
| `FREEDOOM2_SAVE_DIR` | `SD_SAVE_DIR "/freedoom2"` | Katalog na zapisy gry i ustawienia Freedoom: Phase 2. |
| `FREEDOOM2_BIN_PATH` | `SD_BIN_DIR "/freedoom2.bin"` | Program gry Freedoom: Phase 2 na karcie, używany tylko przez multiloader. |
| `HACX_WAD_PATH` | `SD_WAD_DIR "/hacx.wad"` | Plik z danymi gry Hacx na karcie, wersja 1.2. Tu też zostaw oryginalną nazwę pliku. |
| `HACX_SAVE_DIR` | `SD_SAVE_DIR "/hacx"` | Katalog na zapisy gry i ustawienia Hacx. |
| `HACX_BIN_PATH` | `SD_BIN_DIR "/hacx.bin"` | Program gry Hacx na karcie, używany tylko przez multiloader. |
| `STRIFE_WAD_PATH` | `SD_WAD_DIR "/strife1.wad"` | Plik z danymi gry Strife na karcie. Tu też zostaw oryginalną nazwę pliku. Nagrane głosy są w pliku `voices.wad` w tym samym katalogu. Gra działa też bez niego. |
| `STRIFE_SAVE_DIR` | `SD_SAVE_DIR "/strife"` | Katalog na zapisy gry i ustawienia Strife. |
| `STRIFE_BIN_PATH` | `SD_BIN_DIR "/strife.bin"` | Program gry Strife na karcie, używany tylko przez multiloader. |

#### Dźwięk (I2S)

| Pole | Domyślnie | Znaczenie |
|---|---|---|
| `SOUND_DRIVER` | `SOUND_MAX98357` | Układ dźwięku: `SOUND_MAX98357` albo `SOUND_ES8311`. ES8311 potrzebuje też `I2S_PIN_MCLK`, `I2C_PIN_SDA`, `I2C_PIN_SCL` i `SOUND_PIN_AMP` (włącznik wzmacniacza). |
| `I2S_PIN_BCLK` | `5` | Zegar bitów (BCLK). |
| `I2S_PIN_LRC` | `6` | Zegar kanałów lewy/prawy (LRC). |
| `I2S_PIN_DIN` | `4` | Dane dźwięku do wzmacniacza (DIN). |
| `SOUND_VOLUME` | `60` | Ogólna głośność, 0-100. |
| `MUSIC_ENABLED` | `true` | true = muzyka i efekty; false = same efekty, więcej wolnej pamięci i czasu procesora. Muzykę daje emulowana karta AdLib, liczona na rdzeniu 1. |

#### Przyciski

| Pole | Domyślnie | Znaczenie |
|---|---|---|
| `BUTTONS_ENABLED` | `true` | true = przyciski podłączone do poniższych pinów; false = bez przycisków, te piny zostają wolne. |
| `BTN_PIN_UP` | `1` | Naprzód, w menu: w górę. |
| `BTN_PIN_DOWN` | `2` | Do tyłu, w menu: w dół. |
| `BTN_PIN_LEFT` | `42` | Obrót w lewo. |
| `BTN_PIN_RIGHT` | `41` | Obrót w prawo. |
| `BTN_PIN_FIRE` | `40` | Strzał, w menu: wybór. |
| `BTN_PIN_USE` | `39` | Otwieranie drzwi, w menu: cofnij. |
| `BTN_PIN_JUMP` | `47` | Skok. W Hereticu: lot w górę, razem ze STRAFE: w dół. W Strife razem ze STRAFE: bieżąca misja. |
| `BTN_PIN_STRAFE` | `8` | Trzymany: lewo/prawo to krok w bok. |
| `BTN_PIN_WEAPON` | `18` | Następna broń. |
| `BTN_PIN_INV_NEXT` | `17` | Następny przedmiot. W Doomie: poprzednia broń. |
| `BTN_PIN_INV_USE` | `16` | Użycie wybranego przedmiotu. |
| `BTN_PIN_MENU` | `15` | Menu, razem ze STRAFE: mapa. |

## Interfejs WWW (API)

| Adres | Metoda | Do czego służy |
|---|---|---|
| `/`, `/wifi` | GET | strona: pad albo ustawienia Wi-Fi |
| `/ws` | WebSocket | wciśnięte przyciski jako liczba dziesiętna, bit n = przycisk n z `game_port.h`; przy używaniu gałki także prędkość obrotu od -100 (w lewo) do 100 (w prawo), np. `1 -35` |
| `/api/wifi` | GET | ustawienia i stan połączenia jako JSON, bez haseł |
| `/api/wifi` | POST | nowe ustawienia: `own`, `name`, `ssid`, `own_ssid`, `password`, `open` |
| `/api/scan` | GET | lista sieci: `ssid`, `rssi`, `open` |
| `/api/restart` | POST | restart urządzenia |

Strona powtarza wciśnięte przyciski co 250 ms. Gdy przez sekundę nic nie przyjdzie, program je puszcza. Co sekundę wysyła też pustą wiadomość, a program odpowiada nazwą działającej gry, dla menu `Multiloader`. Gdy przez 4 sekundy nie ma odpowiedzi, strona łączy się ponownie. Błędy są zwracane jako klucze z plików językowych, na przykład `errPassShort`.

## Rozwijanie programu

- **Nowy język strony:** skopiuj `src/lang/PL.h`, na przykład jako `IT.h`, przetłumacz teksty po prawej stronie i ustaw `WEB_LANGUAGE` na `IT`. Kluczy nie zmieniaj. Dla menu programu multiloader litery języka muszą być w `src/font.h`.
- **Nowa gra w menu programu multiloader:** dodaj ścieżki jej pliku WAD i programu w `include/config.h`, dopisz ją do tabeli `games` w `src/menu.c` i zwiększ tam `NUM_GAMES`.
- **Nowy plik źródłowy w `src`:** dopisz go do `src/CMakeLists.txt`.
- **Ustawienia ESP-IDF:** zmieniaj `sdkconfig.defaults`, a nie pliki takie jak `sdkconfig.hexen` czy `sdkconfig.doom2`, które powstają automatycznie.
- **Dokumentacja kodu:** uruchom `doxygen` w katalogu projektu i otwórz `docs/html/index.html`. Opisy w kodzie są po angielsku i po polsku.
- **Kompilacja:** `pio run -e doom`. **Wgranie i monitor:** `pio run -e doom -t upload -t monitor`. Pozostałe gry to `hexen`, `heretic`, `doom2`, `tnt`, `plutonia`, `freedoom1`, `freedoom2`, `hacx` i `strife`, a menu to `multiloader`.

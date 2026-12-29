# Historia zmian

[English](CHANGELOG.md) | **Polski**

Wersja programu jest w pliku [`include/version.h`](include/version.h). Strona WWW pokazuje ją na dole.

## 1.3.2

**Skompiluj od nowa wszystkie gry i multiloader** i skopiuj nowe pliki `.bin` na kartę. Nowe programy pomijają ustawienia Wi-Fi zapisane wcześniej na stronie WWW i biorą je z `config.h`, więc sieć domową podaj na stronie jeszcze raz.

Dodane:

- **Osobna nazwa własnej sieci urządzenia.** `WIFI_OWN_SSID` w `config.h` ustawia nazwę (SSID) sieci tworzonej przez urządzenie, a `WIFI_DEVICE_NAME` tylko nazwę widoczną w routerze. Zakładka WIFI pokazuje nazwę, która dotyczy wybranego trybu.

Zmienione:

- **Domyślna nazwa to `HellBox`** zamiast `Hexen`, w routerze i dla własnej sieci urządzenia.

## 1.3.1

Poprawione:

- **Pad WWW w Safari.** Strona nie powiększa się od gestu dwoma palcami ani od podwójnego stuknięcia. Na iPhonie, gdzie Safari nie pozwala na pełny ekran, przycisk pełnego ekranu pokazuje, jak dodać pad do ekranu początkowego. Pełny ekran działa też na iPadach z systemem starszym niż 16.4.

## 1.3.0

Dodane:

- **Strife, dziesiąta gra.** Nowe środowisko `strife`, pozycja w menu programu multiloader i czwarty silnik z Chocolate Doom. Potrzebny jest plik `strife1.wad` z własnej kopii gry w katalogu `HellBox/wad`, a do głosów także `voices.wad` w tym samym miejscu. Aby gra pojawiła się w menu, skompiluj i wgraj od nowa multiloader. Pozostałe gry działają bez ponownej kompilacji.
- **Pad WWW w Strife** ma SKOK i przycisk MISJA, który pokazuje bieżącą misję. To samo można zrobić fizycznymi przyciskami.
- **Nowa gra w Strife bez klawiatury.** Program sam wpisuje nazwę postaci.

## 1.2.0

Dodane:

- **Hacx, dziewiąta gra.** Nowe środowisko `hacx` i pozycja w menu programu multiloader. Potrzebny jest plik `hacx.wad` z darmowego [wydania 1.2](https://www.doomworld.com/idgames/themes/hacx/hacx12), w katalogu `HellBox/wad`. Aby gra pojawiła się w menu, skompiluj i wgraj od nowa multiloader. Pozostałe gry działają bez ponownej kompilacji.

## 1.1.0

**Zmienił się układ karty SD.** Skompiluj od nowa wszystkie gry i multiloader i przenieś pliki WAD do `HellBox/wad`. Program nie szuka w starych miejscach. Aby zachować stare zapisy gry, przenieś ich katalogi, na przykład `doom`, do `HellBox/save`.

Dodane:

- **Jeden katalog na wszystkie pliki na karcie.** Jego nazwę ustawia `MAIN_DIR` w `config.h`, domyślnie `HellBox`. Programy są w `bin`, pliki WAD w `wad`, a zapisy gry i ustawienia w `save`.
- **Katalog gotowy do skopiowania na kartę.** Kompilacja zapisuje programy w `sdcard/HellBox/bin` i tworzy `sdcard/readme.txt` z opisem. Błędna wartość `MAIN_DIR` zatrzymuje kompilację z wyjaśnieniem.
- **Multiloader pokazuje katalog, w którym szukał**, gdy nie znajdzie plików WAD.

## 1.0.2

Dodane:

- **Kod QR z adresem pada w programie multiloader.** Pierwszą kartą po włączeniu jest kod QR z adresem strony z padem, a przyciski lewo i prawo przechodzą z niej do gier. Rozmiar kodu dopasowuje się do ekranu wybranego w `config.h`. Kartę wyłącza `MULTILOADER_QR_CARD` ustawione na `false`: multiloader działa wtedy tak jak w wersji 1.0.1.

## 1.0.1

Obsługa płytki **Waveshare ESP32-S3-Touch-LCD-1.54**. Ma ona wbudowany ekran, czytnik kart microSD, dźwięk i przyciski, więc nie wymaga podłączania modułów. Jak jej używać: [README](README.pl.md#waveshare-esp32-s3-touch-lcd-154).

Dodane:

- **Wybór płytki.** `BOARD` w `config.h` wybiera `ESP32S3N16R8` albo `ESP32S3_TOUCH_LCD_1_54`, a razem z płytką jej piny, ekran, dźwięk i przyciski.
- **Ekran nowej płytki.** ST7789, 240x240 pikseli.
- **Skalowanie obrazu.** `LCD_SCALING` dopasowuje obraz do ekranu innego niż 320x240. Na nowej płytce ma on 240x180 i jest na środku ekranu. Gdy skalowanie jest wyłączone, jego kodu nie ma w programie.
- **Obrót obrazu.** `LCD_ROTATION` obraca obraz o 0, 90, 180 albo 270 stopni, osobno dla każdej płytki. Zastępuje wcześniejsze ustawienie, które mogło tylko odwrócić obraz do góry nogami.
- **Karta SD nowej płytki.** Wbudowany czytnik kart microSD działa przez SPI.
- **Dźwięk przez kodek ES8311.** `SOUND_DRIVER` wybiera układ dźwięku: MAX98357 albo ES8311.
- **Wbudowane przyciski.** Na nowej płytce BOOT to LEFT, PLUS to FIRE, a PWR to MENU.
- **Można pominąć pojedyncze przyciski.** Przycisk z pinem ustawionym na `-1` nie jest używany.
- **Wersja programu** w pliku `include/version.h` i na dole strony WWW.

Naprawione:

- Przycisk MENU, fizyczny i na padzie WWW, otwierał menu gry, ale go nie zamykał.

Ustawienia płytki ESP32-S3 N16R8 zostały bez zmian.

## 1.0.0

Wersja startowa, dla płytki **ESP32-S3 N16R8** z osobnymi modułami.

- Osiem gier na silnikach Chocolate Doom 3.1.1: Hexen, Heretic, Doom, Doom II, TNT: Evilution, The Plutonia Experiment i Freedoom (Phase 1 i Phase 2).
- Multiloader: menu, które uruchamia gry z karty SD, bez komputera.
- Obraz na ekranie ILI9341 albo ST7789, 320x240.
- Efekty dźwiękowe i muzyka (emulowana karta AdLib) przez wzmacniacz MAX98357.
- Sterowanie ze strony WWW w telefonie, fizycznymi przyciskami (do 12) i z konsoli portu szeregowego.
- Zapisy gry i ustawienia na karcie SD.
- Domowa sieć Wi-Fi albo własna sieć urządzenia, ustawiane na stronie WWW. Strona ma siedem języków.
- Liczba klatek, obciążenie rdzeni i wolna pamięć w konsoli.

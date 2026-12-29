/**
 * @file
 * @brief Texts of the web page and of the game menu in Polish. One file is one language. \n
 *        Napisy strony WWW i menu gier po polsku. Jeden plik to jeden język.
 *
 * New language: copy this file, for example as IT.h, translate the texts on the right and set
 * WEB_LANGUAGE to IT in include/config.h. Do not change the keys on the left. {0}, {1} and {2} are
 * the places where the page inserts values. "lang" is the language code for the browser. The file
 * must be saved as UTF-8. Texts starting with "menu" followed by a capital letter are drawn on the
 * display: they must fit on one line, and letters missing in src/font.h are shown as '?'.
 *
 * Nowy język: skopiuj ten plik jako np. IT.h, przetłumacz teksty po prawej stronie i ustaw
 * WEB_LANGUAGE na IT w include/config.h. Kluczy po lewej nie zmieniaj. {0}, {1} i {2} to miejsca, w
 * które strona wstawia wartości. "lang" to kod języka dla przeglądarki. Plik musi być zapisany w
 * UTF-8. Napisy zaczynające się od "menu" i dużej litery są rysowane na ekranie: muszą się zmieścić
 * w jednej linii, a litery, których nie ma w src/font.h, są pokazywane jako '?'.
 */

R"JSON({
"lang":"pl",
"swap":"strony",
"stick":"gałka",
"cross":"krzyżak",
"fullscreen":"pełny ekran",
"fullscreenExit":"zamknij pełny ekran",
"fullscreenIphone":"Safari na iPhonie nie pozwala stronie włączyć pełnego ekranu. Stuknij Udostępnij (w nowszym Safari najpierw przycisk •••), wybierz dodanie do ekranu początkowego i otwieraj pad z tej ikony.",
"refresh":"połącz ponownie",
"online":"online",
"offline":"offline",

"menu":"MENU",
"map":"MAPA",
"weapon":"BROŃ",
"weaponSub":"następna",
"weaponPrev":"poprzednia",
"strafe":"KROK W BOK",
"turnSpeed":"CZUŁOŚĆ OBROTU",
"on":"włączony",
"off":"wyłączony",
"item":"PRZEDMIOT",
"itemNext":"następny",
"itemUse":"użyj",
"jump":"SKOK",
"fly":"LOT",
"flyUp":"w górę",
"flyDown":"w dół",
"mission":"MISJA",
"missionSub":"przytrzymaj",
"use":"UŻYJ",
"useSub":"drzwi, cofnij",
"fire":"STRZAŁ",
"fireSub":"wybierz",

"mode":"Tryb",
"modeHome":"Połącz z routerem (sieć domowa)",
"modeOwn":"Własna sieć (ESP32 tworzy punkt dostępowy)",
"ssid":"Nazwa sieci (SSID)",
"scan":"Szukaj sieci",
"scanning":"Szukam...",
"scanNone":"Nie znaleziono żadnej sieci 2,4 GHz",
"scanOpen":"otwarta",
"password":"Hasło",
"passwordKeep":"bez zmian (zapisane)",
"passwordHint":"8-63 znaki",
"passwordShow":"pokaż hasło",
"open":"sieć bez hasła (otwarta)",
"nameHome":"Nazwa urządzenia (widoczna w routerze)",
"nameOwn":"Nazwa sieci i urządzenia",
"saveHome":"Zapisz i połącz",
"saveOwn":"Zapisz i utwórz sieć",
"restart":"Restart",
"restartAsk":"Zrestartować urządzenie? Niezapisana gra przepadnie.",
"restarting":"Restart...",
"help":"Zmiana sieci nie przerywa gry, ale ta strona straci połączenie. Gdy przez 15 sekund nie uda się połączyć z routerem, ESP32 tworzy własną sieć, a pad jest wtedy pod adresem http://192.168.4.1. Działają tylko sieci 2,4 GHz.",

"nowConnecting":"Teraz: łączenie z {0}",
"nowConnected":"Teraz: sieć {0}, http://{1}, sygnał {2} dBm",
"nowOwn":"Teraz: własna sieć {0}, http://{1}",
"loading":"Wczytuję...",
"saving":"Zapisuję...",
"savedHome":"Zapisano. Połącz telefon z siecią \"{0}\". Nowy adres strony pokaże monitor PlatformIO, znajdziesz go też w routerze.",
"savedOwn":"Zapisano. Połącz się z siecią \"{0}\" i otwórz http://192.168.4.1",

"errLoad":"Nie mogę wczytać ustawień",
"errConnection":"Połączenie przerwane, spróbuj jeszcze raz",
"errTooLong":"Za dużo danych",
"errName":"Nazwa urządzenia musi mieć od 1 do 32 znaków",
"errSsid":"Nazwa sieci musi mieć od 1 do 32 znaków",
"errPassLong":"Hasło może mieć najwyżej 63 znaki",
"errPassShort":"Hasło musi mieć co najmniej 8 znaków",
"errPassEmpty":"Wpisz hasło albo zaznacz sieć bez hasła",
"errSave":"Nie udało się zapisać ustawień",
"errBusy":"Radio jest zajęte, spróbuj za chwilę",
"errScan":"Szukanie sieci nie powiodło się",

"menuNoFiles":"brak plików",
"menuCopying":"Wgrywanie programu z karty",
"menuStarting":"Uruchamianie...",
"menuConnecting":"Łączenie z siecią Wi-Fi...",
"menuNoCard":"Nie widzę karty SD. Sprawdź kartę.",
"menuNoGames":"Na karcie nie ma plików WAD z grami",
"menuBadFile":"Plik programu jest uszkodzony",
"menuFailed":"Nie udało się wgrać programu"
})JSON"

/**
 * @file
 * @brief QR code generator: one version, one error correction level and one mask. \n
 *        Generator kodów QR: jedna wersja, jeden poziom korekcji błędów i jedna maska.
 *
 * The address of the page always fits in version 2, so the tables for other versions are not needed. \n
 * Adres strony zawsze mieści się w wersji 2, więc tabele dla innych wersji nie są potrzebne.
 */

#include "qr.h"

#include <stdlib.h>
#include <string.h>

/// @brief Number of data bytes in version 2-M. \n
/// Liczba bajtów danych w wersji 2-M.
#define DATA_BYTES      28

/// @brief Number of error correction bytes in version 2-M. \n
/// Liczba bajtów korekcji błędów w wersji 2-M.
#define ECC_BYTES       16

/// @brief Middle of the alignment pattern in version 2. \n
/// Środek wzoru wyrównującego w wersji 2.
#define ALIGNMENT       18

/**
 * @brief Multiplies two numbers in the field GF(256) used by QR codes. \n
 *        Mnoży dwie liczby w ciele GF(256) używanym przez kody QR.
 *
 * @param[in] a First number. \n
 *              Pierwsza liczba.
 * @param[in] b Second number. \n
 *              Druga liczba.
 * @return      Product. \n
 *              Iloczyn.
 */
static uint8_t multiply(uint8_t a, uint8_t b)
{
    int product = 0;

    for (int i = 7; i >= 0; i--) {
        product = product << 1 ^ (product >> 7) * 0x11D;
        product ^= (b >> i & 1) * a;
    }
    return product;
}

/**
 * @brief Computes the error correction bytes (Reed-Solomon). \n
 *        Liczy bajty korekcji błędów (Reed-Solomon).
 *
 * @param[in] data Data, DATA_BYTES bytes. \n
 *                 Dane, DATA_BYTES bajtów.
 * @param[out] ecc Result, ECC_BYTES bytes. \n
 *                 Wynik, ECC_BYTES bajtów.
 */
static void add_correction(const uint8_t *data, uint8_t *ecc)
{
    uint8_t divisor[ECC_BYTES] = { [ECC_BYTES - 1] = 1 };
    uint8_t root = 1;

    // Wielomian (x - 1)(x - 2)(x - 4)..., bez pierwszego wspolczynnika, ktory zawsze wynosi 1.
    for (int i = 0; i < ECC_BYTES; i++) {
        for (int j = 0; j < ECC_BYTES; j++) {
            divisor[j] = multiply(divisor[j], root) ^ (j + 1 < ECC_BYTES ? divisor[j + 1] : 0);
        }
        root = multiply(root, 2);
    }
    memset(ecc, 0, ECC_BYTES);
    for (int i = 0; i < DATA_BYTES; i++) {
        uint8_t factor = data[i] ^ ecc[0];
        memmove(ecc, ecc + 1, ECC_BYTES - 1);
        ecc[ECC_BYTES - 1] = 0;
        for (int j = 0; j < ECC_BYTES; j++) {
            ecc[j] ^= multiply(divisor[j], factor);
        }
    }
}

/**
 * @brief Checks whether a module belongs to the fixed patterns or to the format information. \n
 *        Sprawdza, czy moduł należy do stałych wzorów albo do informacji o formacie.
 *
 * @param[in] x Column. \n
 *              Kolumna.
 * @param[in] y Row. \n
 *              Wiersz.
 * @return      true when the module does not hold data. \n
 *              true, gdy w module nie ma danych.
 */
static bool is_reserved(int x, int y)
{
    return (x < 9 && y < 9) || (x >= QR_SIZE - 8 && y < 9) || (x < 9 && y >= QR_SIZE - 8)
           || x == 6 || y == 6
           || (abs(x - ALIGNMENT) <= 2 && abs(y - ALIGNMENT) <= 2);
}

/**
 * @brief Draws one of the three large corner squares. \n
 *        Rysuje jeden z trzech dużych kwadratów w rogach.
 *
 * @param[out] modules Code. \n
 *                     Kod.
 * @param[in] left     Left column. \n
 *                     Lewa kolumna.
 * @param[in] top      Top row. \n
 *                     Górny wiersz.
 */
static void draw_corner(bool modules[QR_SIZE][QR_SIZE], int left, int top)
{
    for (int y = 0; y < 7; y++) {
        for (int x = 0; x < 7; x++) {
            int dx = abs(x - 3), dy = abs(y - 3);
            modules[top + y][left + x] = (dx > dy ? dx : dy) != 2;
        }
    }
}

/**
 * @brief Draws the fixed patterns and the format information (level M, mask 0). \n
 *        Rysuje stałe wzory i informację o formacie (poziom M, maska 0).
 *
 * @param[out] modules Code, cleared before. \n
 *                     Kod, wcześniej wyczyszczony.
 */
static void draw_patterns(bool modules[QR_SIZE][QR_SIZE])
{
    // Poziom M i maska 0 to same zera, wiec po dodaniu stalej maski formatu zostaje ona sama.
    const int format = 0x5412;

    for (int i = 0; i < QR_SIZE; i++) {
        modules[6][i] = modules[i][6] = i % 2 == 0;
    }
    draw_corner(modules, 0, 0);
    draw_corner(modules, QR_SIZE - 7, 0);
    draw_corner(modules, 0, QR_SIZE - 7);
    // Jasne obramowanie kwadratow w rogach przecina linie z wiersza i kolumny 6.
    modules[6][7] = modules[7][6] = modules[6][QR_SIZE - 8] = modules[QR_SIZE - 8][6] = false;
    for (int y = -2; y <= 2; y++) {
        for (int x = -2; x <= 2; x++) {
            modules[ALIGNMENT + y][ALIGNMENT + x] = (abs(x) > abs(y) ? abs(x) : abs(y)) != 1;
        }
    }
    for (int i = 0; i < 15; i++) {
        bool bit = format >> i & 1;
        // Pierwsza kopia wokol lewego gornego rogu, omija wiersz i kolumne 6.
        if (i < 8) {
            modules[i < 6 ? i : i + 1][8] = bit;
        } else {
            modules[8][i == 8 ? 7 : 14 - i] = bit;
        }
        // Druga kopia przy dwoch pozostalych rogach.
        if (i < 8) {
            modules[8][QR_SIZE - 1 - i] = bit;
        } else {
            modules[QR_SIZE - 15 + i][8] = bit;
        }
    }
    modules[QR_SIZE - 8][8] = true;
}

bool qr_encode(const char *text, bool modules[QR_SIZE][QR_SIZE])
{
    uint8_t bytes[DATA_BYTES + ECC_BYTES] = { 0 };
    const size_t length = strlen(text);

    if (length > QR_MAX_TEXT) {
        return false;
    }
    // Cztery bity trybu (0100 = bajty), osiem bitow dlugosci, tekst i cztery zera na koncu.
    bytes[0] = 0x40 | length >> 4;
    bytes[1] = length << 4;
    for (size_t i = 0; i < length; i++) {
        bytes[i + 1] |= (uint8_t)text[i] >> 4;
        bytes[i + 2] = (uint8_t)text[i] << 4;
    }
    for (size_t i = length + 2; i < DATA_BYTES; i++) {
        bytes[i] = (i - length) % 2 == 0 ? 0xEC : 0x11;
    }
    add_correction(bytes, bytes + DATA_BYTES);

    memset(modules, 0, QR_SIZE * sizeof(modules[0]));
    draw_patterns(modules);
    // Bity ida wezykiem parami kolumn od prawej, raz w gore, raz w dol, z pominieciem kolumny 6.
    size_t bit = 0;
    bool up = true;
    for (int right = QR_SIZE - 1; right > 0; right -= 2, up = !up) {
        if (right == 6) {
            right--;
        }
        for (int i = 0; i < QR_SIZE; i++) {
            const int y = up ? QR_SIZE - 1 - i : i;
            for (int x = right; x > right - 2; x--) {
                if (is_reserved(x, y)) {
                    continue;
                }
                bool dark = bit < sizeof(bytes) * 8 && (bytes[bit / 8] >> (7 - bit % 8) & 1);
                modules[y][x] = dark != ((x + y) % 2 == 0);     // maska 0
                bit++;
            }
        }
    }
    return true;
}

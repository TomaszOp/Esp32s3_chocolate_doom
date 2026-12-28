/**
 * @file
 * @brief QR code generator for short texts. \n
 *        Generator kodów QR dla krótkich tekstów.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/// @brief Number of modules (small squares) on each side of the code: QR version 2. \n
/// Liczba modułów (małych kwadratów) na każdym boku kodu: wersja 2 kodu QR.
#define QR_SIZE         25

/// @brief Longest text in bytes. The longest page address, http://255.255.255.255, has 22. \n
/// Najdłuższy tekst w bajtach. Najdłuższy adres strony, http://255.255.255.255, ma 22.
#define QR_MAX_TEXT     26

/**
 * @brief Creates a QR code (version 2, error correction level M). \n
 *        Tworzy kod QR (wersja 2, poziom korekcji błędów M).
 *
 * @param[in] text     Text, at most QR_MAX_TEXT bytes. \n
 *                     Tekst, najwyżej QR_MAX_TEXT bajtów.
 * @param[out] modules Rows of the code, true = dark module. \n
 *                     Wiersze kodu, true = ciemny moduł.
 * @return             false when the text is too long. \n
 *                     false, gdy tekst jest za długi.
 */
bool qr_encode(const char *text, bool modules[QR_SIZE][QR_SIZE]);

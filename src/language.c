/**
 * @file
 * @brief Texts in the language selected in config.h. \n
 *        Napisy w języku wybranym w config.h.
 */

#include "language.h"

#include <stdio.h>
#include <string.h>
#include "config.h"

/// @brief Turns its argument into text. \n
/// Zamienia argument na tekst.
#define TO_STRING(x)        #x

/// @brief Name of the language file, for example "lang/PL.h". \n
/// Nazwa pliku języka, np. "lang/PL.h".
#define LANGUAGE_FILE(x)    TO_STRING(lang/x.h)

const char language_json[] =
#include LANGUAGE_FILE(WEB_LANGUAGE)
;

void language_text(const char *key, char *out, size_t size)
{
    char mark[40];

    snprintf(mark, sizeof(mark), "\n\"%s\":\"", key);
    const char *text = strstr(language_json, mark);
    if (!text) {
        snprintf(out, size, "%s", key);
        return;
    }
    text += strlen(mark);
    snprintf(out, size, "%.*s", (int)strcspn(text, "\""), text);
}

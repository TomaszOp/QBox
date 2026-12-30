/**
 * @file language.c
 * @brief EN: Texts in the language selected in config.h.
 *        PL: Napisy w języku wybranym w config.h.
 */

#include "language.h"

#include <stdio.h>
#include <string.h>
#include "config.h"

/** EN: Turns its argument into text.
 *  PL: Zamienia argument na tekst. */
#define TO_STRING(x)        #x

/** EN: Name of the language file, for example "lang/PL.h".
 *  PL: Nazwa pliku języka, np. "lang/PL.h". */
#define LANGUAGE_FILE(x)    TO_STRING(lang/x.h)

// EN: The language file is one raw string, so it is simply included here.
// PL: Plik języka to jeden surowy napis, więc jest tu po prostu dołączony.
const char language_json[] =
#include LANGUAGE_FILE(WEB_LANGUAGE)
;

// EN: Looks for the text "key":" at the start of a line, so the language files keep one text per line.
// PL: Szuka tekstu "klucz":" na początku linii, dlatego w plikach języków jeden napis to jedna linia.
void language_text(const char *key, char *out, size_t size)
{
    char mark[40];      // EN: start of the line with the key PL: początek linii z kluczem

    snprintf(mark, sizeof(mark), "\n\"%s\":\"", key);
    const char *text = strstr(language_json, mark);
    if (!text) {
        snprintf(out, size, "%s", key);
        return;
    }
    text += strlen(mark);
    snprintf(out, size, "%.*s", (int)strcspn(text, "\""), text);
}

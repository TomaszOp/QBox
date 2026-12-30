/**
 * @file language.h
 * @brief EN: Texts in the language selected in config.h (WEB_LANGUAGE).
 *        PL: Napisy w języku wybranym w config.h (WEB_LANGUAGE).
 */

#pragma once

#include <stddef.h>

/** EN: All texts of the language file in the JSON format.
 *  PL: Wszystkie napisy z pliku języka w formacie JSON. */
extern const char language_json[];

/**
 * @brief EN: Finds one text.
 *        PL: Znajduje jeden napis.
 *
 * @param key  EN: Key from the language file.
 *             PL: Klucz z pliku języka.
 * @param[out] out  EN: Place for the text (UTF-8). When there is no such key, the key itself.
 *                  PL: Miejsce na napis (UTF-8). Gdy nie ma takiego klucza, sam klucz.
 * @param size EN: Size of the place in bytes.
 *             PL: Rozmiar miejsca w bajtach.
 */
void language_text(const char *key, char *out, size_t size);

#ifndef UTF8_HPP
#define UTF8_HPP
/**
 * @file Utf8.hpp
 * @brief Hilfsfunktionen für UTF-8-Text.
 */
#include <cstddef>
#include <string>
#include <string_view>

namespace deutsch::quelle {

/** @brief Ein dekodiertes Zeichen und seine Länge in Bytes. */
struct Zeichen {
    char32_t wert = 0;        ///< Codepoint; U+FFFD bei ungültiger Bytefolge.
    std::size_t laenge = 0;   ///< Anzahl der Bytes; 0 am Textende, 1 bei ungültiger Bytefolge.
};

/**
 * @brief Dekodiert das Zeichen an einer Stelle.
 * @param text UTF-8-Text.
 * @param stelle Byteversatz des Zeichens.
 * @return Zeichen mit Länge; Länge 0, wenn die Stelle am oder hinter dem Ende liegt.
 */
Zeichen dekodiere(std::string_view text, std::size_t stelle);

/**
 * @brief Prüft einen Text streng auf gültiges UTF-8 (RFC 3629).
 * @param text Zu prüfende Bytes.
 * @return true, wenn jede Bytefolge gültig ist (keine überlangen Formen, keine
 *         Ersatzzeichen U+D800–U+DFFF, nichts über U+10FFFF); leerer Text ist gültig.
 */
bool istGueltigesUtf8(std::string_view text);

/**
 * @brief Kodiert einen Codepoint als UTF-8.
 * @param zeichen Gültiger Unicode-Codepoint.
 * @return UTF-8-Bytefolge.
 */
std::string kodiere(char32_t zeichen);

/**
 * @brief Zählt die Codepoints eines gültigen UTF-8-Texts.
 * @param text UTF-8-Text.
 * @return Anzahl der Codepoints.
 */
std::size_t anzahlZeichen(std::string_view text);

/**
 * @brief Prüft auf einen Großbuchstaben nach REQ-LEX-01.
 * @param zeichen Codepoint.
 * @return true bei A–Z, Ä, Ö, Ü, ẞ.
 */
bool istGrossbuchstabe(char32_t zeichen);

/**
 * @brief Prüft auf einen Kleinbuchstaben nach REQ-LEX-01.
 * @param zeichen Codepoint.
 * @return true bei a–z, ä, ö, ü, ß.
 */
bool istKleinbuchstabe(char32_t zeichen);

/**
 * @brief Wandelt den ersten Buchstaben eines Worts in einen Kleinbuchstaben um (REQ-LEX-01a).
 * @param wort UTF-8-Wort, darf leer sein.
 * @return Wort mit kleinem Anfangsbuchstaben; unverändert, wenn es nicht mit
 *         einem deutschen Großbuchstaben beginnt.
 */
std::string mitKleinemAnfang(std::string_view wort);

} // namespace deutsch::quelle
#endif // UTF8_HPP

/**
 * @file Utf8.cpp
 * @brief UTF-8 dekodieren, kodieren und prüfen; deutsche Buchstaben.
 */
#include "deutsch/quelle/Utf8.hpp"

namespace deutsch::quelle {
namespace {

constexpr char32_t ERSATZ = 0xFFFD;
constexpr Zeichen UNGUELTIG{ERSATZ, 1};

/** @brief Prüft auf ein Folgebyte (10xxxxxx). @param byte Byte. @return true bei einem Folgebyte. */
constexpr bool istFolgebyte(unsigned char byte) { return (byte & 0xC0U) == 0x80U; }

/**
 * @brief Dekodiert ein Zeichen streng nach RFC 3629.
 * @param text Text.
 * @param stelle Byteversatz kleiner als text.size().
 * @param ziel Ergebnis; bei ungültiger Bytefolge U+FFFD mit Länge 1.
 * @return true bei gültiger Bytefolge.
 */
bool dekodiereStreng(std::string_view text, std::size_t stelle, Zeichen& ziel) {
    const auto byte = [&](std::size_t i) { return static_cast<unsigned char>(text[stelle + i]); };
    ziel = UNGUELTIG;
    const unsigned char erstes = byte(0);
    if (erstes < 0x80U) {
        ziel = {erstes, 1};
        return true;
    }
    std::size_t laenge = 0;
    char32_t wert = 0;
    char32_t kleinster = 0;
    if ((erstes & 0xE0U) == 0xC0U) {
        laenge = 2;
        wert = erstes & 0x1FU;
        kleinster = 0x80;
    } else if ((erstes & 0xF0U) == 0xE0U) {
        laenge = 3;
        wert = erstes & 0x0FU;
        kleinster = 0x800;
    } else if ((erstes & 0xF8U) == 0xF0U) {
        laenge = 4;
        wert = erstes & 0x07U;
        kleinster = 0x10000;
    } else {
        return false;
    }
    if (text.size() - stelle < laenge) {
        return false;
    }
    for (std::size_t i = 1; i < laenge; ++i) {
        if (!istFolgebyte(byte(i))) {
            return false;
        }
        wert = (wert << 6U) | (byte(i) & 0x3FU);
    }
    if (wert < kleinster || wert > 0x10FFFF || (wert >= 0xD800 && wert <= 0xDFFF)) {
        return false;
    }
    ziel = {wert, laenge};
    return true;
}

} // namespace

/**
 * @brief Dekodiert das Zeichen an einer Stelle.
 * @param text UTF-8-Text.
 * @param stelle Byteversatz des Zeichens.
 * @return Zeichen mit Länge; Länge 0 am oder hinter dem Ende, U+FFFD mit Länge 1 bei ungültiger Bytefolge.
 */
Zeichen dekodiere(std::string_view text, std::size_t stelle) {
    Zeichen ergebnis;
    if (stelle < text.size()) {
        dekodiereStreng(text, stelle, ergebnis);
    }
    return ergebnis;
}

/**
 * @brief Prüft einen Text streng auf gültiges UTF-8 (RFC 3629).
 * @param text Zu prüfende Bytes.
 * @return true, wenn jede Bytefolge gültig ist; leerer Text ist gültig.
 */
bool istGueltigesUtf8(std::string_view text) {
    Zeichen zeichen;
    for (std::size_t i = 0; i < text.size(); i += zeichen.laenge) {
        if (!dekodiereStreng(text, i, zeichen)) {
            return false;
        }
    }
    return true;
}

/**
 * @brief Kodiert einen Codepoint als UTF-8.
 * @param zeichen Gültiger Unicode-Codepoint.
 * @return UTF-8-Bytefolge.
 */
std::string kodiere(char32_t zeichen) {
    const auto folge = [&](unsigned verschiebung) {
        return static_cast<char>(0x80U | ((zeichen >> verschiebung) & 0x3FU));
    };
    if (zeichen < 0x80) {
        return {static_cast<char>(zeichen)};
    }
    if (zeichen < 0x800) {
        return {static_cast<char>(0xC0U | (zeichen >> 6U)), folge(0)};
    }
    if (zeichen < 0x10000) {
        return {static_cast<char>(0xE0U | (zeichen >> 12U)), folge(6), folge(0)};
    }
    return {static_cast<char>(0xF0U | (zeichen >> 18U)), folge(12), folge(6), folge(0)};
}

/**
 * @brief Zählt die Codepoints eines gültigen UTF-8-Texts.
 * @param text UTF-8-Text.
 * @return Anzahl der Codepoints.
 */
std::size_t anzahlZeichen(std::string_view text) {
    std::size_t anzahl = 0;
    for (const char c : text) {
        if (!istFolgebyte(static_cast<unsigned char>(c))) {
            ++anzahl;
        }
    }
    return anzahl;
}

/**
 * @brief Prüft auf einen Großbuchstaben nach REQ-LEX-01.
 * @param zeichen Codepoint.
 * @return true bei A–Z, Ä, Ö, Ü, ẞ.
 */
bool istGrossbuchstabe(char32_t zeichen) {
    return (zeichen >= U'A' && zeichen <= U'Z') || zeichen == U'Ä' || zeichen == U'Ö' || zeichen == U'Ü' ||
           zeichen == U'ẞ';
}

/**
 * @brief Prüft auf einen Kleinbuchstaben nach REQ-LEX-01.
 * @param zeichen Codepoint.
 * @return true bei a–z, ä, ö, ü, ß.
 */
bool istKleinbuchstabe(char32_t zeichen) {
    return (zeichen >= U'a' && zeichen <= U'z') || zeichen == U'ä' || zeichen == U'ö' || zeichen == U'ü' ||
           zeichen == U'ß';
}

/**
 * @brief Wandelt den ersten Buchstaben eines Worts in einen Kleinbuchstaben um (REQ-LEX-01a).
 * @param wort UTF-8-Wort, darf leer sein.
 * @return Wort mit kleinem Anfangsbuchstaben; sonst unverändert.
 */
std::string mitKleinemAnfang(std::string_view wort) {
    const Zeichen erstes = dekodiere(wort, 0);
    if (!istGrossbuchstabe(erstes.wert)) {
        return std::string(wort);
    }
    // Bei A–Z, Ä, Ö und Ü liegt der Kleinbuchstabe 32 Codepoints dahinter.
    const char32_t klein = erstes.wert == U'ẞ' ? U'ß' : erstes.wert + 32;
    return kodiere(klein) + std::string(wort.substr(erstes.laenge));
}

} // namespace deutsch::quelle

/**
 * @file Utf8Test.cpp
 * @brief Tests zu Utf8.hpp nach der Dokumentation, REQ-LEX-01 und REQ-LEX-01a.
 */
#include <string>
#include <string_view>
#include <vector>

#include "TestRahmen.hpp"
#include "deutsch/quelle/Utf8.hpp"

using namespace deutsch::quelle;

namespace {

/** @brief Ein Codepoint mit seiner UTF-8-Bytefolge. */
struct Paar {
    char32_t wert;       ///< Codepoint.
    std::string bytes;   ///< Zugehörige Bytes.
};

/** @brief Liefert die Codepoints an den Grenzen der vier Längen. @return Codepoints mit ihren Bytes. */
std::vector<Paar> grenzwerte() {
    return {{U'\0', std::string(1, '\0')},
            {0x7F, "\x7F"},
            {0x80, "\xC2\x80"},
            {0x7FF, "\xDF\xBF"},
            {0x800, "\xE0\xA0\x80"},
            {0xD7FF, "\xED\x9F\xBF"},
            {0xE000, "\xEE\x80\x80"},
            {0xFFFF, "\xEF\xBF\xBF"},
            {0x10000, "\xF0\x90\x80\x80"},
            {0x10FFFF, "\xF4\x8F\xBF\xBF"}};
}

/** @brief Liefert Texte, die an Stelle 0 mit einer ungültigen Bytefolge beginnen. @return Ungültige Bytefolgen. */
std::vector<std::string> ungueltigeFolgen() {
    return {"\x80",              // Folgebyte ohne Anfang
            "\xBF",
            "\xC3",              // abgeschnitten
            "\xE2\x82",
            "\xF0\x9F\x98",
            "\xC3" "A",          // falsches Folgebyte
            "\xE2\x82" "A",
            "\xF0\x9F\x98" "A",
            "\xC0\x80",          // überlang
            "\xC1\xBF",
            "\xE0\x80\x80",
            "\xE0\x9F\xBF",
            "\xF0\x80\x80\x80",
            "\xF0\x8F\xBF\xBF",
            "\xED\xA0\x80",      // U+D800
            "\xED\xBF\xBF",      // U+DFFF
            "\xF4\x90\x80\x80",  // U+110000
            "\xF5\x80\x80\x80",
            "\xF8\x88\x80\x80\x80",
            "\xFE",
            "\xFF"};
}

/** @brief Prüft, ob ein Codepoint in einer Liste steht. @param liste Codepoints. @param zeichen Gesuchter Codepoint. @return true, wenn enthalten. */
bool enthaelt(std::u32string_view liste, char32_t zeichen) {
    return liste.find(zeichen) != std::u32string_view::npos;
}

} // namespace

TEST(Dekodiere, Grenzwerte) {
    for (const Paar& paar : grenzwerte()) {
        const Zeichen ist = dekodiere(paar.bytes, 0);
        PRUEFE_GLEICH(paar.wert, ist.wert);
        PRUEFE_GLEICH(paar.bytes.size(), ist.laenge);
    }
}

TEST(Dekodiere, StelleImText) {
    const std::string text = "aä€😀z";
    PRUEFE_GLEICH(U'a', dekodiere(text, 0).wert);
    PRUEFE_GLEICH(U'ä', dekodiere(text, 1).wert);
    PRUEFE_GLEICH(2u, dekodiere(text, 1).laenge);
    PRUEFE_GLEICH(U'€', dekodiere(text, 3).wert);
    PRUEFE_GLEICH(3u, dekodiere(text, 3).laenge);
    PRUEFE_GLEICH(U'😀', dekodiere(text, 6).wert);
    PRUEFE_GLEICH(4u, dekodiere(text, 6).laenge);
    PRUEFE_GLEICH(U'z', dekodiere(text, 10).wert);
}

TEST(Dekodiere, AmUndHinterDemEnde) {
    PRUEFE_GLEICH(0u, dekodiere("", 0).laenge);
    PRUEFE_GLEICH(0u, dekodiere("", 5).laenge);
    PRUEFE_GLEICH(0u, dekodiere("abc", 3).laenge);
    PRUEFE_GLEICH(0u, dekodiere("abc", 4).laenge);
    PRUEFE_GLEICH(0u, dekodiere("abc", std::string_view::npos).laenge);
}

TEST(Dekodiere, UngueltigeBytefolge) {
    for (const std::string& folge : ungueltigeFolgen()) {
        const Zeichen ist = dekodiere(folge, 0);
        PRUEFE_GLEICH(char32_t{0xFFFD}, ist.wert);
        PRUEFE_GLEICH(1u, ist.laenge);
    }
}

TEST(Dekodiere, FolgebyteMittenImZeichen) {
    const Zeichen ist = dekodiere("ä", 1);
    PRUEFE_GLEICH(char32_t{0xFFFD}, ist.wert);
    PRUEFE_GLEICH(1u, ist.laenge);
}

TEST(Dekodiere, LiestNichtHinterDasEndeDerSicht) {
    const std::string_view abgeschnitten = std::string_view("€").substr(0, 2);
    const Zeichen ist = dekodiere(abgeschnitten, 0);
    PRUEFE_GLEICH(char32_t{0xFFFD}, ist.wert);
    PRUEFE_GLEICH(1u, ist.laenge);
}

TEST(Dekodiere, GueltigesErsatzzeichenHatDreiBytes) {
    const Zeichen ist = dekodiere("\xEF\xBF\xBD", 0);
    PRUEFE_GLEICH(char32_t{0xFFFD}, ist.wert);
    PRUEFE_GLEICH(3u, ist.laenge);
}

TEST(GueltigesUtf8, GueltigeTexte) {
    PRUEFE(istGueltigesUtf8(""));
    PRUEFE(istGueltigesUtf8("Anna ist 5."));
    PRUEFE(istGueltigesUtf8("Größe äöüßẞ € 😀"));
    PRUEFE(istGueltigesUtf8("\xEF\xBB\xBF" "Anna"));
    PRUEFE(istGueltigesUtf8(std::string_view("a\0b", 3)));
    for (const Paar& paar : grenzwerte()) PRUEFE(istGueltigesUtf8(paar.bytes));
}

TEST(GueltigesUtf8, UngueltigeTexte) {
    for (const std::string& folge : ungueltigeFolgen()) {
        PRUEFE(!istGueltigesUtf8(folge));
        PRUEFE(!istGueltigesUtf8("Anna " + folge));
        PRUEFE(!istGueltigesUtf8(folge + " Anna"));
    }
}

TEST(GueltigesUtf8, FehlerAmEndeEinesLangenTexts) {
    const std::string lang(100000, 'a');
    PRUEFE(istGueltigesUtf8(lang));
    PRUEFE(!istGueltigesUtf8(lang + "\xC3"));
}

TEST(Kodiere, Grenzwerte) {
    for (const Paar& paar : grenzwerte()) PRUEFE_GLEICH(paar.bytes, kodiere(paar.wert));
}

TEST(Kodiere, DeutscheBuchstaben) {
    PRUEFE_GLEICH("A", kodiere(U'A'));
    PRUEFE_GLEICH("ä", kodiere(U'ä'));
    PRUEFE_GLEICH("ß", kodiere(U'ß'));
    PRUEFE_GLEICH("ẞ", kodiere(U'ẞ'));
    PRUEFE_GLEICH("€", kodiere(U'€'));
}

TEST(Kodiere, AlleCodepointsHinUndZurueck) {
    std::size_t abweichungen = 0;
    for (char32_t zeichen = 0; zeichen <= 0x10FFFF; ++zeichen) {
        if (zeichen == 0xD800) zeichen = 0xE000;
        const std::string bytes = kodiere(zeichen);
        const Zeichen ist = dekodiere(bytes, 0);
        if (ist.wert != zeichen || ist.laenge != bytes.size() || !istGueltigesUtf8(bytes)) ++abweichungen;
    }
    PRUEFE_GLEICH(0u, abweichungen);
}

TEST(AnzahlZeichen, ZaehltCodepoints) {
    PRUEFE_GLEICH(0u, anzahlZeichen(""));
    PRUEFE_GLEICH(1u, anzahlZeichen("a"));
    PRUEFE_GLEICH(1u, anzahlZeichen("ä"));
    PRUEFE_GLEICH(1u, anzahlZeichen("😀"));
    PRUEFE_GLEICH(5u, anzahlZeichen("aä€😀z"));
    PRUEFE_GLEICH(3u, anzahlZeichen("\t\r\n"));
    PRUEFE_GLEICH(3u, anzahlZeichen(std::string_view("a\0b", 3)));
}

TEST(AnzahlZeichen, KombinierendeZeichenZaehlenEinzeln) {
    PRUEFE_GLEICH(2u, anzahlZeichen("a\xCC\x88"));
}

TEST(Grossbuchstabe, GenauDieDeutschen) {
    for (char32_t zeichen = 0; zeichen <= 0x2FFF; ++zeichen) {
        const bool erwartet = (zeichen >= U'A' && zeichen <= U'Z') || enthaelt(U"ÄÖÜẞ", zeichen);
        if (istGrossbuchstabe(zeichen) != erwartet) PRUEFE_GLEICH(0, static_cast<long long>(zeichen));
    }
    PRUEFE(!istGrossbuchstabe(0x10FFFF));
}

TEST(Kleinbuchstabe, GenauDieDeutschen) {
    for (char32_t zeichen = 0; zeichen <= 0x2FFF; ++zeichen) {
        const bool erwartet = (zeichen >= U'a' && zeichen <= U'z') || enthaelt(U"äöüß", zeichen);
        if (istKleinbuchstabe(zeichen) != erwartet) PRUEFE_GLEICH(0, static_cast<long long>(zeichen));
    }
    PRUEFE(!istKleinbuchstabe(0x10FFFF));
}

TEST(KleinerAnfang, WandeltNurDenErstenBuchstabenUm) {
    PRUEFE_GLEICH("wenn", mitKleinemAnfang("Wenn"));
    PRUEFE_GLEICH("a", mitKleinemAnfang("A"));
    PRUEFE_GLEICH("z", mitKleinemAnfang("Z"));
    PRUEFE_GLEICH("aBC", mitKleinemAnfang("ABC"));
    PRUEFE_GLEICH("äÄ", mitKleinemAnfang("ÄÄ"));
    PRUEFE_GLEICH("öl", mitKleinemAnfang("Öl"));
    PRUEFE_GLEICH("übergibt", mitKleinemAnfang("Übergibt"));
    PRUEFE_GLEICH("ßa", mitKleinemAnfang("ẞa"));
}

TEST(KleinerAnfang, LaesstAndereAnfaengeUnveraendert) {
    for (const char* wort : {"", "wenn", "übergibt", "ß", "1A", "_A", " A", "Émile", "Ñ", "Ω", "😀A"}) {
        PRUEFE_GLEICH(std::string(wort), mitKleinemAnfang(wort));
    }
}

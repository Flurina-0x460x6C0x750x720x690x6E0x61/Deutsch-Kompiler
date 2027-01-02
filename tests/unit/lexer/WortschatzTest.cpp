/**
 * @file WortschatzTest.cpp
 * @brief Tests der Wortklassen und reservierten Wörter (REQ-LEX-01, REQ-LEX-09, Synonyme.md 8 bis 10).
 */
#include <array>
#include <limits>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "TestRahmen.hpp"
#include "deutsch/lexer/Wortschatz.hpp"

using namespace deutsch;
using namespace deutsch::lexer;

namespace {

/**
 * @brief Vermerkt einen Fehlschlag mit dem geprüften Wort.
 * @param bedingung Erwartete Bedingung.
 * @param wort Geprüftes Wort.
 * @param zeile Zeile des Aufrufs.
 */
void pruefeWort(bool bedingung, std::string_view wort, int zeile) {
    if (!bedingung) test::fehlschlag(__FILE__, zeile, "unerwartetes Ergebnis für \"" + std::string(wort) + "\"");
}

/** @brief Wertnomen je Kategorie (Synonyme.md, Abschnitt 8). */
const std::map<WertnomenKategorie, std::vector<std::string>> WERTNOMEN{
    {WertnomenKategorie::NUR_ZAHLEN, {"Alter", "Größe", "Gewicht", "Reichweite", "Zahl", "Länge", "Höhe", "Menge", "Anzahl", "Betrag"}},
    {WertnomenKategorie::NUR_TEXT, {"Name", "Namen", "Eingabe", "Titel", "Spruch", "Satz", "Bezeichnung", "Wortlaut", "Text"}},
    {WertnomenKategorie::JEDER_TYP, {"Wert", "Ergebnis", "Inhalt", "Angabe", "Information", "Stand"}}};

/** @brief Zahlwörter von 1 bis 12. */
const std::array<std::string, 12> ZAHLWOERTER{"eins",   "zwei", "drei", "vier", "fünf", "sechs",
                                              "sieben", "acht", "neun", "zehn", "elf",  "zwölf"};

/** @brief Alle Währungssymbole aus Synonyme.md, Abschnitt 10 (Kategorie Sc, Unicode 15.0). */
const std::u32string WAEHRUNGSSYMBOLE = U"$¢£¤¥\u058F\u060B\u07FE\u07FF\u09F2\u09F3\u09FB\u0AF1\u0BF9\u0E3F\u17DB"
                                        U"\u20A0\u20A1\u20A2\u20A3\u20A4\u20A5\u20A6\u20A7\u20A8\u20A9\u20AA\u20AB\u20AC\u20AD\u20AE\u20AF"
                                        U"\u20B0\u20B1\u20B2\u20B3\u20B4\u20B5\u20B6\u20B7\u20B8\u20B9\u20BA\u20BB\u20BC\u20BD\u20BE\u20BF\u20C0"
                                        U"\uA838\uFDFC\uFE69\uFF04\uFFE0\uFFE1\uFFE5\uFFE6"
                                        U"\U00011FDD\U00011FDE\U00011FDF\U00011FE0\U0001E2FF\U0001ECB0";

} // namespace

TEST(Wortschatz, Artikel) {
    for (const char* wort : {"der", "das", "ein", "eine", "Der", "Das", "Ein", "Eine"}) pruefeWort(istArtikel(wort), wort, __LINE__);
    for (const char* wort : {"", "d", "er", "ihr", "Anna", "wenn", "DER", "der ", "derr"}) pruefeWort(!istArtikel(wort), wort, __LINE__);
}

TEST(Wortschatz, Pronomen) {
    for (const char* wort : {"ihr", "ihren", "seinen", "sein", "er", "sie", "es", "sich", "Er", "Sie", "Ihr", "Es"})
        pruefeWort(istPronomen(wort), wort, __LINE__);
    for (const char* wort : {"", "e", "der", "eine", "Anna", "wenn", "ER", "er "}) pruefeWort(!istPronomen(wort), wort, __LINE__);
}

TEST(Wortschatz, ReservierteWertnomen) {
    for (const auto& [kategorie, woerter] : WERTNOMEN)
        for (const std::string& wort : woerter) pruefeWort(reservierteWortart(wort) == Wortart::WERTNOMEN, wort, __LINE__);
}

TEST(Wortschatz, ReservierteSchluesselnomen) {
    for (const char* wort : {"Summe", "Liste", "Modul", "Feld", "Feldern", "Zeile", "Quotient", "Quotienten", "Zahlen", "Faktor", "Produkt",
                             "Jahr", "Jahre", "Kilo"})
        pruefeWort(reservierteWortart(wort) == Wortart::SCHLUESSELNOMEN, wort, __LINE__);
}

TEST(Wortschatz, ReservierteArtikelPronomenSchluesselwoerter) {
    for (const char* wort : {"Der", "Das", "Ein", "Eine"}) pruefeWort(reservierteWortart(wort) == Wortart::ARTIKEL, wort, __LINE__);
    for (const char* wort : {"Er", "Sie"}) pruefeWort(reservierteWortart(wort) == Wortart::PRONOMEN, wort, __LINE__);
    for (const char* wort : {"Wenn", "Falls", "Solange", "Im"})
        pruefeWort(reservierteWortart(wort) == Wortart::SCHLUESSELWORT, wort, __LINE__);
    // REQ-LEX-01a nennt "Dieses" als verboten, aber ohne Wortart.
    PRUEFE(reservierteWortart("Dieses").has_value());
}

TEST(Wortschatz, ErlaubteNamen) {
    for (const char* wort : {"", "Anna", "Paul", "Emma", "Auto", "Obst", "Euro", "Max_muster_2", "A"})
        pruefeWort(!reservierteWortart(wort).has_value(), wort, __LINE__);
}

TEST(Wortschatz, Wertnomenkategorie) {
    for (const auto& [kategorie, woerter] : WERTNOMEN)
        for (const std::string& wort : woerter) pruefeWort(wertnomenKategorie(wort) == kategorie, wort, __LINE__);
    for (const char* wort : {"", "Anna", "Liste", "Summe", "Zahlen", "Der"}) pruefeWort(!wertnomenKategorie(wort).has_value(), wort, __LINE__);
}

TEST(Wortschatz, Grundform) {
    PRUEFE_GLEICH(std::string("Name"), grundform("Namen"));
    for (const auto& [kategorie, woerter] : WERTNOMEN)
        for (const std::string& wort : woerter)
            if (wort != "Namen") PRUEFE_GLEICH(wort, grundform(wort));
}

TEST(Wortschatz, Zahlwortwert) {
    for (std::size_t i = 0; i < ZAHLWOERTER.size(); ++i)
        pruefeWort(zahlwortwert(ZAHLWOERTER[i]) == static_cast<int>(i + 1), ZAHLWOERTER[i], __LINE__);
    for (const char* wort : {"", "null", "ein", "dreizehn", "zwoelf", "zwei ", "5", "Anna"}) pruefeWort(!zahlwortwert(wort).has_value(), wort, __LINE__);
}

TEST(Wortschatz, OrdinalzahlenAlsWort) {
    const std::array<std::string, 12> staemme{"erst",  "zweit", "dritt", "viert", "fünft", "sechst",
                                              "siebt", "acht",  "neunt", "zehnt", "elft",  "zwölft"};
    for (std::size_t i = 0; i < staemme.size(); ++i)
        for (const char* endung : {"e", "en", "er", "es"}) PRUEFE(ordinalwert(staemme[i] + endung) == std::to_string(i + 1));
}

TEST(Wortschatz, OrdinalzahlenAlsZiffern) {
    for (const std::string zahl : {"13", "14", "20", "100", "340282366920938463463374607431768211455"})
        for (const char* endung : {"te", "ten", "ter", "tes"}) pruefeWort(ordinalwert(zahl + endung) == zahl, zahl + endung, __LINE__);
}

TEST(Wortschatz, KeineOrdinalzahlen) {
    for (const char* wort : {"", "erst", "eins", "dreizehnte", "13", "13t", "te", "ten", "-13te", "1te", "12ten", "1,5te", "13 te", "13tex", "Anna"})
        pruefeWort(!ordinalwert(wort).has_value(), wort, __LINE__);
}

TEST(Wortschatz, Waehrung) {
    for (const char* text : {"$", "€", "£", "₿", "\U0001ECB0", "CHF", "EUR", "USD", "JPY", "GBP"}) pruefeWort(istWaehrung(text), text, __LINE__);
    for (const char* text : {"", "Euro", "Franken", "€€", "€5", "km", "DEM", "QQQ", "CH", "CHFF", "%"}) pruefeWort(!istWaehrung(text), text, __LINE__);
}

TEST(Wortschatz, WaehrungssymboleVollstaendig) {
    PRUEFE_GLEICH(63, WAEHRUNGSSYMBOLE.size());
    for (char32_t zeichen = 0; zeichen <= 0x10FFFF; ++zeichen) {
        const bool erwartet = WAEHRUNGSSYMBOLE.find(zeichen) != std::u32string::npos;
        if (istWaehrungssymbol(zeichen) != erwartet)
            test::fehlschlag(__FILE__, __LINE__, "Codepoint " + std::to_string(static_cast<unsigned long>(zeichen)) + " falsch eingeordnet");
    }
}

TEST(Wortschatz, Einheiten) {
    for (const char* text : {"km", "m", "g", "kilo", "Kilo", "Jahr", "Jahre", "€", "$", "CHF"}) pruefeWort(istEinheit(text), text, __LINE__);
    for (const char* text : {"", "KM", "Km", "M", "G", "kg", "jahr", "jahre", "Euro", "Anna", "km "}) pruefeWort(!istEinheit(text), text, __LINE__);
}

TEST(Wortschatz, EinheitErgibtKommazahl) {
    for (const char* einheit : {"km", "m", "g", "kilo", "Kilo", "€", "$", "CHF"}) pruefeWort(einheitErgibtKommazahl(einheit), einheit, __LINE__);
    for (const char* einheit : {"Jahr", "Jahre"}) pruefeWort(!einheitErgibtKommazahl(einheit), einheit, __LINE__);
}

TEST(Wortschatz, Frageoperationen) {
    const std::map<Frageoperation, std::vector<std::string>> woerter{
        {Frageoperation::SUMME, {"zusammen", "Zusammen", "Summe", "summe"}},
        {Frageoperation::PRODUKT, {"mal", "Mal", "Produkt", "produkt"}},
        {Frageoperation::DIFFERENZ, {"mehr", "Mehr", "älter", "Älter", "schwerer", "weniger", "jünger", "leichter", "Differenz", "größer", "kleiner",
                                     "höher", "länger", "weiter", "stärker", "niedriger", "kürzer", "geringer", "schwächer"}},
        {Frageoperation::QUOTIENT, {"Faktor", "faktor", "wievielmal", "Wievielmal", "Quotient", "geteilt", "Geteilt"}}};
    for (const auto& [operation, liste] : woerter)
        for (const std::string& wort : liste) pruefeWort(fragewortOperation(wort) == operation, wort, __LINE__);
    for (const char* wort : {"", "Anna", "bin", "viel", "MEHR", "mehrr", "meh"}) pruefeWort(!fragewortOperation(wort).has_value(), wort, __LINE__);
}

TEST(Wortschatz, AnzahlAlsWort) {
    PRUEFE_GLEICH(std::string("0"), anzahlAlsWort(0));
    for (std::size_t i = 0; i < ZAHLWOERTER.size(); ++i) PRUEFE_GLEICH(ZAHLWOERTER[i], anzahlAlsWort(i + 1));
    PRUEFE_GLEICH(std::string("13"), anzahlAlsWort(13));
    PRUEFE_GLEICH(std::string("1000000"), anzahlAlsWort(1000000));
    const std::size_t groesste = std::numeric_limits<std::size_t>::max();
    PRUEFE_GLEICH(std::to_string(groesste), anzahlAlsWort(groesste));
}

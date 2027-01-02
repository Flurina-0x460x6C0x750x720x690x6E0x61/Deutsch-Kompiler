/**
 * @file RechnungTest.cpp
 * @brief Tests für das Rechnen und Umwandeln beliebiger Werte aus Rechnung.hpp.
 *
 * Geprüft wird nur, was die Schnittstelle selbst festlegt. Die Erwartungswerte
 * stammen aus Python (int, fractions.Fraction), nicht aus dem Prüfling.
 */
#include "TestRahmen.hpp"
#include "deutsch_laufzeit/Rechnung.hpp"

#include <deque>
#include <string>
#include <vector>

using namespace deu;

namespace {

/** @brief Liest 64 Hexziffern als 256-Bit-Wert. @param hex Ziffern, höchstwertige zuerst. @return Wert vom Typ T. */
template <class T> T vonHex(const std::string& hex) {
    T ergebnis{};
    for (std::size_t i = 0; i < 4; ++i) ergebnis.w[3 - i] = std::stoull(hex.substr(i * 16, 16), nullptr, 16);
    return ergebnis;
}
/** @brief Stellt einen 256-Bit-Wert dar. @param wert Ganzzahl oder Kommazahl. @return 64 Hexziffern, höchstwertige zuerst. */
template <class T> std::string hex(const T& wert) {
    std::string text;
    for (int i = 3; i >= 0; --i)
        for (int bit = 60; bit >= 0; bit -= 4) text += "0123456789abcdef"[(wert.w[i] >> bit) & 15U];
    return text;
}
/** @brief Liest eine Kommazahl aus ihrem Bitmuster. @param bits 64 Hexziffern. @return Kommazahl. */
[[maybe_unused]] Kommazahl k(const std::string& bits) { return vonHex<Kommazahl>(bits); }
/** @brief Baut eine Ganzzahl unabhängig vom Prüfling. @param dezimal Ziffern, optional mit "-" davor. @return Ganzzahl. */
[[maybe_unused]] Ganzzahl g(const std::string& dezimal) {
    Ganzzahl ergebnis{};
    const bool negativ = dezimal[0] == '-';
    for (std::size_t i = negativ ? 1 : 0; i < dezimal.size(); ++i) {
        unsigned __int128 uebertrag = static_cast<unsigned>(dezimal[i] - '0');
        for (auto& wort : ergebnis.w) {
            uebertrag += static_cast<unsigned __int128>(wort) * 10U;
            wort = static_cast<std::uint64_t>(uebertrag);
            uebertrag >>= 64;
        }
    }
    if (negativ) {
        unsigned __int128 uebertrag = 1;
        for (auto& wort : ergebnis.w) {
            uebertrag += static_cast<std::uint64_t>(~wort);
            wort = static_cast<std::uint64_t>(uebertrag);
            uebertrag >>= 64;
        }
    }
    return ergebnis;
}
/** @brief Speicher für Textergebnisse eines Testfalls. */
struct Ablage { std::deque<std::vector<char>> bloecke; };
/** @brief Liefert genau die verlangten Bytes, damit der Sanitizer Überläufe meldet. @param kontext Zeiger auf Ablage. @param bytes Anzahl. @return Speicher. */
char* hole(void* kontext, std::size_t bytes) {
    auto& ablage = *static_cast<Ablage*>(kontext);
    ablage.bloecke.emplace_back();
    ablage.bloecke.back().reserve(bytes == 0 ? 1 : bytes);
    return ablage.bloecke.back().data();
}
/** @brief Baut einen Speichergeber. @param ablage Ziel. @return Speichergeber. */
Speichergeber geber(Ablage& ablage) { return Speichergeber{hole, &ablage}; }

/** @brief Baut einen Ganzzahlwert. @param dezimal Zahl dezimal. @return Wert. */
Wert ganz(const std::string& dezimal) {
    Wert w;
    w.art = Wertart::GANZZAHL;
    w.ganz = g(dezimal);
    return w;
}
/** @brief Baut einen Kommazahlwert. @param bits 64 Hexziffern. @return Wert. */
Wert komma(const std::string& bits) {
    Wert w;
    w.art = Wertart::KOMMAZAHL;
    w.komma = k(bits);
    return w;
}
/** @brief Baut einen Textwert. @param t Zeichenkettenliteral; muss den Wert überleben. @return Wert. */
Wert txt(const char* t) {
    Wert w;
    w.art = Wertart::TEXT;
    w.text = t;
    w.laenge = std::char_traits<char>::length(t);
    return w;
}
/** @brief Stellt einen Wert zum Vergleichen dar. @param w Wert. @return Art und Inhalt. */
std::string bild(const Wert& w) {
    switch (w.art) {
    case Wertart::GANZZAHL: return "GANZZAHL " + hex(w.ganz);
    case Wertart::KOMMAZAHL: return "KOMMAZAHL " + hex(w.komma);
    case Wertart::TEXT: return "TEXT \"" + (w.laenge == 0 ? std::string() : std::string(w.text, w.laenge)) + "\"";
    }
    return "unbekannte Art";
}
/** @brief Prüft eine Rechnung ohne Textwiederholung. @param art Operation. @param a Links. @param b Rechts. @param erwartet Ergebnis. @param links Erwartete Umwandlung links. @param rechts Erwartete Umwandlung rechts. @param ziel Art des Ziels. */
void pruefe(Rechenart art, const Wert& a, const Wert& b, const Wert& erwartet, Textumwandlung links = Textumwandlung::KEINE,
            Textumwandlung rechts = Textumwandlung::KEINE, Zielart ziel = Zielart::NATUERLICH) {
    Ablage ablage;
    const Rechenergebnis e = rechne(art, a, b, ziel, geber(ablage));
    const std::string fall = bild(a) + " (" + std::to_string(static_cast<int>(art)) + ") " + bild(b) + " = ";
    PRUEFE_GLEICH(fall + "Fehler 0", fall + "Fehler " + std::to_string(static_cast<int>(e.fehler)));
    PRUEFE_GLEICH(fall + bild(erwartet), fall + bild(e.wert));
    PRUEFE_GLEICH(links, e.links);
    PRUEFE_GLEICH(rechts, e.rechts);
    PRUEFE(!e.textWiederholt);
    PRUEFE(!e.wiederholungGerundet);
}
/** @brief Prüft, dass eine Rechnung scheitert. @param art Operation. @param a Links. @param b Rechts. @param fehler Erwarteter Fehler. */
void pruefeFehler(Rechenart art, const Wert& a, const Wert& b, Rechenfehler fehler) {
    Ablage ablage;
    const Rechenergebnis e = rechne(art, a, b, Zielart::NATUERLICH, geber(ablage));
    const std::string fall = bild(a) + " (" + std::to_string(static_cast<int>(art)) + ") " + bild(b) + " = ";
    PRUEFE_GLEICH(fall + std::to_string(static_cast<int>(fehler)), fall + std::to_string(static_cast<int>(e.fehler)));
}
/** @brief Prüft eine Umwandlung. @param w Ausgangswert. @param ziel Zielart. @param erwartet Ergebnis. @param anlass Erwarteter Warnungsanlass. */
void pruefeUmwandlung(const Wert& w, Wertart ziel, const Wert& erwartet, Textumwandlung anlass = Textumwandlung::KEINE) {
    Ablage ablage;
    const Umwandlungsergebnis e = wandleUm(w, ziel, geber(ablage));
    const std::string fall = bild(w) + " -> ";
    PRUEFE_GLEICH(Rechenfehler::KEINER, e.fehler);
    PRUEFE_GLEICH(fall + bild(erwartet), fall + bild(e.wert));
    PRUEFE_GLEICH(anlass, e.text);
}
/** @brief Prüft alsZahl. @param t Text. @param erwartet Ergebnis. @param anlass Erwarteter Warnungsanlass. */
void pruefeAlsZahl(const char* t, const Wert& erwartet, Textumwandlung anlass) {
    Ablage ablage;
    const Umwandlungsergebnis e = alsZahl(txt(t), geber(ablage));
    const std::string fall = "\"" + std::string(t) + "\" -> ";
    PRUEFE_GLEICH(Rechenfehler::KEINER, e.fehler);
    PRUEFE_GLEICH(fall + bild(erwartet), fall + bild(e.wert));
    PRUEFE_GLEICH(anlass, e.text);
}

const char* const MAXIMUM = "340282366920938463463374607431768211455";
const char* const MINIMUM = "-340282366920938463463374607431768211456";
const char* const MAXIMUM_PLUS_EINS = "340282366920938463463374607431768211456";
const std::string KOMMA_ZU_GROSS = std::string(78920, '9') + ",5"; // Zahl-String der Art KOMMAZAHL, größer als 10^78919
const std::string K_MAXIMUM = "7fffefffffffffffffffffffffffffffffffffffffffffffffffffffffffffff";
const std::string K_NULL(64, '0');
const std::string K_HALB = "3fffe00000000000000000000000000000000000000000000000000000000000";
const std::string K_ZWEIEINHALB = "4000040000000000000000000000000000000000000000000000000000000000";
constexpr auto SUMME = Rechenart::SUMME;
constexpr auto DIFFERENZ = Rechenart::DIFFERENZ;
constexpr auto PRODUKT = Rechenart::PRODUKT;
constexpr auto QUOTIENT = Rechenart::QUOTIENT;
constexpr auto ALS_ZAHL = Textumwandlung::ALS_ZAHL;
constexpr auto BYTE_SUMME = Textumwandlung::BYTE_SUMME;
constexpr auto KEINE = Textumwandlung::KEINE;

} // namespace

TEST(Schnittstelle, ZahlenwerteDerAbi) {
    PRUEFE_GLEICH(0, static_cast<int>(Wertart::GANZZAHL));
    PRUEFE_GLEICH(1, static_cast<int>(Wertart::KOMMAZAHL));
    PRUEFE_GLEICH(2, static_cast<int>(Wertart::TEXT));
    PRUEFE_GLEICH(0, static_cast<int>(SUMME));
    PRUEFE_GLEICH(1, static_cast<int>(DIFFERENZ));
    PRUEFE_GLEICH(2, static_cast<int>(PRODUKT));
    PRUEFE_GLEICH(3, static_cast<int>(QUOTIENT));
}
TEST(Rechne, GanzzahlMitGanzzahl) {
    pruefe(SUMME, ganz("2"), ganz("3"), ganz("5"));
    pruefe(DIFFERENZ, ganz("2"), ganz("3"), ganz("-1"));
    pruefe(PRODUKT, ganz("-4"), ganz("3"), ganz("-12"));
    pruefe(SUMME, ganz(MAXIMUM), ganz("0"), ganz(MAXIMUM));
    pruefe(SUMME, ganz(MAXIMUM), ganz(MINIMUM), ganz("-1"));
    pruefe(PRODUKT, ganz("18446744073709551616"), ganz("-18446744073709551616"), ganz(MINIMUM));
}
TEST(Rechne, QuotientIstImmerKommazahl) {
    pruefe(QUOTIENT, ganz("6"), ganz("3"), komma("4000000000000000000000000000000000000000000000000000000000000000"));
    pruefe(QUOTIENT, ganz("0"), ganz("3"), komma(K_NULL));
    pruefe(QUOTIENT, ganz("1"), ganz("3"), komma("3fffd55555555555555555555555555555555555555555555555555555555555"));
    pruefe(QUOTIENT, ganz("-7"), ganz("2"), komma("c0000c0000000000000000000000000000000000000000000000000000000000"));
    pruefe(QUOTIENT, ganz(MAXIMUM), ganz("7"), komma("4007c249249249249249249249249249249236db6db6db6db6db6db6db6db6db"));
    pruefe(QUOTIENT, komma(K_ZWEIEINHALB), komma(K_HALB), komma("4000140000000000000000000000000000000000000000000000000000000000"));
}
TEST(Rechne, KommazahlMitKommazahl) {
    pruefe(SUMME, komma(K_HALB), komma(K_ZWEIEINHALB), komma("4000080000000000000000000000000000000000000000000000000000000000"));
    pruefe(DIFFERENZ, komma(K_HALB), komma(K_ZWEIEINHALB), komma("c000000000000000000000000000000000000000000000000000000000000000"));
    pruefe(PRODUKT, komma(K_HALB), komma(K_ZWEIEINHALB), komma("3ffff40000000000000000000000000000000000000000000000000000000000"));
    pruefe(DIFFERENZ, komma(K_HALB), komma(K_HALB), komma(K_NULL));
}
TEST(Rechne, GanzzahlMitKommazahl) {
    // Nur Fälle mit gebrochenem Ergebnis: Sie sind allein als KOMMAZAHL darstellbar.
    pruefe(SUMME, ganz("1"), komma(K_HALB), komma("3ffff80000000000000000000000000000000000000000000000000000000000"));
    pruefe(DIFFERENZ, komma(K_HALB), ganz("1"), komma("bfffe00000000000000000000000000000000000000000000000000000000000"));
    pruefe(PRODUKT, ganz("3"), komma(K_HALB), komma("3ffff80000000000000000000000000000000000000000000000000000000000"));
    pruefe(QUOTIENT, ganz("1"), komma(K_ZWEIEINHALB), komma("3fffd9999999999999999999999999999999999999999999999999999999999a"));
}
TEST(Rechne, GanzzahlAusserhalb) {
    pruefeFehler(SUMME, ganz(MAXIMUM), ganz("1"), Rechenfehler::GANZZAHL_AUSSERHALB);
    pruefeFehler(DIFFERENZ, ganz(MINIMUM), ganz("1"), Rechenfehler::GANZZAHL_AUSSERHALB);
    pruefeFehler(PRODUKT, ganz(MAXIMUM), ganz("2"), Rechenfehler::GANZZAHL_AUSSERHALB);
    pruefeFehler(PRODUKT, ganz(MINIMUM), ganz("-1"), Rechenfehler::GANZZAHL_AUSSERHALB);
}
TEST(Rechne, KommazahlAusserhalb) {
    pruefeFehler(SUMME, komma(K_MAXIMUM), komma(K_MAXIMUM), Rechenfehler::KOMMAZAHL_AUSSERHALB);
    pruefeFehler(DIFFERENZ, komma("ffffefffffffffffffffffffffffffffffffffffffffffffffffffffffffffff"), komma(K_MAXIMUM), Rechenfehler::KOMMAZAHL_AUSSERHALB);
    pruefeFehler(PRODUKT, komma(K_MAXIMUM), komma(K_MAXIMUM), Rechenfehler::KOMMAZAHL_AUSSERHALB);
    pruefeFehler(QUOTIENT, komma(K_MAXIMUM), komma(K_HALB), Rechenfehler::KOMMAZAHL_AUSSERHALB);
}
TEST(Rechne, DivisionDurchNull) {
    pruefeFehler(QUOTIENT, ganz("5"), ganz("0"), Rechenfehler::DIVISION_DURCH_NULL);
    pruefeFehler(QUOTIENT, ganz("0"), ganz("0"), Rechenfehler::DIVISION_DURCH_NULL);
    pruefeFehler(QUOTIENT, ganz("5"), komma(K_NULL), Rechenfehler::DIVISION_DURCH_NULL);
    pruefeFehler(QUOTIENT, komma(K_HALB), ganz("0"), Rechenfehler::DIVISION_DURCH_NULL);
    pruefeFehler(QUOTIENT, txt("5"), txt("0"), Rechenfehler::DIVISION_DURCH_NULL);
    pruefeFehler(QUOTIENT, ganz("5"), txt(""), Rechenfehler::DIVISION_DURCH_NULL);
    pruefeFehler(QUOTIENT, ganz("5"), txt("  "), Rechenfehler::DIVISION_DURCH_NULL);
}
TEST(Rechne, TexteAneinanderhaengen) {
    pruefe(SUMME, txt("Hallo "), txt("Welt"), txt("Hallo Welt"));
    pruefe(SUMME, txt("ä"), txt("ß"), txt("äß"));
    pruefe(SUMME, txt("Hallo"), txt(""), txt("Hallo"));
    pruefe(SUMME, txt(""), txt("Hallo"), txt("Hallo"));
    pruefe(SUMME, txt(""), txt(""), txt(""));
    pruefe(SUMME, txt("a"), txt("b"), txt("ab"), KEINE, KEINE, Zielart::TEXT);
}
TEST(Rechne, TexteBeiSubtraktionUmwandeln) {
    pruefe(DIFFERENZ, txt("5"), txt("3"), ganz("2"), ALS_ZAHL, ALS_ZAHL);
    pruefe(DIFFERENZ, txt("5"), ganz("7"), ganz("-2"), ALS_ZAHL, KEINE);
    pruefe(DIFFERENZ, ganz("400"), txt("Anna"), ganz("18"), KEINE, BYTE_SUMME);
    pruefe(DIFFERENZ, txt("2,5"), txt("0,5"), komma("4000000000000000000000000000000000000000000000000000000000000000"), ALS_ZAHL, ALS_ZAHL);
    pruefe(DIFFERENZ, txt(""), ganz("1"), ganz("-1"), BYTE_SUMME, KEINE);
    pruefe(DIFFERENZ, txt(" "), ganz("1"), ganz("-1"), ALS_ZAHL, KEINE);
}
TEST(Rechne, TexteBeiDivisionUmwandeln) {
    pruefe(QUOTIENT, txt("10"), txt("4"), komma(K_ZWEIEINHALB), ALS_ZAHL, ALS_ZAHL);
    pruefe(QUOTIENT, txt("Anna"), ganz("2"), komma("400067e000000000000000000000000000000000000000000000000000000000"), BYTE_SUMME, KEINE);
    pruefe(QUOTIENT, ganz("1"), txt("0,5"), komma("4000000000000000000000000000000000000000000000000000000000000000"), KEINE, ALS_ZAHL);
}
TEST(Rechne, LeerraumNurBeiTextziel) {
    pruefe(DIFFERENZ, txt(" 5"), txt("3"), ganz("2"), ALS_ZAHL, ALS_ZAHL, Zielart::GANZZAHL);
    pruefe(DIFFERENZ, txt(" 5"), txt("3"), ganz("2"), ALS_ZAHL, ALS_ZAHL, Zielart::KOMMAZAHL);
    pruefe(DIFFERENZ, txt(" 5"), txt("3"), ganz("2"), ALS_ZAHL, ALS_ZAHL, Zielart::NATUERLICH);
    // Ohne Leerraum bleibt eine Zahl auch beim Ziel TEXT eine Zahl.
    pruefe(DIFFERENZ, txt("5"), txt("3"), ganz("2"), ALS_ZAHL, ALS_ZAHL, Zielart::TEXT);
    pruefe(SUMME, ganz("5"), ganz("3"), ganz("8"), KEINE, KEINE, Zielart::TEXT);
    // Mit Leerraum entsteht ein Text mit Leerraum; dessen genaue Menge legt Rechnung.hpp nicht fest.
    Ablage ablage;
    const Rechenergebnis e = rechne(DIFFERENZ, txt(" 5"), txt("3"), Zielart::TEXT, geber(ablage));
    PRUEFE_GLEICH(Rechenfehler::KEINER, e.fehler);
    VERLANGE(e.wert.art == Wertart::TEXT);
    PRUEFE_ENTHAELT(bild(e.wert), "2");
    PRUEFE(std::string(e.wert.text, e.wert.laenge).find(' ') != std::string::npos);
}
TEST(Rechne, ZielartWandeltZahlenNichtUm) {
    pruefe(SUMME, ganz("2"), ganz("3"), ganz("5"), KEINE, KEINE, Zielart::KOMMAZAHL);
    pruefe(SUMME, komma(K_HALB), komma(K_HALB), komma("3ffff00000000000000000000000000000000000000000000000000000000000"), KEINE, KEINE, Zielart::GANZZAHL);
}
TEST(Rechne, TextWiederholen) {
    Ablage ablage;
    const Speichergeber s = geber(ablage);
    const Rechenergebnis rechtsZahl = rechne(PRODUKT, txt("ab"), ganz("3"), Zielart::NATUERLICH, s);
    PRUEFE_GLEICH(Rechenfehler::KEINER, rechtsZahl.fehler);
    PRUEFE_GLEICH(bild(txt("ababab")), bild(rechtsZahl.wert));
    PRUEFE(rechtsZahl.textWiederholt);
    PRUEFE(!rechtsZahl.textIstRechts);
    PRUEFE(!rechtsZahl.wiederholungGerundet);
    PRUEFE_GLEICH(KEINE, rechtsZahl.links);
    PRUEFE_GLEICH(KEINE, rechtsZahl.rechts);
    const Rechenergebnis linksZahl = rechne(PRODUKT, ganz("2"), txt("ä"), Zielart::NATUERLICH, s);
    PRUEFE_GLEICH(Rechenfehler::KEINER, linksZahl.fehler);
    PRUEFE_GLEICH(bild(txt("ää")), bild(linksZahl.wert));
    PRUEFE(linksZahl.textWiederholt);
    PRUEFE(linksZahl.textIstRechts);
}
TEST(Rechne, TextWiederholenGrenzen) {
    Ablage ablage;
    const Speichergeber s = geber(ablage);
    PRUEFE_GLEICH(bild(txt("")), bild(rechne(PRODUKT, txt("ab"), ganz("0"), Zielart::NATUERLICH, s).wert));
    PRUEFE_GLEICH(bild(txt("ab")), bild(rechne(PRODUKT, txt("ab"), ganz("1"), Zielart::NATUERLICH, s).wert));
    PRUEFE_GLEICH(bild(txt("")), bild(rechne(PRODUKT, txt(""), ganz("3"), Zielart::NATUERLICH, s).wert));
    const Rechenergebnis viele = rechne(PRODUKT, ganz("1000"), txt("abc"), Zielart::NATUERLICH, s);
    PRUEFE_GLEICH(std::size_t{3000}, viele.wert.laenge);
    pruefeFehler(PRODUKT, txt("ab"), ganz("-1"), Rechenfehler::NEGATIVE_WIEDERHOLUNG);
    pruefeFehler(PRODUKT, ganz("-1"), txt("ab"), Rechenfehler::NEGATIVE_WIEDERHOLUNG);
    pruefeFehler(PRODUKT, txt("ab"), ganz(MINIMUM), Rechenfehler::NEGATIVE_WIEDERHOLUNG);
    pruefeFehler(PRODUKT, txt("ab"), komma("c000040000000000000000000000000000000000000000000000000000000000"), Rechenfehler::NEGATIVE_WIEDERHOLUNG);
}
TEST(Rechne, TextWiederholenMitKommazahl) {
    Ablage ablage;
    const Speichergeber s = geber(ablage);
    const Rechenergebnis zwei = rechne(PRODUKT, txt("ab"), komma(K_ZWEIEINHALB), Zielart::NATUERLICH, s);
    PRUEFE_GLEICH(Rechenfehler::KEINER, zwei.fehler);
    PRUEFE_GLEICH(bild(txt("abab")), bild(zwei.wert));
    PRUEFE(zwei.textWiederholt);
    PRUEFE(zwei.wiederholungGerundet);
    PRUEFE_GLEICH(K_ZWEIEINHALB, hex(zwei.anzahlVorher));
    PRUEFE_GLEICH(hex(g("2")), hex(zwei.anzahlNachher));
    const Rechenergebnis vier = rechne(PRODUKT, komma("40000c0000000000000000000000000000000000000000000000000000000000"), txt("ab"), Zielart::NATUERLICH, s);
    PRUEFE_GLEICH(bild(txt("abababab")), bild(vier.wert));
    PRUEFE(vier.textIstRechts);
    PRUEFE(vier.wiederholungGerundet);
    PRUEFE_GLEICH(hex(g("4")), hex(vier.anzahlNachher));
}

TEST(WandleUm, GleicheArtBleibtUnveraendert) {
    for (const Wert& w : {ganz("0"), ganz(MINIMUM), komma(K_HALB), komma(K_MAXIMUM), txt(""), txt(" 5 "), txt("Anna")}) {
        Ablage ablage;
        const Umwandlungsergebnis e = wandleUm(w, w.art, geber(ablage));
        PRUEFE_GLEICH(Rechenfehler::KEINER, e.fehler);
        PRUEFE_GLEICH(bild(w), bild(e.wert));
        PRUEFE_GLEICH(KEINE, e.text);
        PRUEFE(!e.gerundet);
    }
}
TEST(WandleUm, GanzzahlInKommazahl) {
    pruefeUmwandlung(ganz("0"), Wertart::KOMMAZAHL, komma(K_NULL));
    pruefeUmwandlung(ganz("-5"), Wertart::KOMMAZAHL, komma("c000140000000000000000000000000000000000000000000000000000000000"));
    pruefeUmwandlung(ganz(MAXIMUM), Wertart::KOMMAZAHL, komma("4007efffffffffffffffffffffffffffffffe000000000000000000000000000"));
}
TEST(WandleUm, ZahlInText) {
    pruefeUmwandlung(ganz("0"), Wertart::TEXT, txt("0"));
    pruefeUmwandlung(ganz(MINIMUM), Wertart::TEXT, txt(MINIMUM));
    pruefeUmwandlung(komma("4000140000000000000000000000000000000000000000000000000000000000"), Wertart::TEXT, txt("5,0"));
    pruefeUmwandlung(komma("bffff40000000000000000000000000000000000000000000000000000000000"), Wertart::TEXT, txt("-1,25"));
    pruefeUmwandlung(komma("3ffee4f8b588e368f08461f9f01b866e43aa79bbadc0980b242070b8cfbfc654"), Wertart::TEXT, txt("0,00001"));
}
TEST(WandleUm, KommazahlInGanzzahl) {
    const std::string faelle[][2] = {{K_ZWEIEINHALB, "2"}, {"40000c0000000000000000000000000000000000000000000000000000000000", "4"}, {"c000040000000000000000000000000000000000000000000000000000000000", "-2"}, {"4000140000000000000000000000000000000000000000000000000000000000", "5"}, {K_NULL, "0"}};
    for (const auto& f : faelle) {
        Ablage ablage;
        const Umwandlungsergebnis e = wandleUm(komma(f[0]), Wertart::GANZZAHL, geber(ablage));
        PRUEFE_GLEICH(Rechenfehler::KEINER, e.fehler);
        PRUEFE_GLEICH(bild(ganz(f[1])), bild(e.wert));
        PRUEFE(e.gerundet); // auch bei glatten Werten
        PRUEFE_GLEICH(f[0], hex(e.vorher));
        PRUEFE_GLEICH(KEINE, e.text);
    }
}
TEST(WandleUm, TextInZahl) {
    pruefeUmwandlung(txt("22"), Wertart::GANZZAHL, ganz("22"), ALS_ZAHL);
    pruefeUmwandlung(txt(" -5 "), Wertart::GANZZAHL, ganz("-5"), ALS_ZAHL);
    pruefeUmwandlung(txt("2,5"), Wertart::GANZZAHL, ganz("2"), ALS_ZAHL);
    pruefeUmwandlung(txt("  "), Wertart::GANZZAHL, ganz("0"), ALS_ZAHL);
    pruefeUmwandlung(txt(""), Wertart::GANZZAHL, ganz("0"), BYTE_SUMME);
    pruefeUmwandlung(txt("Anna"), Wertart::GANZZAHL, ganz("382"), BYTE_SUMME);
    pruefeUmwandlung(txt("1,25"), Wertart::KOMMAZAHL, komma("3ffff40000000000000000000000000000000000000000000000000000000000"), ALS_ZAHL);
    pruefeUmwandlung(txt("22"), Wertart::KOMMAZAHL, komma("4000360000000000000000000000000000000000000000000000000000000000"), ALS_ZAHL);
    pruefeUmwandlung(txt("\t"), Wertart::KOMMAZAHL, komma(K_NULL), ALS_ZAHL);
    pruefeUmwandlung(txt("Anna"), Wertart::KOMMAZAHL, komma("400077e000000000000000000000000000000000000000000000000000000000"), BYTE_SUMME);
}
TEST(WandleUm, Ausserhalb) {
    Ablage ablage;
    const Speichergeber s = geber(ablage);
    PRUEFE_GLEICH(Rechenfehler::GANZZAHL_AUSSERHALB, wandleUm(komma("4007f00000000000000000000000000000000000000000000000000000000000"), Wertart::GANZZAHL, s).fehler);
    PRUEFE_GLEICH(Rechenfehler::GANZZAHL_AUSSERHALB, wandleUm(komma(K_MAXIMUM), Wertart::GANZZAHL, s).fehler);
    PRUEFE_GLEICH(Rechenfehler::GANZZAHL_AUSSERHALB, wandleUm(txt("1e39"), Wertart::GANZZAHL, s).fehler);
    PRUEFE_GLEICH(Rechenfehler::KOMMAZAHL_AUSSERHALB, wandleUm(txt(KOMMA_ZU_GROSS.c_str()), Wertart::KOMMAZAHL, s).fehler);
}

TEST(AlsZahl, NatuerlicheArt) {
    pruefeAlsZahl("22", ganz("22"), ALS_ZAHL);
    pruefeAlsZahl("1e5", ganz("100000"), ALS_ZAHL);
    pruefeAlsZahl(" +5 ", ganz("5"), ALS_ZAHL);
    pruefeAlsZahl("1,25", komma("3ffff40000000000000000000000000000000000000000000000000000000000"), ALS_ZAHL);
    pruefeAlsZahl("1,0e0", komma("3ffff00000000000000000000000000000000000000000000000000000000000"), ALS_ZAHL);
    pruefeAlsZahl("1e-5", komma("3ffee4f8b588e368f08461f9f01b866e43aa79bbadc0980b242070b8cfbfc654"), ALS_ZAHL);
    pruefeAlsZahl(" \t ", ganz("0"), ALS_ZAHL);
    pruefeAlsZahl("", ganz("0"), BYTE_SUMME);
    pruefeAlsZahl("Anna", ganz("382"), BYTE_SUMME);
    pruefeAlsZahl("ä", ganz("359"), BYTE_SUMME);
}
TEST(AlsZahl, Ausserhalb) {
    Ablage ablage;
    const Speichergeber s = geber(ablage);
    PRUEFE_GLEICH(Rechenfehler::GANZZAHL_AUSSERHALB, alsZahl(txt(MAXIMUM_PLUS_EINS), s).fehler);
    PRUEFE_GLEICH(Rechenfehler::GANZZAHL_AUSSERHALB, alsZahl(txt("-1e39"), s).fehler);
    PRUEFE_GLEICH(Rechenfehler::KOMMAZAHL_AUSSERHALB, alsZahl(txt(KOMMA_ZU_GROSS.c_str()), s).fehler);
}

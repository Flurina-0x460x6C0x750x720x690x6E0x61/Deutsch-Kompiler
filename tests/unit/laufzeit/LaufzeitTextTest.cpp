/**
 * @file LaufzeitTextTest.cpp
 * @brief Tests für Textfunktionen, Ausgabe, Programmende und deu_laufzeitfehler (REQ-SYN-04, REQ-SYN-15, REQ-SYN-18, REQ-SEM-06).
 */
#include "LaufzeitHilfen.hpp"

using namespace lz;

/** @brief Leeres Hauptprogramm; die Laufzeit verlangt es beim Linken. */
void deu_hauptprogramm() {}
extern const DeuProgramm deu_programmbeschreibung = {nullptr, nullptr, nullptr, nullptr};

namespace {

constexpr std::int64_t NORMAL = static_cast<std::int64_t>(DeuModus::NORMAL);
constexpr std::int64_t GROSS = static_cast<std::int64_t>(DeuModus::GROSS);
constexpr std::int64_t KLEIN = static_cast<std::int64_t>(DeuModus::KLEIN);

/** @brief Prüft eine Ausgabe auf stdout. @param wert Wert. @param modus Ausgabemodus. @param erwartet Ausgabe ohne Zeilenumbruch. @param zeile Zeile des Aufrufs. */
void pruefeAusgabe(const Wert& wert, std::int64_t modus, const std::string& erwartet, int zeile = __builtin_LINE()) {
    const Ergebnis e = imKind([&] { deu_ausgabe(&wert.slot, wert.art, modus); });
    pruefeLauf("Ausgabe " + kurz(wert.name), e, "", "", zeile, __FILE__);
    pruefeFall("Ausgabe " + kurz(wert.name) + " (stdout)", erwartet + "\n", e.aus, zeile, __FILE__);
}

/** @brief Wertet eine Vergleichsfunktion für zwei Texte aus. @param funktion Funktion der Laufzeit. @param a Text. @param b Text. @param erwartet Rückgabewert. @param zeile Zeile des Aufrufs. */
void pruefeTextvergleich(std::int64_t (*funktion)(const void*, const void*), const std::string& a, const std::string& b,
                         int erwartet, int zeile = __builtin_LINE()) {
    const Slot links = text(a), rechts = text(b);
    const Ergebnis e = imKind([&] { melde(std::to_string(funktion(&links, &rechts))); });
    pruefeLauf("\"" + a + "\" und \"" + b + "\"", e, std::to_string(erwartet), "", zeile, __FILE__);
}

} // namespace

TEST(TextGleich, ZeichenFuerZeichen) {
    pruefeTextvergleich(deu_text_gleich, "Anna", "Anna", 1);
    pruefeTextvergleich(deu_text_gleich, "", "", 1);
    pruefeTextvergleich(deu_text_gleich, "äß€", "äß€", 1);
    pruefeTextvergleich(deu_text_gleich, "Anna", "anna", 0);
    pruefeTextvergleich(deu_text_gleich, "Anna", "Ann", 0);
    pruefeTextvergleich(deu_text_gleich, "Anna", "annA", 0);
    pruefeTextvergleich(deu_text_gleich, "", "a", 0);
    pruefeTextvergleich(deu_text_gleich, "5", " 5", 0);
    pruefeTextvergleich(deu_text_gleich, "5", "+5", 0);
    pruefeTextvergleich(deu_text_gleich, "ä", "a", 0);
}

TEST(TextLaenge, ZaehltCodepoints) {
    pruefeTextvergleich(deu_text_vergleiche_laenge, "", "", 0);
    pruefeTextvergleich(deu_text_vergleiche_laenge, "", "a", -1);
    pruefeTextvergleich(deu_text_vergleiche_laenge, "ab", "a", 1);
    pruefeTextvergleich(deu_text_vergleiche_laenge, "ä", "a", 0);
    pruefeTextvergleich(deu_text_vergleiche_laenge, "ää", "abc", -1);
    pruefeTextvergleich(deu_text_vergleiche_laenge, "€€", "a", 1);
    pruefeTextvergleich(deu_text_vergleiche_laenge, "😀", "a", 0);
    pruefeTextvergleich(deu_text_vergleiche_laenge, "😀", "ab", -1);
    pruefeTextvergleich(deu_text_vergleiche_laenge, "22", "9", 1);
}

TEST(TextVerkette, InhaltUndAlias) {
    const Ergebnis e = imKind([] {
        Slot a = text("Grüß"), b = text(" dich"), leer = text(""), ziel;
        deu_text_verkette(&ziel, &a, &b);
        melde(inhalt(ziel) + "|" + inhalt(a) + "|" + inhalt(b) + "|");
        deu_text_verkette(&ziel, &leer, &leer);
        melde(inhalt(ziel) + "|");
        deu_text_verkette(&ziel, &leer, &a);
        melde(inhalt(ziel) + "|");
        deu_text_verkette(&a, &a, &b);
        melde(inhalt(a) + "|");
        deu_text_verkette(&b, &a, &b);
        melde(inhalt(b) + "|");
        Slot x = text("xy");
        deu_text_verkette(&x, &x, &x);
        melde(inhalt(x));
    });
    pruefeLauf("verkette", e, "Grüß dich|Grüß| dich||Grüß|Grüß dich|Grüß dich dich|xyxy");
}

TEST(TextVerkette, LangerText) {
    const std::string lang(3'000'000, 'a');
    const Slot a = text(lang), b = text("ende");
    const Ergebnis e = imKind([&] {
        Slot ziel;
        deu_text_verkette(&ziel, &a, &b);
        melde(inhalt(ziel));
    });
    PRUEFE_GLEICH(0, e.code);
    PRUEFE(e.werte == lang + "ende");
}

TEST(Ausgabe, WerteMitZeilenumbruch) {
    pruefeAusgabe(t("Hallo Welt"), NORMAL, "Hallo Welt");
    pruefeAusgabe(t(""), NORMAL, "");
    pruefeAusgabe(t("äöüß€😀"), NORMAL, "äöüß€😀");
    pruefeAusgabe(t("a\nb"), NORMAL, "a\nb");
    pruefeAusgabe(t(std::string("a\0b", 3)), NORMAL, std::string("a\0b", 3));
    pruefeAusgabe(g("-42"), NORMAL, "-42");
    pruefeAusgabe(g("0"), NORMAL, "0");
    pruefeAusgabe(g(GROESSTE), NORMAL, GROESSTE);
    pruefeAusgabe(k("1,25"), NORMAL, "1,25");
    pruefeAusgabe(k("5"), NORMAL, "5,0");
    pruefeAusgabe(k("1e-5"), NORMAL, "0,00001");
    pruefeAusgabe(k("1e5"), NORMAL, "100000,0");
}

TEST(Ausgabe, GrossUndKlein) {
    pruefeAusgabe(t("Grüße, Anna 1!"), GROSS, "GRÜẞE, ANNA 1!");
    pruefeAusgabe(t("äöü"), GROSS, "ÄÖÜ");
    pruefeAusgabe(t("ÄÖÜ Anna"), KLEIN, "äöü anna");
    pruefeAusgabe(t("STRAẞE"), KLEIN, "straße");
    pruefeAusgabe(t("€😀"), GROSS, "€😀");
    pruefeAusgabe(t(""), GROSS, "");
    pruefeAusgabe(t(""), KLEIN, "");
    pruefeAusgabe(g("-5"), GROSS, "-5");
    pruefeAusgabe(k("1,5"), KLEIN, "1,5");
}

TEST(Ausgabe, AendertDenGespeichertenWertNicht) {
    const Ergebnis e = imKind([] {
        Slot a = text("Größe");
        deu_ausgabe(&a, T, GROSS);
        deu_ausgabe(&a, T, KLEIN);
        melde(inhalt(a));
    });
    pruefeLauf("gespeicherter Wert", e, "Größe");
    PRUEFE_GLEICH(std::string("GRÖẞE\ngröße\n"), e.aus);
}

TEST(Ausgabe, GrosseMengenInDerRichtigenReihenfolge) {
    pruefeAusgabe(t(std::string(2'000'000, 'x')), NORMAL, std::string(2'000'000, 'x'));
    std::string erwartet;
    for (int i = 0; i < 50'000; ++i) erwartet += std::to_string(i) + "\n";
    const Ergebnis e = imKind([] {
        for (int i = 0; i < 50'000; ++i) {
            const Slot s = ganz(i);
            deu_ausgabe(&s, G, NORMAL);
        }
    });
    PRUEFE_GLEICH(0, e.code);
    PRUEFE(e.aus == erwartet);
}

TEST(Programmende, LeertDenPuffer) {
    const Ergebnis e = imKind([] {
        const Slot s = text("letzte Zeile");
        deu_ausgabe(&s, T, NORMAL);
        deu_programmende();
    });
    pruefeLauf("Programmende", e, "");
    PRUEFE_GLEICH(std::string("letzte Zeile\n"), e.aus);
}

TEST(Programmende, OhneAusgabe) {
    const Ergebnis e = imKind([] { deu_programmende(); });
    pruefeLauf("Programmende", e, "");
    PRUEFE_GLEICH(std::string(), e.aus);
}

TEST(Laufzeitfehler, RueckgabeOhneErgebnis) {
    const Ergebnis e = imKind([] { deu_laufzeitfehler(static_cast<std::int64_t>(DeuFehler::RUECKGABE_OHNE_ERGEBNIS), nullptr); });
    pruefeFehler("Rückgabe", e, EXITCODE_LAUFZEITFEHLER, LAUFZEITFEHLER_RUECKGABE_OHNE_ERGEBNIS);
    PRUEFE_GLEICH(std::string(), e.aus);
}

TEST(Laufzeitfehler, WertNichtInStruktur) {
    for (const std::string wert : {"22", "Anna", "", "ä 'x'"}) {
        const Slot anzeige = text(wert);
        const Ergebnis e = imKind([&] { deu_laufzeitfehler(static_cast<std::int64_t>(DeuFehler::WERT_NICHT_IN_STRUKTUR), &anzeige); });
        pruefeFehler("Struktur " + wert, e, EXITCODE_LAUFZEITFEHLER, setzeEin(LAUFZEITFEHLER_WERT_NICHT_IN_STRUKTUR, {{"<Wert>", wert}}));
    }
}

TEST(Laufzeitfehler, AusgabeErscheintVorDerMeldung) {
    const Ergebnis e = imKind([] {
        const Slot s = text("vorher");
        deu_ausgabe(&s, T, NORMAL);
        deu_laufzeitfehler(static_cast<std::int64_t>(DeuFehler::RUECKGABE_OHNE_ERGEBNIS), nullptr);
    }, {.zusammen = true});
    PRUEFE_GLEICH(EXITCODE_LAUFZEITFEHLER, e.code);
    PRUEFE_GLEICH("vorher\n" + std::string(LAUFZEITFEHLER_RUECKGABE_OHNE_ERGEBNIS) + "\n", e.aus);
}

TEST(Warnung, ErscheintZwischenDenAusgaben) {
    const Ergebnis e = imKind([] {
        Slot s = text("22"), zahl;
        deu_ausgabe(&s, T, NORMAL);
        deu_wandle_um(&zahl, G, &s, T, DEU_WARNE_LINKS);
        deu_ausgabe(&zahl, G, NORMAL);
    }, {.zusammen = true});
    PRUEFE_GLEICH(0, e.code);
    PRUEFE_GLEICH("22\n" + std::string(WARNUNG_LAUFZEIT_STRING_IN_ZAHL) + "\n22\n", e.aus);
}

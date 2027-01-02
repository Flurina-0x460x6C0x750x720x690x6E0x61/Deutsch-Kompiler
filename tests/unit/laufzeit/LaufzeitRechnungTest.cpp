/**
 * @file LaufzeitRechnungTest.cpp
 * @brief Tests für deu_rechne, deu_negiere, deu_wandle_um, deu_vergleiche und deu_kopiere_slot (REQ-SYN-02, REQ-SYN-14, REQ-SYN-15).
 */
#include "LaufzeitHilfen.hpp"

using namespace lz;

/** @brief Leeres Hauptprogramm; die Laufzeit verlangt es beim Linken. */
void deu_hauptprogramm() {}
extern const DeuProgramm deu_programmbeschreibung = {nullptr, nullptr, nullptr, nullptr};

namespace {

const std::string ALS_ZAHL = WARNUNG_LAUFZEIT_STRING_IN_ZAHL;
const std::string BYTE_SUMME = WARNUNG_LAUFZEIT_STRING_IN_ZAHL_BYTE_SUMME;

/** @brief Baut die Warnung beim Runden. @param vorher Kommazahl. @param nachher Ganzzahl. @return Meldung. */
std::string gerundet(const std::string& vorher, const std::string& nachher) {
    return setzeEin(WARNUNG_LAUFZEIT_GLEITKOMMAZAHL_ALS_GANZZAHL,
                    {{"<Gleitkommazahl>", vorher}, {"<Ganzzahlwert nach der Rundung>", nachher}});
}

/** @brief Baut die Warnung bei gerundeter Wiederholung. @param was Text. @param vorher Kommazahl. @param nachher Anzahl. @return Meldung. */
std::string wiederholt(const std::string& was, const std::string& vorher, const std::string& nachher) {
    return setzeEin(WARNUNG_LAUFZEIT_TEXT_GLEITKOMMAZAHL_MAL_WIEDERHOLT,
                    {{"<Text>", was}, {"<Gleitkommazahl>", vorher}, {"<Wert nach der Rundung>", nachher}});
}

/** @brief Rechnet in einem Kindprozess. @param a Links. @param op Operation. @param b Rechts. @param zielart Zielart. @param warnen Bitmaske. @return Ergebnis. */
Ergebnis rechne(const Wert& a, std::int64_t op, const Wert& b, std::int64_t zielart, std::int64_t warnen = 0) {
    return imKind([&] {
        Slot ziel;
        deu_rechne(&ziel, zielart, op, &a.slot, a.art, &b.slot, b.art, warnen);
        melde(zeigeWert(ziel, zielart));
    });
}

/** @brief Beschreibt eine Rechnung. @param a Links. @param op Operation. @param b Rechts. @param zielart Zielart. @return Text. */
std::string name(const Wert& a, std::int64_t op, const Wert& b, std::int64_t zielart) {
    return a.name + " " + std::string(1, "+-*/"[op]) + " " + b.name + " -> Art " + std::to_string(zielart);
}

/** @brief Prüft eine Rechnung ohne Fehler. @param a Links. @param op Operation. @param b Rechts. @param zielart Zielart. @param erwartet Ergebnis. @param warnen Bitmaske. @param err Erwartete Warnungen. @param zeile Zeile des Aufrufs. */
void pruefeRechnung(const Wert& a, std::int64_t op, const Wert& b, std::int64_t zielart, const std::string& erwartet,
                    std::int64_t warnen = 0, const std::string& err = "", int zeile = __builtin_LINE()) {
    pruefeLauf(name(a, op, b, zielart), rechne(a, op, b, zielart, warnen), erwartet, err, zeile, __FILE__);
}

/** @brief Wandelt in einem Kindprozess um. @param a Quelle. @param zielart Zielart. @param warnen Bitmaske. @return Ergebnis. */
Ergebnis wandle(const Wert& a, std::int64_t zielart, std::int64_t warnen = 0) {
    return imKind([&] {
        Slot ziel;
        deu_wandle_um(&ziel, zielart, &a.slot, a.art, warnen);
        melde(zeigeWert(ziel, zielart));
    });
}

/** @brief Prüft eine Umwandlung ohne Fehler. @param a Quelle. @param zielart Zielart. @param erwartet Ergebnis. @param warnen Bitmaske. @param err Erwartete Warnung. @param zeile Zeile des Aufrufs. */
void pruefeUmwandlung(const Wert& a, std::int64_t zielart, const std::string& erwartet, std::int64_t warnen = 0,
                      const std::string& err = "", int zeile = __builtin_LINE()) {
    pruefeLauf(a.name + " -> Art " + std::to_string(zielart), wandle(a, zielart, warnen), erwartet, err, zeile, __FILE__);
}

/** @brief Prüft einen Vergleich und seine Umkehrung. @param a Links. @param b Rechts. @param erwartet -1, 0 oder 1. @param zeile Zeile des Aufrufs. */
void pruefeVergleich(const Wert& a, const Wert& b, int erwartet, int zeile = __builtin_LINE()) {
    const Ergebnis e = imKind([&] {
        melde(std::to_string(deu_vergleiche(&a.slot, a.art, &b.slot, b.art, 0)) + " " +
              std::to_string(deu_vergleiche(&b.slot, b.art, &a.slot, a.art, 0)));
    });
    pruefeLauf(a.name + " <=> " + b.name, e, std::to_string(erwartet) + " " + std::to_string(-erwartet), "", zeile, __FILE__);
}

} // namespace

TEST(KopiereSlot, kopiertAlleBytes) {
    const Ergebnis e = imKind([] {
        Slot a{{1, 2, 3, ~0ULL}};
        Slot b{{9, 9, 9, 9}};
        deu_kopiere_slot(&b, &a);
        melde(std::memcmp(&a, &b, sizeof a) == 0 ? "gleich" : "ungleich");
        deu_kopiere_slot(&a, &a);
        melde(std::memcmp(&a, &b, sizeof a) == 0 ? " gleich" : " ungleich");
    });
    pruefeLauf("kopiere", e, "gleich gleich");
}

TEST(Rechne, Ganzzahlen) {
    pruefeRechnung(g("2"), PLUS, g("3"), G, "5");
    pruefeRechnung(g("2"), MINUS, g("5"), G, "-3");
    pruefeRechnung(g("-4"), MAL, g("5"), G, "-20");
    pruefeRechnung(g("0"), MAL, g("5"), G, "0");
    pruefeRechnung(g("2"), PLUS, g("3"), K, "5,0", ALLE_WARNUNGEN);
    pruefeRechnung(g("2"), PLUS, g("3"), T, "5", ALLE_WARNUNGEN);
}

TEST(Rechne, QuotientIstImmerKommazahl) {
    pruefeRechnung(g("4"), DURCH, g("2"), K, "2,0");
    pruefeRechnung(g("4"), DURCH, g("2"), T, "2,0");
    pruefeRechnung(g("5"), DURCH, g("4"), K, "1,25");
    pruefeRechnung(g("0"), DURCH, g("4"), K, "0,0");
}

TEST(Rechne, Kommazahlen) {
    pruefeRechnung(k("1,5"), PLUS, k("2,25"), K, "3,75");
    pruefeRechnung(g("1"), PLUS, k("0,5"), K, "1,5");
    pruefeRechnung(k("0,5"), MINUS, g("1"), K, "-0,5");
    pruefeRechnung(k("2,5"), MAL, g("2"), K, "5,0");
    pruefeRechnung(k("1,0"), DURCH, k("8,0"), K, "0,125");
    pruefeRechnung(k("2,5"), MAL, g("2"), T, "5,0");
}

TEST(Rechne, RundetBeimSpeichernInGanzzahl) {
    pruefeRechnung(g("5"), DURCH, g("4"), G, "1", DEU_WARNE_RUNDUNG, gerundet("1,25", "1"));
    pruefeRechnung(g("5"), DURCH, g("2"), G, "2", DEU_WARNE_RUNDUNG, gerundet("2,5", "2"));
    pruefeRechnung(g("7"), DURCH, g("2"), G, "4", DEU_WARNE_RUNDUNG, gerundet("3,5", "4"));
    pruefeRechnung(g("-5"), DURCH, g("2"), G, "-2", DEU_WARNE_RUNDUNG, gerundet("-2,5", "-2"));
    pruefeRechnung(g("4"), DURCH, g("2"), G, "2", DEU_WARNE_RUNDUNG, gerundet("2,0", "2"));
    pruefeRechnung(g("5"), DURCH, g("4"), G, "1", DEU_WARNE_LINKS | DEU_WARNE_RECHTS);
}

TEST(Rechne, AddiertTexte) {
    pruefeRechnung(t("Anna"), PLUS, t("Paul"), T, "AnnaPaul", ALLE_WARNUNGEN);
    pruefeRechnung(t("22"), PLUS, t("3"), T, "223", ALLE_WARNUNGEN);
    pruefeRechnung(t("Anna"), PLUS, t("3"), T, "Anna3");
    pruefeRechnung(t(""), PLUS, t(""), T, "");
    pruefeRechnung(t(""), PLUS, t("ä"), T, "ä");
    pruefeRechnung(t("ä"), PLUS, t(""), T, "ä");
    pruefeRechnung(t("  "), PLUS, t("3"), T, "  3");
    pruefeRechnung(t(" a"), PLUS, t(" 3 "), T, " a 3 ");
}

TEST(Rechne, AddiertTextUndZahl) {
    pruefeRechnung(t("Anna"), PLUS, g("2"), G, "384", ALLE_WARNUNGEN, BYTE_SUMME);
    pruefeRechnung(g("3"), PLUS, t("3"), G, "6", ALLE_WARNUNGEN, ALS_ZAHL);
    pruefeRechnung(g("3"), PLUS, t("1,25"), K, "4,25", ALLE_WARNUNGEN, ALS_ZAHL);
    pruefeRechnung(t("Anna"), PLUS, g("2"), T, "384", ALLE_WARNUNGEN, BYTE_SUMME);
    pruefeRechnung(t(""), PLUS, g("2"), G, "2", ALLE_WARNUNGEN, BYTE_SUMME);
    pruefeRechnung(t(" \t "), PLUS, g("2"), G, "2", ALLE_WARNUNGEN, ALS_ZAHL);
    pruefeRechnung(t(" e5 "), PLUS, g("0"), G, "218", ALLE_WARNUNGEN, BYTE_SUMME);
    pruefeRechnung(t("+5"), PLUS, g("1"), G, "6", ALLE_WARNUNGEN, ALS_ZAHL);
    pruefeRechnung(t("1e5"), PLUS, g("1"), G, "100001", ALLE_WARNUNGEN, ALS_ZAHL);
}

TEST(Rechne, WarntNurBeiGesetztemBit) {
    pruefeRechnung(t("Anna"), PLUS, g("2"), G, "384", 0);
    pruefeRechnung(t("Anna"), PLUS, g("2"), G, "384", DEU_WARNE_RECHTS | DEU_WARNE_RUNDUNG);
    pruefeRechnung(g("3"), PLUS, t("3"), G, "6", DEU_WARNE_LINKS | DEU_WARNE_RUNDUNG);
    pruefeRechnung(g("3"), PLUS, t("3"), G, "6", DEU_WARNE_RECHTS, ALS_ZAHL);
    pruefeRechnung(t("Anna"), MINUS, t("3"), G, "379", DEU_WARNE_LINKS, BYTE_SUMME);
    pruefeRechnung(t("Anna"), MINUS, t("3"), G, "379", DEU_WARNE_RECHTS, ALS_ZAHL);
}

TEST(Rechne, SubtrahiertUndDividiertTexte) {
    pruefeRechnung(t("Paul"), MINUS, t("Anna"), G, "20", ALLE_WARNUNGEN, BYTE_SUMME + "\n" + BYTE_SUMME);
    pruefeRechnung(t("Anna"), MINUS, g("3"), G, "379");
    pruefeRechnung(t("22"), MINUS, g("2"), G, "20", ALLE_WARNUNGEN, ALS_ZAHL);
    pruefeRechnung(t("22"), MINUS, t("2"), T, "20");
    pruefeRechnung(t("Anna"), DURCH, g("2"), K, "191,0", ALLE_WARNUNGEN, BYTE_SUMME);
    pruefeRechnung(t("5"), DURCH, t("4"), K, "1,25");
    pruefeRechnung(t("   "), MINUS, g("3"), G, "-3", ALLE_WARNUNGEN, ALS_ZAHL);
}

TEST(Rechne, MultipliziertTexte) {
    pruefeRechnung(t("22"), MAL, g("3"), G, "66", ALLE_WARNUNGEN, ALS_ZAHL);
    pruefeRechnung(t("22"), MAL, g("3"), T, "66");
    pruefeRechnung(t("3"), MAL, t("2"), T, "6");
    pruefeRechnung(t("Anna"), MAL, g("3"), T, "AnnaAnnaAnna");
    pruefeRechnung(g("3"), MAL, t("Anna"), T, "AnnaAnnaAnna");
    pruefeRechnung(t("22b"), MAL, g("3"), T, "22b22b22b");
    pruefeRechnung(t("Anna"), MAL, t("3"), T, "AnnaAnnaAnna");
    pruefeRechnung(t("3"), MAL, t("Anna"), T, "AnnaAnnaAnna");
    pruefeRechnung(t("Anna"), MAL, g("1"), T, "Anna");
    pruefeRechnung(t("Anna"), MAL, g("0"), T, "");
    pruefeRechnung(t("Anna"), MAL, t("0"), T, "");
    pruefeRechnung(t(""), MAL, g("3"), T, "");
    pruefeRechnung(t(""), MAL, t("Paul"), T, "");
    std::string oft;
    for (int i = 0; i < 382; ++i) oft += "Paul";
    pruefeRechnung(t("Anna"), MAL, t("Paul"), T, oft);
}

TEST(Rechne, RundetDieAnzahlDerWiederholungen) {
    pruefeRechnung(t("ab"), MAL, k("2,5"), T, "abab", DEU_WARNE_RUNDUNG, wiederholt("ab", "2,5", "2"));
    pruefeRechnung(k("3,5"), MAL, t("ab"), T, "abababab", DEU_WARNE_RUNDUNG, wiederholt("ab", "3,5", "4"));
    pruefeRechnung(t("ab"), MAL, k("0,5"), T, "", DEU_WARNE_RUNDUNG, wiederholt("ab", "0,5", "0"));
    pruefeRechnung(t("ab"), MAL, k("2,5"), T, "abab", DEU_WARNE_LINKS);
    pruefeRechnung(t("ab"), MAL, t("2,5"), T, "abab", DEU_WARNE_RUNDUNG, wiederholt("ab", "2,5", "2"));
}

TEST(Rechne, TextergebnisInZahlspeicher) {
    pruefeRechnung(t("22"), PLUS, t("3"), G, "223");
    pruefeRechnung(t("Anna"), PLUS, t("Paul"), G, "784");
    pruefeRechnung(t("a"), MAL, g("2"), G, "194");
    pruefeRechnung(t("a"), MAL, g("2"), K, "194,0");
}

TEST(Rechne, LeerraumImTextergebnis) {
    struct Fall { const char* a; std::int64_t op; const char* b; bool zahlLinks; bool zahlRechts; const char* erwartet; };
    const Fall faelle[] = {
        {" 5 ", PLUS, "1", false, true, " 6 "},        {" 5", PLUS, "1", false, true, " 6"},
        {"5 ", PLUS, "1", false, true, "6 "},          {"1", PLUS, " 5 ", true, false, " 6 "},
        {" 5 ", MINUS, "3", false, true, " 2 "},       {"3", MINUS, " 5 ", true, false, " -2 "},
        {" 5 ", PLUS, " 3 ", false, false, "  8  "},   {" 5 ", PLUS, "3", false, false, " 8 "},
        {"\t 5", MINUS, " 3", false, false, "\t2"},    {"5 \t", MINUS, "3 ", false, false, "2\t"},
        {"\t 5", MINUS, "\t3", false, false, "\t2"},   {" 5 ", MINUS, " 3", false, false, "2 "},
        {" 5 ", MINUS, "3 ", false, false, " 2"},      {" 5  ", MINUS, "3 ", false, false, " 2 "},
        {" 5 ", MINUS, "3  ", false, false, " 2"},     {" 5 ", MINUS, "  3", false, false, "2 "},
        {" 5 ", MAL, "3", false, true, "   15   "},    {"3", MAL, " 5 ", true, false, "   15   "},
        {"5", MAL, " 3 ", false, false, "335"},        {" 5 ", MAL, "3", false, false, "   15   "},
        {"6", DURCH, " 2 ", true, false, " 3,0 "},     {" 6 ", DURCH, "2", false, true, " 3,0 "},
        {" 6  ", DURCH, " 2 ", false, false, " 3,0  "}, {"5", MAL, "\t3", false, false, "60"},
    };
    for (const Fall& f : faelle) pruefeRechnung(f.zahlLinks ? g(f.a) : t(f.a), f.op, f.zahlRechts ? g(f.b) : t(f.b), T, f.erwartet);
    const std::string rand(67, ' ');
    pruefeRechnung(t(" 5 "), MAL, t(" 3 "), T, rand + "335" + rand);
}

TEST(Rechne, LeerraumZaehltInZahlenNicht) {
    pruefeRechnung(t(" 5 "), PLUS, t(" 3 "), G, "8");
    pruefeRechnung(t(" 5 "), PLUS, t("3"), G, "8");
    pruefeRechnung(t(" 5 "), PLUS, g("1"), G, "6", ALLE_WARNUNGEN, ALS_ZAHL);
    pruefeRechnung(t(" 5 "), MINUS, t(" 3"), G, "2");
    pruefeRechnung(t(" 5 "), MAL, t(" 3 "), G, "15");
    pruefeRechnung(t(" 6 "), DURCH, t("\t2"), K, "3,0");
}

TEST(Rechne, ZielGleichtOperand) {
    const Ergebnis e = imKind([] {
        Slot a = ganz(7), b = ganz(3);
        deu_rechne(&a, G, MINUS, &a, G, &b, G, 0);
        melde(zeigeWert(a, G));
        a = ganz(7);
        deu_rechne(&b, G, MINUS, &a, G, &b, G, 0);
        melde(" " + zeigeWert(b, G));
        deu_rechne(&a, K, DURCH, &a, G, &a, G, 0);
        melde(" " + zeigeWert(a, K));
        Slot x = text("ab"), y = text("cd");
        deu_rechne(&x, T, PLUS, &x, T, &y, T, 0);
        deu_rechne(&y, T, PLUS, &x, T, &y, T, 0);
        melde(" " + inhalt(x) + " " + inhalt(y));
        deu_rechne(&x, T, PLUS, &x, T, &x, T, 0);
        melde(" " + inhalt(x));
        Slot n = ganz(2);
        deu_rechne(&n, T, MAL, &y, T, &n, G, 0);
        melde(" " + inhalt(n));
    });
    pruefeLauf("ziel gleicht Operand", e, "4 4 1,0 abcd abcdcd abcdabcd abcdcdabcdcd");
}

TEST(Rechne, OperandenBleibenUnveraendert) {
    const Ergebnis e = imKind([] {
        Slot a = text(" 5 "), b = ganz(3), ziel;
        deu_rechne(&ziel, T, MAL, &a, T, &b, G, 0);
        melde(inhalt(a) + zeigeWert(b, G));
    });
    pruefeLauf("Operanden", e, " 5 3");
}

TEST(Rechne, DivisionDurchNull) {
    for (const Wert& null : {g("0"), k("0,0"), t("0"), t(" 0 "), t(""), t("  ")})
        for (const Wert& a : {g("5"), g("0"), k("1,5"), t("Anna")})
            for (const std::int64_t ziel : {G, K, T})
                pruefeFehler(name(a, DURCH, null, ziel), rechne(a, DURCH, null, ziel), EXITCODE_LAUFZEITFEHLER,
                             LAUFZEITFEHLER_DIVISION_DURCH_NULL);
}

TEST(Rechne, NegativeWiederholung) {
    const std::pair<Wert, Wert> faelle[] = {{t("Anna"), g("-1")}, {g("-3"), t("Anna")}, {t("Anna"), t("-2")}, {t("Anna"), k("-2,5")}, {t(""), g("-1")}};
    for (const auto& [a, b] : faelle)
        pruefeFehler(name(a, MAL, b, T), rechne(a, MAL, b, T), EXITCODE_LAUFZEITFEHLER, LAUFZEITFEHLER_TEXT_WENIGER_ALS_NULL_MAL);
}

TEST(Rechne, GrenzenDerGanzzahlen) {
    pruefeRechnung(g("340282366920938463463374607431768211454"), PLUS, g("1"), G, GROESSTE);
    pruefeRechnung(g("-340282366920938463463374607431768211455"), MINUS, g("1"), G, KLEINSTE);
    pruefeRechnung(g(GROESSTE), PLUS, g(KLEINSTE), G, "-1");
    const std::string meldung = LAUFZEITFEHLER_GANZZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH;
    pruefeFehler("größte + 1", rechne(g(GROESSTE), PLUS, g("1"), G), EXITCODE_TYPEN_UND_SEMANTIK, meldung);
    pruefeFehler("kleinste - 1", rechne(g(KLEINSTE), MINUS, g("1"), G), EXITCODE_TYPEN_UND_SEMANTIK, meldung);
    pruefeFehler("größte * 2", rechne(g(GROESSTE), MAL, g("2"), T), EXITCODE_TYPEN_UND_SEMANTIK, meldung);
    pruefeFehler("größte * größte", rechne(g(GROESSTE), MAL, g(GROESSTE), G), EXITCODE_TYPEN_UND_SEMANTIK, meldung);
}

TEST(Rechne, GrenzenDerKommazahlen) {
    const std::string meldung = LAUFZEITFEHLER_KOMMAZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH;
    pruefeFehler("1e78913 * 10", rechne(k("1e78913"), MAL, k("10,0"), K), EXITCODE_TYPEN_UND_SEMANTIK, meldung);
    pruefeFehler("1e78913 + 1e78913", rechne(k("1e78913"), PLUS, k("1e78913"), K), EXITCODE_TYPEN_UND_SEMANTIK, meldung);
    pruefeFehler("-1e78913 / 0,1", rechne(k("-1e78913"), DURCH, k("0,1"), K), EXITCODE_TYPEN_UND_SEMANTIK, meldung);
    const Ergebnis e = rechne(k("1e50"), PLUS, k("1,0"), G);
    PRUEFE_GLEICH(EXITCODE_TYPEN_UND_SEMANTIK, e.code);
    PRUEFE(e.err.starts_with("[LAUFZEITFEHLER]: "));
}

TEST(Negiere, ZahlenUndGrenzen) {
    const auto negiere = [](const Wert& a) {
        return imKind([&] {
            Slot ziel;
            deu_negiere(&ziel, &a.slot, a.art);
            melde(zeigeWert(ziel, a.art));
            Slot selbst = a.slot;
            deu_negiere(&selbst, &selbst, a.art);
            melde(" " + zeigeWert(selbst, a.art));
        });
    };
    const std::pair<Wert, const char*> faelle[] = {{g("5"), "-5 -5"}, {g("-3"), "3 3"}, {g("0"), "0 0"}, {k("1,25"), "-1,25 -1,25"}, {k("-2,0"), "2,0 2,0"}, {k("0,0"), "0,0 0,0"}};
    for (const auto& [a, erwartet] : faelle) pruefeLauf("negiere " + a.name, negiere(a), erwartet);
    pruefeLauf("negiere größte", negiere(g(GROESSTE)), "-" + std::string(GROESSTE) + " -" + GROESSTE);
    const Ergebnis e = negiere(g(KLEINSTE));
    PRUEFE_GLEICH(EXITCODE_TYPEN_UND_SEMANTIK, e.code);
    PRUEFE(e.err.starts_with("[LAUFZEITFEHLER]: "));
}

TEST(WandleUm, GleicheArtBleibtUnveraendert) {
    pruefeUmwandlung(g("-7"), G, "-7", ALLE_WARNUNGEN);
    pruefeUmwandlung(k("2,5"), K, "2,5", ALLE_WARNUNGEN);
    pruefeUmwandlung(t(" +5 "), T, " +5 ", ALLE_WARNUNGEN);
    pruefeUmwandlung(t(""), T, "", ALLE_WARNUNGEN);
}

TEST(WandleUm, ZahlInText) {
    pruefeUmwandlung(g("2"), T, "2", ALLE_WARNUNGEN);
    pruefeUmwandlung(g("-2"), T, "-2", ALLE_WARNUNGEN);
    pruefeUmwandlung(g(KLEINSTE), T, KLEINSTE);
    pruefeUmwandlung(k("1,25"), T, "1,25", ALLE_WARNUNGEN);
    pruefeUmwandlung(k("5"), T, "5,0");
    pruefeUmwandlung(k("1e-5"), T, "0,00001");
}

TEST(WandleUm, ZahlInAndereZahl) {
    pruefeUmwandlung(g("5"), K, "5,0", ALLE_WARNUNGEN);
    pruefeUmwandlung(k("2,5"), G, "2", DEU_WARNE_RUNDUNG, gerundet("2,5", "2"));
    pruefeUmwandlung(k("3,5"), G, "4", DEU_WARNE_RUNDUNG, gerundet("3,5", "4"));
    pruefeUmwandlung(k("-2,5"), G, "-2", DEU_WARNE_RUNDUNG, gerundet("-2,5", "-2"));
    pruefeUmwandlung(k("2,51"), G, "3", DEU_WARNE_RUNDUNG, gerundet("2,51", "3"));
    pruefeUmwandlung(k("1e-5"), G, "0", DEU_WARNE_RUNDUNG, gerundet("0,00001", "0"));
    pruefeUmwandlung(k("5,0"), G, "5", DEU_WARNE_RUNDUNG, gerundet("5,0", "5"));
    pruefeUmwandlung(k("2,5"), G, "2", DEU_WARNE_LINKS | DEU_WARNE_RECHTS);
}

TEST(WandleUm, TextInZahl) {
    pruefeUmwandlung(t("22"), G, "22", DEU_WARNE_LINKS, ALS_ZAHL);
    pruefeUmwandlung(t("-5"), G, "-5", DEU_WARNE_LINKS, ALS_ZAHL);
    pruefeUmwandlung(t("+5"), G, "5", DEU_WARNE_LINKS, ALS_ZAHL);
    pruefeUmwandlung(t("1e5"), G, "100000", DEU_WARNE_LINKS, ALS_ZAHL);
    pruefeUmwandlung(t("\t5 "), G, "5", DEU_WARNE_LINKS, ALS_ZAHL);
    pruefeUmwandlung(t("   "), G, "0", DEU_WARNE_LINKS, ALS_ZAHL);
    pruefeUmwandlung(t(""), G, "0", DEU_WARNE_LINKS, BYTE_SUMME);
    pruefeUmwandlung(t("Anna"), G, "382", DEU_WARNE_LINKS, BYTE_SUMME);
    pruefeUmwandlung(t(" e5 "), G, "218", DEU_WARNE_LINKS, BYTE_SUMME);
    pruefeUmwandlung(t("ä"), G, "359", DEU_WARNE_LINKS, BYTE_SUMME);
    pruefeUmwandlung(t("1,25"), K, "1,25", DEU_WARNE_LINKS, ALS_ZAHL);
    pruefeUmwandlung(t("22"), K, "22,0", DEU_WARNE_LINKS, ALS_ZAHL);
    pruefeUmwandlung(t("Anna"), K, "382,0", DEU_WARNE_LINKS, BYTE_SUMME);
    pruefeUmwandlung(t("  "), K, "0,0", DEU_WARNE_LINKS, ALS_ZAHL);
    pruefeUmwandlung(t("Anna"), G, "382", 0);
    pruefeUmwandlung(t("Anna"), G, "382", DEU_WARNE_RUNDUNG);
}

TEST(WandleUm, KommazahlTextInGanzzahl) {
    const Ergebnis e = wandle(t("12,5"), G, ALLE_WARNUNGEN);
    PRUEFE_GLEICH(0, e.code);
    PRUEFE_GLEICH(std::string("12"), e.werte);
    PRUEFE_ENTHAELT(e.err, ALS_ZAHL);
    PRUEFE_ENTHAELT(e.err, gerundet("12,5", "12"));
}

TEST(WandleUm, AusserhalbDesWertebereichs) {
    pruefeUmwandlung(t(GROESSTE), G, GROESSTE);
    pruefeUmwandlung(t(KLEINSTE), G, KLEINSTE);
    const std::string ganzMeldung = LAUFZEITFEHLER_GANZZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH;
    const std::string kommaMeldung = LAUFZEITFEHLER_KOMMAZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH;
    pruefeFehler("\"1e80\" -> Ganzzahl", wandle(t("1e80"), G), EXITCODE_TYPEN_UND_SEMANTIK, ganzMeldung);
    pruefeFehler("2^128 als Text", wandle(t("340282366920938463463374607431768211456"), G), EXITCODE_TYPEN_UND_SEMANTIK, ganzMeldung);
    pruefeFehler("1e50 -> Ganzzahl", wandle(k("1e50"), G), EXITCODE_TYPEN_UND_SEMANTIK, ganzMeldung);
    pruefeFehler("\"1e99999\" -> Kommazahl", wandle(t("1e99999"), K), EXITCODE_TYPEN_UND_SEMANTIK, kommaMeldung);
}

TEST(WandleUm, ZielGleichtQuelle) {
    const Ergebnis e = imKind([] {
        Slot s = text("22");
        deu_wandle_um(&s, G, &s, T, 0);
        melde(zeigeWert(s, G));
        deu_wandle_um(&s, K, &s, G, 0);
        melde(" " + zeigeWert(s, K));
        deu_wandle_um(&s, T, &s, K, 0);
        melde(" " + inhalt(s));
    });
    pruefeLauf("ziel gleicht quelle", e, "22 22,0 22,0");
}

TEST(Vergleiche, Zahlen) {
    pruefeVergleich(g("1"), g("2"), -1);
    pruefeVergleich(g("2"), g("2"), 0);
    pruefeVergleich(g("-1"), g("0"), -1);
    pruefeVergleich(g(KLEINSTE), g(GROESSTE), -1);
    pruefeVergleich(k("1,25"), k("1,3"), -1);
    pruefeVergleich(k("0,0"), k("0,0"), 0);
    pruefeVergleich(g("5"), k("5,0"), 0);
    pruefeVergleich(g("5"), k("5,1"), -1);
    pruefeVergleich(g(GROESSTE), k("340282366920938463463374607431768211456"), -1);
}

TEST(Vergleiche, Texte) {
    pruefeVergleich(t("22"), g("22"), 0);
    pruefeVergleich(t("+5"), g("5"), 0);
    pruefeVergleich(t(" 5 "), g("5"), 0);
    pruefeVergleich(t("Anna"), g("382"), 0);
    pruefeVergleich(t("Anna"), t("Paul"), -1);
    pruefeVergleich(t("100"), t("99"), 1);
    pruefeVergleich(t("1e5"), t("100000"), 0);
    pruefeVergleich(t("1,25"), k("1,25"), 0);
    pruefeVergleich(t(""), g("0"), 0);
    pruefeVergleich(t("   "), g("0"), 0);
    pruefeVergleich(t("-1"), t(""), -1);
}

TEST(Vergleiche, Warnungen) {
    const auto vergleiche = [](const Wert& a, const Wert& b, std::int64_t warnen) {
        return imKind([&] { melde(std::to_string(deu_vergleiche(&a.slot, a.art, &b.slot, b.art, warnen))); });
    };
    pruefeLauf("links", vergleiche(t("22"), g("5"), ALLE_WARNUNGEN), "1", ALS_ZAHL);
    pruefeLauf("rechts", vergleiche(g("5"), t("Anna"), ALLE_WARNUNGEN), "-1", BYTE_SUMME);
    pruefeLauf("nur links", vergleiche(t("22"), t("Anna"), DEU_WARNE_LINKS), "-1", ALS_ZAHL);
    pruefeLauf("nur rechts", vergleiche(t("22"), t("Anna"), DEU_WARNE_RECHTS), "-1", BYTE_SUMME);
    pruefeLauf("Leerraum", vergleiche(t(" "), g("0"), DEU_WARNE_LINKS), "0", ALS_ZAHL);
    pruefeLauf("Zahlen", vergleiche(g("5"), k("5,5"), ALLE_WARNUNGEN), "-1");
}

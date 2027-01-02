/**
 * @file ParserRegressionTest.cpp
 * @brief Regressionstests zu Funden aus Blackbox-Tests: Vorrang genauer Phrasen, Satzanfang, verbotene Namen, Numerus.
 */
#include "ParserHilfen.hpp"

using namespace parsertest;

namespace {

/**
 * @brief Prüft alle Meldungen eines Programms samt Spalte; alle stehen in Zeile 1.
 * @param text Programmtext. @param erwartet Erwartete Meldungen in beliebiger Reihenfolge: Vorlage und Spalte. @param zeile Zeile des Tests.
 */
void pruefeMeldungen(const std::string& text, std::initializer_list<std::pair<std::string_view, unsigned>> erwartet, int zeile) {
    const auto lauf = parse(text);
    const auto& alle = lauf->sammler.alle();
    bool gleich = alle.size() == erwartet.size();
    for (const auto& [vorlage, spalte] : erwartet) {
        bool gefunden = false;
        for (const auto& d : alle) {
            gefunden = gefunden || (d.vorlage == vorlage && d.stelle && d.stelle->zeile == 1 && d.stelle->spalte == spalte);
        }
        gleich = gleich && gefunden;
    }
    if (!gleich) {
        test::fehlschlag(__FILE__, zeile, "Satz:     " + text + "\n      andere Meldungen als erwartet:" + meldungen(*lauf));
    }
}

/**
 * @brief Prüft, dass ein Programm genau eine Meldung mit einem bestimmten Textteil ergibt.
 * @param text Programmtext. @param teil Erwarteter Teil der Meldung. @param zeile Zeile des Tests.
 */
void pruefeMeldungstext(const std::string& text, const std::string& teil, int zeile) {
    const auto lauf = parse(text);
    const auto& alle = lauf->sammler.alle();
    if (alle.size() != 1 || alle[0].text.find(teil) == std::string::npos) {
        test::fehlschlag(__FILE__, zeile, "Satz:     " + text + "\n      erwartet: " + teil + "\n      ist:" + meldungen(*lauf));
    }
}

/** @brief Wort und seine Bezeichnung in der Meldung. */
struct Verboten {
    const char* wort;          ///< Wort mit großem Anfang.
    const char* bezeichnung;   ///< Anfang der Meldung, z. B. "das verbotene Pronomen".
};
/// Beispiele aller Wortarten aus REQ-LEX-01.
constexpr Verboten WOERTER[] = {{"Er", "das verbotene Pronomen"},          {"Sie", "das verbotene Pronomen"},
                                {"Es", "das verbotene Pronomen"},          {"Ihr", "das verbotene Pronomen"},
                                {"Der", "den verbotenen Artikel"},         {"Eine", "den verbotenen Artikel"},
                                {"Wenn", "das verbotene Schlüsselwort"},   {"Falls", "das verbotene Schlüsselwort"},
                                {"Sofern", "das verbotene Schlüsselwort"}, {"Insofern", "das verbotene Schlüsselwort"},
                                {"Solange", "das verbotene Schlüsselwort"}, {"Im", "das verbotene Schlüsselwort"},
                                {"Und", "das verbotene Schlüsselwort"},    {"Wert", "das verbotene Wertnomen"},
                                {"Alter", "das verbotene Wertnomen"},      {"Summe", "das verbotene Schlüsselnomen"},
                                {"Liste", "das verbotene Schlüsselnomen"}};

/**
 * @brief Prüft alle verbotenen Wörter in Sätzen, in denen sie eine bestimmte Rolle haben.
 * @param saetze Sätze mit "#" an der Stelle des Namens. @param rolle "Variable", "Funktion" oder "Struktur". @param zeile Zeile des Tests.
 */
void pruefeRolle(std::initializer_list<const char*> saetze, const std::string& rolle, int zeile) {
    for (const Verboten& v : WOERTER) {
        for (std::string satz : saetze) {
            satz.replace(satz.find('#'), 1, v.wort);
            pruefeMeldungstext(satz, std::string(v.bezeichnung) + " '" + v.wort + "' als " + rolle + " zu verwenden.", zeile);
        }
    }
}

} // namespace

TEST(Regression, NenntSichIstEineZuweisung) {
    SATZ("Emma nennt sich 1,5.", "ZUWEISUNG Emma HEISST 1,5d");
    SATZ("Emma nennt sich 15.", "ZUWEISUNG Emma HEISST 15");
    SATZ("Emma nennt sich fünf.", "ZUWEISUNG Emma HEISST 5");
    SATZ("Emma nennt sich \"x\".", "ZUWEISUNG Emma HEISST \"x\"");
    SATZ("Emma nennt sich Paula.", "ZUWEISUNG Emma HEISST Paula");
    SATZ("Emma nennt sich <Paula + 2>.", "ZUWEISUNG Emma HEISST (Paula + 2)");
    SATZ("Anna und Paula nennen sich 15.", "ZUWEISUNG Anna&Paula HEISST 15");
    SATZ("Emma nennt 15.", "AUSGABE Emma NORMAL 15");
    SATZ("Emma nennt ihren Wert.", "AUSGABE Emma NORMAL NOMEN(Wert,pron)");
}

TEST(Regression, WarnungZumSatzanfangTrotzFehlerImBlock) {
    pruefeMeldungen("wenn 5 größer als 3 ist, \"emma ist 6.\".",
                    {{WARNUNG_SATZANFANG_KLEIN, 1}, {FEHLER_VARIABLENNAME_KLEIN_GESCHRIEBEN, 27}}, __LINE__);
    pruefeMeldungen("emma ist 6.", {{FEHLER_VARIABLENNAME_KLEIN_GESCHRIEBEN, 1}}, __LINE__);
    pruefeMeldungen("wenn 5 größer als 3 ist, \"Emma ist 6.\".", {{WARNUNG_SATZANFANG_KLEIN, 1}}, __LINE__);
}

TEST(Regression, VerboteneWoerterAlsVariable) {
    pruefeRolle({"# ist 5.", "# heißt \"x\".", "# hat den Wert 5.", "# sagt ihren Wert.", "# addiert 5 und 6.", "Das # ist 5.",
                 "# ist 5 und Anna ist 6.", "Anna ist 5 und # ist 6."},
                "Variable", __LINE__);
}

TEST(Regression, VerboteneWoerterAlsFunktion) {
    pruefeRolle({"# merkt sich: 'Max ist 1.'.", "# merkt sich folgende Schritte: 'Max ist 1.'.", "# wird ausgeführt.",
                 "# werden die Zahlen 1 und 2 gegeben."},
                "Funktion", __LINE__);
}

TEST(Regression, VerboteneWoerterAlsStruktur) {
    pruefeRolle({"Eine # besteht aus Namen und Alter.", "Paul ist eine #, besitzt den Namen \"x\"."}, "Struktur", __LINE__);
}

TEST(Regression, BedingungenBleibenBedingungen) {
    SATZ("Wenn nun Anna 5 ist, sagt Anna ihren Wert.", "WENN (Anna == 5){AUSGABE Anna NORMAL NOMEN(Wert,pron)}");
    SATZ("Solange Anna kleiner 5 ist, wird Anna um 1 erhöht.", "SCHLEIFE KOPF (Anna < 5){AENDERUNG Anna + 1}");
}

TEST(Regression, NumerusInZusaetzen) {
    SATZ("Anna addiert A und B und merkt sich das Ergebnis, und sagt das Ergebnis.", "BERECHNUNG Anna + [A; B] | ERGEBNISSAGEN Anna");
    SATZ("Beide addieren A und B und merken sich das Ergebnis, und sagen das Ergebnis.",
         "BERECHNUNG BEIDE + [A; B] | ERGEBNISSAGEN BEIDE");
    UNGUELTIG("Anna addiert A und B und merken sich das Ergebnis.", FEHLER_SYNTAX);
    UNGUELTIG("Anna addiert A und B, und sagen das Ergebnis.", FEHLER_SYNTAX);
    UNGUELTIG("Anna addiert A und B, und dividieren 5 durch diese Summe.", FEHLER_SYNTAX);
    UNGUELTIG("Anna und Paula addieren A und B und merkt sich das Ergebnis.", FEHLER_SYNTAX);
    UNGUELTIG("Anna und Paula addieren A und B, und sagt das Ergebnis.", FEHLER_SYNTAX);
    UNGUELTIG("Anna rechnen es aus, und Max antwortet: \"x\".", FEHLER_SYNTAX);
    UNGUELTIG("Anna führt Rad aus und speichern das Ergebnis ab.", FEHLER_SYNTAX);
    UNGUELTIG("Anna befördert Emma um 2 km und verlieren dabei 2 km.", FEHLER_SYNTAX);
}

TEST(Regression, EinheitBeiSynonymenVonHeisst) {
    SATZ("Emma heißt 5 km.", "ZUWEISUNG Emma HEISST 5 einheit=km");
    SATZ("Emma nennt sich 5 km.", "ZUWEISUNG Emma HEISST 5 einheit=km");
    SATZ("Emma wird 5 km genannt.", "ZUWEISUNG Emma HEISST 5 einheit=km");
    SATZ("Emma ist benannt 5 Jahre alt.", "ZUWEISUNG Emma HEISST 5 einheit=Jahre");
}

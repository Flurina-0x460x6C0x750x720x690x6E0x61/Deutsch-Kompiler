/**
 * @file LexerTest.cpp
 * @brief Tests der lexikalischen Analyse (REQ-LEX-01 bis REQ-LEX-07, REQ-FILE-05, Abschnitt 3.3).
 */
#include <algorithm>
#include <array>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "TestRahmen.hpp"
#include "deutsch/lexer/Lexer.hpp"

using namespace deutsch;
using lexer::Lexergebnis;
using lexer::Token;
using lexer::TokenArt;
using lexer::Zitatart;

namespace {

/** @brief Öffnendes und schließendes Anführungszeichen einer Art. */
struct Zitatzeichen {
    Zitatart art;             ///< Art.
    std::string_view auf;     ///< Öffnendes Zeichen.
    std::string_view zu;      ///< Schließendes Zeichen.
};

/** @brief Alle sechs Arten aus Abschnitt 3.3. */
constexpr std::array<Zitatzeichen, 6> ZITATZEICHEN{{{Zitatart::DOPPELT, "\"", "\""},
                                                    {Zitatart::EINFACH, "'", "'"},
                                                    {Zitatart::AKUT, "´", "´"},
                                                    {Zitatart::GRAVIS, "`", "`"},
                                                    {Zitatart::DEUTSCH, "„", "“"},
                                                    {Zitatart::GUILLEMET, "»", "«"}}};

/**
 * @brief Lext einen Text mit einer eigenen Quellverwaltung.
 * @param text Zu lexender Text.
 * @param anfang Stelle des ersten Zeichens.
 * @return Ergebnis des Lexers.
 */
Lexergebnis lexeText(std::string_view text, quelle::Quellposition anfang = {}) {
    quelle::Quellverwaltung quellen;
    while (quellen.anzahl() <= anfang.datei) quellen.fuegeHinzu("test.deu", std::string(text));
    const diagnose::DiagnoseSammler sammler(quellen);
    Lexergebnis ergebnis = lexer::lexe(text, anfang, sammler);
    PRUEFE(sammler.alle().empty());
    return ergebnis;
}

/**
 * @brief Liefert den Namen einer Tokenart.
 * @param art Tokenart.
 * @return Name wie in der Aufzählung.
 */
std::string artname(TokenArt art) {
    switch (art) {
    case TokenArt::WORT_GROSS: return "WORT_GROSS";
    case TokenArt::WORT_KLEIN: return "WORT_KLEIN";
    case TokenArt::ZAHL: return "ZAHL";
    case TokenArt::ZITAT: return "ZITAT";
    case TokenArt::DATEINAME: return "DATEINAME";
    case TokenArt::PUNKT: return "PUNKT";
    case TokenArt::KOMMA: return "KOMMA";
    case TokenArt::DOPPELPUNKT: return "DOPPELPUNKT";
    case TokenArt::PLUS: return "PLUS";
    case TokenArt::MINUS: return "MINUS";
    case TokenArt::STERN: return "STERN";
    case TokenArt::SCHRAEGSTRICH: return "SCHRAEGSTRICH";
    case TokenArt::KLAMMER_AUF: return "KLAMMER_AUF";
    case TokenArt::KLAMMER_ZU: return "KLAMMER_ZU";
    case TokenArt::SPITZ_AUF: return "SPITZ_AUF";
    case TokenArt::SPITZ_ZU: return "SPITZ_ZU";
    case TokenArt::ECKIG_AUF: return "ECKIG_AUF";
    case TokenArt::ECKIG_ZU: return "ECKIG_ZU";
    case TokenArt::EINHEIT: return "EINHEIT";
    case TokenArt::DATEIENDE: return "DATEIENDE";
    case TokenArt::FEHLER: return "FEHLER";
    }
    return "?";
}

/**
 * @brief Stellt eine Tokenfolge als Text dar.
 * @param ergebnis Ergebnis des Lexers.
 * @return Je Token "ART[text]" mit Leerzeichen dazwischen; das abschließende DATEIENDE fehlt.
 */
std::string folge(const Lexergebnis& ergebnis) {
    std::string aus;
    if (ergebnis.token.empty() || ergebnis.token.back().art != TokenArt::DATEIENDE) return "(kein DATEIENDE am Schluss)";
    for (std::size_t i = 0; i + 1 < ergebnis.token.size(); ++i) {
        if (i > 0) aus += ' ';
        aus += artname(ergebnis.token[i].art) + "[" + ergebnis.token[i].text + "]";
    }
    return aus;
}

/**
 * @brief Stellt eine Stelle als Text dar.
 * @param stelle Stelle.
 * @return "Zeile:Spalte".
 */
std::string ort(const quelle::Quellposition& stelle) {
    return std::to_string(stelle.zeile) + ":" + std::to_string(stelle.spalte);
}

/**
 * @brief Stellt die Anfangsstellen aller Token dar.
 * @param ergebnis Ergebnis des Lexers.
 * @return "Zeile:Spalte" je Token einschließlich DATEIENDE, mit Leerzeichen dazwischen.
 */
std::string orte(const Lexergebnis& ergebnis) {
    std::string aus;
    for (const Token& token : ergebnis.token) aus += (aus.empty() ? "" : " ") + ort(token.anfang);
    return aus;
}

/**
 * @brief Stellt die Meldungen anhand ihrer Vorlage dar.
 * @param ergebnis Ergebnis des Lexers.
 * @return Je Meldung "KURZNAME@Zeile:Spalte" mit Leerzeichen dazwischen.
 */
std::string meldungen(const Lexergebnis& ergebnis) {
    std::string aus;
    for (const diagnose::Diagnose& meldung : ergebnis.meldungen) {
        if (!aus.empty()) aus += ' ';
        if (meldung.vorlage == FEHLER_ZEICHEN_NICHT_ERLAUBT) aus += "ZEICHEN";
        else if (meldung.vorlage == FEHLER_ZU_VIELE_LEERZEICHEN) aus += "LEERZEICHEN";
        else if (meldung.vorlage == FEHLER_TABULATOR) aus += "TABULATOR";
        else if (meldung.vorlage == FEHLER_ANFUEHRUNGSZEICHEN_NICHT_GESCHLOSSEN) aus += "ANFUEHRUNG";
        else if (meldung.vorlage == WARNUNG_ZAHL_MIT_MEHREREN_KOMMAS) aus += "KOMMAS";
        else aus += std::string(meldung.vorlage);
        aus += "@" + (meldung.stelle ? ort(*meldung.stelle) : std::string("ohne"));
    }
    return aus;
}

/**
 * @brief Prüft eine einzelne Zahl.
 * @param text Literal.
 * @param kommazahl Erwarteter Wert von istKommazahl.
 */
void pruefeZahl(const std::string& text, bool kommazahl) {
    const Lexergebnis e = lexeText(text);
    PRUEFE_GLEICH("ZAHL[" + text + "]", folge(e));
    PRUEFE_GLEICH(std::string(), meldungen(e));
    if (!e.token.empty() && e.token[0].istKommazahl != kommazahl)
        test::fehlschlag(__FILE__, __LINE__, text + ": istKommazahl soll " + (kommazahl ? "true" : "false") + " sein");
}

} // namespace

// --- Leere Eingaben, Stellen und Leerraum-Kennzeichen ------------------------

TEST(Lexer, LeererText) {
    const Lexergebnis e = lexeText("", {3, 7, 9});
    VERLANGE(e.token.size() == 1);
    PRUEFE(e.token[0].art == TokenArt::DATEIENDE);
    PRUEFE(e.token[0].anfang == quelle::Quellposition{3, 7, 9});
    PRUEFE(e.token[0].leerraumDavor);
    PRUEFE(!e.token[0].zeileDavor);
    PRUEFE(e.meldungen.empty());
}

TEST(Lexer, NurLeerraum) {
    for (const char* text : {" ", "\n", "\n\n", "  \n\t\n  "}) {
        const Lexergebnis e = lexeText(text);
        PRUEFE_GLEICH(std::string(), folge(e));
        PRUEFE_GLEICH(std::string(), meldungen(e));
    }
}

TEST(Lexer, EinfacherSatz) {
    const Lexergebnis e = lexeText("Anna ist 5.");
    PRUEFE_GLEICH(std::string("WORT_GROSS[Anna] WORT_KLEIN[ist] ZAHL[5] PUNKT[.]"), folge(e));
    PRUEFE_GLEICH(std::string("1:1 1:6 1:10 1:11 1:12"), orte(e));
    PRUEFE(e.meldungen.empty());
}

TEST(Lexer, SpaltenZaehlenCodepoints) {
    const Lexergebnis e = lexeText("Öl heißt „Äö“ €.");
    PRUEFE_GLEICH(std::string("WORT_GROSS[Öl] WORT_KLEIN[heißt] ZITAT[Äö] EINHEIT[€] PUNKT[.]"), folge(e));
    PRUEFE_GLEICH(std::string("1:1 1:4 1:10 1:15 1:16 1:17"), orte(e));
}

TEST(Lexer, StellenUeberMehrereZeilen) {
    const Lexergebnis e = lexeText("Anna ist 5.\n\nPaul ist 6.");
    PRUEFE_GLEICH(std::string("1:1 1:6 1:10 1:11 3:1 3:6 3:10 3:11 3:12"), orte(e));
}

TEST(Lexer, AnfangVerschiebtNurErsteZeile) {
    const Lexergebnis e = lexeText("Anna ist\nPaul", {2, 3, 10});
    PRUEFE_GLEICH(std::string("3:10 3:15 4:1 4:5"), orte(e));
    for (const Token& token : e.token) PRUEFE_GLEICH(2, token.anfang.datei);
}

TEST(Lexer, AnfangGiltAuchFuerMeldungen) {
    const Lexergebnis e = lexeText("Anna  ist\nPaul\tist", {4, 3, 10});
    PRUEFE_GLEICH(std::string("LEERZEICHEN@3:15 TABULATOR@4:5"), meldungen(e));
    for (const auto& meldung : e.meldungen) PRUEFE(meldung.stelle && meldung.stelle->datei == 4);
}

TEST(Lexer, LeerraumUndZeileDavor) {
    const Lexergebnis e = lexeText("Anna ist 5.\nPaul");
    VERLANGE(e.token.size() == 6);
    PRUEFE(e.token[0].leerraumDavor);
    PRUEFE(!e.token[0].zeileDavor);
    PRUEFE(e.token[1].leerraumDavor);
    PRUEFE(!e.token[1].zeileDavor);
    PRUEFE(!e.token[3].leerraumDavor);
    PRUEFE(!e.token[3].zeileDavor);
    PRUEFE(e.token[4].leerraumDavor);
    PRUEFE(e.token[4].zeileDavor);
    PRUEFE(!e.token[5].leerraumDavor);
}

TEST(Lexer, ZeileDavorBeimErstenToken) {
    const Lexergebnis e = lexeText("\nAnna");
    VERLANGE(e.token.size() == 2);
    PRUEFE(e.token[0].zeileDavor);
    PRUEFE_GLEICH(std::string("2:1 2:5"), orte(e));
}

// --- Wörter (REQ-LEX-01) -----------------------------------------------------

TEST(Lexer, GrosseWoerter) {
    for (const std::string wort : {"A", "Anna", "Max_muster_2", "Ärger", "Öl", "Übung", "ẞa", "Straße", "A1", "A_", "Wenn"}) {
        const Lexergebnis e = lexeText(wort);
        PRUEFE_GLEICH("WORT_GROSS[" + wort + "]", folge(e));
        PRUEFE(e.meldungen.empty());
        PRUEFE_GLEICH(wort, e.token[0].original);
    }
}

TEST(Lexer, KleineWoerter) {
    for (const std::string wort : {"a", "ist", "heißt", "älter", "ihr", "zwölf", "eins"}) {
        const Lexergebnis e = lexeText(wort);
        PRUEFE_GLEICH("WORT_KLEIN[" + wort + "]", folge(e));
        PRUEFE(e.meldungen.empty());
    }
}

TEST(Lexer, OrdinalzahlenSindKleineWoerter) {
    for (const std::string wort : {"13te", "13ten", "13ter", "13tes", "100ten"}) {
        const Lexergebnis e = lexeText(wort);
        PRUEFE_GLEICH("WORT_KLEIN[" + wort + "]", folge(e));
        PRUEFE(e.meldungen.empty());
    }
}

// --- Zahlen (REQ-LEX-03) -----------------------------------------------------

TEST(Lexer, GanzeZahlen) {
    for (const char* text : {"0", "5", "-5", "1e5", "1E5", "1e+5", "1e0", "1,0e1", "1,5e3", "1,5e1", "1e80"}) pruefeZahl(text, false);
}

TEST(Lexer, Kommazahlen) {
    for (const char* text : {"0,0", "1,25", "-1,25", "1e-5", "10e-1", "1,0e0", "1,00e1", "1,5e0", "1,55e1", "1,5E-3"}) pruefeZahl(text, true);
}

TEST(Lexer, SehrGrosseZahlenUndExponenten) {
    pruefeZahl("123456789012345678901234567890123456789012345678901234567890", false);
    pruefeZahl("1e99999999999999999999999", false);
    pruefeZahl("1,5e99999999999999999999999", false);
    pruefeZahl("1e-99999999999999999999999", true);
}

TEST(Lexer, KommaMitLeerzeichenTrennt) {
    const Lexergebnis e = lexeText("1, 2,5, 3");
    PRUEFE_GLEICH(std::string("ZAHL[1] KOMMA[,] ZAHL[2,5] KOMMA[,] ZAHL[3]"), folge(e));
    PRUEFE_GLEICH(std::string("1:1 1:2 1:4 1:7 1:9 1:10"), orte(e));
    PRUEFE(e.meldungen.empty());
}

TEST(Lexer, KommaOhneZifferDanachIstKeinDezimaltrenner) {
    PRUEFE_GLEICH(std::string("ZAHL[5] KOMMA[,] WORT_GROSS[Anna]"), folge(lexeText("5,Anna")));
    PRUEFE_GLEICH(std::string("WORT_GROSS[Anna] KOMMA[,] ZAHL[5]"), folge(lexeText("Anna,5")));
    PRUEFE_GLEICH(std::string("ZAHL[5] KOMMA[,]"), folge(lexeText("5,")));
}

TEST(Lexer, MehrereKommas) {
    const std::vector<std::pair<std::string, std::string>> faelle{{"1,2,4", "1,24"}, {"1,2,4,5", "1,245"}, {"-1,2,4", "-1,24"}};
    for (const auto& [text, gespeichert] : faelle) {
        const Lexergebnis e = lexeText("Anna ist " + text + ".");
        PRUEFE_GLEICH("WORT_GROSS[Anna] WORT_KLEIN[ist] ZAHL[" + gespeichert + "] PUNKT[.]", folge(e));
        PRUEFE_GLEICH(std::string("KOMMAS@1:10"), meldungen(e));
        VERLANGE(e.token.size() == 5 && e.meldungen.size() == 1);
        PRUEFE_GLEICH(text, e.token[2].original);
        PRUEFE(e.token[2].istKommazahl);
        PRUEFE(e.meldungen[0].schwere == diagnose::Schwere::WARNUNG);
        PRUEFE_GLEICH(0, e.meldungen[0].fehlercode);
    }
}

TEST(Lexer, MinusUndZahl) {
    PRUEFE_GLEICH(std::string("ZAHL[5] MINUS[-] ZAHL[3]"), folge(lexeText("5 - 3")));
    PRUEFE_GLEICH(std::string("WORT_KLEIN[ist] ZAHL[-3]"), folge(lexeText("ist -3")));
}

// --- Einheiten (REQ-LEX-03, REQ-SYN-17) --------------------------------------

TEST(Lexer, EinheitDirektAnZahl) {
    for (const std::string einheit : {"km", "m", "g", "kilo", "Kilo", "Jahr", "Jahre", "€", "$", "CHF"}) {
        const Lexergebnis e = lexeText("5" + einheit + ".");
        PRUEFE_GLEICH("ZAHL[5] EINHEIT[" + einheit + "] PUNKT[.]", folge(e));
        PRUEFE(e.meldungen.empty());
        VERLANGE(e.token.size() == 4);
        PRUEFE_GLEICH(std::string("1:2"), ort(e.token[1].anfang));
        PRUEFE(!e.token[1].leerraumDavor);
    }
}

TEST(Lexer, EinheitNachExponentUndKommazahl) {
    PRUEFE_GLEICH(std::string("ZAHL[1e5] EINHEIT[m]"), folge(lexeText("1e5m")));
    PRUEFE_GLEICH(std::string("ZAHL[1,5] EINHEIT[km]"), folge(lexeText("1,5km")));
    PRUEFE_GLEICH(std::string("ZAHL[5000] EINHEIT[€]"), folge(lexeText("5000€")));
    PRUEFE_GLEICH(std::string("ZAHL[5e3]"), folge(lexeText("5e3")));
}

TEST(Lexer, WaehrungNachLeerzeichen) {
    for (const std::string waehrung : {"€", "$", "₿", "CHF"}) {
        const Lexergebnis e = lexeText("5 " + waehrung);
        PRUEFE_GLEICH("ZAHL[5] EINHEIT[" + waehrung + "]", folge(e));
        PRUEFE(e.meldungen.empty());
        PRUEFE(e.token[1].leerraumDavor);
    }
}

TEST(Lexer, AusgeschriebeneWaehrungIstWort) {
    PRUEFE_GLEICH(std::string("ZAHL[5] WORT_GROSS[Euro]"), folge(lexeText("5 Euro")));
}

// --- Punkt und Dateinamen (REQ-LEX-04, REQ-LEX-05) ---------------------------

TEST(Lexer, PunktVorLeerraumOderEnde) {
    PRUEFE_GLEICH(std::string("WORT_GROSS[Anna] PUNKT[.]"), folge(lexeText("Anna.")));
    PRUEFE_GLEICH(std::string("WORT_GROSS[Anna] PUNKT[.] WORT_GROSS[Paul]"), folge(lexeText("Anna. Paul")));
    PRUEFE_GLEICH(std::string("WORT_GROSS[Anna] PUNKT[.] WORT_GROSS[Paul]"), folge(lexeText("Anna.\nPaul")));
    PRUEFE_GLEICH(std::string("WORT_GROSS[Anna] PUNKT[.] WORT_GROSS[Paul]"), folge(lexeText("Anna.\tPaul")));
}

TEST(Lexer, Dateinamen) {
    for (const std::string name : {"Emma.txt", "emma.txt", "2.txt", "Multiplikation.Flurina", "/home/anna/Emma.txt", "daten/Emma.txt"}) {
        const Lexergebnis e = lexeText(name + ". Paul");
        PRUEFE_GLEICH("DATEINAME[" + name + "] PUNKT[.] WORT_GROSS[Paul]", folge(e));
        PRUEFE(e.meldungen.empty());
        PRUEFE_GLEICH(name, e.token[0].original);
    }
}

TEST(Lexer, DateinameMitGeschuetztemLeerzeichen) {
    const Lexergebnis e = lexeText("/home/anna/Meine\\ Dateien/Emma.txt notiert");
    PRUEFE_GLEICH(std::string("DATEINAME[/home/anna/Meine Dateien/Emma.txt] WORT_KLEIN[notiert]"), folge(e));
    PRUEFE_GLEICH(std::string("/home/anna/Meine\\ Dateien/Emma.txt"), e.token[0].original);
    PRUEFE_GLEICH(std::string("1:1 1:36 1:43"), orte(e));
    PRUEFE(e.meldungen.empty());
}

TEST(Lexer, LeerzeichenBeendetDateinamen) {
    PRUEFE_GLEICH(std::string("WORT_GROSS[Meine] DATEINAME[Emma.txt]"), folge(lexeText("Meine Emma.txt")));
    PRUEFE_GLEICH(std::string("DATEINAME[Emma.txt] WORT_GROSS[Paul]"), folge(lexeText("Emma.txt Paul")));
}

// --- Satz- und Rechenzeichen -------------------------------------------------

TEST(Lexer, Einzelzeichen) {
    const Lexergebnis e = lexeText("Anna : 1 + 2 * 3 / 4 - 5 , ( ) < > [ ]");
    PRUEFE_GLEICH(std::string("WORT_GROSS[Anna] DOPPELPUNKT[:] ZAHL[1] PLUS[+] ZAHL[2] STERN[*] ZAHL[3] SCHRAEGSTRICH[/] ZAHL[4] "
                              "MINUS[-] ZAHL[5] KOMMA[,] KLAMMER_AUF[(] KLAMMER_ZU[)] SPITZ_AUF[<] SPITZ_ZU[>] ECKIG_AUF[[] ECKIG_ZU[]]"),
                  folge(e));
    PRUEFE(e.meldungen.empty());
}

TEST(Lexer, KlammernOhneLeerzeichen) {
    PRUEFE_GLEICH(std::string("KLAMMER_AUF[(] WORT_GROSS[Anna] KLAMMER_ZU[)]"), folge(lexeText("(Anna)")));
    PRUEFE_GLEICH(std::string("SPITZ_AUF[<] WORT_GROSS[Anna] SPITZ_ZU[>]"), folge(lexeText("<Anna>")));
    PRUEFE_GLEICH(std::string("ECKIG_AUF[[] WORT_GROSS[Anna] ECKIG_ZU[]]"), folge(lexeText("[Anna]")));
}

TEST(Lexer, AusrufeUndFragezeichenBeendenKeinenSatz) {
    for (const char* text : {"Anna ! Paul", "Anna ? Paul"}) {
        const Lexergebnis e = lexeText(text);
        PRUEFE(std::none_of(e.token.begin(), e.token.end(), [](const Token& t) { return t.art == TokenArt::PUNKT; }));
        // Erlaubte Zeichen (REQ-FILE-05), die in der Grammatik aber nicht vorkommen (Lexer.hpp).
        VERLANGE(e.meldungen.size() == 1);
        PRUEFE(e.meldungen[0].vorlage == FEHLER_SYNTAX);
    }
}

// --- Zitate (REQ-LEX-03, Abschnitt 3.3) --------------------------------------

TEST(Lexer, AlleZitatarten) {
    for (const Zitatzeichen& z : ZITATZEICHEN) {
        const std::string zitat = std::string(z.auf) + "Äa  \tb é" + std::string(z.zu);
        const Lexergebnis e = lexeText("sagt: " + zitat + ".");
        PRUEFE_GLEICH(std::string("WORT_KLEIN[sagt] DOPPELPUNKT[:] ZITAT[Äa  \tb é] PUNKT[.]"), folge(e));
        PRUEFE_GLEICH(std::string("1:1 1:5 1:7 1:17 1:18"), orte(e));
        PRUEFE_GLEICH(std::string(), meldungen(e));
        VERLANGE(e.token.size() == 5);
        PRUEFE_GLEICH(z.art, e.token[2].zitatart);
        PRUEFE_GLEICH(zitat, e.token[2].original);
        PRUEFE_GLEICH(std::string("1:8"), ort(e.token[2].inhaltsanfang));
    }
}

TEST(Lexer, LeereZitate) {
    for (const Zitatzeichen& z : ZITATZEICHEN) {
        const Lexergebnis e = lexeText(std::string(z.auf) + std::string(z.zu));
        PRUEFE_GLEICH(std::string("ZITAT[]"), folge(e));
        PRUEFE_GLEICH(std::string("1:1 1:3"), orte(e));
        PRUEFE(e.meldungen.empty());
    }
}

TEST(Lexer, AndereAnfuehrungszeichenImZitat) {
    PRUEFE_GLEICH(std::string("ZITAT[a 'b' „c“ »d« `e` ´f´]"), folge(lexeText("\"a 'b' „c“ »d« `e` ´f´\"")));
    PRUEFE_GLEICH(std::string("ZITAT[a \"b\" c]"), folge(lexeText("„a \"b\" c“")));
}

TEST(Lexer, GeschuetztesAnfuehrungszeichen) {
    for (const Zitatzeichen& z : ZITATZEICHEN) {
        const std::string inhalt = "a\\" + std::string(z.zu) + "b";
        const Lexergebnis e = lexeText(std::string(z.auf) + inhalt + std::string(z.zu) + ".");
        PRUEFE_GLEICH("ZITAT[" + inhalt + "] PUNKT[.]", folge(e));
        PRUEFE(e.meldungen.empty());
    }
}

TEST(Lexer, GeschuetzterRueckstrichVorAnfuehrungszeichen) {
    PRUEFE_GLEICH(std::string("ZITAT[a\\\\] PUNKT[.]"), folge(lexeText("\"a\\\\\".")));
}

TEST(Lexer, EscapeBleibtRohUndUngemeldet) {
    const Lexergebnis e = lexeText("\"a\\n\\x\\<\"");
    PRUEFE_GLEICH(std::string("ZITAT[a\\n\\x\\<]"), folge(e));
    PRUEFE_GLEICH(std::string(), meldungen(e));
}

TEST(Lexer, MehrzeiligesZitat) {
    const Lexergebnis e = lexeText("Anna sagt: \"a\nbc\". Paul");
    PRUEFE_GLEICH(std::string("WORT_GROSS[Anna] WORT_KLEIN[sagt] DOPPELPUNKT[:] ZITAT[a\nbc] PUNKT[.] WORT_GROSS[Paul]"), folge(e));
    PRUEFE_GLEICH(std::string("1:1 1:6 1:10 1:12 2:4 2:6 2:10"), orte(e));
    PRUEFE(e.meldungen.empty());
    VERLANGE(e.token.size() == 7);
    PRUEFE(!e.token[4].zeileDavor);
}

TEST(Lexer, NichtGeschlossenesZitat) {
    for (const Zitatzeichen& z : ZITATZEICHEN) {
        const Lexergebnis e = lexeText("Anna sagt: " + std::string(z.auf) + "abc");
        PRUEFE_GLEICH(std::string("ANFUEHRUNG@1:12"), meldungen(e));
        PRUEFE(std::any_of(e.token.begin(), e.token.end(), [](const Token& t) { return t.art == TokenArt::FEHLER; }));
        PRUEFE(std::none_of(e.token.begin(), e.token.end(), [](const Token& t) { return t.art == TokenArt::ZITAT; }));
        VERLANGE(e.meldungen.size() == 1);
        PRUEFE(e.meldungen[0].schwere == diagnose::Schwere::FEHLER);
        PRUEFE_GLEICH(FEHLERCODE_ANFUEHRUNGSZEICHEN_NICHT_GESCHLOSSEN, e.meldungen[0].fehlercode);
    }
}

TEST(Lexer, GeschuetztesEndeSchliesstZitatNicht) {
    PRUEFE_GLEICH(std::string("ANFUEHRUNG@1:1"), meldungen(lexeText("\"abc\\\"")));
    PRUEFE_GLEICH(std::string("ANFUEHRUNG@1:1"), meldungen(lexeText("\"")));
}

// --- Verbotene Zeichen (REQ-FILE-05) -----------------------------------------

TEST(Lexer, VerboteneZeichen) {
    for (const std::string zeichen : {"é", "ñ", "日", "😀", "я"}) {
        const Lexergebnis e = lexeText("Anna " + zeichen + " Paul");
        PRUEFE_GLEICH(std::string("ZEICHEN@1:6"), meldungen(e));
        PRUEFE_GLEICH("WORT_GROSS[Anna] FEHLER[" + zeichen + "] WORT_GROSS[Paul]", folge(e));
        PRUEFE_GLEICH(std::string("1:1 1:6 1:8 1:12"), orte(e));
        VERLANGE(e.meldungen.size() == 1);
        PRUEFE(e.meldungen[0].schwere == diagnose::Schwere::FEHLER);
        PRUEFE_GLEICH(FEHLERCODE_ZEICHEN_NICHT_ERLAUBT, e.meldungen[0].fehlercode);
    }
}

TEST(Lexer, KeineUnicodeNormalisierung) {
    // "A" mit kombinierendem Trema (U+0308) ist kein "Ä".
    PRUEFE_GLEICH(std::string("ZEICHEN@1:2"), meldungen(lexeText("A\u0308")));
}

// --- Leerzeichen und Tabulatoren (REQ-LEX-02a) -------------------------------

TEST(Lexer, UeberzaehligeLeerzeichen) {
    const std::string satz = "WORT_GROSS[Anna] WORT_KLEIN[ist]";
    for (const char* text : {"Anna  ist", "Anna   ist", "Anna          ist"}) {
        const Lexergebnis e = lexeText(text);
        PRUEFE_GLEICH(satz, folge(e));
        PRUEFE_GLEICH(std::string("LEERZEICHEN@1:6"), meldungen(e));
        VERLANGE(e.meldungen.size() == 1);
        PRUEFE(e.meldungen[0].schwere == diagnose::Schwere::FEHLER);
        PRUEFE_GLEICH(FEHLERCODE_ZU_VIELE_LEERZEICHEN, e.meldungen[0].fehlercode);
    }
    PRUEFE_GLEICH(std::string("LEERZEICHEN@1:7"), meldungen(lexeText("Anna.  Paul")));
}

TEST(Lexer, Tabulatoren) {
    for (const char* text : {"Anna\tist", "Anna\t\t\tist"}) {
        const Lexergebnis e = lexeText(text);
        PRUEFE_GLEICH(std::string("WORT_GROSS[Anna] WORT_KLEIN[ist]"), folge(e));
        PRUEFE_GLEICH(std::string("TABULATOR@1:5"), meldungen(e));
        VERLANGE(e.meldungen.size() == 1);
        PRUEFE_GLEICH(FEHLERCODE_TABULATOR, e.meldungen[0].fehlercode);
    }
    const Lexergebnis e = lexeText("Anna.\tPaul");
    PRUEFE_GLEICH(std::string("TABULATOR@1:6"), meldungen(e));
    PRUEFE_GLEICH(std::string("1:1 1:5 1:7 1:11"), orte(e));
}

TEST(Lexer, GemischteFolgen) {
    PRUEFE_GLEICH(std::string("TABULATOR@1:6"), meldungen(lexeText("Anna \tist")));
    PRUEFE_GLEICH(std::string("LEERZEICHEN@1:6"), meldungen(lexeText("Anna  \tist")));
    PRUEFE_GLEICH(std::string("TABULATOR@1:5"), meldungen(lexeText("Anna\t ist")));
    PRUEFE_GLEICH(std::string("TABULATOR@1:5"), meldungen(lexeText("Anna\t  \tist")));
}

TEST(Lexer, EinrueckungImBlockWirdIgnoriert) {
    // Inhalt eines Blocks: Er beginnt direkt hinter dem öffnenden Anführungszeichen.
    const Lexergebnis e = lexeText("\n    Anna ist 5.\n\t\tPaul ist 6.\n \t  Emma ist 7.\n", {0, 1, 20});
    PRUEFE_GLEICH(std::string(), meldungen(e));
    VERLANGE(e.token.size() == 13);
    PRUEFE_GLEICH(std::string("2:5"), ort(e.token[0].anfang));
    PRUEFE_GLEICH(std::string("3:3"), ort(e.token[4].anfang));
    PRUEFE_GLEICH(std::string("4:5"), ort(e.token[8].anfang));
}

TEST(Lexer, LeerraumAmZeilenendeWirdIgnoriert) {
    for (const char* text : {"Anna ist 5.  \nPaul", "Anna ist 5.\t\nPaul", "Anna ist 5. \t \nPaul", "Anna ist 5.   ", "Anna ist 5.\t"}) {
        PRUEFE_GLEICH(std::string(), meldungen(lexeText(text)));
    }
}

TEST(Lexer, MeldungenNachStelleSortiert) {
    const Lexergebnis e = lexeText("Anna  ist\t1,2,3 é.\nPaul  sagt: \"abc");
    PRUEFE_GLEICH(std::string("LEERZEICHEN@1:6 TABULATOR@1:10 KOMMAS@1:11 ZEICHEN@1:17 LEERZEICHEN@2:6 ANFUEHRUNG@2:13"), meldungen(e));
}

// --- Anmerkungen (REQ-LEX-07) ------------------------------------------------

TEST(Lexer, EinzeiligeAnmerkung) {
    const Lexergebnis e = lexeText("Anmerkung: é  \tist 1,2,3 \"offen\nPaul ist 5.");
    PRUEFE_GLEICH(std::string("WORT_GROSS[Paul] WORT_KLEIN[ist] ZAHL[5] PUNKT[.]"), folge(e));
    PRUEFE_GLEICH(std::string("2:1 2:6 2:10 2:11 2:12"), orte(e));
    PRUEFE_GLEICH(std::string(), meldungen(e));
    PRUEFE(e.token[0].zeileDavor);
}

TEST(Lexer, AnmerkungNachEinemSatz) {
    PRUEFE_GLEICH(std::string("WORT_GROSS[Anna] PUNKT[.] WORT_GROSS[Paul]"), folge(lexeText("Anna. Anmerkung: Text.\nPaul")));
}

TEST(Lexer, LeereAnmerkung) {
    PRUEFE_GLEICH(std::string("WORT_GROSS[Paul] PUNKT[.]"), folge(lexeText("Anmerkung:\nPaul.")));
    PRUEFE_GLEICH(std::string(), folge(lexeText("Anmerkung:")));
}

TEST(Lexer, MehrzeiligeAnmerkung) {
    for (const Zitatzeichen& z : ZITATZEICHEN) {
        const Lexergebnis e = lexeText("Anmerkung: " + std::string(z.auf) + "é  \tx\nzwei 1,2,3" + std::string(z.zu) + ".\nPaul.");
        PRUEFE_GLEICH(std::string("WORT_GROSS[Paul] PUNKT[.]"), folge(e));
        PRUEFE_GLEICH(std::string("3:1 3:5 3:6"), orte(e));
        PRUEFE_GLEICH(std::string(), meldungen(e));
    }
}

TEST(Lexer, AnmerkungNurMitDoppelpunkt) {
    PRUEFE_GLEICH(std::string("WORT_GROSS[Anmerkung] WORT_KLEIN[ist] ZAHL[5] PUNKT[.]"), folge(lexeText("Anmerkung ist 5.")));
}

TEST(Lexer, AnmerkungImZitatBleibtInhalt) {
    PRUEFE_GLEICH(std::string("ZITAT[Anmerkung: x] PUNKT[.]"), folge(lexeText("\"Anmerkung: x\".")));
}

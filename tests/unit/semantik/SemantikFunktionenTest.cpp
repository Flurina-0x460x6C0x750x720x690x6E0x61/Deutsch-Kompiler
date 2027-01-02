/** @file SemantikFunktionenTest.cpp @brief Funktionen, Parameter, Aufrufe und Rückgaben (REQ-SYN-07, REQ-SYN-08, REQ-SYN-14, REQ-SEM-07). */
#include "SemantikHilfe.hpp"
#include "TestRahmen.hpp"

using namespace semantiktest;

namespace {
/** @brief Funktion "Flurina" mit zwei benannten Zahlen, die das Produkt zurückgibt (Beispiel 23). */
const std::string PRODUKT = "Flurina merkt sich folgende Schritte: 'Flurina nimmt zwei Zahlen, wobei die erste Zahl \"Emma\" und die zweite "
                            "Zahl \"Gelgia\" heißen.\nFlurina multipliziert diese zwei Zahlen.\nFlurina gibt das Produkt zurück.'.\n";
/** @brief Funktion "Rad" mit einem Text, der ausgegeben wird. */
const std::string RAD = "Rad merkt sich: 'Rad übernimmt einen Text, welcher \"Anna\" heißt.\nAnna sagt ihren Wert.\n'.\n";
/** @brief Funktion "Zug" mit zwei Zahlen "Hallo" und "Bus" (REQ-SYN-07). */
const std::string ZUG = "Zug merkt sich: 'Zug übernimmt zwei Zahlen, wobei die erste \"Hallo\" heißt, und die zweite \"Bus\" heißt.\n"
                        "Hallo sagt ihren Wert.\nBus sagt ihren Wert.\n'.\n";
} // namespace

TEST(Funktionen, UnbenannteParameter) {
    Analyse a("Flurina merkt sich folgende Schritte: 'Flurina nimmt zwei Zahlen.\nFlurina zählt diese zwei Zahlen zusammen.\n"
              "Flurina gibt das Ergebnis zurück.'.\n\nFlurina werden die Zahlen 2 und 3 gegeben.");
    OHNE_MELDUNG(a);
    GUELTIG(a);
    TEXT_GLEICH("(A:double, B:double) -> double", a.signatur("Flurina", 2));
    PRUEFE_GLEICH(1, a.ausdruecke(MAusdruckArt::AUFRUF));
    PRUEFE_GLEICH(1, a.anweisungen(MAnweisungArt::AUSWERTEN));
}

TEST(Funktionen, BenannteParameterUndErgebnis) {
    Analyse a(PRODUKT + "Paul übergibt Flurina die Zahlen 2 und 3 und merkt sich die Zahl, welches Flurina zurückgibt.");
    OHNE_MELDUNG(a);
    GUELTIG(a);
    TEXT_GLEICH("(Emma:double, Gelgia:double) -> double", a.signatur("Flurina", 2));
    TEXT_GLEICH("double", a.typ("Paul"));
}

TEST(Funktionen, TypenAusDemFunktionskoerper) {
    Analyse a("Emma merkt sich: 'Emma nimmt vier Parameter, wobei die erste \"Anna\" heißt und eine Zahl ist, die zweite Variable \"Auto\" "
              "heißt, die dritte Variable eine Gleitkommazahl ist und \"Haus\" heißt, und die vierte \"Baum\" heißt.\n"
              "Anna wird um 5 erhöht.\nAuto bekommt den Wert 0,5.\n'.");
    GUELTIG(a);
    TEXT_GLEICH("(Anna:int, Auto:double, Haus:double, Baum:str) -> void", a.signatur("Emma", 4));
}

TEST(Funktionen, LeererKoerper) {
    Analyse a("Anna merkt sich: ''.\nAnna wird ausgeführt.");
    OHNE_MELDUNG(a);
    GUELTIG(a);
    TEXT_GLEICH("() -> void", a.signatur("Anna", 0));
}

TEST(Funktionen, ReferenzparameterUndRest) {
    Analyse a("Lisa merkt sich: 'Lisa übernimmt drei Zahlen, wobei die erste \"Geschwindigkeit\" heißt und eine Referenz ist, und die zweite "
              "heißt \"Auto\".\nGeschwindigkeit wird um 1 erhöht.\n'.\nTempo ist 5.\nLisa werden die Zahlen Tempo, 2 und 3 übergeben.");
    GUELTIG(a);
    TEXT_GLEICH("(Geschwindigkeit:int&, Auto:double, A:double) -> void", a.signatur("Lisa", 3));
}

// Ein Wert, der keine Variable ist, wird als Kopie übergeben (Annahmen.md).
TEST(Funktionen, ReferenzMitFestemWert) {
    Analyse a("Lisa merkt sich: 'Lisa übernimmt eine Zahl, wobei diese \"Tempo\" heißt und eine Referenz ist.\nTempo wird um 1 erhöht.\n'.\n"
              "Lisa wird die Zahl 2 gegeben.");
    GUELTIG(a);
}

TEST(Funktionen, AnzahlDerArgumente) {
    Analyse a(PRODUKT + "Flurina werden die Zahlen 2, 3 und 4 gegeben.\nFlurina wird die Zahl 2 gegeben.");
    TEXT_GLEICH("4", a.zeilen(FEHLER_ZU_VIELE_PARAMETER));
    PRUEFE_ENTHAELT(a.texte(FEHLER_ZU_VIELE_PARAMETER), "Der Funktion 'Flurina' wurden zu viele Parameter übergeben. Erwartet werden 2, übergeben wurden 3.");
    TEXT_GLEICH("5", a.zeilen(FEHLER_ZU_WENIGE_PARAMETER));
    PRUEFE_ENTHAELT(a.texte(FEHLER_ZU_WENIGE_PARAMETER), "Erwartet werden 2, übergeben wurden 1.");
}

TEST(Funktionen, UeberladungUeberDieAnzahl) {
    const std::string rad2 = "Rad merkt sich: 'Rad übernimmt zwei Texte.\nA sagt ihren Wert.\n'.\n";
    Analyse a(RAD + rad2 + "Rad wird \"a\" gegeben.\nRad werden \"a\" und \"b\" gegeben.");
    GUELTIG(a);
    TEXT_GLEICH("(Anna:str) -> void", a.signatur("Rad", 1));
    TEXT_GLEICH("(A:str, B:str) -> void", a.signatur("Rad", 2));
    Analyse b(RAD + "Rad merkt sich: 'Rad übernimmt eine Zahl.\nA sagt ihren Wert.\n'.");
    TEXT_GLEICH("4", b.zeilen(FEHLER_FUNKTION_DOPPELT));
}

TEST(Funktionen, UnbekanntUndVorDefinition) {
    Analyse a("Rad wird \"a\" gegeben.\n" + RAD + "Haus wird ausgeführt.");
    TEXT_GLEICH("1", a.zeilen(FEHLER_FUNKTION_VOR_DEFINITION));
    TEXT_GLEICH("5", a.zeilen(FEHLER_UNBEKANNTE_FUNKTION));
}

TEST(Funktionen, NameSchonAlsVariable) {
    Analyse a("Rad ist 5.\n" + RAD);
    // Welche der beiden Stellen gemeldet wird, legt die Dokumentation nicht fest.
    PRUEFE_GLEICH(1, a.sammler.anzahl(FEHLER_NAME_MEHRFACH_VERWENDET));
    PRUEFE_ENTHAELT(a.texte(FEHLER_NAME_MEHRFACH_VERWENDET), "Der Name 'Rad' wird schon als");
}

TEST(Funktionen, DoppelterParameter) {
    Analyse a("Zug merkt sich: 'Zug übernimmt zwei Zahlen, wobei die erste \"Bus\" heißt, und die zweite \"Bus\" heißt.\n'.");
    TEXT_GLEICH("1", a.zeilen(FEHLER_PARAMETER_DOPPELT));
}

TEST(Funktionen, UmwandlungVonArgumenten) {
    Analyse a(RAD + ZUG + "Rad wird die Zahl 2 gegeben.\nZug werden \"eins\" und \"zwei\" übergeben.\nZug werden 1 und 2 übergeben.");
    GUELTIG(a);
    TEXT_GLEICH("8,9,9", a.zeilen(WARNUNG_UEBERGABEWERT_UMGEWANDELT));
    const std::string t = a.texte(WARNUNG_UEBERGABEWERT_UMGEWANDELT);
    PRUEFE_ENTHAELT(t, "Übergabewert '2' für Parameter 'Anna' wird implizit von int nach str umgewandelt.");
    PRUEFE_ENTHAELT(t, "Übergabewert 'eins' für Parameter 'Hallo' wird implizit von str nach double umgewandelt.");
    PRUEFE_ENTHAELT(t, "Übergabewert 'zwei' für Parameter 'Bus' wird implizit von str nach double umgewandelt.");
}

TEST(Funktionen, BenannteArgumente) {
    Analyse a(ZUG + "Zug werden \"eins\" für Zug.Bus und \"zwei\" für Zug.Hallo übergeben.\nZug werden \"eins\" und \"zwei\" für Zug.Hallo übergeben.");
    GUELTIG(a);
    const std::string t = a.texte(WARNUNG_UEBERGABEWERT_UMGEWANDELT);
    PRUEFE_ENTHAELT(t, "Übergabewert 'eins' für Parameter 'Bus'");
    PRUEFE_ENTHAELT(t, "Übergabewert 'zwei' für Parameter 'Hallo'");
    PRUEFE(t.find("'eins' für Parameter 'Hallo'") == std::string::npos);
    Analyse b(ZUG + "Zug werden 1 für Zug.Auto und 2 übergeben.\nZug werden 1 für Zug.Bus und 2 für Zug.Bus übergeben.");
    TEXT_GLEICH("5", b.zeilen(FEHLER_PARAMETER_UNBEKANNT));
    TEXT_GLEICH("6", b.zeilen(FEHLER_PARAMETER_MEHRFACH_UEBERGEBEN));
}

TEST(Funktionen, ArgumenteNachTypen) {
    Analyse a("Bus merkt sich: 'Bus übernimmt zwei Variablen, wobei die erste \"Anna\" heißt und ein Text ist, und die zweite \"Haus\" heißt und "
              "eine Gleitkommazahl ist.\nAnna sagt ihren Wert.\nHaus sagt ihren Wert.\n'.\nBus werden 2,5 und \"a\" übergeben.");
    OHNE_MELDUNG(a);
    GUELTIG(a);
    TEXT_GLEICH("(Anna:str, Haus:double) -> void", a.signatur("Bus", 2));
}

TEST(Funktionen, AufrufOhneErgebnis) {
    Analyse a(RAD + "Haus merkt sich: ''.\nPaul führt Haus aus und speichert das Ergebnis ab.");
    TEXT_GLEICH("5", a.zeilen(FEHLER_FUNKTION_OHNE_ERGEBNIS));
}

TEST(Funktionen, FalscheFunktionGibtZurueck) {
    Analyse a(PRODUKT + "Paul übergibt Flurina die Zahlen 2 und 3 und merkt sich die Zahl, welches Rad zurückgibt.");
    TEXT_GLEICH("4", a.zeilen(FEHLER_FALSCHE_FUNKTION_GIBT_ZURUECK));
}

TEST(Funktionen, UebergabeAnFunktionVariableUndUnbekannt) {
    Analyse a(RAD + "Emma ist 22.\nEmma übergibt Rad \"<Emma>\".\nPaul heißt \"x\".\nEmma übergibt Paul \"Hallo\".");
    OHNE_MELDUNG(a);
    GUELTIG(a);
    PRUEFE_GLEICH(1, a.ausdruecke(MAusdruckArt::AUFRUF));
    TEXT_GLEICH("str", a.typ("Paul"));
    Analyse b("Emma ist 22.\nEmma übergibt Paul \"Hallo\".");
    TEXT_GLEICH("2", b.zeilen(FEHLER_UNBEKANNTE_FUNKTION));
}

TEST(Funktionen, Rekursion) {
    const std::string kopf = "Rad merkt sich: 'Rad nimmt eine Zahl, wobei diese \"Emma\" heißt.\nEmma zieht 1 ab.\n";
    Analyse a(kopf + "Wenn Emma größer als 0 ist, \"Rad wird die Zahl Emma übergeben.\".\n'.\nRad wird die Zahl 3 gegeben.");
    GUELTIG(a);
    Analyse b(kopf + "Rad wird die Zahl Emma übergeben.\n'.");
    TEXT_GLEICH("3", b.zeilen(FEHLER_REKURSION_OHNE_ENDE));
}

TEST(Funktionen, AnzahlBeiDiesenZahlen) {
    Analyse a("Flurina merkt sich: 'Flurina nimmt drei Zahlen.\nFlurina addiert diese zwei Zahlen.\n'.");
    TEXT_GLEICH("2", a.zeilen(FEHLER_ANZAHL_WERTE_FALSCH));
    PRUEFE_ENTHAELT(a.texte(FEHLER_ANZAHL_WERTE_FALSCH), "mit 2 Werten, vorhanden sind 3.");
    Analyse b("Max ist 1.\nFlurina merkt sich: 'Flurina nimmt zwei Zahlen.\nFlurina addiert diese drei Zahlen.\n'.\nPaul ist 1.");
    GUELTIG(b);
}

TEST(Funktionen, DieseTexte) {
    Analyse a("Flurina merkt sich: 'Flurina nimmt zwei Texte.\nFlurina multipliziert diese zwei Texte.\nFlurina gibt das Produkt zurück.\n'.\n"
              "Flurina werden \"3\" und \"2\" gegeben.");
    GUELTIG(a);
    TEXT_GLEICH("(A:str, B:str) -> str", a.signatur("Flurina", 2));
    Analyse b("Max ist 7.\nFlurina merkt sich: 'Flurina nimmt einen Text.\nFlurina multipliziert diese zwei Texte.\n'.");
    TEXT_GLEICH("3", b.zeilen(FEHLER_MULTIPLIZIERT_DIESE_TEXTE_ZAHL));
}

TEST(Funktionen, RueckgabeOhneRechnung) {
    Analyse a("Rad merkt sich: 'Rad gibt das Ergebnis zurück.\n'.");
    TEXT_GLEICH("1", a.zeilen(FEHLER_RUECKGABE_OHNE_ERGEBNIS));
    Analyse b("Rad merkt sich: 'Rad addiert 1 und 2.\nRad gibt das Produkt zurück.\n'.");
    TEXT_GLEICH("2", b.zeilen(FEHLER_RUECKGABE_OHNE_ERGEBNIS));
}

TEST(Funktionen, RueckgabetypAusDerRueckgabe) {
    Analyse a("Rad merkt sich: 'Rad gibt \"a\" zurück.\n'.\nBus merkt sich: 'Bus gibt 5 zurück.\n'.\n"
              "Paul führt Rad aus und speichert das Ergebnis ab.\nBus wird von Max ausgeführt und merkt sich das Ergebnis.");
    OHNE_MELDUNG(a);
    GUELTIG(a);
    TEXT_GLEICH("() -> str", a.signatur("Rad", 0));
    TEXT_GLEICH("() -> int", a.signatur("Bus", 0));
    TEXT_GLEICH("str", a.typ("Paul"));
    TEXT_GLEICH("int", a.typ("Max"));
}

TEST(Funktionen, FunktionsendeLegtKeinenTypFest) {
    Analyse a("Rad merkt sich: 'Rad nimmt eine Zahl, wobei diese \"Emma\" heißt.\nWenn Emma 1 ist, \"Die Funktion endet hier.\".\n"
              "Rad gibt 5 zurück.\n'.\nBus merkt sich: 'Die Funktion endet hier.\nBus gibt 5 zurück.\n'.");
    GUELTIG(a);
    TEXT_GLEICH("(Emma:double) -> int", a.signatur("Rad", 1));
    TEXT_GLEICH("() -> void", a.signatur("Bus", 0));
}

TEST(Funktionen, VertauschteEndanweisungen) {
    Analyse a("Rad merkt sich: 'Das Programm endet hier.\n'.\nDie Funktion endet hier.");
    TEXT_GLEICH("1", a.zeilen(FEHLER_PROGRAMMENDE_IN_FUNKTION));
    TEXT_GLEICH("3", a.zeilen(FEHLER_FUNKTIONSENDE_AUSSERHALB_FUNKTION));
}

TEST(Funktionen, LokaleVariablen) {
    Analyse a("Rad merkt sich: 'Paula ist 3.\nPaula sagt ihren Wert.\n'.\nRad wird ausgeführt.\nPaula sagt ihren Wert.");
    TEXT_GLEICH("5", a.fehlerzeilen());
    Analyse b("Rad merkt sich: 'Paula ist 3.\nPaula sagt ihren Wert.\n'.\nBus merkt sich: 'Paula heißt \"a\".\nPaula sagt ihren Wert.\n'.");
    GUELTIG(b);
    PRUEFE_GLEICH(2, b.anzahlVariablen("Paula"));
}

TEST(Funktionen, TopLevelVariablenInFunktionen) {
    Analyse a("Max ist 5.\nRad merkt sich: 'Max ist 6.\n'.");
    GUELTIG(a);
    PRUEFE_GLEICH(1, a.anzahlVariablen("Max"));
    Analyse b("Rad merkt sich: 'Max sagt seinen Wert.\n'.\nMax ist 5.");
    TEXT_GLEICH("1", b.fehlerzeilen());
    Analyse c("Rad merkt sich: 'Max ist 6.\n'.\nMax ist 5.");
    TEXT_GLEICH("1", c.zeilen(FEHLER_TOP_LEVEL_VARIABLE_ERNEUT_DEFINIERT));
}

TEST(Funktionen, ParameterMitNamenEinerTopLevelVariable) {
    Analyse a("Anna ist 5.\n" + RAD);
    TEXT_GLEICH("2", a.zeilen(FEHLER_TOP_LEVEL_VARIABLE_ERNEUT_DEFINIERT));
}

TEST(Funktionen, ParameterVorVerwendungGeschrieben) {
    Analyse a("Rad merkt sich: 'Rad nimmt eine Zahl, wobei diese \"Emma\" heißt.\nEmma ist 5.\nEmma sagt ihren Wert.\n'.");
    GUELTIG(a);
    TEXT_GLEICH("2", a.zeilen(WARNUNG_PARAMETER_VOR_VERWENDUNG_GESCHRIEBEN));
    PRUEFE_ENTHAELT(a.texte(WARNUNG_PARAMETER_VOR_VERWENDUNG_GESCHRIEBEN), "Die Variable 'Emma', die der Funktion 'Rad' übergeben wird");
    Analyse b("Rad merkt sich: 'Rad nimmt eine Zahl, wobei diese \"Emma\" heißt.\nEmma sagt ihren Wert.\nEmma ist 5.\n'.");
    OHNE_MELDUNG(b);
}

/** @file SemantikKonstantenTest.cpp @brief Werte, die beim Kompilieren feststehen, sichtbar an Meldungen (REQ-SYN-01, 02, 12 bis 14, REQ-SEM-03). */
#include "SemantikHilfe.hpp"
#include "TestRahmen.hpp"

using namespace semantiktest;

TEST(Konstanten, HeisstNenntDenWert) {
    Analyse a("Flurina ist 55.\nPaul heißt Flurina.");
    GUELTIG(a);
    TEXT_GLEICH("2", a.zeilen(WARNUNG_ZAHL_BEI_HEISST_IN_TEXT));
    PRUEFE_ENTHAELT(a.texte(WARNUNG_ZAHL_BEI_HEISST_IN_TEXT), "Die Zahl '55' wird bei");
}

TEST(Konstanten, HeisstMitUndOhneKlammern) {
    Analyse a("Emma ist 22.\nPaul heißt <Emma + 2>.\nMax heißt Emma + 2.\nLena heißt Emma plus 2.");
    GUELTIG(a);
    TEXT_GLEICH("2,3,4", a.zeilen(WARNUNG_ZAHL_BEI_HEISST_IN_TEXT));
    const std::string t = a.texte(WARNUNG_ZAHL_BEI_HEISST_IN_TEXT);
    PRUEFE_ENTHAELT(t, ":2:");
    PRUEFE_ENTHAELT(t, "'24'");
    PRUEFE_ENTHAELT(t, "'222'");
}

TEST(Konstanten, InAnfuehrungszeichenKeineWarnung) {
    Analyse a("Emma ist 22.\nPaul heißt \"22\".\nMax heißt \"<Emma>\".");
    OHNE_MELDUNG(a);
}

TEST(Konstanten, NachEingabeGiltDerStandardwert) {
    Analyse a("Emma ist 22.\nEmma fragt nach einer Zahl.\nPaul heißt Emma.\nLena fragt nach einer Zahl.\nMax heißt Lena.");
    GUELTIG(a);
    TEXT_GLEICH("3,5", a.zeilen(WARNUNG_ZAHL_BEI_HEISST_IN_TEXT));
    PRUEFE_ENTHAELT(a.texte(WARNUNG_ZAHL_BEI_HEISST_IN_TEXT), "'0'");
    PRUEFE_ENTHAELT(a.texte(WARNUNG_ZAHL_BEI_HEISST_IN_TEXT), "'0,0'");
}

TEST(Konstanten, ByteSummeUndZahlString) {
    Analyse a("X ist \"Anna\".\nY heißt X.\nZ ist \"22\".");
    GUELTIG(a);
    TEXT_GLEICH("1", a.zeilen(WARNUNG_STRING_IN_ZAHL_BYTE_SUMME));
    TEXT_GLEICH("3", a.zeilen(WARNUNG_STRING_IN_ZAHL));
    PRUEFE_ENTHAELT(a.texte(WARNUNG_ZAHL_BEI_HEISST_IN_TEXT), "'382'");
}

TEST(Konstanten, NurLeerraumErgibtNull) {
    Analyse a("X ist \"   \".\nY heißt X.");
    GUELTIG(a);
    TEXT_GLEICH("1", a.zeilen(WARNUNG_STRING_IN_ZAHL));
    PRUEFE_ENTHAELT(a.texte(WARNUNG_ZAHL_BEI_HEISST_IN_TEXT), "'0'");
}

TEST(Konstanten, RundungZurGeradenZahl) {
    Analyse a("X ist 1.\nX ist 2,5.\nX ist 3,5.\nX ist -2,5.");
    GUELTIG(a);
    TEXT_GLEICH("2,3,4", a.zeilen(WARNUNG_GLEITKOMMAZAHL_IN_GANZZAHLVARIABLE));
    const std::string t = a.texte(WARNUNG_GLEITKOMMAZAHL_IN_GANZZAHLVARIABLE);
    PRUEFE_ENTHAELT(t, "'2,5' in die Ganzzahlvariable 'X' zu speichern. Es wird der Wert '2' in");
    PRUEFE_ENTHAELT(t, "'3,5' in die Ganzzahlvariable 'X' zu speichern. Es wird der Wert '4' in");
    PRUEFE_ENTHAELT(t, "'-2,5' in die Ganzzahlvariable 'X' zu speichern. Es wird der Wert '-2' in");
}

TEST(Konstanten, QuotientInGanzzahlvariable) {
    Analyse a("Flurina ist 20.\nGelgia ist 25.\nFlurina berechnet den Quotienten von Gelgia und Flurina aus und merkt sich das Ergebnis.");
    GUELTIG(a);
    TEXT_GLEICH("3", a.zeilen(WARNUNG_GLEITKOMMAZAHL_IN_GANZZAHLVARIABLE));
    PRUEFE_ENTHAELT(a.texte(WARNUNG_GLEITKOMMAZAHL_IN_GANZZAHLVARIABLE), "'1,25' in die Ganzzahlvariable 'Flurina'");
}

TEST(Konstanten, BeschreibungVonElementen) {
    Analyse a("Lisa übergibt Flurina eine Liste, auf dieser stehen die Zahlen 1, 2 und 3.\n"
              "Die Position 2 von der Liste Flurina ist 2,5.\n"
              "Ein Regal besteht aus 5 Feldern, wo Ganzzahlen hineingeschrieben werden können.\n"
              "Das zweite Feld vom Regal ist 2,5.\n"
              "Emma ist 2.\n"
              "Die Position Emma von der Liste Flurina ist 3,5.");
    GUELTIG(a);
    const std::string t = a.texte(WARNUNG_GLEITKOMMAZAHL_IN_GANZZAHLVARIABLE);
    TEXT_GLEICH("2,4,6", a.zeilen(WARNUNG_GLEITKOMMAZAHL_IN_GANZZAHLVARIABLE));
    PRUEFE_ENTHAELT(t, "'2,5' in die Ganzzahlvariable 'Position 2 der Liste Flurina'");
    PRUEFE_ENTHAELT(t, "'Position 2 des Arrays Regal'");
    PRUEFE_ENTHAELT(t, "'3,5' in die Ganzzahlvariable 'Position 2 der Liste Flurina'");
}

TEST(Konstanten, WertebereichGanzzahl) {
    Analyse a("X ist 340282366920938463463374607431768211455.\nY ist -340282366920938463463374607431768211456.");
    OHNE_MELDUNG(a);
    Analyse b("X ist 340282366920938463463374607431768211456.\nY ist 1e80.\nZ ist 1,5.\nZ ist 1e80.");
    TEXT_GLEICH("1,2", b.zeilen(FEHLER_GANZZAHL_AUSSERHALB_WERTEBEREICH));
    PRUEFE_ENTHAELT(b.texte(FEHLER_GANZZAHL_AUSSERHALB_WERTEBEREICH), "Die Zahl '1e80' liegt");
    Analyse c("X ist 340282366920938463463374607431768211455.\nY addiert X und 1.");
    TEXT_GLEICH("2", c.zeilen(FEHLER_GANZZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH));
}

TEST(Konstanten, WertebereichKommazahl) {
    Analyse a("X ist 1,5.\nX ist 1,5e80000.");
    TEXT_GLEICH("2", a.zeilen(FEHLER_GLEITKOMMAZAHL_AUSSERHALB_WERTEBEREICH));
    Analyse b("X ist 1,5.\nX ist 1e78000.\nY multipliziert X und X.");
    TEXT_GLEICH("3", b.zeilen(FEHLER_KOMMAZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH));
}

TEST(Konstanten, DivisionDurchNull) {
    Analyse a("X ist 0.\nY dividiert 5 durch X.\nZ dividiert 5 durch 0.\nW sagt: \"<Z durch X>\".");
    PRUEFE_ENTHAELT(a.zeilen(FEHLER_DIVISION_DURCH_NULL), "2,3");
    Analyse b("X fragt nach einer Zahl.\nY dividiert 5 durch X.");
    GUELTIG(b);
}

TEST(Konstanten, TextWenigerAlsNullMal) {
    Analyse a("Anna ist -5.\nMax rechnet Anna mal \"Ich\" und merkt sich das Ergebnis.\nAnna ist 6.");
    TEXT_GLEICH("2", a.zeilen(FEHLER_TEXT_WENIGER_ALS_NULL_MAL));
    Analyse b("Anna ist 5.\nMax rechnet Anna mal \"Ich\" und merkt sich das Ergebnis.\nAnna ist -6.");
    GUELTIG(b);
    TEXT_GLEICH("2", b.zeilen(WARNUNG_MIT_TEXTEN_MULTIPLIZIERT));
}

TEST(Konstanten, TextWiederholungMitRundung) {
    Analyse a("X multipliziert \"Anna\" und 2,5.\nY heißt \"Anna\".\nZ multipliziert Y und 2,5.");
    GUELTIG(a);
    TEXT_GLEICH("1", a.zeilen(WARNUNG_TEXTLITERAL_GLEITKOMMAZAHL_MAL_WIEDERHOLT));
    TEXT_GLEICH("3", a.zeilen(WARNUNG_TEXT_GLEITKOMMAZAHL_MAL_WIEDERHOLT));
    PRUEFE_ENTHAELT(a.texte(WARNUNG_TEXT_GLEITKOMMAZAHL_MAL_WIEDERHOLT), "den Text 'Anna' in der Variable 'Y' '2,5' mal zu wiederholen. Der Text wird '2' mal");
}

TEST(Konstanten, ZugriffAusserhalb) {
    Analyse a("Lisa übergibt Flurina eine Liste, auf dieser stehen die Zahlen 1, 2 und 3.\n"
              "Anna liest aus Flurina die Stelle 4.\n"
              "Paula liest aus Flurina die Zahl 7.\n"
              "Flurina nimmt aus sich die Zahl 8 heraus.\n"
              "Ein Regal besteht aus 5 Feldern, wo Ganzzahlen hineingeschrieben werden können.\n"
              "Das Feld 6 vom Regal ist 5.\n"
              "Maria liest aus dem Regal die Zahl 9.");
    TEXT_GLEICH("2", a.zeilen(FEHLER_LISTENINDEX_AUSSERHALB));
    PRUEFE_ENTHAELT(a.texte(FEHLER_LISTENINDEX_AUSSERHALB), "Listenindex '4' liegt außerhalb des gültigen Bereichs. Der Bereich geht von 1 bis 3.");
    TEXT_GLEICH("3", a.zeilen(FEHLER_WERT_NICHT_IN_LISTE));
    TEXT_GLEICH("4", a.zeilen(FEHLER_WERT_NICHT_IN_LISTE_HERAUSNEHMEN));
    TEXT_GLEICH("6", a.zeilen(FEHLER_ARRAYINDEX_AUSSERHALB));
    PRUEFE_ENTHAELT(a.texte(FEHLER_ARRAYINDEX_AUSSERHALB), "Arrayindex '6' liegt außerhalb des gültigen Bereichs. Der Bereich geht von 1 bis 5.");
    TEXT_GLEICH("7", a.zeilen(FEHLER_WERT_NICHT_IM_ARRAY));
}

TEST(Konstanten, LeereListe) {
    Analyse a("Lisa ist eine Liste.\nLisa löscht den letzten Wert der Liste.");
    TEXT_GLEICH("2", a.zeilen(FEHLER_LEERE_LISTE_LETZTEN_WERT_HERAUSNEHMEN));
    Analyse b("Lisa ist eine Liste.\nLisa nimmt aus sich den Wert \"a\" heraus.");
    TEXT_GLEICH("2", b.zeilen(FEHLER_LEERE_LISTE_WERT_HERAUSNEHMEN));
    Analyse c("Obst ist eine Liste.\nAnna wählt ein Obst aus.");
    TEXT_GLEICH("2", c.zeilen(FEHLER_LEERE_LISTE_WERT_AUSWAEHLEN));
}

TEST(Konstanten, ZufallGrenzen) {
    Analyse a("Anna sagt eine zufällige Zahl zwischen 5 und 7.");
    GUELTIG(a);
    PRUEFE_GLEICH(0, a.ausdruecke(MAusdruckArt::ZUFALL_GANZZAHL));
    Analyse b("Anna sagt eine zufällige Zahl zwischen 5 und 6.\nPaula sagt eine zufällige Zahl zwischen 55 und 2.\n"
              "Maria sagt eine zufällige Zahl zwischen 5,0 und 5,1.\nLena sagt eine zufällige Zahl zwischen 5 und 5,1.");
    TEXT_GLEICH("1,2", b.zeilen(FEHLER_ZUFALL_KEINE_GANZZAHL_IM_BEREICH));
    TEXT_GLEICH("3,4", b.zeilen(FEHLER_ZUFALL_BEREICH_ZU_SCHMAL));
    Analyse c("Anna sagt eine zufällige Zahl zwischen 5,0 und 5,2.");
    GUELTIG(c);
    PRUEFE_GLEICH(1, c.ausdruecke(MAusdruckArt::ZUFALL_KOMMAZAHL));
}

TEST(Konstanten, ErreichbareZufallsanweisung) {
    const std::string zufall = "\"Paula sagt eine zufällige Zahl zwischen 5 und 100.\".";
    PRUEFE(Analyse("Paula sagt eine zufällige Zahl zwischen 5 und 100.").modell->brauchtWerteArrays);
    PRUEFE(Analyse("\"a\" und \"b\" sind Obst.\nAnna wählt ein Obst aus.").modell->brauchtWerteArrays);
    PRUEFE(Analyse("Anna fragt nach einer Zahl.\nWenn Anna 6 ist, " + zufall).modell->brauchtWerteArrays);
    PRUEFE(!Analyse("Anna ist 5.\nWenn Anna 6 ist, " + zufall).modell->brauchtWerteArrays);
    PRUEFE(!Analyse("Anna ist 5.\nSolange Anna kleiner 3 ist, " + zufall).modell->brauchtWerteArrays);
    const std::string rad = "Rad merkt sich: 'Paula sagt eine zufällige Zahl zwischen 5 und 100.\n'.\n";
    PRUEFE(!Analyse(rad).modell->brauchtWerteArrays);
    PRUEFE(Analyse(rad + "Rad wird ausgeführt.").modell->brauchtWerteArrays);
}

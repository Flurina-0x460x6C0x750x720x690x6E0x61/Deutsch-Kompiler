/** @file SemantikDialogTest.cpp @brief Dialoge, Platzhalter, Verzweigungen und Schleifen im Modell (REQ-SEM-01, 02, 04, 05). */
#include "SemantikHilfe.hpp"
#include "TestRahmen.hpp"

using namespace semantiktest;

namespace {
const std::string ZWEI = "Flurina ist 20.\nGelgia ist 25.\n";

/** @brief Liefert die erste Schleife des Hauptprogramms. @param a Analyse. @return Schleife oder nullptr. */
const MAnweisung* schleife(const Analyse& a) {
    const MAnweisung* s = nullptr;
    besuche(a.modell->hauptprogramm.koerper, [&](const MAnweisung& x) {
        if (x.art == MAnweisungArt::SCHLEIFE && s == nullptr) s = &x;
    });
    return s;
}
} // namespace

TEST(Dialoge, FrageUndAntwortWerdenAusgegeben) {
    Analyse a(ZWEI + "Gelgia fragt Flurina: \"Wie alt sind wir zusammen?\".\nFlurina antwortet: \"Wir sind zusammen 45.\".");
    OHNE_MELDUNG(a);
    GUELTIG(a);
    PRUEFE_GLEICH(2, a.anweisungen(MAnweisungArt::AUSGEBEN));
    PRUEFE_GLEICH(0, a.ausdruecke(MAusdruckArt::RECHNUNG));
}

TEST(Dialoge, AntwortOhneFrage) {
    Analyse a("Flurina ist 20.\nFlurina antwortet: \"Ja <Flurina>\".");
    OHNE_MELDUNG(a);
    GUELTIG(a);
}

TEST(Dialoge, ErgebnisWirdImGefragtenGespeichert) {
    Analyse a(ZWEI + "Gelgia fragt Flurina: \"Wie viel älter bin ich als du?\".\n"
                     "Flurina rechnet es aus und merkt sich das Ergebnis, und Flurina antwortet: \"Du bist um <Flurina> Jahre älter.\".\nPaul heißt Flurina.");
    GUELTIG(a);
    PRUEFE_ENTHAELT(a.texte(WARNUNG_ZAHL_BEI_HEISST_IN_TEXT), "'5'");
    PRUEFE_GLEICH(2, a.anweisungen(MAnweisungArt::AUSGEBEN));
}

TEST(Dialoge, OhneMerkenBleibtDerWert) {
    Analyse a(ZWEI + "Gelgia fragt Flurina: \"Wie viel älter bin ich als du?\".\n"
                     "Flurina rechnet es aus, und Flurina antwortet: \"Fertig\".\nPaul heißt Flurina.");
    GUELTIG(a);
    PRUEFE_ENTHAELT(a.texte(WARNUNG_ZAHL_BEI_HEISST_IN_TEXT), "'20'");
}

TEST(Dialoge, FaktorHatVorrangVorDifferenz) {
    Analyse a("Flurina ist 5.\nGelgia ist 20.\nGelgia fragt Flurina: \"Um welchen Faktor bin ich älter als du?\".\n"
              "Flurina rechnet es aus und merkt sich das Ergebnis, und Flurina antwortet: \"<Flurina>\".\nPaul heißt Flurina.");
    GUELTIG(a);
    PRUEFE_ENTHAELT(a.texte(WARNUNG_ZAHL_BEI_HEISST_IN_TEXT), "'4'");
}

TEST(Dialoge, DivisionDurchNullAuchOhneMerken) {
    Analyse a("Flurina ist 0.\nGelgia ist 20.\nGelgia fragt Flurina: \"Um welchen Faktor bin ich älter als du?\".\n"
              "Flurina rechnet es aus, und Flurina antwortet: \"Fertig\".");
    TEXT_GLEICH("4", a.zeilen(FEHLER_DIVISION_DURCH_NULL));
}

TEST(Dialoge, AusrechnenOhneFrage) {
    Analyse a("Flurina ist 0.\nFlurina rechnet es aus, und Flurina antwortet: \"Fertig\".");
    TEXT_GLEICH("2", a.zeilen(FEHLER_OHNE_FRAGE));
    Analyse b(ZWEI + "Gelgia fragt Flurina: \"Hallo?\".\nFlurina rechnet es aus, und Flurina antwortet: \"Fertig\".");
    PRUEFE_GLEICH(1, b.sammler.anzahl(FEHLER_FRAGE_OHNE_RECHNUNG)); // Stelle (Frage oder Antwort) nicht festgelegt
}

TEST(Dialoge, RechnungImPlatzhalter) {
    Analyse a(ZWEI + "Flurina antwortet: \"Faktor <Gelgia durch Flurina> und [Gelgia + Flurina * 2]\".");
    OHNE_MELDUNG(a);
    GUELTIG(a);
    PRUEFE(a.ausdruecke(MAusdruckArt::RECHNUNG) <= 3);
}

TEST(Dialoge, UnbekannteVariableInFrageUndAufforderung) {
    Analyse a(ZWEI + "Gelgia fragt Flurina: \"Wo ist <Paul>?\".\nAnna fragt nach einer Zahl: \"Wie alt ist <Paul>?\".");
    TEXT_GLEICH("3,4", a.zeilen(FEHLER_NICHT_EXISTIERENDE_VARIABLE));
}

TEST(Dialoge, WoertlicheKlammern) {
    Analyse a("Anna ist 1.\nAnna sagt: \"\\[HINWEIS\\] 3 \\< 5\".");
    OHNE_MELDUNG(a);
    std::string text;
    besuche(a.modell->hauptprogramm.koerper, [&](const MAnweisung& x) {
        if (x.art != MAnweisungArt::AUSGEBEN) return;
        besuche(x.wert.get(), [&](const MAusdruck& e) { text += e.text; });
    });
    TEXT_GLEICH("[HINWEIS] 3 < 5", text);
}

TEST(Dialoge, Eingabe) {
    Analyse a("Anna fragt nach einer Zahl: \"Alter?\".\nPaul fragt nach einem Namen.");
    OHNE_MELDUNG(a);
    GUELTIG(a);
    PRUEFE_GLEICH(1, a.anweisungen(MAnweisungArt::AUSGEBEN));
    std::string art;
    besuche(a.modell->hauptprogramm.koerper, [&](const MAnweisung& x) {
        if (x.art == MAnweisungArt::EINGEBEN) art += x.zahlenabfrage ? "Zahl " : "Wert ";
    });
    TEXT_GLEICH("Zahl Wert ", art);
}

TEST(Dialoge, WertnomenMitUmwandlung) {
    Analyse a("Flurina ist 55.\nFlurina sagt ihren Namen.\nPaul heißt \"Paul\".\nPaul sagt sein Alter.");
    GUELTIG(a);
    TEXT_GLEICH("2", a.zeilen(WARNUNG_ZAHL_FUER_WERTNOMEN_IN_TEXT));
    PRUEFE_ENTHAELT(a.texte(WARNUNG_ZAHL_FUER_WERTNOMEN_IN_TEXT), "Die Zahl '55' wird für das Wertnomen 'Name' in einen Text umgewandelt.");
    TEXT_GLEICH("4", a.zeilen(WARNUNG_TEXT_FUER_WERTNOMEN_IN_ZAHL));
    TEXT_GLEICH("", a.zeilen(WARNUNG_STRING_IN_ZAHL_BYTE_SUMME));
}

TEST(Dialoge, VerzweigungMitSonst) {
    Analyse a("Anna hat den Wert 55 und Paula hat den Wert 26.\n"
              "Wenn Anna größer als Paula ist, dann sagt Anna ihren Wert, sonst sagt Paula ihren Wert, falls Anna kleiner ist.\n"
              "Falls Anna und Paula gleich groß sind, sagen die zwei: \"Wir sind gleich groß.\".");
    OHNE_MELDUNG(a);
    GUELTIG(a);
}

TEST(Dialoge, WhileSchleifeMitSchrittweite) {
    Analyse a("Flurina ist -8.\nSolange, bis Flurina 6 ist, \"Flurina sagt ihren Wert.\".");
    OHNE_MELDUNG(a);
    GUELTIG(a);
    const auto* s = schleife(a);
    VERLANGE(s != nullptr);
    PRUEFE(s->kopfgeprueft);
    PRUEFE_GLEICH(1, s->schritt.size());
}

TEST(Dialoge, DoWhileSchleife) {
    Analyse a("Anna ist 55.\n\"Anna sagt ihren Wert. Wenn Anna 52 ist, wird dieser Schleifendurchgang übersprungen. "
              "Wenn Anna 51 ist, wird diese Schleife abgebrochen.\" solange Anna größer als 50 ist.");
    OHNE_MELDUNG(a);
    GUELTIG(a);
    const auto* s = schleife(a);
    VERLANGE(s != nullptr);
    PRUEFE(!s->kopfgeprueft);
    PRUEFE_GLEICH(1, s->schritt.size());
    PRUEFE_GLEICH(1, a.anweisungen(MAnweisungArt::WEITER));
    PRUEFE_GLEICH(1, a.anweisungen(MAnweisungArt::ABBRUCH));
}

TEST(Dialoge, SchleifeOhneAlsHatKeinenSchritt) {
    Analyse a("Flurina ist -8.\nFlurina sagt ihren Wert solange, Flurina kleiner 6 ist.");
    GUELTIG(a);
    PRUEFE(!a.meldungen().empty());
    const auto* s = schleife(a);
    VERLANGE(s != nullptr);
    PRUEFE(s->schritt.empty());
}

TEST(Dialoge, ImmerUndSteuerungAusserhalbEinerSchleife) {
    Analyse a("Emma hat den Wert 0.\nAuto hat 100 km Reichweite.\nDas Auto befördert Emma um 2 km und verliert dabei immer 2 km Reichweite.\n"
              "Wenn Emma 2 ist, wird diese Schleife abgebrochen.");
    TEXT_GLEICH("3", a.zeilen(FEHLER_IMMER_AUSSERHALB_SCHLEIFE));
    TEXT_GLEICH("4", a.zeilen(FEHLER_SCHLEIFENSTEUERUNG_AUSSERHALB));
}

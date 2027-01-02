/** @file SemantikMeldungenTest.cpp @brief Meldungen zu ungültigen Programmen: Vorlage, Datei und Stelle (NFR-02, NFR-03). */
#include "SemantikHilfe.hpp"
#include "TestRahmen.hpp"

using namespace semantiktest;

namespace {
const std::string PERSON = "Eine Person besteht aus einem Alter und einem Wohnort.\n"
                           "Paul ist eine Person, sein Alter ist 25 und besitzt den Wohnort \"Salzburg\".\n";
} // namespace

TEST(Meldungen, AlleFehlerWerdenGesammelt) {
    Analyse a("X ist 1e80.\nAnna sagt: \"<Bert>\".\nHaus wird ausgeführt.\nY dividiert 1 durch 0.");
    TEXT_GLEICH("1", a.zeilen(FEHLER_GANZZAHL_AUSSERHALB_WERTEBEREICH));
    TEXT_GLEICH("2", a.zeilen(FEHLER_NICHT_EXISTIERENDE_VARIABLE));
    TEXT_GLEICH("3", a.zeilen(FEHLER_UNBEKANNTE_FUNKTION));
    TEXT_GLEICH("4", a.zeilen(FEHLER_DIVISION_DURCH_NULL));
}

TEST(Meldungen, TextNenntDateiUndStelle) {
    Analyse a("Y dividiert 1 durch 0.");
    VERLANGE(a.sammler.alle().size() == 1);
    const auto& d = a.sammler.alle()[0];
    VERLANGE(d.stelle.has_value());
    PRUEFE(d.schwere == diagnose::Schwere::FEHLER);
    PRUEFE_GLEICH(FEHLERCODE_DIVISION_DURCH_NULL, d.fehlercode);
    PRUEFE_GLEICH(0, d.stelle->datei);
    TEXT_GLEICH("[FEHLER]: Test.deu:1:" + std::to_string(d.stelle->spalte) + ": Du hast versucht, durch 0 zu teilen.", d.text);
    PRUEFE(d.stelle->spalte >= 1 && d.stelle->spalte <= 22);
}

TEST(Meldungen, TypwechselBeiDeklaration) {
    Analyse a("Anna ist 25.\nAnna ist ein Text.");
    TEXT_GLEICH("2", a.zeilen(FEHLER_TYPWECHSEL_BESTEHENDER_VARIABLE));
    PRUEFE_ENTHAELT(a.texte(FEHLER_TYPWECHSEL_BESTEHENDER_VARIABLE), "mit dem Typ int in einen anderen Typ umzuwandeln str.");
}

TEST(Meldungen, PlatzhalterOhneRechnungInZuweisung) {
    Analyse a("Emma ist 5.\nPaul hat den Wert von <Emma>.");
    TEXT_GLEICH("2", a.zeilen(FEHLER_ZUWEISUNG_OHNE_WERT));
    PRUEFE_ENTHAELT(a.texte(FEHLER_ZUWEISUNG_OHNE_WERT), "'Paul'");
}

TEST(Meldungen, Strukturfelder) {
    Analyse a(PERSON + "Max ist eine Person, sein Gewicht ist 3.\nLena ist eine Person, ihr Alter ist 3, ihr Alter ist 4.\n"
                       "Das Feld Farbe der Struktur Paul ist 5.\nBert ist eine Katze, sein Alter ist 3.");
    TEXT_GLEICH("3,5", a.zeilen(FEHLER_FELD_UNBEKANNT));
    TEXT_GLEICH("4", a.zeilen(FEHLER_FELD_DOPPELT));
    TEXT_GLEICH("6", a.zeilen(FEHLER_UNBEKANNTE_STRUKTUR));
}

TEST(Meldungen, EinzelwertFuerStruktur) {
    Analyse a(PERSON + "Paul heißt \"Paul\".\nPaul ist 5.\nPaul hat sich in \"Max\" umbenannt.");
    TEXT_GLEICH("3,4,5", a.zeilen(FEHLER_EINZELWERT_FUER_STRUKTUR));
}

TEST(Meldungen, StrukturErhoehenUndSuchen) {
    Analyse a(PERSON + "Paul wird um 1 erhöht.\nPaul verliert den Wert 1.\nAnna liest aus Paul die Zahl 22.\nPauls Alter wird um 1 erhöht.");
    TEXT_GLEICH("3", a.zeilen(FEHLER_GANZE_STRUKTUR_ERHOEHT));
    PRUEFE_ENTHAELT(a.texte(FEHLER_GANZE_STRUKTUR_ERHOEHT), "Die Strukturvariable 'Paul' vertritt die Struktur Person");
    TEXT_GLEICH("4", a.zeilen(FEHLER_GANZE_STRUKTUR_VERMINDERT));
    TEXT_GLEICH("5", a.zeilen(FEHLER_WERT_NICHT_IN_STRUKTUR));
    PRUEFE_ENTHAELT(a.texte(FEHLER_WERT_NICHT_IN_STRUKTUR), "Der Wert '22' ist nicht in der Struktur 'Paul' enthalten.");
    PRUEFE_GLEICH(3, a.sammler.alle().size());
}

TEST(Meldungen, DoppelteStruktur) {
    Analyse a(PERSON + "Eine Person besteht aus einem Alter und einem Gewicht.");
    TEXT_GLEICH("3", a.zeilen(FEHLER_STRUKTUR_DOPPELT));
}

TEST(Meldungen, ArrayGroesseUndDimension) {
    Analyse a("Ein Regal besteht aus 0 Feldern.\nEin Haus besteht aus 2,5 Feldern.");
    TEXT_GLEICH("1,2", a.zeilen(FEHLER_ARRAYGROESSE));
    Analyse b("Ein Regal besteht aus 5 Feldern, wo Zahlen hineingeschrieben werden können.\nDas erste Feld von der ersten Zeile vom Regal ist 5.");
    TEXT_GLEICH("2", b.zeilen(FEHLER_ARRAYDIMENSION));
}

TEST(Meldungen, FalscheArtDerVariable) {
    Analyse a("Emma ist 5.\nEmma fügt der Liste 8 hinzu.\nDas erste Feld von der Emma ist 5.\nDas Feld Alter der Struktur Emma ist 5.");
    TEXT_GLEICH("2", a.zeilen(FEHLER_KEINE_LISTE));
    TEXT_GLEICH("3", a.zeilen(FEHLER_KEIN_ARRAY));
    TEXT_GLEICH("4", a.zeilen(FEHLER_KEINE_STRUKTUR));
}

TEST(Meldungen, AnweisungNurInFunktion) {
    Analyse a("Emma ist 5.\nEmma gibt das Ergebnis zurück.");
    TEXT_GLEICH("2", a.zeilen(FEHLER_ANWEISUNG_NUR_IN_FUNKTION));
}

TEST(Meldungen, StringInVergleichUndRechnung) {
    Analyse a("Paul heißt \"Anna\".\nWenn Paul größer 5 ist, sagt Paul: \"a\".\nWenn Paul länger \"ab\" ist, sagt Paul: \"b\".\nX addiert Paul und 3.");
    GUELTIG(a);
    TEXT_GLEICH("2,4", a.zeilen(WARNUNG_STRING_IN_ZAHL_BYTE_SUMME));
}

TEST(Meldungen, StringNachEingabeErstZurLaufzeit) {
    Analyse a("Paul fragt nach einem Namen.\nWenn Paul größer 5 ist, sagt Paul: \"a\".\nX addiert Paul und 3.");
    OHNE_MELDUNG(a);
    GUELTIG(a);
}

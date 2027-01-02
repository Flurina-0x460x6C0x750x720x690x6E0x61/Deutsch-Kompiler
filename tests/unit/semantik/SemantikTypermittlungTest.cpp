/** @file SemantikTypermittlungTest.cpp @brief Typermittlung, auch bei später feststehendem Typ (REQ-SYN-01, 02, 11 bis 14, 17, 18). */
#include "SemantikHilfe.hpp"
#include "TestRahmen.hpp"

using namespace semantiktest;

namespace {
/** @brief Analysiert ein gültiges Programm und liefert einen Typ. @param text Anweisungen. @param name Variable. @return Typ oder die gefundenen Mängel. */
std::string typNach(const std::string& text, const std::string& name) {
    Analyse a(text);
    const std::string m = a.maengel();
    return m.empty() ? a.typ(name) : m;
}
} // namespace

TEST(Typen, TypAusDemWert) {
    TEXT_GLEICH("int", typNach("X ist 5.", "X"));
    TEXT_GLEICH("int", typNach("X ist minus 3.", "X"));
    TEXT_GLEICH("double", typNach("X ist 1,25.", "X"));
    TEXT_GLEICH("str", typNach("X hat den Wert \"5\".", "X"));
    TEXT_GLEICH("int", typNach("X besitzt den Wert 5.", "X"));
    TEXT_GLEICH("str", typNach("X heißt \"5\".", "X"));
}

TEST(Typen, Exponent) {
    TEXT_GLEICH("int", typNach("X ist 1e5.", "X"));
    TEXT_GLEICH("int", typNach("X ist 1,5e3.", "X"));
    TEXT_GLEICH("int", typNach("X ist 1,0e1.", "X"));
    TEXT_GLEICH("double", typNach("X ist 1,0e0.", "X"));
    TEXT_GLEICH("double", typNach("X ist 1e-5.", "X"));
}

TEST(Typen, EinheitenUndWaehrungen) {
    TEXT_GLEICH("double", typNach("X hat 100 km Reichweite.", "X"));
    TEXT_GLEICH("double", typNach("X ist 5 g.", "X"));
    TEXT_GLEICH("double", typNach("X ist 5000€.", "X"));
    TEXT_GLEICH("int", typNach("X ist 20 Jahre alt.", "X"));
}

TEST(Typen, IstWandeltTextInZahl) {
    TEXT_GLEICH("double", typNach("X ist \"1,25\".", "X"));
    TEXT_GLEICH("int", typNach("X ist \"22\".", "X"));
    TEXT_GLEICH("int", typNach("X ist \" 5 \".", "X"));
    TEXT_GLEICH("int", typNach("X ist \"Apfel\".", "X"));
    TEXT_GLEICH("int", typNach("Paul heißt \"Paul\".\nX ist Paul.", "X"));
}

TEST(Typen, HeisstErgibtImmerText) {
    TEXT_GLEICH("str", typNach("Paul heißt 22.", "Paul"));
    TEXT_GLEICH("str", typNach("Emma ist 22.\nPaul heißt Emma.", "Paul"));
    TEXT_GLEICH("str", typNach("Emma ist 22.\nPaul heißt \"<Emma>\".", "Paul"));
    TEXT_GLEICH("str", typNach("Emma ist 22.\nPaul hat den Wert von \"<Emma>\".", "Paul"));
    TEXT_GLEICH("int", typNach("Emma ist 22.\nPaul hat den Wert von Emma.", "Paul"));
    TEXT_GLEICH("str", typNach("Emma ist 22.\nPaul heißt <Emma + 2>.", "Paul"));
}

TEST(Typen, RechnungInZuweisung) {
    TEXT_GLEICH("double", typNach("Emma ist 5.\nPaul hat den Wert von <Emma / 2>.", "Paul"));
    TEXT_GLEICH("int", typNach("Emma ist 5.\nPaul hat den Wert von Emma / 2.", "Paul"));
    TEXT_GLEICH("int", typNach("Emma ist 5.\nPaul ist Emma + 2.", "Paul"));
}

TEST(Typen, TypBleibtNachSpaetererZuweisung) {
    Analyse a("Flurina ist 20.\nFlurina wird nun der Wert \"Apfel\" übergeben.\nFlurina ist 1,5.\nPaul heißt \"a\".\nPaul hat den Wert 5.");
    GUELTIG(a);
    TEXT_GLEICH("int", a.typ("Flurina"));
    TEXT_GLEICH("str", a.typ("Paul"));
}

TEST(Typen, ZahlErhaeltTypAusErsterZuweisung) {
    TEXT_GLEICH("int", typNach("Emma ist eine Zahl.\nEmma ist 5.", "Emma"));
    TEXT_GLEICH("double", typNach("Emma ist eine Zahl.\nEmma ist 5,5.\nEmma ist 6.", "Emma"));
    TEXT_GLEICH("int", typNach("Emma ist eine Zahl.\nEmma ist 5.\nEmma ist 5,5.", "Emma"));
    TEXT_GLEICH("double", typNach("Emma ist eine Zahl.\nEmma ist \"1,25\".", "Emma"));
    TEXT_GLEICH("int", typNach("Emma ist eine Zahl.\nEmma ist \"Anna\".", "Emma"));
    TEXT_GLEICH("double", typNach("Emma ist eine Zahl.", "Emma"));
    TEXT_GLEICH("double", typNach("Lena ist eine Gleitkommazahl.\nLena ist 5.", "Lena"));
}

TEST(Typen, EingabeErhaeltTypAusSpaetererZuweisung) {
    TEXT_GLEICH("double", typNach("X fragt nach einer Zahl.", "X"));
    TEXT_GLEICH("str", typNach("X fragt nach einem Namen.", "X"));
    TEXT_GLEICH("str", typNach("X fragt nach einer Eingabe: \"Was?\".", "X"));
    TEXT_GLEICH("int", typNach("X fragt nach einer Zahl.\nX ist 5.", "X"));
    TEXT_GLEICH("double", typNach("X fragt nach einer Zahl.\nX ist 5,5.", "X"));
    TEXT_GLEICH("str", typNach("X fragt nach einer Zahl.\nX heißt \"Anna\".", "X"));
    TEXT_GLEICH("int", typNach("X ist 5.\nX fragt nach einer Zahl.\nX ist 5,5.", "X"));
}

TEST(Typen, Rechnungen) {
    TEXT_GLEICH("int", typNach("X addiert 2 und 3.", "X"));
    TEXT_GLEICH("double", typNach("X addiert 2 und 3,5.", "X"));
    TEXT_GLEICH("double", typNach("X dividiert 4 durch 2.", "X"));
    TEXT_GLEICH("int", typNach("X addiert \"Anna\" und 3.", "X"));
    TEXT_GLEICH("str", typNach("X addiert \"Anna\" und \"3\".", "X"));
    TEXT_GLEICH("str", typNach("X addiert \"22\" und \"3\".", "X"));
    TEXT_GLEICH("int", typNach("X addiert \" 5 \" und \"3\".", "X"));
    TEXT_GLEICH("int", typNach("X subtrahiert \"Paul\" und \"Anna\".", "X"));
    TEXT_GLEICH("str", typNach("X multipliziert \"Anna\" und 3.", "X"));
    TEXT_GLEICH("str", typNach("X multipliziert 3 und \"Anna\".", "X"));
    TEXT_GLEICH("int", typNach("X multipliziert \"22\" und 3.", "X"));
    TEXT_GLEICH("int", typNach("Y ist 4.\nX ist das Negative von Y.", "X"));
}

TEST(Typen, Zufallszahl) {
    TEXT_GLEICH("int", typNach("Anna sagt eine zufällige Zahl zwischen 5 und 100.", "Anna"));
    TEXT_GLEICH("double", typNach("Anna sagt eine zufällige Zahl zwischen 5,0 und 100,0.", "Anna"));
    TEXT_GLEICH("double", typNach("Anna sagt eine zufällige Zahl zwischen 5 und 100,0.", "Anna"));
}

TEST(Typen, Dateiinhalt) { TEXT_GLEICH("str", typNach("Flurina liest Emma.txt und merkt sich was drinnen steht.", "Flurina")); }

TEST(Typen, Listen) {
    TEXT_GLEICH("list<int>", typNach("Lisa übergibt Flurina eine Liste, auf dieser stehen die Zahlen 1, 2 und 3.", "Flurina"));
    TEXT_GLEICH("list<double>", typNach("Lisa übergibt Flurina eine Liste, auf dieser stehen die Zahlen 1, 2,5 und 3.", "Lisa"));
    TEXT_GLEICH("list<str>", typNach("Lisa übergibt Flurina eine Liste, auf dieser stehen die Zahlen 1, 2,5 und \"a\".", "Lisa"));
    TEXT_GLEICH("list<str>", typNach("\"Äpfel\", \"Bananen\" und \"Trauben\" sind Obst.", "Obst"));
    TEXT_GLEICH("list<int>", typNach("Anna ist 1.\nPaula ist 2.\nAnna und Paula sind Obst.", "Obst"));
}

TEST(Typen, LeereListeErhaeltTypSpaeter) {
    TEXT_GLEICH("list<str>", typNach("Lisa ist eine Liste.", "Lisa"));
    TEXT_GLEICH("list<int>", typNach("Lisa ist eine Liste.\nLisa fügt der Liste 8 hinzu.", "Lisa"));
    TEXT_GLEICH("list<double>", typNach("Lisa ist eine Liste.\nLisa fügt der Liste 8,5 hinzu.\nLisa fügt der Liste 8 hinzu.", "Lisa"));
}

TEST(Typen, Listenelemente) {
    const std::string liste = "Lisa übergibt Flurina eine Liste, auf dieser stehen die Zahlen 1, 2,5 und 3.\n";
    TEXT_GLEICH("double", typNach(liste + "Anna liest aus Flurina die Stelle 2.", "Anna"));
    TEXT_GLEICH("double", typNach(liste + "Anna ist der Wert, der an der Position 2 von der Liste Flurina steht.", "Anna"));
    TEXT_GLEICH("double", typNach(liste + "Anna liest aus Flurina die Zahl 2,5.", "Anna"));
    TEXT_GLEICH("str", typNach("\"a\" und \"b\" sind Obst.\nAnna wählt ein Obst aus.", "Anna"));
    TEXT_GLEICH("str", typNach("\"a\" und \"b\" sind Obst.\nAnna ist der Wert, der an der Position 1 von der Liste Obst steht.", "Anna"));
}

TEST(Typen, Arrays) {
    const std::string b = "Ein Spielbrett besteht aus 3 * 4 Feldern";
    TEXT_GLEICH("array<str>[3][4]", typNach(b + ", wo Buchstaben hineingeschrieben werden können.", "Spielbrett"));
    TEXT_GLEICH("array<double>[3][4]", typNach(b + ", wo Zahlen hineingeschrieben werden können.", "Spielbrett"));
    TEXT_GLEICH("array<int>[3][4]", typNach(b + ", wo Ganzzahlen hineingeschrieben werden können.", "Spielbrett"));
    TEXT_GLEICH("array<str>[3][4]", typNach(b + ", wo Text hineingeschrieben werden können.", "Spielbrett"));
    TEXT_GLEICH("array<int>[5]", typNach("Ein Regal besteht aus 5 Feldern, wo Ganzzahlen hineingeschrieben werden können.", "Regal"));
}

TEST(Typen, ArrayErhaeltElementtypSpaeter) {
    const std::string r = "Ein Regal besteht aus 5 Feldern.\n";
    TEXT_GLEICH("array<int>[5]", typNach(r + "Im ersten Feld vom Regal wird 2 hineingeschrieben.", "Regal"));
    TEXT_GLEICH("array<str>[5]", typNach(r + "Im ersten Feld vom Regal wird \"a\" hineingeschrieben.", "Regal"));
    TEXT_GLEICH("array<int>[5]", typNach(r + "Das erste Feld vom Regal ist \"Text\".", "Regal"));
    TEXT_GLEICH("array<double>[5]", typNach(r + "Das erste Feld vom Regal ist \"1,25\".", "Regal"));
    TEXT_GLEICH("array<str>[5]", typNach(r + "Das erste Feld vom Regal heißt \"Anna\".\nDas zweite Feld vom Regal ist 5.", "Regal"));
}

TEST(Typen, Arrayfeldlesen) {
    TEXT_GLEICH("str", typNach("Ein Spielbrett besteht aus 3 * 3 Feldern, wo Text hineingeschrieben werden können.\n"
                               "Anna ist der Wert, der im ersten Feld in der zweiten Zeile vom Spielbrett steht.",
                               "Anna"));
}

TEST(Typen, StrukturMitFeldtypen) {
    Analyse a("Eine Person besteht aus einen Namen, hat ein Alter, einen Wohnort und einen Kontostand.\n"
              "Paul ist eine Person, besitzt den Wohnort \"Salzburg\", sein Alter ist 25 und hat einen Kontostand von 5000€.\n"
              "Paul hat seinen Namen in \"Chistian\" geändert.\n"
              "Anna ist der Wert, der im Feld Alter der Struktur Paul steht.");
    GUELTIG(a);
    VERLANGE(a.modell->strukturen.size() == 1);
    const auto& s = *a.modell->strukturen[0];
    TEXT_GLEICH("Person", s.name);
    VERLANGE(s.felder.size() == 4);
    std::string felder;
    for (const auto& f : s.felder) felder += f.name + ":" + semantik::typname(semantik::einzelwert(f.art)) + " ";
    TEXT_GLEICH("Namen:str Alter:int Wohnort:str Kontostand:double ", felder);
    TEXT_GLEICH("Person", a.typ("Paul"));
    PRUEFE(a.variable("Paul") != nullptr && a.variable("Paul")->typ.struktur == &s);
    TEXT_GLEICH("int", a.typ("Anna"));
}

TEST(Typen, FeldOhneZuweisungIstText) {
    Analyse a("Eine Person besteht aus einem Alter und einem Wohnort.\nPaul ist eine Person, sein Alter ist 25.");
    GUELTIG(a);
    VERLANGE(a.modell->strukturen.size() == 1 && a.modell->strukturen[0]->felder.size() == 2);
    PRUEFE(a.modell->strukturen[0]->felder[0].art == Wertart::GANZZAHL);
    PRUEFE(a.modell->strukturen[0]->felder[1].art == Wertart::TEXT);
    TEXT_GLEICH("2", a.zeilen(WARNUNG_FELD_NICHT_INITIALISIERT));
}

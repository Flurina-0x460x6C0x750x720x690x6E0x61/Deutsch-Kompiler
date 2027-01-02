/** @file SemantikModuleTest.cpp @brief Programme aus mehreren Dateien und die Textausgabe des Modells (REQ-MOD-05 bis REQ-MOD-10, REQ-SYN-08). */
#include "SemantikHilfe.hpp"
#include "TestRahmen.hpp"

using namespace semantiktest;

namespace {
const std::string PRODUKT = "Flurina merkt sich folgende Schritte: 'Flurina nimmt zwei Zahlen, wobei die erste Zahl \"Emma\" und die zweite "
                            "Zahl \"Gelgia\" heißen.\nFlurina multipliziert diese zwei Zahlen.\nFlurina gibt das Produkt zurück.'.\n";
const std::string EIN = "Das Modul Multiplikation wird eingebunden.\n";
const std::string AUFRUF = "Emma übergibt Multiplikation.Flurina die Zahlen 2 und 3 und merkt sich die Zahl, welches Multiplikation.Flurina zurückgibt.";

/** @brief Stellt Hauptprogramm und Bibliothek "Multiplikation" zusammen. @param haupt Anweisungen ohne Endpunkt. @param bibliothek Bibliothek. @return Dateien. */
std::vector<Datei> mitBibliothek(const std::string& haupt, const std::string& bibliothek) {
    return {{"Haupt.deu", mitEnde(haupt)}, {"Multiplikation.deu", bibliothek}};
}
} // namespace

TEST(Module, QualifizierterAufruf) {
    const std::string paul = "Paul übergibt Flurina die Zahlen 2 und 3 und merkt sich die Zahl, welches Flurina zurückgibt.";
    Analyse a(mitBibliothek(EIN + AUFRUF, PRODUKT + mitEnde(paul)));
    OHNE_MELDUNG(a);
    GUELTIG(a);
    std::string typen;
    for (auto id : a.modell->globale) {
        if (a.modell->variablen[id].name == "Emma") typen += semantik::typname(a.modell->variablen[id].typ);
    }
    TEXT_GLEICH("double", typen);
    TEXT_GLEICH("(Emma:double, Gelgia:double) -> double", a.signatur("Multiplikation.Flurina", 2));
    PRUEFE_GLEICH(1, a.ausdruecke(MAusdruckArt::AUFRUF));
}

TEST(Module, GleicherNameImHauptprogramm) {
    const std::string eigene = "Flurina merkt sich: 'Flurina nimmt zwei Zahlen.\nA sagt ihren Wert.\n'.\n";
    Analyse a(mitBibliothek(EIN + eigene + AUFRUF + "\nFlurina werden die Zahlen 2 und 3 gegeben.", PRODUKT));
    GUELTIG(a);
    PRUEFE_GLEICH(2, a.modell->funktionen.size());
    PRUEFE_GLEICH(2, a.ausdruecke(MAusdruckArt::AUFRUF));
}

TEST(Module, UnqualifizierterNameIstUnbekannt) {
    Analyse a(mitBibliothek(EIN + "Flurina werden die Zahlen 2 und 3 gegeben.", PRODUKT));
    TEXT_GLEICH("2", a.zeilen(FEHLER_UNBEKANNTE_FUNKTION));
}

TEST(Module, NichtEingebundeneBibliothek) {
    Analyse a({{"Haupt.deu", mitEnde("Das Modul Brücke wird eingebunden.\n" + AUFRUF)}, {"Brücke.deu", EIN}, {"Multiplikation.deu", PRODUKT}});
    TEXT_GLEICH("2", a.zeilen(FEHLER_BIBLIOTHEK_NICHT_EINGEBUNDEN));
}

TEST(Module, ZugriffUeberZweiBibliotheken) {
    Analyse a({{"Haupt.deu", mitEnde("Das Modul Brücke wird eingebunden.\nBrücke.Multiplikation.Flurina werden die Zahlen 2 und 3 gegeben.")},
               {"Brücke.deu", EIN},
               {"Multiplikation.deu", PRODUKT}});
    TEXT_GLEICH("2", a.zeilen(FEHLER_AUFRUF_UEBER_ZYKLUS));
    PRUEFE_ENTHAELT(a.texte(FEHLER_AUFRUF_UEBER_ZYKLUS), "kann nicht über einen Zyklus aufgerufen werden.");
}

TEST(Module, ZyklusIstErlaubt) {
    Analyse a({{"Haupt.deu", mitEnde(EIN + "Multiplikation.Flurina werden die Zahlen 2 und 3 gegeben.")},
               {"Multiplikation.deu", "Das Modul Helfer wird eingebunden.\n" + PRODUKT},
               {"Helfer.deu", EIN + "Rad merkt sich: ''.\n"}});
    OHNE_MELDUNG(a);
    GUELTIG(a);
}

TEST(Module, FehlerInDerBibliothekNenntDieDatei) {
    Analyse a(mitBibliothek(EIN, "Rad merkt sich: 'Paul sagt: \"<Bert>\".\n'.\n"));
    VERLANGE(a.sammler.anzahl(FEHLER_NICHT_EXISTIERENDE_VARIABLE) == 1);
    PRUEFE_ENTHAELT(a.texte(FEHLER_NICHT_EXISTIERENDE_VARIABLE), "[FEHLER]: Multiplikation.deu:1:");
}

TEST(Module, VariableDerBibliothek) {
    Analyse a(mitBibliothek(EIN + "Multiplikation.Anna sagt ihren Wert.\nMultiplikation.Anna ist 7.\nAnna heißt \"eigene\".", "Anna ist 5.\n"));
    GUELTIG(a);
    PRUEFE_GLEICH(2, a.modell->globale.size());
    std::string typen;
    for (auto id : a.modell->globale) typen += semantik::typname(a.modell->variablen[id].typ) + " ";
    PRUEFE(typen == "int str " || typen == "str int ");
    Analyse b(mitBibliothek(EIN + "Anna sagt ihren Wert.", "Anna ist 5.\n"));
    TEXT_GLEICH("2", b.fehlerzeilen());
}

TEST(Module, StrukturDerBibliothek) {
    Analyse a(mitBibliothek(EIN + "Paul ist eine Multiplikation.Person, sein Alter ist 25 und besitzt den Wohnort \"Wien\".",
                            "Eine Person besteht aus einem Alter und einem Wohnort.\n"));
    GUELTIG(a);
    VERLANGE(a.modell->strukturen.size() == 1);
    PRUEFE_GLEICH(1, a.modell->strukturen[0]->datei);
    for (const auto& f : a.modell->strukturen[0]->felder) PRUEFE(f.art == Wertart::TEXT);
}

TEST(Module, NachDemMarkerNichtExportiert) {
    Analyse a(mitBibliothek(EIN + "Multiplikation.Rad wird ausgeführt.\nMultiplikation.Haus wird ausgeführt.",
                            "Rad merkt sich: ''.\nDieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.\nHaus merkt sich: ''.\n"));
    TEXT_GLEICH("3", a.zeilen(FEHLER_UNBEKANNTE_FUNKTION));
}

TEST(Module, MarkerImHauptprogramm) {
    Analyse a("Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.\nFlurina ist 22.\nFlurina sagt ihren Wert.");
    OHNE_MELDUNG(a);
    GUELTIG(a);
    PRUEFE_GLEICH(1, a.anweisungen(MAnweisungArt::AUSGEBEN));
}

TEST(Module, DateinameGleichQualifiziertemNamen) {
    const std::string bib = PRODUKT + "Anna ist 5.\nEine Person besteht aus einem Alter und einem Wohnort.\n";
    Analyse a(mitBibliothek(EIN + "Multiplikation.Flurina notiert sich: \"a\".\n./Multiplikation.Person notiert sich: \"a\".\n"
                                  "Multiplikation.Anna notiert sich: \"a\".\nMultiplikation.txt notiert sich: \"a\".",
                            bib));
    TEXT_GLEICH("2", a.zeilen(FEHLER_DATEINAME_GLEICH_FUNKTION));
    TEXT_GLEICH("3", a.zeilen(FEHLER_DATEINAME_GLEICH_STRUKTUR));
    TEXT_GLEICH("4", a.zeilen(FEHLER_NAMENSKONFLIKT_DATEINAME_VARIABLE));
    TEXT_GLEICH("2,3,4", a.fehlerzeilen());
}

TEST(Module, FunktionNichtVomParameterUnterscheidbar) {
    Analyse a({{"Haupt.deu", mitEnde("Das Modul Zug wird eingebunden.\nZug merkt sich: 'Zug nimmt eine Zahl, wobei diese \"Hallo\" heißt.\n'.")},
               {"Zug.deu", "Anmerkung: erste Zeile\nHallo merkt sich: ''.\n"}});
    TEXT_GLEICH("2", a.zeilen(FEHLER_FUNKTION_NICHT_VON_PARAMETER_UNTERSCHEIDBAR));
    PRUEFE_ENTHAELT(a.texte(FEHLER_FUNKTION_NICHT_VON_PARAMETER_UNTERSCHEIDBAR),
                    "Die Funktion 'Hallo' in der Bibliothek 'Zug' in der Zeile 2 kann nicht vom Parameter 'Hallo' von der Funktion 'Zug'");
}

TEST(Modelltext, StabilUndUnterscheidbar) {
    const std::string programm = PRODUKT + "Paul übergibt Flurina die Zahlen 2 und 3 und merkt sich die Zahl, welches Flurina zurückgibt.";
    Analyse a(programm);
    Analyse b(programm);
    const std::string t = semantik::alsText(*a.modell);
    PRUEFE(!t.empty());
    TEXT_GLEICH(t, semantik::alsText(*a.modell));
    TEXT_GLEICH(t, semantik::alsText(*b.modell));
    Analyse c(programm + "\nPaul sagt seinen Wert.");
    PRUEFE(t != semantik::alsText(*c.modell));
    PRUEFE(semantik::alsText(*Analyse("X ist 1.").modell) != semantik::alsText(*Analyse("X ist 2.").modell));
}

TEST(Modelltext, LeeresModell) {
    TEXT_GLEICH(semantik::alsText(*Analyse("").modell), semantik::alsText(*Analyse("Anmerkung: nichts").modell));
}

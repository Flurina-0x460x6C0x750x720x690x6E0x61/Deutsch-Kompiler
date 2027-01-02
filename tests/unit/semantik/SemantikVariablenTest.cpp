/** @file SemantikVariablenTest.cpp @brief Variablen, Gültigkeitsbereiche und leere Programme (REQ-SYN-01, REQ-SYN-08, REQ-SYN-09). */
#include "SemantikHilfe.hpp"
#include "TestRahmen.hpp"

using namespace semantiktest;

TEST(Variablen, NurEndpunkt) {
    Analyse a("");
    OHNE_MELDUNG(a);
    GUELTIG(a);
    PRUEFE_GLEICH(0, a.modell->variablen.size());
    PRUEFE_GLEICH(0, a.modell->globale.size());
    PRUEFE_GLEICH(0, a.modell->funktionen.size());
    PRUEFE(a.modell->hauptprogramm.parameter.empty());
    PRUEFE(a.modell->hauptprogramm.rueckgabe.art == TypArt::KEIN);
    PRUEFE(!a.modell->brauchtWerteArrays);
}

TEST(Variablen, LeereDateiHatKeinenEndpunkt) {
    for (const char* text : {"", "  \n\n", "Anmerkung: nur Text\n"}) {
        Analyse a(std::vector<Datei>{{"Leer.deu", text}});
        PRUEFE(a.modell != nullptr);
        TEXT_GLEICH("ohne", a.zeilen(FEHLER_KEIN_FESTER_ENDPUNKT));
        PRUEFE_GLEICH(1, a.sammler.alle().size());
    }
}

TEST(Variablen, ModellAuchBeiFehlernVorhanden) {
    Analyse a("Unsinn blubbert.\nX sagt seinen Wert.");
    PRUEFE(a.sammler.hatFehler());
    PRUEFE(a.modell != nullptr);
}

TEST(Variablen, OhneModule) {
    quelle::Quellverwaltung quellen;
    diagnose::DiagnoseSammler sammler(quellen);
    const module::Modulgraph leer;
    PRUEFE(semantik::analysiere(leer, quellen, sammler) != nullptr);
}

TEST(Variablen, TopLevelIstGlobal) {
    Analyse a("Flurina heißt \"Flurina\".\nFlurina gibt ihren Namen aus.");
    OHNE_MELDUNG(a);
    GUELTIG(a);
    VERLANGE(a.variable("Flurina") != nullptr);
    PRUEFE(a.variable("Flurina")->istGlobal);
    PRUEFE(!a.variable("Flurina")->istReferenz);
    TEXT_GLEICH("str", a.typ("Flurina"));
    PRUEFE_GLEICH(1, a.anweisungen(MAnweisungArt::AUSGEBEN));
}

TEST(Variablen, TextHinterEndpunktWirdIgnoriert) {
    Analyse a(std::vector<Datei>{{"T.deu", "Anna ist 5.\nDas Programm endet hier.\nPaula ist 3.\nX sagt seinen Wert.\n"}});
    OHNE_MELDUNG(a);
    PRUEFE(a.variable("Anna") != nullptr);
    PRUEFE_GLEICH(0, a.anzahlVariablen("Paula"));
}

TEST(Variablen, ArtikelGehoertNichtZumNamen) {
    Analyse a("Das Auto ist 5.\nAuto wird um 1 erhöht.");
    GUELTIG(a);
    PRUEFE_GLEICH(1, a.anzahlVariablen("Auto"));
    TEXT_GLEICH("int", a.typ("Auto"));
}

TEST(Variablen, LesenEinerUnbekanntenVariableIstFehler) {
    Analyse a("Anna ist 5.\nX sagt seinen Wert.");
    TEXT_GLEICH("2", a.fehlerzeilen());
}

TEST(Variablen, UnbekannterNameImPlatzhalter) {
    Analyse a("Anna ist 5.\nAnna sagt: \"Hallo <Bert>\".\nAnna sagt: \"<Anna + Carl>\".");
    TEXT_GLEICH("2,3", a.zeilen(FEHLER_NICHT_EXISTIERENDE_VARIABLE));
}

TEST(Variablen, ZuweisungVonUnbekannterVariableIstFehler) {
    Analyse a("Anna hat den Wert von Bert.");
    TEXT_GLEICH("1", a.fehlerzeilen());
}

TEST(Variablen, VerwendungVorErsterZuweisungIstFehler) {
    Analyse a("Anna sagt ihren Wert.\nAnna ist 5.");
    TEXT_GLEICH("1", a.fehlerzeilen());
}

TEST(Variablen, DeklarationOhneWert) {
    Analyse a("Anna ist ein Text.\nMax heißt Anna + \"3\".\nAnna hat den Wert \"52\".");
    GUELTIG(a);
    TEXT_GLEICH("2", a.zeilen(WARNUNG_VARIABLE_HAT_NOCH_KEINEN_WERT));
    PRUEFE_ENTHAELT(a.texte(WARNUNG_VARIABLE_HAT_NOCH_KEINEN_WERT), "Die Variable Anna hat hier noch keinen Wert.");
    TEXT_GLEICH("str", a.typ("Anna"));
    TEXT_GLEICH("str", a.typ("Max"));
}

TEST(Variablen, VariableImBlockEndetMitDemBlock) {
    Analyse a("Anna fragt nach einer Zahl.\nWenn Anna 5 ist, \"Paula ist 3. Paula sagt ihren Wert.\".\nPaula sagt ihren Wert.");
    TEXT_GLEICH("3", a.fehlerzeilen());
}

TEST(Variablen, ZuweisungImBlockAendertAeussereVariable) {
    Analyse a("Anna ist 5.\nBert fragt nach einer Zahl.\nWenn Bert 5 ist, \"Anna ist 6.\".\nAnna sagt ihren Wert.");
    GUELTIG(a);
    PRUEFE_GLEICH(1, a.anzahlVariablen("Anna"));
}

TEST(Variablen, DeklarationImBlockDefiniertTopLevelErneut) {
    Analyse a("Anna ist 5.\nBert fragt nach einer Zahl.\nWenn Bert 5 ist, \"Anna ist eine Zahl.\".");
    TEXT_GLEICH("3", a.zeilen(FEHLER_TOP_LEVEL_VARIABLE_ERNEUT_DEFINIERT));
}

TEST(Variablen, DoWhileBedingungSiehtVariableDesKoerpers) {
    Analyse a("\"Paula fragt nach einer Zahl.\", solange Paula kleiner 10 ist.");
    GUELTIG(a);
}

TEST(Variablen, WhileBedingungSiehtVariableDesKoerpersNicht) {
    Analyse a("Solange Paula kleiner 10 ist, \"Paula fragt nach einer Zahl.\".");
    TEXT_GLEICH("1", a.fehlerzeilen());
}

TEST(Variablen, GenitivNamenspaar) {
    Analyse a("Paul ist 1.\nPauls ist 2.");
    TEXT_GLEICH("2", a.zeilen(FEHLER_GENITIV_NAME_MIT_S_ANGELEGT));
    Analyse b("Hans ist 1.\nHan ist 2.");
    TEXT_GLEICH("2", b.zeilen(FEHLER_GENITIV_NAME_OHNE_S_ANGELEGT));
    PRUEFE_ENTHAELT(b.texte(FEHLER_GENITIV_NAME_OHNE_S_ANGELEGT), "die Variable 'Han' anzulegen");
    Analyse c("Pauls ist 2.\nPauls sagt seinen Wert.");
    OHNE_MELDUNG(c);
}

TEST(Variablen, PluralSubjekt) {
    Analyse a("Anna und Paula sind 5.\nDie zwei sind 6.\nAnna und Paula sagen ihren Wert.");
    GUELTIG(a);
    TEXT_GLEICH("int", a.typ("Anna"));
    TEXT_GLEICH("int", a.typ("Paula"));
    PRUEFE_GLEICH(1, a.anweisungen(MAnweisungArt::AUSGEBEN));
    Analyse b("Anna ist 5.\nBeide sind 6.");
    TEXT_GLEICH("2", b.zeilen(FEHLER_PLURAL_SUBJEKT_KEINE_ZWEI_VARIABLEN));
    PRUEFE_ENTHAELT(b.texte(FEHLER_PLURAL_SUBJEKT_KEINE_ZWEI_VARIABLEN), "'beide'");
}

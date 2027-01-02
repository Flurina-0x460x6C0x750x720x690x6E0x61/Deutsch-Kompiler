/** @file SemantikReferenzenTest.cpp @brief Referenzen, tiefe Kopien und Listen (REQ-SYN-03, REQ-SYN-13). */
#include "SemantikHilfe.hpp"
#include "TestRahmen.hpp"

using namespace semantiktest;

namespace {
const std::string LISTE = "Lisa übergibt Flurina eine Liste, auf dieser stehen die Zahlen 1, 2 und 3.\n";
} // namespace

TEST(Referenzen, ZeigtErzeugtReferenz) {
    Analyse a(LISTE + "Flurina zeigt Emma diese Liste.");
    OHNE_MELDUNG(a);
    GUELTIG(a);
    PRUEFE_GLEICH(1, a.anweisungen(MAnweisungArt::REFERENZ));
    TEXT_GLEICH("list<int>", a.typ("Emma"));
    besuche(a.modell->hauptprogramm.koerper, [&](const MAnweisung& x) {
        if (x.art != MAnweisungArt::REFERENZ) return;
        TEXT_GLEICH("Emma", a.modell->variablen[x.variable].name);
        TEXT_GLEICH("Flurina", a.modell->variablen[x.wert->variable].name);
    });
}

TEST(Referenzen, KopierenErzeugtKeineReferenz) {
    for (const char* verb : {"übergibt", "kopiert"}) {
        Analyse a(LISTE + "Flurina " + verb + " Emma ihre Liste.");
        OHNE_MELDUNG(a);
        GUELTIG(a);
        PRUEFE_GLEICH(0, a.anweisungen(MAnweisungArt::REFERENZ));
        PRUEFE_GLEICH(0, a.anweisungen(MAnweisungArt::LISTE_LEEREN));
        TEXT_GLEICH("list<int>", a.typ("Emma"));
    }
}

TEST(Referenzen, SchenktLeertDieQuelle) {
    Analyse a(LISTE + "Flurina schenkt Emma ihre Liste.\nAnna liest aus Emma die Stelle 3.\nPaula liest aus Flurina die Stelle 1.");
    TEXT_GLEICH("4", a.zeilen(FEHLER_LISTENINDEX_AUSSERHALB));
    TEXT_GLEICH("4", a.fehlerzeilen());
    Analyse b("Lisa schenkt Flurina eine Liste, auf dieser stehen die Zahlen 1, 2 und 3.\nAnna liest aus Lisa die Stelle 3.");
    GUELTIG(b);
}

TEST(Referenzen, AenderungUeberReferenzWirktAufBeide) {
    Analyse a(LISTE + "Flurina zeigt Emma diese Liste.\nEmma löscht den letzten Wert der Liste.\nAnna liest aus Flurina die Stelle 3.");
    TEXT_GLEICH("4", a.zeilen(FEHLER_LISTENINDEX_AUSSERHALB));
    Analyse b(LISTE + "Flurina kopiert Emma ihre Liste.\nEmma löscht den letzten Wert der Liste.\nAnna liest aus Flurina die Stelle 3.");
    GUELTIG(b);
}

TEST(Referenzen, KeineListeAlsQuelleOderZiel) {
    Analyse a("Emma ist 4.\n" + LISTE + "Emma übergibt Flurina ihre Liste.\nEmma übergibt Bert ihre Liste.");
    GUELTIG(a);
    TEXT_GLEICH("3,4", a.zeilen(WARNUNG_KEINE_LISTE_ALS_LISTE_UEBERGEBEN));
    TEXT_GLEICH("list<int>", a.typ("Bert"));
    Analyse b("Emma ist 4.\n" + LISTE + "Flurina übergibt Emma ihre Liste.");
    TEXT_GLEICH("3", b.zeilen(FEHLER_KEINE_LISTE_ALS_LISTE_UEBERGEBEN));
}

TEST(Referenzen, GemischteListe) {
    Analyse a("Lisa übergibt Flurina eine Liste, auf dieser stehen die Zahlen 1, 2, 3, 55, 55,8 und 4.\nFlurina zeigt Emma diese Liste.\n"
              "Emma löscht die letzte Zahl der Liste.\nFlurina fügt der Liste 8 hinzu.\nFlurina nimmt aus sich die Zahl 55 heraus.");
    GUELTIG(a);
    TEXT_GLEICH("list<double>", a.typ("Lisa"));
    TEXT_GLEICH("list<double>", a.typ("Flurina"));
    TEXT_GLEICH("list<double>", a.typ("Emma"));
    PRUEFE_ENTHAELT(a.zeilen(WARNUNG_LISTE_GEMISCHT), "1");
    TEXT_GLEICH("4", a.zeilen(WARNUNG_LISTENWERT_UMGEWANDELT));
    PRUEFE_GLEICH(1, a.anweisungen(MAnweisungArt::LISTE_ENTFERNE_LETZTES));
    PRUEFE_GLEICH(1, a.anweisungen(MAnweisungArt::LISTE_ANHAENGEN));
    PRUEFE_GLEICH(1, a.anweisungen(MAnweisungArt::LISTE_ENTFERNE_WERT));
}

TEST(Referenzen, SucheMitUmwandlung) {
    Analyse a("\"22\" und \"b\" sind Obst.\nAnna liest aus Obst die Zahl 22.");
    GUELTIG(a);
    TEXT_GLEICH("2", a.zeilen(WARNUNG_ZAHL_BEI_SUCHE_IN_TEXT));
    TEXT_GLEICH("str", a.typ("Anna"));
    Analyse b("\"22\" und \"b\" sind Obst.\nPaul fragt nach einem Namen.\nDie Position 2 von der Liste Obst heißt Paul.\n"
              "Die Position 1 von der Liste Obst heißt Paul.\nAnna liest aus Obst die Zahl 22.");
    GUELTIG(b); // Inhalt steht erst zur Laufzeit fest, deshalb muss gesucht werden.
    PRUEFE_GLEICH(1, b.ausdruecke(MAusdruckArt::LISTENSUCHE));
}

TEST(Referenzen, GanzeWerteErhoehen) {
    Analyse a(LISTE + "Flurina wird um 5 erhöht.\nFlurina verliert den Wert 2.\n"
                      "Ein Regal besteht aus 5 Feldern, wo Ganzzahlen hineingeschrieben werden können.\n"
                      "Das Regal wird um 5 erhöht.\nDas Regal verliert den Wert 2.\nDie Position 2 von der Liste Flurina wird um 5 erhöht.");
    TEXT_GLEICH("2", a.zeilen(FEHLER_GANZE_LISTE_ERHOEHT));
    TEXT_GLEICH("3", a.zeilen(FEHLER_GANZE_LISTE_VERMINDERT));
    TEXT_GLEICH("5", a.zeilen(FEHLER_GANZES_ARRAY_ERHOEHT));
    TEXT_GLEICH("6", a.zeilen(FEHLER_GANZES_ARRAY_VERMINDERT));
    PRUEFE_GLEICH(4, a.sammler.alle().size());
}

/**
 * @file DiagnoseSammlerTest.cpp
 * @brief Tests zu DiagnoseSammler.hpp (NFR-02, NFR-03, NFR-04).
 */
#include <sstream>
#include <string>

#include "TestRahmen.hpp"
#include "deutsch/diagnose/DiagnoseSammler.hpp"

using namespace deutsch::diagnose;
using deutsch::quelle::Quellposition;
using deutsch::quelle::Quellverwaltung;

namespace {

/** @brief Sammler mit den Dateien 0 (Haupt.deu) und 1 (Bib.deu). */
struct Umgebung {
    Quellverwaltung quellen;                  ///< Verwaltung der Dateien.
    DiagnoseSammler sammler{quellen};         ///< Zu prüfender Sammler.
    /** @brief Nimmt die beiden Dateien auf. */
    Umgebung() {
        quellen.fuegeHinzu("ordner/Haupt.deu", "");
        quellen.fuegeHinzu("/weg/Bib.deu", "");
    }
};

/** @brief Beide Ausgaben eines Sammlers. */
struct Ausgabe {
    std::string standard;   ///< Hinweise.
    std::string fehler;     ///< Fehler und Warnungen.
};

/** @brief Gibt einen Sammler in Zeichenketten aus. @param sammler Sammler. @return Beide Ausgaben. */
Ausgabe gibAus(const DiagnoseSammler& sammler) {
    std::ostringstream standard;
    std::ostringstream fehler;
    sammler.gibAus(standard, fehler);
    return {standard.str(), fehler.str()};
}

} // namespace

TEST(Sammler, LeerNachDemAnlegen) {
    const Umgebung u;
    PRUEFE(u.sammler.alle().empty());
    PRUEFE(!u.sammler.hatFehler());
    PRUEFE_GLEICH(0, u.sammler.exitCode());
    PRUEFE_GLEICH(0u, u.sammler.anzahl(FEHLER_TABULATOR));
    const Ausgabe aus = gibAus(u.sammler);
    PRUEFE_GLEICH("", aus.standard);
    PRUEFE_GLEICH("", aus.fehler);
}

TEST(Melde, FuelltStelleUndArgumente) {
    Umgebung u;
    u.sammler.melde(FEHLER_UNBEKANNTER_BEZEICHNER, {1, 12, 34}, {{"Name", "Größe"}});
    VERLANGE(u.sammler.alle().size() == 1);
    const Diagnose& ist = u.sammler.alle().front();
    PRUEFE_GLEICH("[FEHLER]: Bib.deu:12:34: Unbekannter Bezeichner 'Größe'; weder Feld noch Variable mit diesem Namen gefunden.",
                  ist.text);
    PRUEFE_GLEICH(Schwere::FEHLER, ist.schwere);
    PRUEFE_GLEICH(FEHLERCODE_UNBEKANNTER_BEZEICHNER, ist.fehlercode);
    PRUEFE(ist.vorlage == FEHLER_UNBEKANNTER_BEZEICHNER);
    PRUEFE(ist.stelle == Quellposition{1, 12, 34});
}

TEST(Melde, WarnungUndHinweisHabenKeinenFehlercode) {
    Umgebung u;
    u.sammler.melde(WARNUNG_ENDLOSSCHLEIFE, {0, 2, 1});
    u.sammler.melde(HINWEIS_BIBLIOTHEK_LEER, {1, 1, 1}, {{"Bibliothekname", "Bib"}});
    VERLANGE(u.sammler.alle().size() == 2);
    PRUEFE_GLEICH(Schwere::WARNUNG, u.sammler.alle()[0].schwere);
    PRUEFE_GLEICH(0, u.sammler.alle()[0].fehlercode);
    PRUEFE_GLEICH("[WARNUNG]: Haupt.deu:2:1: Die Schleife endet nie.", u.sammler.alle()[0].text);
    PRUEFE_GLEICH(Schwere::HINWEIS, u.sammler.alle()[1].schwere);
    PRUEFE_GLEICH(0, u.sammler.alle()[1].fehlercode);
    PRUEFE_GLEICH("[HINWEIS]: Bib.deu:1:1: Die Bibliothek 'Bib' ist leer.", u.sammler.alle()[1].text);
}

TEST(Melde, EingesetzteWerteBleibenWoertlich) {
    Umgebung u;
    u.sammler.melde(FEHLER_UNBEKANNTE_FUNKTION, {0, 3, 4}, {{"Name", "<Zeile><Datei><Name>"}});
    VERLANGE(u.sammler.alle().size() == 1);
    PRUEFE_GLEICH("[FEHLER]: Haupt.deu:3:4: Die Funktion '<Zeile><Datei><Name>' existiert nicht.",
                  u.sammler.alle().front().text);
}

TEST(Melde, GleicherTextNurEinmal) {
    Umgebung u;
    u.sammler.melde(FEHLER_TABULATOR, {0, 1, 1});
    u.sammler.melde(FEHLER_TABULATOR, {0, 1, 1});
    PRUEFE_GLEICH(1u, u.sammler.alle().size());
    PRUEFE_GLEICH(1u, u.sammler.anzahl(FEHLER_TABULATOR));
}

TEST(Melde, UnterschiedlicherTextMehrfach) {
    Umgebung u;
    u.sammler.melde(FEHLER_TABULATOR, {0, 1, 1});
    u.sammler.melde(FEHLER_TABULATOR, {0, 1, 2});
    u.sammler.melde(FEHLER_TABULATOR, {0, 2, 1});
    u.sammler.melde(FEHLER_TABULATOR, {1, 1, 1});
    u.sammler.melde(FEHLER_ZU_VIELE_LEERZEICHEN, {0, 1, 1});
    PRUEFE_GLEICH(5u, u.sammler.alle().size());
    PRUEFE_GLEICH(4u, u.sammler.anzahl(FEHLER_TABULATOR));
    PRUEFE_GLEICH(1u, u.sammler.anzahl(FEHLER_ZU_VIELE_LEERZEICHEN));
    PRUEFE_GLEICH(0u, u.sammler.anzahl(FEHLER_SYNTAX));
}

TEST(MeldeOhneStelle, HatKeineStelle) {
    Umgebung u;
    u.sammler.meldeOhneStelle(FEHLER_DATEI_FEHLT, {{"Datei", "Weg.deu"}});
    u.sammler.meldeOhneStelle(FEHLER_MASTERTABELLEN_BEIDE_LEER);
    VERLANGE(u.sammler.alle().size() == 2);
    const Diagnose& ist = u.sammler.alle().front();
    PRUEFE_GLEICH("[FEHLER]: Weg.deu: Die Datei fehlt.", ist.text);
    PRUEFE(!ist.stelle.has_value());
    PRUEFE_GLEICH(FEHLERCODE_DATEI_FEHLT, ist.fehlercode);
    PRUEFE(ist.vorlage == FEHLER_DATEI_FEHLT);
    PRUEFE_GLEICH("[FEHLER]: Die Dateien für die Zufallszahlen sind leer.", u.sammler.alle()[1].text);
}

TEST(Erzeuge, NimmtNichtAuf) {
    const Umgebung u;
    const Diagnose ist = u.sammler.erzeuge(FEHLER_KEINE_LISTE, {0, 7, 8}, {{"Name", "Anna"}});
    PRUEFE_GLEICH("[FEHLER]: Haupt.deu:7:8: Die Variable 'Anna' ist keine Liste.", ist.text);
    PRUEFE_GLEICH(Schwere::FEHLER, ist.schwere);
    PRUEFE_GLEICH(FEHLERCODE_KEINE_LISTE, ist.fehlercode);
    PRUEFE(ist.vorlage == FEHLER_KEINE_LISTE);
    PRUEFE(ist.stelle == Quellposition{0, 7, 8});
    PRUEFE(u.sammler.alle().empty());
    PRUEFE(!u.sammler.hatFehler());
}

TEST(NimmAuf, IgnoriertVorhandenenText) {
    Umgebung u;
    const Diagnose meldung = u.sammler.erzeuge(FEHLER_TABULATOR, {0, 1, 1});
    u.sammler.nimmAuf(meldung);
    u.sammler.nimmAuf(meldung);
    u.sammler.melde(FEHLER_TABULATOR, {0, 1, 1});
    PRUEFE_GLEICH(1u, u.sammler.alle().size());
    PRUEFE(u.sammler.hatFehler());
    u.sammler.nimmAuf(u.sammler.erzeuge(FEHLER_TABULATOR, {0, 1, 2}));
    PRUEFE_GLEICH(2u, u.sammler.anzahl(FEHLER_TABULATOR));
}

TEST(HatFehler, NurBeiFehlern) {
    Umgebung u;
    u.sammler.melde(WARNUNG_ENDLOSSCHLEIFE, {0, 1, 1});
    PRUEFE(!u.sammler.hatFehler());
    u.sammler.melde(HINWEIS_BIBLIOTHEK_LEER, {1, 1, 1}, {{"Bibliothekname", "Bib"}});
    PRUEFE(!u.sammler.hatFehler());
    u.sammler.melde(FEHLER_TABULATOR, {0, 1, 1});
    PRUEFE(u.sammler.hatFehler());
}

TEST(Alle, ReihenfolgeDerAufnahme) {
    Umgebung u;
    u.sammler.melde(FEHLER_TABULATOR, {1, 9, 9});
    u.sammler.meldeOhneStelle(FEHLER_DATEI_FEHLT, {{"Datei", "Weg.deu"}});
    u.sammler.melde(FEHLER_TABULATOR, {0, 1, 1});
    VERLANGE(u.sammler.alle().size() == 3);
    PRUEFE(u.sammler.alle()[0].stelle == Quellposition{1, 9, 9});
    PRUEFE(!u.sammler.alle()[1].stelle.has_value());
    PRUEFE(u.sammler.alle()[2].stelle == Quellposition{0, 1, 1});
}

TEST(GibAus, TrenntHinweiseVonFehlernUndWarnungen) {
    Umgebung u;
    u.sammler.melde(HINWEIS_BIBLIOTHEK_LEER, {1, 1, 1}, {{"Bibliothekname", "Bib"}});
    u.sammler.melde(WARNUNG_ENDLOSSCHLEIFE, {0, 2, 1});
    u.sammler.melde(FEHLER_DIVISION_DURCH_NULL, {0, 3, 1});
    const Ausgabe aus = gibAus(u.sammler);
    PRUEFE_GLEICH("[HINWEIS]: Bib.deu:1:1: Die Bibliothek 'Bib' ist leer.\n", aus.standard);
    PRUEFE_GLEICH("[WARNUNG]: Haupt.deu:2:1: Die Schleife endet nie.\n"
                  "[FEHLER]: Haupt.deu:3:1: Du hast versucht, durch 0 zu teilen.\n",
                  aus.fehler);
}

TEST(GibAus, SortiertNachStelle) {
    Umgebung u;
    for (const Quellposition stelle : {Quellposition{1, 1, 1}, {0, 10, 1}, {0, 2, 10}, {0, 2, 9}, {0, 9, 1}}) {
        u.sammler.melde(WARNUNG_ENDLOSSCHLEIFE, stelle);
    }
    u.sammler.meldeOhneStelle(FEHLER_DATEI_FEHLT, {{"Datei", "Z.deu"}});
    u.sammler.meldeOhneStelle(FEHLER_DATEI_FEHLT, {{"Datei", "A.deu"}});
    PRUEFE_GLEICH("[FEHLER]: Z.deu: Die Datei fehlt.\n"
                  "[FEHLER]: A.deu: Die Datei fehlt.\n"
                  "[WARNUNG]: Haupt.deu:2:9: Die Schleife endet nie.\n"
                  "[WARNUNG]: Haupt.deu:2:10: Die Schleife endet nie.\n"
                  "[WARNUNG]: Haupt.deu:9:1: Die Schleife endet nie.\n"
                  "[WARNUNG]: Haupt.deu:10:1: Die Schleife endet nie.\n"
                  "[WARNUNG]: Bib.deu:1:1: Die Schleife endet nie.\n",
                  gibAus(u.sammler).fehler);
}

TEST(GibAus, AendertDenSammlerNicht) {
    Umgebung u;
    u.sammler.melde(FEHLER_TABULATOR, {1, 1, 1});
    u.sammler.melde(FEHLER_TABULATOR, {0, 1, 1});
    const std::string erste = gibAus(u.sammler).fehler;
    PRUEFE_GLEICH(erste, gibAus(u.sammler).fehler);
    PRUEFE(u.sammler.alle()[0].stelle == Quellposition{1, 1, 1});
}

TEST(ExitCode, NullOhneFehler) {
    Umgebung u;
    u.sammler.melde(WARNUNG_ENDLOSSCHLEIFE, {0, 1, 1});
    u.sammler.melde(HINWEIS_BIBLIOTHEK_LEER, {1, 1, 1}, {{"Bibliothekname", "Bib"}});
    PRUEFE_GLEICH(0, u.sammler.exitCode());
}

TEST(ExitCode, EineFamilie) {
    Umgebung u;
    u.sammler.melde(WARNUNG_ENDLOSSCHLEIFE, {0, 1, 1});
    u.sammler.melde(FEHLER_TABULATOR, {0, 1, 1});
    PRUEFE_GLEICH(EXITCODE_LEXIK_UND_FORMATIERUNG, u.sammler.exitCode());
    u.sammler.melde(FEHLER_ZU_VIELE_LEERZEICHEN, {0, 1, 5});
    PRUEFE_GLEICH(EXITCODE_LEXIK_UND_FORMATIERUNG, u.sammler.exitCode());
}

TEST(ExitCode, JedeFamilieDesKompilers) {
    struct Fall {
        std::string_view vorlage;
        int exitCode;
    };
    for (const Fall& fall : {Fall{FEHLER_DATEI_FEHLT, 3}, Fall{FEHLER_ZWEI_BIBLIOTHEKEN_GLEICHER_NAME, 4},
                             Fall{FEHLER_TABULATOR, 5}, Fall{FEHLER_KEIN_FESTER_ENDPUNKT, 6},
                             Fall{FEHLER_DIVISION_DURCH_NULL, 7}, Fall{FEHLER_MASTERTABELLEN_BEIDE_LEER, 1}}) {
        Umgebung u;
        u.sammler.meldeOhneStelle(fall.vorlage);
        PRUEFE_GLEICH(fall.exitCode, u.sammler.exitCode());
    }
}

TEST(ExitCode, MehrereFamilien) {
    Umgebung u;
    u.sammler.melde(FEHLER_TABULATOR, {0, 1, 1});
    u.sammler.melde(FEHLER_DIVISION_DURCH_NULL, {0, 2, 1});
    PRUEFE_GLEICH(EXITCODE_ALLGEMEINER_KOMPILIERFEHLER, u.sammler.exitCode());
    u.sammler.melde(FEHLER_TABULATOR, {0, 3, 1});
    PRUEFE_GLEICH(EXITCODE_ALLGEMEINER_KOMPILIERFEHLER, u.sammler.exitCode());
}

/**
 * @file DiagnoseTest.cpp
 * @brief Tests zu Diagnose.hpp, Fehlercodes.hpp und Fehlermeldungen.hpp (NFR-03, NFR-04).
 */
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "TestRahmen.hpp"
#include "deutsch/diagnose/Diagnose.hpp"

using namespace deutsch::diagnose;

namespace {

/** @brief Eine Fehlervorlage mit ihrem Code. */
struct Zuordnung {
    std::string_view vorlage;   ///< Makro FEHLER_X.
    int code;                   ///< Makro FEHLERCODE_X.
};

/** @brief Ordnet FEHLER_X nach der Namensregel in Fehlercodes.hpp FEHLERCODE_X zu. */
#define ZUORDNUNG(name) {FEHLER_##name, FEHLERCODE_##name}

/** @brief Liefert alle Fehlervorlagen mit eigenem Code. @return Vorlagen mit dem Code nach der Namensregel. */
std::vector<Zuordnung> alleZuordnungen() {
    return {
        ZUORDNUNG(ABSCHLIESSENDER_PUNKT_FEHLT),
        ZUORDNUNG(ANFUEHRUNGSZEICHEN_NICHT_GESCHLOSSEN),
        ZUORDNUNG(ANWEISUNG_NUR_AUF_OBERSTER_EBENE),
        ZUORDNUNG(ANWEISUNG_NUR_IN_FUNKTION),
        ZUORDNUNG(ANZAHL_WERTE_FALSCH),
        ZUORDNUNG(ARRAYDIMENSION),
        ZUORDNUNG(ARRAYGROESSE),
        ZUORDNUNG(ARRAYINDEX_AUSSERHALB),
        ZUORDNUNG(AUFRUF_UEBER_ZYKLUS),
        ZUORDNUNG(AUSGABE_NICHT_GESCHRIEBEN),
        ZUORDNUNG(AUSGABE_UEBERSCHREIBT_QUELLDATEI),
        ZUORDNUNG(BIBLIOTHEK_MEHRERE_PFADE),
        ZUORDNUNG(BIBLIOTHEK_NICHT_EINGEBUNDEN),
        ZUORDNUNG(BIBLIOTHEK_NICHT_UEBERGEBEN),
        ZUORDNUNG(DATEI_FEHLT),
        ZUORDNUNG(DATEI_KEINE_LESERECHTE),
        ZUORDNUNG(DATEINAME_GLEICH_FUNKTION),
        ZUORDNUNG(DATEINAME_GLEICH_STRUKTUR),
        ZUORDNUNG(DATEI_NICHT_UTF8),
        ZUORDNUNG(DIVISION_DURCH_NULL),
        ZUORDNUNG(EINGEBUNDENE_DATEI_FEHLT),
        ZUORDNUNG(EINZELWERT_FUER_STRUKTUR),
        ZUORDNUNG(ERGEBNIS_OHNE_RECHNUNG),
        ZUORDNUNG(FALSCHE_FUNKTION_GIBT_ZURUECK),
        ZUORDNUNG(FALSCHER_DATEITYP),
        ZUORDNUNG(FELD_DOPPELT),
        ZUORDNUNG(FELD_UNBEKANNT),
        ZUORDNUNG(FRAGE_OHNE_RECHNUNG),
        ZUORDNUNG(FUNKTION_DOPPELT),
        ZUORDNUNG(FUNKTION_NICHT_VON_PARAMETER_UNTERSCHEIDBAR),
        ZUORDNUNG(FUNKTION_OHNE_ERGEBNIS),
        ZUORDNUNG(FUNKTIONSENDE_AUSSERHALB_FUNKTION),
        ZUORDNUNG(FUNKTION_VOR_DEFINITION),
        ZUORDNUNG(GANZE_LISTE_ERHOEHT),
        ZUORDNUNG(GANZE_LISTE_VERMINDERT),
        ZUORDNUNG(GANZES_ARRAY_ERHOEHT),
        ZUORDNUNG(GANZES_ARRAY_VERMINDERT),
        ZUORDNUNG(GANZE_STRUKTUR_ERHOEHT),
        ZUORDNUNG(GANZE_STRUKTUR_VERMINDERT),
        ZUORDNUNG(GANZZAHL_AUSSERHALB_WERTEBEREICH),
        ZUORDNUNG(GANZZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH),
        ZUORDNUNG(GENITIV_NAME_MIT_S_ANGELEGT),
        ZUORDNUNG(GENITIV_NAME_OHNE_S_ANGELEGT),
        ZUORDNUNG(GLEITKOMMAZAHL_AUSSERHALB_WERTEBEREICH),
        ZUORDNUNG(HAUPTPROGRAMM_MEHRFACH_UEBERGEBEN),
        ZUORDNUNG(IMMER_AUSSERHALB_SCHLEIFE),
        ZUORDNUNG(KEIN_ARRAY),
        ZUORDNUNG(KEINE_LISTE),
        ZUORDNUNG(KEINE_LISTE_ALS_LISTE_UEBERGEBEN),
        ZUORDNUNG(KEINE_STRUKTUR),
        ZUORDNUNG(KEIN_FESTER_ENDPUNKT),
        ZUORDNUNG(KEIN_SUBJEKT),
        ZUORDNUNG(KLAMMER_NICHT_GESCHLOSSEN),
        ZUORDNUNG(KOMMAZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH),
        ZUORDNUNG(LEERE_LISTE_LETZTEN_WERT_HERAUSNEHMEN),
        ZUORDNUNG(LEERE_LISTE_WERT_AUSWAEHLEN),
        ZUORDNUNG(LEERE_LISTE_WERT_HERAUSNEHMEN),
        ZUORDNUNG(LISTENINDEX_AUSSERHALB),
        ZUORDNUNG(MEHRERE_BIBLIOTHEKEN_GLEICHER_NAME),
        ZUORDNUNG(MULTIPLIZIERT_DIESE_TEXTE_ZAHL),
        ZUORDNUNG(NAME_MEHRFACH_VERWENDET),
        ZUORDNUNG(NAMENSKONFLIKT_DATEINAME_VARIABLE),
        ZUORDNUNG(NICHT_EXISTIERENDE_VARIABLE),
        ZUORDNUNG(OHNE_FRAGE),
        ZUORDNUNG(PARAMETER_DOPPELT),
        ZUORDNUNG(PARAMETER_MEHRFACH_UEBERGEBEN),
        ZUORDNUNG(PARAMETER_UNBEKANNT),
        ZUORDNUNG(PLURAL_SUBJEKT_KEINE_ZWEI_VARIABLEN),
        ZUORDNUNG(PROGRAMMENDE_IN_FUNKTION),
        ZUORDNUNG(REFERENZ_BRAUCHT_VARIABLE),
        ZUORDNUNG(REKURSION_OHNE_ENDE),
        ZUORDNUNG(RUECKGABE_OHNE_ERGEBNIS),
        ZUORDNUNG(SCHLEIFENSTEUERUNG_AUSSERHALB),
        ZUORDNUNG(STRUKTUR_DOPPELT),
        ZUORDNUNG(SYNTAX),
        ZUORDNUNG(TABULATOR),
        ZUORDNUNG(TEXT_WENIGER_ALS_NULL_MAL),
        ZUORDNUNG(TOP_LEVEL_VARIABLE_ERNEUT_DEFINIERT),
        ZUORDNUNG(TYP_NICHT_ERLAUBT),
        ZUORDNUNG(TYPWECHSEL_BESTEHENDER_VARIABLE),
        ZUORDNUNG(UNBEKANNTE_ESCAPE_SEQUENZ),
        ZUORDNUNG(UNBEKANNTE_FUNKTION),
        ZUORDNUNG(UNBEKANNTER_BEZEICHNER),
        ZUORDNUNG(UNBEKANNTE_STRUKTUR),
        ZUORDNUNG(VARIABLENNAME_KLEIN_GESCHRIEBEN),
        ZUORDNUNG(VERBOTENER_ARTIKEL_ALS_FELD),
        ZUORDNUNG(VERBOTENER_ARTIKEL_ALS_NAME),
        ZUORDNUNG(VERBOTENES_WORT_ALS_FELD),
        ZUORDNUNG(VERBOTENES_WORT_ALS_NAME),
        ZUORDNUNG(WERT_NICHT_IM_ARRAY),
        ZUORDNUNG(WERT_NICHT_IN_LISTE),
        ZUORDNUNG(WERT_NICHT_IN_LISTE_HERAUSNEHMEN),
        ZUORDNUNG(WERT_NICHT_IN_STRUKTUR),
        ZUORDNUNG(ZEICHEN_NICHT_ERLAUBT),
        ZUORDNUNG(ZEILENUMBRUCH_IM_SATZ),
        ZUORDNUNG(ZUFALL_BEREICH_ZU_SCHMAL),
        ZUORDNUNG(ZUFALL_KEINE_GANZZAHL_IM_BEREICH),
        ZUORDNUNG(ZU_VIELE_LEERZEICHEN),
        ZUORDNUNG(ZU_VIELE_PARAMETER),
        ZUORDNUNG(ZUWEISUNG_OHNE_WERT),
        ZUORDNUNG(ZU_WENIGE_PARAMETER),
        ZUORDNUNG(ZWEI_BIBLIOTHEKEN_GLEICHER_NAME),
    };
}

/** @brief Liefert die Vorlagen ohne eigene Familie. @return Meldungen der Master-Tabellen und interner Fehler. */
std::vector<std::string_view> allgemeineFehler() {
    return {
        FEHLER_INTERN,
        FEHLER_MASTERTABELLE_BUCHSTABE,
        FEHLER_MASTERTABELLE_DOPPELTER_INDEX,
        FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_EINTRAEGE,
        FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_SPALTEN,
        FEHLER_MASTERTABELLE_FEHLT,
        FEHLER_MASTERTABELLE_GANZZAHL_WERT_AUSSERHALB,
        FEHLER_MASTERTABELLE_GLEITKOMMA_WERT_AUSSERHALB,
        FEHLER_MASTERTABELLE_INDEX_AUSSERHALB,
        FEHLER_MASTERTABELLE_KEINE_LESERECHTE,
        FEHLER_MASTERTABELLE_KOMMAZAHL,
        FEHLER_MASTERTABELLE_LEER,
        FEHLER_MASTERTABELLE_MEHRERE_ZYKLEN,
        FEHLER_MASTERTABELLEN_BEIDE_LEER,
        FEHLER_MASTERTABELLE_SONDERZEICHEN,
    };
}

/** @brief Liefert alle Warnungen. @return Vorlagen. */
std::vector<std::string_view> alleWarnungen() {
    return {
        WARNUNG_DATEIENDUNG_NICHT_DEU,
        WARNUNG_ZAHL_MIT_MEHREREN_KOMMAS,
        WARNUNG_ZAHL_BEI_HEISST_IN_TEXT,
        WARNUNG_ZAHL_FUER_WERTNOMEN_IN_TEXT,
        WARNUNG_TEXT_FUER_WERTNOMEN_IN_ZAHL,
        WARNUNG_VARIABLE_HAT_NOCH_KEINEN_WERT,
        WARNUNG_STRING_IN_ZAHL_BYTE_SUMME,
        WARNUNG_STRING_IN_ZAHL,
        WARNUNG_LAUFZEIT_STRING_IN_ZAHL_BYTE_SUMME,
        WARNUNG_LAUFZEIT_STRING_IN_ZAHL,
        WARNUNG_GLEITKOMMAZAHL_IN_GANZZAHLVARIABLE,
        WARNUNG_LAUFZEIT_GLEITKOMMAZAHL_ALS_GANZZAHL,
        WARNUNG_UEBERGABEWERT_UMGEWANDELT,
        WARNUNG_PARAMETER_VOR_VERWENDUNG_GESCHRIEBEN,
        WARNUNG_ZAHL_BEI_SUCHE_IN_TEXT,
        WARNUNG_KEINE_LISTE_ALS_LISTE_UEBERGEBEN,
        WARNUNG_MIT_TEXTEN_MULTIPLIZIERT,
        WARNUNG_TEXT_GLEITKOMMAZAHL_MAL_WIEDERHOLT,
        WARNUNG_TEXTLITERAL_GLEITKOMMAZAHL_MAL_WIEDERHOLT,
        WARNUNG_LAUFZEIT_TEXT_GLEITKOMMAZAHL_MAL_WIEDERHOLT,
        WARNUNG_ZAHL_BEI_DIESE_TEXTE_IN_TEXT,
        WARNUNG_SATZANFANG_KLEIN,
        WARNUNG_LISTE_GEMISCHT,
        WARNUNG_LISTENWERT_UMGEWANDELT,
        WARNUNG_SCHLEIFENVARIABLE_NIE_VERAENDERT,
        WARNUNG_ENDLOSSCHLEIFE,
    };
}

/** @brief Liefert alle Hinweise. @return Vorlagen. */
std::vector<std::string_view> alleHinweise() {
    return {
        HINWEIS_BIBLIOTHEK_LEER,
        HINWEIS_BIBLIOTHEK_NICHT_EINGEBUNDEN,
        HINWEIS_EINGABE_LEER,
        HINWEIS_EINGABEDATEI_LEER,
        HINWEIS_EINGABEDATEI_NAME_NICHT_ERMITTELBAR,
        HINWEIS_EINGABE_KEINE_ZAHL,
        HINWEIS_BIBLIOTHEK_MEHRFACH_EINGEBUNDEN,
    };
}

} // namespace

TEST(SetzeEin, ErsetztPlatzhalter) {
    PRUEFE_GLEICH("Hallo Anna!", setzeEin("Hallo <Name>!", {{"Name", "Anna"}}));
    PRUEFE_GLEICH("Größe: 5", setzeEin("<Maß>: <Wert>", {{"Wert", "5"}, {"Maß", "Größe"}}));
    PRUEFE_GLEICH("Anna", setzeEin("<Name>", {{"Name", "Anna"}}));
    PRUEFE_GLEICH("12", setzeEin("<A><B>", {{"A", "1"}, {"B", "2"}}));
}

TEST(SetzeEin, ErsetztJedesVorkommen) {
    PRUEFE_GLEICH("Anna, Anna und Annas", setzeEin("<Name>, <Name> und <Name>s", {{"Name", "Anna"}}));
}

TEST(SetzeEin, LeereEingaben) {
    PRUEFE_GLEICH("", setzeEin("", {}));
    PRUEFE_GLEICH("", setzeEin("", {{"Name", "Anna"}}));
    PRUEFE_GLEICH("''", setzeEin("'<Name>'", {{"Name", ""}}));
    PRUEFE_GLEICH("ohne Platzhalter", setzeEin("ohne Platzhalter", {{"Name", "Anna"}}));
}

TEST(SetzeEin, PlatzhalterOhneArgumentBleibt) {
    PRUEFE_GLEICH("<Name> ist 5", setzeEin("<Name> ist <Wert>", {{"Wert", "5"}}));
    PRUEFE_GLEICH("<Name>", setzeEin("<Name>", {}));
    PRUEFE_GLEICH("<Name>", setzeEin("<Name>", {{"name", "Anna"}}));
    PRUEFE_GLEICH("<Zeile der Funktion> 7", setzeEin("<Zeile der Funktion> <Zeile>", {{"Zeile", "7"}}));
}

TEST(SetzeEin, WerteWerdenNichtErneutAusgewertet) {
    PRUEFE_GLEICH("<B> x", setzeEin("<A> <B>", {{"A", "<B>"}, {"B", "x"}}));
    PRUEFE_GLEICH("x <A>", setzeEin("<A> <B>", {{"A", "x"}, {"B", "<A>"}}));
    PRUEFE_GLEICH("<A>", setzeEin("<A>", {{"A", "<A>"}}));
    PRUEFE_GLEICH("<B>", setzeEin("<A>B>", {{"A", "<"}, {"B", "x"}}));
}

TEST(SetzeEin, NamenMitLeerzeichenUndSchraegstrichen) {
    PRUEFE_GLEICH(
        "[FEHLER]: A.deu:1:2: Es wird versucht, den verbotenen Artikel 'Der' als Variable zu verwenden.",
        setzeEin(FEHLER_VERBOTENER_ARTIKEL_ALS_NAME, {{"Datei", "A.deu"},
                                                       {"Zeile", "1"},
                                                       {"Spalte", "2"},
                                                       {"Name", "Der"},
                                                       {"Variable/Funktion/Struktur", "Variable"}}));
    PRUEFE_GLEICH("[FEHLER]: Es wurden dem Kompiler mit a/X.deu und b/X.deu zwei Bibliotheken mit dem gleichen Namen übergeben.",
                  setzeEin(FEHLER_ZWEI_BIBLIOTHEKEN_GLEICHER_NAME, {{"Datei 1", "a/X.deu"}, {"Datei 2", "b/X.deu"}}));
}

TEST(SchwereVon, RichtetSichNachDemPraefix) {
    PRUEFE_GLEICH(Schwere::FEHLER, schwereVon("[FEHLER]: Text"));
    PRUEFE_GLEICH(Schwere::WARNUNG, schwereVon("[WARNUNG]: Text"));
    PRUEFE_GLEICH(Schwere::HINWEIS, schwereVon("[HINWEIS]: Text"));
    PRUEFE_GLEICH(Schwere::WARNUNG, schwereVon("[WARNUNG]: danach [FEHLER]: im Text"));
}

TEST(SchwereVon, AlleVorlagen) {
    for (const Zuordnung& eintrag : alleZuordnungen()) PRUEFE_GLEICH(Schwere::FEHLER, schwereVon(eintrag.vorlage));
    for (const std::string_view vorlage : allgemeineFehler()) PRUEFE_GLEICH(Schwere::FEHLER, schwereVon(vorlage));
    for (const std::string_view vorlage : alleWarnungen()) PRUEFE_GLEICH(Schwere::WARNUNG, schwereVon(vorlage));
    for (const std::string_view vorlage : alleHinweise()) PRUEFE_GLEICH(Schwere::HINWEIS, schwereVon(vorlage));
}

TEST(FehlercodeVon, JedeFehlervorlageHatIhrenCode) {
    for (const Zuordnung& eintrag : alleZuordnungen()) {
        const int ist = fehlercodeVon(eintrag.vorlage);
        if (ist != eintrag.code) {
            deutsch::test::fehlschlag(__FILE__, __LINE__,
                                      std::string(eintrag.vorlage) + " erwartet: " + std::to_string(eintrag.code) +
                                          " ist: " + std::to_string(ist));
        }
    }
}

TEST(FehlercodeVon, CodesSindEindeutig) {
    std::set<int> codes;
    for (const Zuordnung& eintrag : alleZuordnungen()) PRUEFE(codes.insert(eintrag.code).second);
}

TEST(FehlercodeVon, MastertabellenUndInterneFehler) {
    for (const std::string_view vorlage : allgemeineFehler()) {
        PRUEFE_GLEICH(FEHLERCODE_ALLGEMEINER_KOMPILIERFEHLER, fehlercodeVon(vorlage));
    }
}

TEST(FehlercodeVon, UnbekannteFehlervorlage) {
    PRUEFE_GLEICH(FEHLERCODE_ALLGEMEINER_KOMPILIERFEHLER, fehlercodeVon("[FEHLER]: Diese Vorlage gibt es nicht."));
}

TEST(FehlercodeVon, NullBeiWarnungenUndHinweisen) {
    for (const std::string_view vorlage : alleWarnungen()) PRUEFE_GLEICH(0, fehlercodeVon(vorlage));
    for (const std::string_view vorlage : alleHinweise()) PRUEFE_GLEICH(0, fehlercodeVon(vorlage));
}

TEST(ExitCodeVon, GrenzenDerFamilien) {
    for (int familie = 1; familie <= 7; ++familie) {
        PRUEFE_GLEICH(familie + 1, exitCodeVon(familie * 100));
        PRUEFE_GLEICH(familie + 1, exitCodeVon(familie * 100 + 50));
        PRUEFE_GLEICH(familie + 1, exitCodeVon(familie * 100 + 99));
    }
}

TEST(ExitCodeVon, ErfolgUndAllgemeinerFehler) {
    PRUEFE_GLEICH(EXITCODE_ERFOLG, exitCodeVon(FEHLERCODE_ERFOLG));
    PRUEFE_GLEICH(EXITCODE_ALLGEMEINER_KOMPILIERFEHLER, exitCodeVon(FEHLERCODE_ALLGEMEINER_KOMPILIERFEHLER));
}

TEST(ExitCodeVon, AusserhalbAllerFamilien) {
    for (const int code : {2, 50, 99, 800, 899, 1000, -1, -100, -250}) PRUEFE_GLEICH(1, exitCodeVon(code));
}

#ifndef MODELL_HPP
#define MODELL_HPP
/**
 * @file Modell.hpp
 * @brief Semantisches Modell: vollständig aufgelöstes, typisiertes Programm.
 *
 * Einziger Vertrag zwischen Semantik und Codegenerierung. Alle Namen sind
 * aufgelöst, alle Umwandlungen stehen ausdrücklich da, Synonyme, Pronomen und
 * Schrittweiten sind umgesetzt. Die Codegenerierung prüft nichts mehr und
 * übersetzt jeden Knoten in Aufrufe der Laufzeit (Laufzeit.hpp).
 */
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "deutsch/semantik/Typ.hpp"
#include "deutsch_laufzeit/Laufzeit.hpp"

namespace deutsch::semantik {

/** @brief Index in Modell::variablen. */
using VariableId = std::uint32_t;
/** @brief Index in Modell::funktionen. */
using FunktionId = std::uint32_t;

/** @brief Variable, Parameter oder von der Semantik angelegte Hilfsvariable. */
struct Variable {
    std::string name;              ///< Name im Quelltext, nur für Tests und Meldungen; nie im erzeugten Programm.
    Typ typ;                       ///< EINZELWERT, LISTE, ARRAY oder STRUKTUR.
    bool istGlobal = false;        ///< Top-Level-Variable; sonst lokal in genau einer Funktion.
    bool istReferenz = false;      ///< Referenzparameter: Der Slot enthält die Adresse des Slots der übergebenen Variable.
};

/** @brief Art eines Modellausdrucks. */
enum class MAusdruckArt {
    KONSTANTE,           ///< typ EINZELWERT; Wert in ganz, komma oder text.
    VARIABLE,            ///< Wert von "variable".
    FELD,                ///< Feld "index" der Struktur kinder[0] (VARIABLE).
    LISTENELEMENT,       ///< kinder[0] Liste (VARIABLE), kinder[1] Position (int, ab 1).
    ARRAYELEMENT,        ///< kinder[0] Array (VARIABLE), kinder[1] Feld (int, ab 1), optional kinder[2] Zeile (int, ab 1).
    UMWANDLUNG,          ///< kinder[0] nach typ; EINZELWERT → EINZELWERT oder LISTE/ARRAY → str; "warnen" gilt.
    RECHNUNG,            ///< kinder[0] "op" kinder[1], gespeichert in typ.element (deu_rechne); "warnen" gilt.
    VERKETTUNG,          ///< Alle kinder (mindestens eines, alle str) aneinandergehängt.
    NEGATION,            ///< -kinder[0] (int oder double).
    VERGLEICH,           ///< kinder[0] "vergleich" kinder[1]; typ WAHRHEIT; Texte werden in Zahlen umgewandelt; "warnen" gilt.
    TEXTGLEICH,          ///< kinder[0] und kinder[1] (str) sind Zeichen für Zeichen gleich; typ WAHRHEIT.
    LAENGENVERGLEICH,    ///< Längen von kinder[0] und kinder[1] (str) mit "vergleich"; typ WAHRHEIT.
    UND, ODER,           ///< kinder[0], kinder[1] WAHRHEIT; kinder[1] wird nur bei Bedarf ausgewertet.
    NICHT,               ///< Umkehrung von kinder[0] (WAHRHEIT).
    WAHR,                ///< Immer wahr; typ WAHRHEIT.
    AUFRUF,              ///< Aufruf von "funktion" mit kinder als Argumenten in Parameterreihenfolge; für Referenzparameter steht
                         ///< dort eine VARIABLE. Zusammengesetzte Werte werden tief kopiert übergeben. typ = Rückgabetyp.
    LISTE,               ///< Neue Liste typ aus kinder (in der Elementart).
    LISTENSUCHE,         ///< Erstes Element von kinder[0] (Liste) gleich kinder[1]; kinder[2] Anzeigetext (str).
    ARRAYSUCHE,          ///< Wie LISTENSUCHE für ein Array.
    LISTENAUSWAHL,       ///< Zufälliges Element von kinder[0].
    ZUFALL_GANZZAHL,     ///< kinder[0] kleinster, kinder[1] größter Wert (int).
    ZUFALL_KOMMAZAHL,    ///< kinder[0], kinder[1]: Grenzen als str mit dem Zahl-Literal.
    DATEIINHALT          ///< Inhalt der Datei kinder[0] (str).
};

/** @brief Vergleichsoperation. */
enum class Vergleich { GROESSER, KLEINER, GROESSER_GLEICH, KLEINER_GLEICH, GLEICH, UNGLEICH };

struct MAusdruck;
using MAusdruckPtr = std::unique_ptr<MAusdruck>;

/** @brief Typisierter Ausdruck; welche Felder gelten, steht bei MAusdruckArt. */
struct MAusdruck {
    MAusdruckArt art{};                              ///< Art.
    Typ typ;                                         ///< Ergebnistyp.
    std::vector<MAusdruckPtr> kinder;                ///< Operanden.
    deu::Ganzzahl ganz{};                            ///< KONSTANTE int.
    deu::Kommazahl komma{};                          ///< KONSTANTE double.
    std::string text;                                ///< KONSTANTE str.
    VariableId variable = 0;                         ///< VARIABLE.
    FunktionId funktion = 0;                         ///< AUFRUF.
    std::uint32_t index = 0;                         ///< FELD: Nummer ab 0.
    deu::Rechenart op = deu::Rechenart::SUMME;       ///< RECHNUNG.
    Vergleich vergleich = Vergleich::GLEICH;         ///< VERGLEICH, LAENGENVERGLEICH.
    std::int64_t warnen = 0;                         ///< Bitmaske DEU_WARNE_*: Warnungen, die erst zur Laufzeit erscheinen.
};

/** @brief Art einer Modellanweisung. */
enum class MAnweisungArt {
    ANLEGEN,               ///< Setzt "variable" auf den Standardwert bzw. ein neues leeres Objekt ("", 0, 0,0, leere Liste, Array, Struktur).
    ZUWEISEN,              ///< ziel (VARIABLE, FELD, LISTENELEMENT, ARRAYELEMENT) erhält wert gleichen Typs. Bei LISTE, ARRAY und
                           ///< STRUKTUR wird der Inhalt tief in das bestehende Objekt kopiert; Referenzen darauf bleiben gültig.
    REFERENZ,              ///< Listenvariable "variable" zeigt danach auf dasselbe Objekt wie die VARIABLE in wert.
    AUSGEBEN,              ///< Gibt wert (EINZELWERT) mit "modus" und Zeilenumbruch aus.
    EINGEBEN,              ///< Liest eine Zeile in ziel; "zahlenabfrage" gilt.
    LISTE_ANHAENGEN,       ///< Hängt wert an die Liste ziel (VARIABLE) an; ist wert eine Liste, alle ihre Elemente, umgewandelt in die
                           ///< Elementart von ziel; dabei gilt "warnen" je Element.
    LISTE_ENTFERNE_WERT,   ///< Entfernt wert aus der Liste ziel; "anzeige" (str) ersetzt <Wert>.
    LISTE_ENTFERNE_POSITION, ///< Entfernt das Element an der Position wert (int, ab 1) aus der Liste ziel.
    LISTE_ENTFERNE_LETZTES,  ///< Entfernt das letzte Element der Liste ziel.
    LISTE_LEEREN,          ///< Leert die Liste ziel.
    DATEI_SCHREIBEN,       ///< Schreibt wert (str) in die Datei "anzeige" (str); "anhaengen" gilt.
    AUSWERTEN,             ///< Wertet wert aus und verwirft das Ergebnis (auch void).
    WENN,                  ///< bedingung in wert; "koerper", sonst "sonst".
    SCHLEIFE,              ///< "koerper", dann "schritt", solange wert gilt. kopfgeprueft: Prüfung auch vor dem ersten Durchlauf.
    WEITER,                ///< Springt zu "schritt" der innersten Schleife.
    ABBRUCH,               ///< Verlässt die innerste Schleife ohne "schritt".
    RUECKGABE,             ///< Verlässt die Funktion mit wert bzw. ohne Wert (nullptr bei void).
    PROGRAMMENDE,          ///< Beendet das Programm mit Exit-Code 0.
    LAUFZEITFEHLER         ///< Löst "fehler" aus; "anzeige" optional.
};

struct MAnweisung;
/** @brief Folge von Anweisungen. */
using MBlock = std::vector<std::unique_ptr<MAnweisung>>;

/** @brief Aufgelöste Anweisung; welche Felder gelten, steht bei MAnweisungArt. */
struct MAnweisung {
    MAnweisungArt art{};                     ///< Art.
    VariableId variable = 0;                 ///< ANLEGEN, REFERENZ.
    MAusdruckPtr ziel;                       ///< Ziel.
    MAusdruckPtr wert;                       ///< Wert bzw. Bedingung.
    MAusdruckPtr anzeige;                    ///< Anzeigetext bzw. Dateiname.
    DeuModus modus = DeuModus::NORMAL;       ///< AUSGEBEN.
    bool zahlenabfrage = false;              ///< EINGEBEN.
    bool anhaengen = false;                  ///< DATEI_SCHREIBEN.
    bool kopfgeprueft = false;               ///< SCHLEIFE.
    std::int64_t warnen = 0;                 ///< LISTE_ANHAENGEN einer Liste: Bitmaske DEU_WARNE_*.
    DeuFehler fehler{};                      ///< LAUFZEITFEHLER.
    MBlock koerper;                          ///< WENN, SCHLEIFE.
    MBlock sonst;                            ///< WENN.
    MBlock schritt;                          ///< SCHLEIFE.
};

/** @brief Funktion mit endgültigen Typen; erreicht der Körper sein Ende, kehrt sie mit dem Standardwert des Rückgabetyps zurück. */
struct Funktion {
    std::string name;                      ///< Name für Tests, bei Bibliotheken qualifiziert; nie im erzeugten Programm.
    std::vector<VariableId> parameter;     ///< Parameter in Reihenfolge.
    std::vector<VariableId> lokale;        ///< Übrige lokale Variablen einschließlich Hilfsvariablen.
    Typ rueckgabe;                         ///< Rückgabetyp; KEIN bei void.
    MBlock koerper;                        ///< Anweisungen.
};

/** @brief Vollständig analysiertes Programm. */
struct Modell {
    std::vector<std::unique_ptr<Strukturtyp>> strukturen;   ///< Besitzt alle Strukturtypen.
    std::vector<Variable> variablen;                        ///< Alle Variablen.
    std::vector<VariableId> globale;                        ///< Top-Level-Variablen aller verwendeten Dateien; haben beim Programmstart
                                                            ///< den Standardwert ihres Typs.
    std::vector<Funktion> funktionen;                       ///< Alle Funktionen.
    Funktion hauptprogramm;                                 ///< Top-Level-Code des Hauptprogramms, ohne Parameter, void.
    bool brauchtWerteArrays = false;                        ///< Eine Zufallsanweisung ist erreichbar (REQ-SEM-03).
};

/**
 * @brief Stellt das Modell als stabilen, eingerückten Text dar (für Tests).
 * @param modell Modell.
 * @return Text.
 */
std::string alsText(const Modell& modell);

} // namespace deutsch::semantik
#endif // MODELL_HPP

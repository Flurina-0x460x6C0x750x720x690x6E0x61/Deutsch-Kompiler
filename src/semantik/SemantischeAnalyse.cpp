/**
 * ============================================================================
 *  Datei:        src/semantik/SemantischeAnalyse.cpp
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Orchestrierung der Semantik-Pässe und Aufbau des SemantischesModell.
 *
 * ----------------------------------------------------------------------------
 *  Ablauf (Reihenfolge der Pässe und Begründung)
 * ----------------------------------------------------------------------------
 *  0. Vorbereitung: TypKontext und Symboltabelle anlegen; pro Modul einen
 *     Modul-Scope.
 *
 *  1. Pronomenaufloesung (pro Modul)
 *     Setzt Bezüge von Pronomen, „dies“, Pronomen-Subjekten sowie „die
 *     zwei“/„beide“ (REQ-LEX-02, REQ-LEX-09, REQ-SEM-04). Muss vor der
 *     Namensaufloesung laufen, weil aus „ihr Tank“ ein FeldZugriff auf ein
 *     noch unaufgelöstes Subjekt wird. Arbeitet rein syntaktisch; ob das
 *     Wort ein Feld oder ein Wertnomen ist, wird vorgemerkt und in Pass 4
 *     entschieden.
 *
 *  2. Namensaufloesung, Phase A (alle Module)
 *     Sammelt Einbindungen, Funktionsdefinitionen, Strukturtypen und die
 *     Namen der Top-Level-Variablen. Nötig, weil sich Dateien gegenseitig
 *     einbinden dürfen (REQ-MOD-10) und weil Namenskonflikte auch spätere
 *     Definitionen betreffen (REQ-SYN-01, REQ-SYN-08). Ein Aufruf VOR der
 *     Definition bleibt trotzdem ein Fehler (REQ-SYN-07).
 *
 *  3. Namensaufloesung, Phase B (pro Modul, Quelltextreihenfolge)
 *     Variablen deklarieren (implizit, REQ-SYN-09), Namen und qualifizierte
 *     Namen auflösen, Funktion nach Arität wählen, Scopes und Rekursion
 *     prüfen (REQ-SYN-07, REQ-SYN-08).
 *
 *  4. Typpruefung (pro Modul) zusammen mit 5. Konstantenfaltung
 *     Inferenz mit Backtracking, implizite Konvertierungen und ihre
 *     Warnungen (REQ-SYN-01, REQ-SYN-02). Die Typen hängen stellenweise vom
 *     Wert ab (ein Zahl-String legt den Typ wie seine Zahl fest), und viele
 *     Meldungen nennen Werte. Die Typpruefung fragt den Wert deshalb
 *     Anweisung für Anweisung bei der Konstantenfaltung ab; diese wertet
 *     nur bereits typisierte Ausdrücke aus. Danach prüft die
 *     Konstantenfaltung, was das ganze Programm betrifft (Zufall,
 *     Endlosschleifen, Erreichbarkeit).
 *
 *  6. DialogAnalyse (REQ-SEM-01)
 *     Bestimmt für „rechnet es aus“ die erfragte Operation und fügt die
 *     Rechnung ein. Platzhalter hat bereits der Parser in
 *     InterpolierteZeichenkette-Knoten zerlegt.
 *
 *  7. Referenzanalyse (REQ-SYN-03)
 *     Kennzeichnet tiefe Kopien, Referenzen, zu leerende Quellen und
 *     Kopien am Scope-Ende; benötigt Typen.
 *
 *  8. Modellaufbau
 *     - Hauptprogramm: alle Top-Level-Anweisungen vor und nach dem Marker
 *       in Quelltextreihenfolge, bis zum festen Endpunkt (REQ-MOD-08,
 *       REQ-SEM-07).
 *     - Bibliothek: Top-Level-Code wird NIE ausgeführt; sie liefert
 *       Funktionen, Strukturen und Top-Level-Variablen. Eine exportierte
 *       Top-Level-Variable hat den Standardwert ihres Typs, bis ihr das
 *       laufende Programm zum ersten Mal etwas zuweist (REQ-SYN-08). Code
 *       nach dem Marker wird bei Verwendung als Bibliothek nicht kompiliert
 *       (REQ-MOD-06).
 *     - Funktionsdefinitionen sind keine ausführbaren Anweisungen.
 *     - Die Erreichbarkeit der Zufallsanweisungen bestimmt, ob das Programm
 *       die beiden Werte-Arrays erhält (REQ-SEM-03).
 *
 *  Jeder Pass läuft auch nach Fehlern früherer Pässe, damit alle Meldungen
 *  gesammelt werden (NFR-03). Codegen nur bei „fehlerfrei“.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - Zyklische Einbindungen sind erlaubt, auch mit dem Hauptprogramm; ein
 *    Fehler ist erst ein Zugriff A.B.<Name> (REQ-MOD-10).
 *  - Marker, Einbindungen und Funktionsdefinitionen innerhalb eines Blocks
 *    oder Funktionskörpers sind nicht zulässig (EBNF simple_statement) und
 *    werden schon vom Parser gemeldet, ebenso „Das Programm endet hier.“ in
 *    einer Funktion und „Die Funktion endet hier.“ außerhalb (REQ-SEM-07).
 *  - Eine Bibliothek, die übergeben, aber nirgends eingebunden wird, gehört
 *    nicht zum Modell (REQ-MOD-03).
 *  - Mehrere Marker in einer Datei regelt die Spezifikation nicht.
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-005 qualifizierter Zugriff (REQ-MOD-05).
 *  F-006, F-069 Ausführung und Marker (REQ-MOD-06, REQ-MOD-08).
 *  F-007 ein Modell für alle Module (REQ-MOD-09).
 *  F-015 Feld vor Wertnomen (REQ-SYN-10).
 *  F-036 Wörter ohne Anführungszeichen sind immer Bezeichner.
 *  F-038 erlaubte Anweisungen in Blöcken (EBNF simple_statement).
 *  F-040 Feldtypen, F-048 implizite Deklaration, F-050 Überladung, F-051
 *        Aufruf erst nach der Definition (REQ-SYN-01, -07, -09).
 *  F-056 der Arrayname ist Pflicht (REQ-SYN-12).
 *  FF-088, FF-100 Bibliotheksfunktionen dürfen Top-Level-Variablen ihrer
 *        Bibliothek verwenden, ohne Meldung (REQ-SYN-08).
 *  FF-112, FF-124, FF-130 automatische Ersetzung in Antworten entfällt samt
 *        Warnung (REQ-SEM-01).
 */

#include "deutsch/semantik/SemantischeAnalyse.hpp"
#include "Pronomenaufloesung.hpp"
#include "Namensaufloesung.hpp"
#include "Typpruefung.hpp"
#include "Konstantenfaltung.hpp"
#include "DialogAnalyse.hpp"
#include "Referenzanalyse.hpp"

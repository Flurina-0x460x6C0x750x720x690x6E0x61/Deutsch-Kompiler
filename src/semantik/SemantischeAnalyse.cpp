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
 *     Setzt Bezüge von Pronomen, „dies“ und Pronomen-Subjekten. Muss vor
 *     der Namensaufloesung laufen, weil aus „ihr Tank“ ein FeldZugriff auf
 *     ein noch unaufgelöstes Subjekt wird. Kann rein syntaktisch arbeiten
 *     (Bezug = Subjekt des Satzes), Feld-vs.-Wertnomen-Entscheidung (F-015)
 *     wird nur vorgemerkt und nach der Typpruefung finalisiert.
 *
 *  2. Namensaufloesung, Phase A (alle Module, topologische Reihenfolge)
 *     Sammelt Funktionsdefinitionen und Strukturtypen (Deklarationen ohne
 *     Körper) → Aufrufe vor der Definition und modulübergreifende
 *     Überladung möglich (F-051, F-005). Danach Importe verknüpfen.
 *
 *  3. Namensaufloesung, Phase B (pro Modul, Quelltextreihenfolge)
 *     Variablen deklarieren (implizit bei Erstzuweisung, F-048),
 *     Referenzen auflösen, UnquotiertesWort entscheiden (F-036),
 *     Arrayziel ergänzen (F-056), Überladungsmenge an Aufrufen setzen.
 *
 *  4. Typpruefung (pro Modul; Funktionsinstanzen bei Bedarf)
 *     Inferenz, implizite Konvertierungen inkl. Warnungen (REQ-SYN-02),
 *     Überladungsauflösung nach Arität/Typen, Instanziierung generischer
 *     Funktionen (F-050), Struktur-Feldtypen (F-040).
 *     Danach: offene Pronomen-Entscheidungen (F-015) finalisieren.
 *
 *  5. Konstantenfaltung
 *     Compile-Zeit-Werte (Literale, unveränderte Variablen bis zur
 *     Verwendung, Bytesumme konstanter Strings); Zufall mit B−A == 2
 *     (REQ-SEM-03); Division durch konstante 0 → Fehler.
 *
 *  6. DialogAnalyse (REQ-SEM-01)
 *     Platzhalter in Ausgaben/Dateitexten, Operation für „rechnet es aus“.
 *     Konstantenwerte von A und B aus Pass 5 nur für die automatische
 *     Ersetzung und ihre Warnung (FF-112; Details offen: FF-124).
 *
 *  7. Referenzanalyse (REQ-SYN-03)
 *     Markiert Kopier-/Referenzsemantik an Zuweisungen und
 *     Listenoperationen; benötigt Typen (nur Listen/Strukturen relevant).
 *
 *  8. Modellaufbau
 *     - Einteilung jedes Moduls in Initialisierungs- und Hauptanweisungen:
 *         * Bibliotheksmodul: Top-Level-Code wird NIE ausgeführt
 *           (REQ-MOD-08); Bibliotheken liefern nur Funktionen und
 *           Strukturen. Deshalb sind Funktionen, die Top-Level-Variablen
 *           ihrer Bibliothek verwenden, beim Einbinden ein Fehler bzw. eine
 *           Warnung (REQ-SYN-08, FF-088, FF-100; siehe Namensaufloesung).
 *           Code nach dem Marker wird bei Verwendung als Bibliothek nicht
 *           kompiliert (REQ-MOD-06).
 *         * Hauptmodul: Code vor dem Marker = Initialisierung, Code danach
 *           = Hauptanweisungen; ohne Marker: alles = Hauptanweisungen.
 *     - Funktionsdefinitionen sind keine ausführbaren Anweisungen und
 *       gehören keiner der Listen an (Ort im Quelltext egal).
 *     - Initialisierungsreihenfolge = topologische Modulreihenfolge.
 *
 *  Abbruchkriterien: Jeder Pass läuft auch nach Fehlern früherer Pässe;
 *  Ausnahme: Ist Pass 2 an Zyklen o. Ä. gescheitert (sollte durch die Komponente module
 *  ausgeschlossen sein), wird abgebrochen. Codegen nur bei
 *  „fehlerfrei“.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - Mehrere Einstiegspunkt-Marker → Fehler (Parser oder hier, F-069).
 *  - Marker innerhalb eines Blocks/Funktionskörpers → Fehler (F-038).
 *  - Variable in Bibliothek nach dem Marker, die im Hauptprogramm genutzt
 *    wird – irrelevant, da Variablen nach F-005 a nicht exportiert werden.
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-005 (Importe in Phase A), F-006/F-069 (Einteilung in Listen),
 *  F-007 (ein Modell für alle Module), F-015 (verzögerte Entscheidung),
 *  F-050 (Instanzen).
 */

#include "deutsch/semantik/SemantischeAnalyse.hpp"
#include "Pronomenaufloesung.hpp"
#include "Namensaufloesung.hpp"
#include "Typpruefung.hpp"
#include "Konstantenfaltung.hpp"
#include "DialogAnalyse.hpp"
#include "Referenzanalyse.hpp"

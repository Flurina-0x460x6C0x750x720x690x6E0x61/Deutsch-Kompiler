#ifndef SEMANTISCHEANALYSE_HPP
#define SEMANTISCHEANALYSE_HPP
/**
 * ============================================================================
 *  Datei:        include/deutsch/semantik/SemantischeAnalyse.hpp
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Öffentlicher Einstieg in die semantische Analyse. Nimmt die ASTs aller
 *  Module (in topologischer Reihenfolge aus module/Abhaengigkeitsgraph) und
 *  führt die Analysepässe nacheinander aus. Ergebnis ist ein
 *  SemantischesModell, das der Codegenerator ohne weitere Prüfungen
 *  übersetzen kann.
 *
 *  Rolle in der Pipeline
 *  ---------------------
 *    Parser (pro Datei) → Modulgraph → [Semantische Analyse] → Codegen
 *
 * ----------------------------------------------------------------------------
 *  Geplante Typen und Schnittstellen
 * ----------------------------------------------------------------------------
 *  - SemantischesModell:
 *      * besitzt die (nun annotierten) ast::Programm-Objekte aller Module
 *        in Initialisierungsreihenfolge,
 *      * besitzt TypKontext und Symboltabelle,
 *      * Liste der Funktionsinstanzen (pro Funktion und Argumenttyp-
 *        kombination, F-050),
 *      * Kennzeichnung des Hauptmoduls und dessen Einstiegspunkt-Index,
 *      * Pro Modul: Liste der „Initialisierungsanweisungen“ (Top-Level-Code
 *        vor dem Marker bzw. ohne Marker) und – nur im Hauptmodul – der
 *        „Hauptanweisungen“ (nach dem Marker) (F-006, F-069).
 *      * Flag „fehlerfrei“.
 *  - AnalyseOptionen: z. B. Warnungen für Zeiger-Fallback (F-017), strenge
 *    Unquotiert-Regel (F-036), Seed für Konstantenfaltung nicht nötig.
 *  - Funktion „analysiere“: Eingabe = Module (AST + Modulname + DateiId) in
 *    topologischer Reihenfolge, DiagnoseSammler, Optionen; Ausgabe =
 *    SemantischesModell. Läuft auch bei Fehlern so weit wie möglich
 *    (Folgefehler werden über den FEHLER-Typ unterdrückt).
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  - ast: liest/annotiert/ersetzt Knoten.
 *  - diagnose: Meldungen mit Codes E-SEM-xxx, W-TYP-xxx usw.
 *  - interne Pässe (interne Header in src/semantik/): Pronomenaufloesung,
 *    Namensaufloesung, Typpruefung, Konstantenfaltung, DialogAnalyse,
 *    Referenzanalyse.
 *  - module: liefert die Reihenfolge; die Semantik selbst kennt keine
 *    Dateien.
 *  - codegen: einziger Konsument des Modells.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - Hat der Parser Fehler gemeldet, läuft die Analyse dennoch (mehr
 *    Fehler pro Lauf), der Treiber ruft den Codegen aber nicht auf.
 *  - Hauptprogramm ohne Einstiegspunkt-Marker → gesamter Top-Level-Code ist
 *    Hauptcode (Vorschlag F-006 a).
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-005, F-006, F-007, F-050, F-069 – siehe SemantischeAnalyse.cpp.
 */

#endif // SEMANTISCHEANALYSE_HPP

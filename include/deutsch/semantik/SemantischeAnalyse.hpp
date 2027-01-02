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
 *  Module in der Kompilierreihenfolge aus module/Abhaengigkeitsgraph
 *  (REQ-FILE-03; Dateien eines Zyklus in Kommandozeilenreihenfolge,
 *  REQ-MOD-10) und führt die Analysepässe nacheinander aus. Ergebnis ist
 *  ein SemantischesModell, das der Codegenerator ohne weitere Prüfungen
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
 *      * besitzt die (nun annotierten) ast::Programm-Objekte des
 *        Hauptprogramms und aller eingebundenen Bibliotheken
 *        (REQ-MOD-09),
 *      * besitzt TypKontext und Symboltabelle,
 *      * Liste der Funktionen mit endgültigen Parameter- und
 *        Rückgabetypen; je Definition genau eine Fassung, da die Typen
 *        aus dem Funktionskörper stammen und nicht vom Aufruf abhängen
 *        (REQ-SYN-01, REQ-SYN-07),
 *      * Kennzeichnung des Hauptprogramms (erste übergebene Datei,
 *        REQ-CLI-01) und die Liste seiner Top-Level-Anweisungen, vor und
 *        nach dem optionalen Marker, bis zum festen Endpunkt (REQ-MOD-08,
 *        REQ-SEM-07),
 *      * Liste der Top-Level-Variablen aller Module mit Typ und
 *        Standardwert (REQ-SYN-08),
 *      * Flag „brauchtWerteArrays“: Eine Zufallsanweisung ist vom
 *        Hauptprogramm aus erreichbar (REQ-SEM-03),
 *      * Flag „fehlerfrei“.
 *  - Funktion „analysiere“: Eingabe = Module (AST + Bibliothekname +
 *    DateiId), DiagnoseSammler; Ausgabe = SemantischesModell. Läuft auch
 *    bei Fehlern vollständig durch und sammelt alle Meldungen (NFR-03);
 *    Folgefehler werden über den FEHLER-Typ unterdrückt.
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  - ast: liest/annotiert/ersetzt Knoten.
 *  - diagnose: Meldungen mit den Texten aus Fehlermeldungen.hpp; Fehler
 *    dieser Komponente gehören in der Regel zur Familie „Typen und
 *    Semantik“ (600–699, Exit-Code 7), Fehler bei Bibliotheken zur Familie
 *    300–399 (NFR-04).
 *  - interne Pässe (interne Header in src/semantik/): Pronomenaufloesung,
 *    Namensaufloesung, Typpruefung, Konstantenfaltung, DialogAnalyse,
 *    Referenzanalyse.
 *  - module: liefert die Reihenfolge und die Einbindungen; die Semantik
 *    selbst öffnet keine Dateien.
 *  - codegen: einziger Konsument des Modells.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - Hat der Parser Fehler gemeldet, läuft die Analyse dennoch (mehr
 *    Fehler pro Lauf), der Treiber ruft den Codegen aber nicht auf.
 *  - Der Marker „Dieses Programm wird nur dann ausgeführt, …“ ist
 *    optional. Im Hauptprogramm wird der Code davor und danach ausgeführt
 *    (REQ-MOD-08).
 *  - Text hinter „Das Programm endet hier.“ auf oberster Ebene erreicht die
 *    Semantik nicht; der Parser verwirft ihn in jeder Datei (REQ-SEM-07).
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-005 qualifizierter Zugriff <Bibliothekname>.<Name> (REQ-MOD-05).
 *  F-006, F-069 nur Top-Level-Code des Hauptprogramms wird ausgeführt; der
 *        Marker ist optional (REQ-MOD-06, REQ-MOD-08).
 *  F-007 ein Gesamtprogramm aus allen Dateien (REQ-MOD-09).
 *  F-050 Überladung nur über die Arität, keine Instanzen je Aufruf
 *        (REQ-SYN-01, REQ-SYN-07).
 */

#endif // SEMANTISCHEANALYSE_HPP

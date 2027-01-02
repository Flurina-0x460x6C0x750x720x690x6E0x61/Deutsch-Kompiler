#ifndef ABHAENGIGKEITSGRAPH_HPP
#define ABHAENGIGKEITSGRAPH_HPP
/**
 * Datei:       include/deutsch/module/Abhaengigkeitsgraph.hpp
 * Komponente:  module (Namensraum deutsch::module)
 *
 * Verantwortung
 * -------------
 * Umsetzung von REQ-FILE-03: Die über „Das Modul <Name> wird eingebunden.“
 * definierten Abhängigkeiten bilden einen gerichteten Graphen, der
 * azyklisch sein muss und topologisch sortiert wird. Die Sortierung
 * bestimmt
 *   - die Reihenfolge der semantischen Analyse (Module, von denen andere
 *     abhängen, zuerst – ihre exportierten Funktionen/Typen müssen bekannt
 *     sein),
 *   - die Reihenfolge der Modul-Initialisierer zur Laufzeit (F-006),
 *   - die Linkreihenfolge (F-007).
 *
 * Rolle in der Pipeline
 * ---------------------
 * Nach module/Modulaufloesung, vor der Semantik.
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Klasse Abhaengigkeitsgraph
//   - Knoten = Modulindizes (aus der Modulauflösung), Kanten
//     „A bindet B ein“ (A → B) mit dem Quellbereich des Imports.
//   - Methode kanteHinzufuegen(von, nach, Bereich).
//   - Methode topologischSortieren(DiagnoseSammler) → optional Reihenfolge.
//     Reihenfolge: Abhängigkeiten VOR den abhängigen Modulen, also B vor A;
//     das Hauptprogramm steht immer zuletzt.
//     Bei Zyklus: leeres Ergebnis und Diagnose E-MOD-002 mit dem
//     vollständigen Zyklus „A → B → C → A“ (F-004).
//
// Ergebnis Initialisierungsreihenfolge
//   - Liste der Modulindizes; wird von der Semantik und vom Codegenerator
//     (Erzeugung von main: Initialisierer aller Bibliotheken in dieser
//     Reihenfolge, danach Hauptprogramm) verwendet.

// =============================================================================
// Algorithmen / Ablauf (Details in Abhaengigkeitsgraph.cpp)
// =============================================================================
//
// Kahn-Algorithmus mit deterministischer Auswahl (bei mehreren Kandidaten
// das Modul mit der kleinsten Kommandozeilen-Position zuerst), damit die
// Ausgabe reproduzierbar ist (wichtig für Tests und reproduzierbare
// Binärdateien).

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - module/Modulaufloesung liefert Knoten und Kanten.
// - semantik/SemantischeAnalyse analysiert in topologischer Reihenfolge.
// - codegen/ZwischencodeGenerator erzeugt die Aufrufe der Modul-Initialisierer.

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-004: Zyklen (Fehler vs. erlaubt bei reinen Funktionsmodulen),
//   doppelte Einbindung.
// - F-006: Ob Top-Level-Code von Bibliotheken überhaupt ausgeführt wird
//   (sonst wird die Reihenfolge nur für Analyse/Linken gebraucht).
// - F-007: Bedeutung von „Linkreihenfolge“ bei Gesamtprogramm-Übersetzung.

#endif // ABHAENGIGKEITSGRAPH_HPP

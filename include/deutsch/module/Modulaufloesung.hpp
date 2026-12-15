#ifndef MODULAUFLOESUNG_HPP
#define MODULAUFLOESUNG_HPP
/**
 * Datei:       include/deutsch/module/Modulaufloesung.hpp
 * Komponente:  module (Namensraum deutsch::module)
 *
 * Verantwortung
 * -------------
 * Ordnet jede Importanweisung („Das Modul <Name> wird eingebunden.“) einer
 * konkreten Quelldatei des aktuellen Kompilerlaufs zu und prüft das
 * Verhältnis zwischen den auf der Kommandozeile übergebenen Bibliotheken
 * und den tatsächlich eingebundenen Modulen.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Nach dem Parsen ALLER Dateien (die Importanweisungen stehen erst im AST
 * fest), vor dem Aufbau des Abhängigkeitsgraphen. Ergebnis ist eine Tabelle
 * Modul → Liste eingebundener Module, die module/Abhaengigkeitsgraph
 * sortiert.
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Struktur Modul
//   - name (aus dem Dateinamen, F-003), DateiId, Verweis auf den AST
//     (Programm-Knoten), Flag istHauptprogramm, Liste der Importe (je
//     ModulImport-Knoten: Zielname + Quellbereich für Diagnosen), nach der
//     Auflösung: Liste der Ziel-Module.
//
// Klasse Modulaufloesung
//   - Konstruktor: Quellverwaltung, Liste der geparsten Programme (Index 0 =
//     Hauptprogramm laut Kommandozeile), DiagnoseSammler.
//   - Methode loese() → Liste von Modulen mit aufgelösten Importen.
//     Meldet:
//       E-MOD-001  eingebundenes Modul nicht unter den übergebenen Dateien
//       W-MOD-001  übergebene Bibliothek wird von keinem Modul (auch nicht
//                  transitiv) eingebunden
//       Konflikt   zwei Dateien mit gleichem Modulnamen
//       Hinweis    Bibliothek bindet das Hauptprogramm ein (ungewöhnlich;
//                  führt im Graphen meist zu einem Zyklus)
//
// Exportierte Namen (Schnittstelle für die Semantik, F-005)
//   - Die Modulauflösung entscheidet NICHT über Sichtbarkeit; sie liefert
//     nur, wer wen einbindet. Die Semantik (Symboltabelle) baut daraus die
//     Sichtbarkeitsregeln auf (vorläufig: Funktionen und Strukturtypen
//     werden unqualifiziert, nicht transitiv exportiert, F-005 (a)).

// =============================================================================
// Algorithmen / Ablauf
// =============================================================================
//
// 1. Tabelle Modulname → Modul aus allen übergebenen Dateien aufbauen;
//    Duplikate melden.
// 2. Für jeden Importknoten jedes Moduls: Namen nachschlagen; fehlt er →
//    E-MOD-001 mit Hinweis auf die Kommandozeilenform
//    („deutsch Hauptprogramm.deu <Name>.deu“).
//    Eine Dateisystemsuche findet NICHT statt (F-003 (a)); sie ließe sich
//    hier später ergänzen (Suchreihenfolge: Verzeichnis des einbindenden
//    Moduls, dann Arbeitsverzeichnis).
// 3. Erreichbarkeit ab Hauptprogramm berechnen (Tiefensuche); nicht
//    erreichbare Bibliotheken → W-MOD-001. Sie werden trotzdem analysiert
//    (Fehler darin sollen gemeldet werden), aber nicht gelinkt (zu
//    entscheiden).
// 4. Doppelte Importe desselben Moduls in einer Datei → Warnung, einmal
//    zählen (F-004).

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - ast: liest ModulImport-Knoten (nur oberste Ebene; Importe in Blöcken
//   → Fehler, F-038).
// - module/Abhaengigkeitsgraph: erhält die aufgelösten Kanten.
// - semantik/Symboltabelle: verwendet die Modulliste für Sichtbarkeit.
// - treiber/Treiber: ruft auf; codegen erzeugt je Modul einen
//   Initialisierer in topologischer Reihenfolge (F-006).

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-003: Modulname ↔ Datei, Suchpfade, fehlende/überflüssige Module.
// - F-005: Sichtbarkeit (wird hier nur vorbereitet).
// - F-007: Gesamtprogramm vs. separate Kompilierung – vorläufig
//   Gesamtprogramm: alle Module eines Laufs werden gemeinsam aufgelöst.
// - F-027: „wird eingebunden/aufgerufen“-Varianten (Parser-Thema).

#endif // MODULAUFLOESUNG_HPP

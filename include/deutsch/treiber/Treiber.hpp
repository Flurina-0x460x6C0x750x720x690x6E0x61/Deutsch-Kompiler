#ifndef TREIBER_HPP
#define TREIBER_HPP
/**
 * Datei:       include/deutsch/treiber/Treiber.hpp
 * Komponente:  treiber (Namensraum deutsch::treiber)
 *
 * Verantwortung
 * -------------
 * Orchestriert einen vollständigen Kompilerlauf: ruft alle Phasen in der
 * richtigen Reihenfolge auf, reicht die Zwischenergebnisse weiter,
 * entscheidet nach jeder Phase über Abbruch und bildet den Exit-Code.
 * Der Treiber enthält selbst keine Sprachlogik.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Klammer um die gesamte Pipeline:
 *
 *   Kommandozeile
 *     → Laden + Vorprüfung (REQ-FILE-01/02/04/05) für jede Datei
 *     → Lexen + Parsen je Datei (AST pro Modul)
 *     → Modulauflösung + Abhängigkeitsgraph (REQ-FILE-03)
 *     → Semantische Analyse (in topologischer Reihenfolge)
 *     → Codegenerierung (eigener Zwischencode)
 *     → Werkzeugkette (eigener Codegenerator für x86-64, eigener Linker
 *       für ELF → native Binärdatei, NFR-01)
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Aufzählung ExitCode (Vorschlag, F-010)
//   - Erfolg = 0, Kompilierfehler = 1, Aufruffehler = 2,
//     interner Fehler = 3 (Ausnahme/Programmierfehler im Kompiler),
//     Werkzeugfehler = 4 (Laufzeitbibliothek fehlt, Linken oder Schreiben
//     der Ausgabedatei schlägt fehl).
//     (Diese Aufteilung ist durch die Exit-Codes aus NFR-04 überholt.)
//
// Klasse Treiber
//   - Konstruktor: Aufrufkonfiguration, Ausgabeströme (stdout/stderr als
//     Referenzen, damit Tests sie umleiten können).
//   - Methode ausfuehren() → ExitCode. Führt die Aktion aus der
//     Konfiguration aus (Hilfe, Version oder Kompilieren).
//   - Für Tests und Entwickleroptionen (F-001 (c)) zusätzlich einzelne
//     Phasenmethoden, die bis zu einer bestimmten Phase laufen und das
//     Zwischenergebnis zurückgeben (z. B. nurBisParser → AST-Ausgabe,
//     nurBisCodegen → Zwischencode-Text). Integrationstests verwenden
//     diese, um ohne Linken testen zu können.
//
// Freie Funktion fuehreAus(Argumentliste, Ausgabeströme) → ExitCode
//   - Bequeme Gesamtschnittstelle für main.cpp: Kommandozeile auswerten,
//     Treiber erzeugen, ausführen, Diagnosen ausgeben.

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// Hängt von allen Komponenten ab (oberste Schicht). Keine andere Komponente
// darf vom Treiber abhängen.

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-001: Ausgabedatei, Ziel.
// - F-006/F-007: Gesamtprogramm-Übersetzung, Initialisierungsreihenfolge.
// - F-010: Exit-Codes, Abbruch- vs. Sammelverhalten.

#endif // TREIBER_HPP

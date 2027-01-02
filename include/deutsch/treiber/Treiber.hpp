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
 * entscheidet an den Abbruchpunkten und liefert den Exit-Code.
 * Der Treiber enthält selbst keine Sprachlogik.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Klammer um die gesamte Pipeline:
 *
 *   Kommandozeile (REQ-CLI-01 bis REQ-CLI-05)
 *     → Laden + Vorprüfung (REQ-FILE-01/02/04 bis 08) für jede Datei
 *     → Lexen + Parsen je Datei (AST pro Modul)
 *     → Modulauflösung + Abhängigkeitsgraph (REQ-FILE-03, REQ-MOD-01 ff.)
 *     → Semantische Analyse (in der Kompilierreihenfolge)
 *     → Codegenerierung (eigener Zwischencode)
 *     → Werkzeugkette (eigener Codegenerator für x86-64, eigener Linker
 *       für ELF → native Binärdatei, NFR-01)
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Exit-Code
//   - Die Werte stehen als EXITCODE_* in diagnose/Fehlercodes.hpp (NFR-04);
//     der DiagnoseSammler bestimmt ihn aus den Familien der gesammelten
//     Fehler. Eine eigene Aufzählung gibt es hier nicht.
//
// Klasse Treiber
//   - Konstruktor: Aufrufkonfiguration, Ausgabeströme (stdout/stderr als
//     Referenzen, damit Tests sie umleiten können).
//   - Methode ausfuehren() → Exit-Code. Führt die Aktion aus der
//     Konfiguration aus (Hilfe, Version oder Kompilieren).
//   - Für Tests zusätzlich einzelne Phasenmethoden, die bis zu einer
//     bestimmten Phase laufen und das Zwischenergebnis zurückgeben (z. B.
//     nurBisParser → AST-Ausgabe, nurBisCodegen → Zwischencode-Text). Auf
//     der Kommandozeile sind sie nicht erreichbar (REQ-CLI-02).
//
// Freie Funktion fuehreAus(Argumentliste, Ausgabeströme) → Exit-Code
//   - Bequeme Gesamtschnittstelle für main.cpp: Kommandozeile auswerten,
//     Treiber erzeugen, ausführen, Diagnosen ausgeben.

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// Hängt von allen Komponenten ab (oberste Schicht). Keine andere Komponente
// darf vom Treiber abhängen.

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-001: Name und Ort der Ausgabe (REQ-CLI-05), Ziel nur Linux x86-64
//   (NFR-01).
// - F-006/F-007: Nur das Hauptprogramm wird ausgeführt (REQ-MOD-08); eine
//   Binärdatei für alles (REQ-MOD-09).
// - F-010, FF-007, FF-049, FF-076: Exit-Codes nach Familien (NFR-04); alle
//   Fehler sammeln, dann ausgeben (NFR-03).

#endif // TREIBER_HPP

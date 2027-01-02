#ifndef ZWISCHENCODEGENERATOR_HPP
#define ZWISCHENCODEGENERATOR_HPP

/**
 * @file ZwischencodeGenerator.hpp
 * @brief Komponente: codegen – öffentliche Schnittstelle der Codeerzeugung.
 *
 * Verantwortung:
 *   Übersetzt das von der semantischen Analyse gelieferte SemantischesModell
 *   (attributierter AST + Symboltabellen + aufgelöste Typen) in den eigenen
 *   Zwischencode des Kompilers (siehe src/codegen/Zwischencode.hpp). Der
 *   Zwischencode entsteht im Speicher, geplant als ein Zwischencode-Modul
 *   für das Gesamtprogramm (REQ-MOD-09, NFR-01).
 *   Es wird keine fremde Bibliothek verwendet: Zwischencode, Erzeugung des
 *   Maschinencodes und Linker sind Teil dieses Projekts (NFR-01, „Lizenz“).
 *
 * Rolle in der Pipeline:
 *   Quelle → Vorprüfung → Lexer → Parser → AST → Semantik
 *   → [ZwischencodeGenerator] → Werkzeugkette (eigener Codegenerator für
 *   x86-64 + eigener Linker für ELF) → native Binärdatei.
 *
 *   Der Generator ist die letzte Stufe, die Wissen über die Sprache hat. Er
 *   darf davon ausgehen, dass das Modell fehlerfrei ist: Alle Bezeichner sind
 *   aufgelöst, alle Typen bekannt, alle impliziten Konvertierungen als
 *   eigene Knoten (Konvertierung) eingetragen, alle Pronomen aufgelöst, die
 *   Operation von Dialogen (REQ-SEM-01) bestimmt und Konstantenfaltungen
 *   (REQ-SYN-14, REQ-SEM-03) bereits durchgeführt. Findet der Generator
 *   dennoch eine Inkonsistenz, ist das ein interner Kompilerfehler (Diagnose
 *   mit Schwere „intern“), kein Benutzerfehler.
 */

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Klasse ZwischencodeGenerator
//   - Wird mit einer Referenz auf den DiagnoseSammler und einer
//     Konfigurationsstruktur „GeneratorOptionen“ erzeugt.
//   - Öffentliche Hauptoperation „erzeugeProgramm“: nimmt das
//     SemantischesModell aller Module (Reihenfolge aus
//     module/Abhaengigkeitsgraph; innerhalb eines Zyklus die Reihenfolge
//     der Kommandozeile, REQ-MOD-10) entgegen und liefert das
//     Zwischencode-Modul (für Tests zusätzlich als Text druckbar).
//
// Struktur GeneratorOptionen
//   - Hauptmodul (die erste übergebene Datei, REQ-CLI-01): Nur sein
//     Top-Level-Code wird ausgeführt (REQ-MOD-08).
//   - Pfade der beiden Master-Tabellen für Zufallszahlen (REQ-SEM-03);
//     Tests übergeben hier eigene Tabellen.
//   Zielplattform ist nur x86-64 unter Linux (NFR-01).
//
// Ergebnis „ZwischencodeErgebnis“
//   - Zwischencode-Modul, Liste der benötigten Laufzeitfunktionen (für
//     Konsistenzprüfungen in Tests), Erfolgskennzeichen.
//
// ---------------------------------------------------------------------------
// Zusammenspiel mit anderen Komponenten
// ---------------------------------------------------------------------------
//
//   - semantik/SemantischesModell: einzige Eingabe; der Generator liest
//     Typen aus semantik/Typ und Symbole aus semantik/Symboltabelle.
//   - ast/AstBesucher: Der Generator implementiert den Besucher für alle
//     Anweisungs- und Ausdrucksknoten.
//   - codegen/Zwischencode (intern): Datenstrukturen und Erbauer des
//     Zwischencodes.
//   - codegen/Namensmangling (intern): liefert Symbolnamen.
//   - codegen/LaufzeitSchnittstelle (intern): Katalog der deu_-Funktionen
//     der Laufzeitbibliothek, die als externe Funktionen eingetragen werden.
//   - codegen/Werkzeugkette: übernimmt das Modul, erzeugt daraus mit
//     codegen/X86Codegenerator den Maschinencode und mit codegen/ElfLinker
//     die ausführbare Datei.
//   - diagnose/DiagnoseSammler: nimmt interne Fehler und die Fehler der
//     Master-Tabellen (FEHLER_MASTERTABELLE_*) entgegen.
//   - treiber/Treiber: ruft den Generator nach erfolgreicher Semantik auf.
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-001: nur x86-64 unter Linux (NFR-01).
//   - F-006, F-069: Nur das Hauptprogramm wird ausgeführt, keine
//     Initialisierung von Modulen (REQ-MOD-08, REQ-SEM-07).
//   - F-007: Gesamtprogramm in einer Binärdatei (REQ-MOD-09).
//   - F-050: Überladung nur nach Arität, eine Fassung je Funktion
//     (REQ-SYN-01).
//   - F-059: Garbage Collector (REQ-SYN-03).
//   - F-070: Laufzeitfehler ohne Ortsangabe (REQ-SEM-06).
//   Details der Abbildung stehen in src/codegen/ZwischencodeGenerator.cpp.

#endif // ZWISCHENCODEGENERATOR_HPP

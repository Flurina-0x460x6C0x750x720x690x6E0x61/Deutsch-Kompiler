#ifndef LLVMIRGENERATOR_HPP
#define LLVMIRGENERATOR_HPP

/**
 * @file LlvmIrGenerator.hpp
 * @brief Komponente: codegen – öffentliche Schnittstelle der Codeerzeugung.
 *
 * Verantwortung:
 *   Übersetzt das von der semantischen Analyse gelieferte SemantischesModell
 *   (attributierter AST + Symboltabellen + aufgelöste Typen) in LLVM-IR,
 *   das über die LLVM-C++-API im Speicher aufgebaut wird (ein LLVM-Modul
 *   für das Gesamtprogramm bzw. je Übersetzungseinheit, siehe F-007;
 *   NFR-01, FF-044).
 *
 * Rolle in der Pipeline:
 *   Quelle → Vorprüfung → Lexer → Parser → AST → Semantik → [LlvmIrGenerator]
 *   → Werkzeugkette (LLVM-Backend im Kompiler + Linker ld) → native
 *   Binärdatei.
 *
 *   Der Generator ist die letzte Stufe, die Wissen über die Sprache hat. Er
 *   darf davon ausgehen, dass das Modell fehlerfrei ist: Alle Bezeichner sind
 *   aufgelöst, alle Typen bekannt, alle impliziten Konvertierungen als
 *   eigene Knoten (bzw. Annotationen) eingetragen, alle Pronomen ersetzt,
 *   Dialog-Interpolationen (REQ-SEM-01) und Konstantenfaltungen
 *   (REQ-SEM-03) bereits durchgeführt. Findet der Generator dennoch eine
 *   Inkonsistenz, ist das ein interner Kompilerfehler (Diagnose mit
 *   Schwere „intern“), kein Benutzerfehler.
 */

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Klasse LlvmIrGenerator
//   - Wird mit einer Referenz auf den DiagnoseSammler und einer
//     Konfigurationsstruktur „GeneratorOptionen“ erzeugt.
//   - Öffentliche Hauptoperation „erzeugeProgramm“: nimmt das
//     SemantischesModell aller Module (in topologischer Reihenfolge aus
//     module/Abhaengigkeitsgraph) entgegen und liefert das LLVM-Modul
//     (für Tests und --llvm-ir zusätzlich als Text druckbar).
//   - Optionale Operation „erzeugeModul“ für einzelne Module, falls später
//     separate Kompilierung gewünscht ist (F-007, Variante b).
//
// Struktur GeneratorOptionen
//   - Zieltripel: vorerst nur Linux x86-64 (NFR-01); Windows
//     (x86_64-pc-windows-msvc) erst in einer späteren Version.
//   - Schalter für Zeileninformationen in Laufzeitfehlern (F-070).
//   - Optional: Schalter für DWARF/CodeView-Debuginformationen (später).
//   - Name des Hauptmoduls (für den Programmeinstieg, F-006/F-069).
//
// Ergebnis „IrErgebnis“
//   - LLVM-Modul, Liste der benötigten Laufzeitfunktionen (für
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
//   - codegen/IrSchreiber (intern): baut das IR über die LLVM-API auf.
//   - codegen/Namensmangling (intern): liefert Symbolnamen.
//   - codegen/LaufzeitSchnittstelle (intern): Katalog der deu_-Funktionen
//     der Laufzeitbibliothek, die per „declare“ eingebunden werden.
//   - codegen/Werkzeugkette: übernimmt das Modul, erzeugt mit LLVM die
//     Objektdatei und ruft den Linker ld.
//   - treiber/Treiber: ruft den Generator nach erfolgreicher Semantik auf
//     und gibt bei der (geplanten) Option „--llvm-ir“ das IR als Text aus.
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-001 (Zielplattform), F-006/F-069 (Programmeinstieg, Modul-
//   initialisierung), F-007 (Gesamtprogramm vs. separate Übersetzung),
//   F-050 (Funktionsinstanzen), F-059 (Speicherverwaltung), F-070
//   (Laufzeitfehler).
//   Details der Abbildung stehen in src/codegen/LlvmIrGenerator.cpp.

#endif // LLVMIRGENERATOR_HPP

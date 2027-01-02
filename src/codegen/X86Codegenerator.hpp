#ifndef X86CODEGENERATOR_HPP
#define X86CODEGENERATOR_HPP

/**
 * @file X86Codegenerator.hpp
 * @brief Komponente: codegen (intern) – eigener Codegenerator für x86-64.
 *
 * Verantwortung:
 *   Übersetzt ein Zwischencode-Modul (Zwischencode.hpp) in Maschinencode
 *   für x86-64 unter Linux (NFR-01). Der Maschinencode wird direkt als
 *   Bytefolge erzeugt; es gibt keinen Umweg über Assemblertext und keinen
 *   Aufruf eines externen Assemblers oder einer fremden Bibliothek
 *   (NFR-01, „Lizenz“: Was es nicht unter der MIT-Lizenz gibt, wird im
 *   Projekt selbst umgesetzt).
 *   Ergebnis ist ein Objektmodul im Speicher, das der ElfLinker
 *   weiterverarbeitet.
 *
 * Rolle in der Pipeline:
 *   Zwischencode → [X86Codegenerator] → Objektmodul → ElfLinker.
 *   Wird nur von der Werkzeugkette aufgerufen; nicht Teil der öffentlichen
 *   Schnittstelle (liegt deshalb unter src/, nicht unter include/).
 */

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Struktur Objektmodul (Ausgabe; wird auch vom ElfLinker verwendet)
//   - Abschnitte: Code (.text), Konstanten (.rodata), initialisierte Daten
//     (.data), nicht initialisierte Daten (.bss) – jeweils Bytefolge bzw.
//     Größe und Ausrichtung.
//   - Symbole: Name, Abschnitt, Versatz, Größe, Bindung (lokal/global),
//     „undefiniert“ für Funktionen der Laufzeitbibliothek.
//   - Verschiebungen (Relocations): Abschnitt, Versatz, Symbol, Art,
//     Addend. Es werden nur die wenigen Arten erzeugt, die der ElfLinker
//     kennt (siehe ElfLinker.hpp).
//   - Das Objektmodul bleibt im Speicher; Bibliotheken dürfen intern als
//     einzelne Objektmodule vorgehalten werden, gespeichert werden sie
//     nicht (REQ-MOD-09, NFR-01).
//
// Klasse X86Codegenerator
//   - Operation „erzeugeObjektmodul“: nimmt ein geprüftes
//     Zwischencode-Modul, liefert ein Objektmodul; Fehler sind interne
//     Kompilerfehler und gehen an den DiagnoseSammler.
//
// Klasse X86Kodierer (Hilfsklasse)
//   - Kodiert einzelne Befehle in Bytes (Präfixe, REX, Opcode, ModRM, SIB,
//     Versatz, Direktwert). Unterstützt nur die Befehle, die der
//     Codegenerator tatsächlich auswählt.
//
// ---------------------------------------------------------------------------
// Zusammenspiel mit anderen Komponenten
// ---------------------------------------------------------------------------
//
//   - codegen/Zwischencode: einzige Eingabe.
//   - codegen/LaufzeitSchnittstelle: Aufrufe von deu_-Funktionen folgen der
//     Aufrufkonvention System V AMD64, mit der auch die Laufzeitbibliothek
//     gebaut wird.
//   - codegen/ElfLinker: verarbeitet das Objektmodul.
//   - codegen/Werkzeugkette: ruft Codegenerator und Linker nacheinander auf.
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-001: nur x86-64 unter Linux, eigener Codegenerator (NFR-01).
//   - F-019: Zahlen mit 256 Bit, in Software gerechnet (REQ-SYN-01).

#endif // X86CODEGENERATOR_HPP

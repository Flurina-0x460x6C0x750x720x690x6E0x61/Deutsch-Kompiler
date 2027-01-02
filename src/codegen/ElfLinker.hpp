#ifndef ELFLINKER_HPP
#define ELFLINKER_HPP

/**
 * @file ElfLinker.hpp
 * @brief Komponente: codegen (intern) – eigener Linker für ELF (x86-64).
 *
 * Verantwortung:
 *   Verbindet das Objektmodul des Programms (X86Codegenerator.hpp) mit der
 *   Laufzeitbibliothek dieses Projekts zu einer statisch gelinkten,
 *   ausführbaren ELF-Datei für x86-64 unter Linux (NFR-01). Der Linker ist
 *   Teil des Kompilers: Es wird weder der System-Linker `ld` noch ein
 *   anderer Linker aufgerufen oder eingebunden (NFR-01, „Lizenz“).
 *   Der Linker ist kein allgemeiner Linker. Er verarbeitet nur, was der
 *   eigene Codegenerator und die eigene Laufzeitbibliothek enthalten.
 *
 * Rolle in der Pipeline:
 *   Objektmodul(e) + Laufzeitbibliothek → [ElfLinker] → Binärdatei.
 *   Wird nur von der Werkzeugkette aufgerufen; nicht Teil der öffentlichen
 *   Schnittstelle (liegt deshalb unter src/, nicht unter include/).
 */

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Klasse ElfLinker
//   - Operation „fuegeObjektmodulHinzu“: Objektmodul aus dem
//     X86Codegenerator (im Speicher).
//   - Operation „fuegeLaufzeitHinzu“: liest die Laufzeitbibliothek
//     („libdeutsch_laufzeit.a“: ar-Archiv mit verschiebbaren ELF-
//     Objektdateien, beim Bauen des Kompilers erzeugt) und wandelt ihre
//     Mitglieder in Objektmodule um.
//   - Operation „linke“: liefert die fertige ELF-Datei als Bytefolge bzw.
//     schreibt sie unter dem Ausgabenamen; Fehler gehen an den
//     DiagnoseSammler.
//
// Unterstützter Umfang
//   - Eingabe: ELF64, little-endian, x86-64, Typ „verschiebbar“ (ET_REL);
//     ar-Archive ohne dünne Mitglieder (thin archives).
//   - Ausgabe: ELF64, Typ „ausführbar“ (ET_EXEC), statisch, feste
//     Ladeadresse, Einsprungpunkt _start aus der Laufzeitbibliothek, kein
//     dynamischer Lader, keine dynamischen Abschnitte.
//   - Verschiebungsarten: R_X86_64_64, R_X86_64_PC32, R_X86_64_PLT32 (wie
//     PC32 behandelt, da statisch), R_X86_64_32, R_X86_64_32S. Weitere
//     Arten werden ergänzt, sobald der zum Bauen verwendete C++-Compiler
//     sie für die Laufzeitbibliothek erzeugt; eine unbekannte Art ist ein
//     Fehler, nie ein stilles Überspringen.
//   - Nicht unterstützt: dynamisches Linken, gemeinsam genutzte
//     Bibliotheken, Thread-lokaler Speicher, Linkerskripte,
//     Debuginformationen (werden verworfen).
//
// ---------------------------------------------------------------------------
// Zusammenspiel mit anderen Komponenten
// ---------------------------------------------------------------------------
//
//   - codegen/X86Codegenerator: liefert das Objektmodul des Programms.
//   - runtime/: Die Laufzeitbibliothek wird beim Bauen des Kompilers mit
//     dem C++-Compiler erzeugt (Bauwerkzeuge dürfen beliebig lizenziert
//     sein, NFR-01) und mit dem Kompiler installiert. Sie ist eigener Code
//     dieses Projekts (MIT) und wird ohne Standardbibliotheken übersetzt;
//     sie darf deshalb keine Symbole aus libc, libstdc++, libgcc oder
//     compiler-rt benötigen. Ein solches Symbol fällt hier als
//     „undefiniertes Symbol“ auf.
//   - codegen/Werkzeugkette: ruft den Linker auf und schreibt die Datei.
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-007: Bibliotheken werden in das eine Programm integriert, es
//     entstehen keine Bibliotheksdateien (REQ-MOD-09, REQ-CLI-05).
//   - Eigener Linker statt `ld` oder LLD (NFR-01).

#endif // ELFLINKER_HPP

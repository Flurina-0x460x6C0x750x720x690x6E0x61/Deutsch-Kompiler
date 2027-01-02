#ifndef WERKZEUGKETTE_HPP
#define WERKZEUGKETTE_HPP

/**
 * @file Werkzeugkette.hpp
 * @brief Komponente: codegen – Erzeugung der ausführbaren Datei mit dem
 *        eigenen Codegenerator und dem eigenen Linker.
 *
 * Verantwortung:
 *   Wandelt das vom ZwischencodeGenerator im Speicher aufgebaute
 *   Zwischencode-Modul in eine native, ausführbare Datei um (NFR-01):
 *     1. Prüfung des Zwischencodes,
 *     2. Erzeugung des Maschinencodes für x86-64 als Objektmodul im
 *        Speicher (codegen/X86Codegenerator),
 *     3. Linken mit der Laufzeitbibliothek zu einer ELF-Datei
 *        (codegen/ElfLinker).
 *   Alle drei Schritte laufen im Kompiler selbst. Der fertige Kompiler
 *   ruft kein externes Werkzeug auf – weder `ld` noch einen Assembler
 *   noch einen C/C++-Compiler – und bindet keine fremde Bibliothek dafür
 *   ein (NFR-01, „Lizenz“). Ein Zwischenschritt über eine andere
 *   Programmiersprache findet nicht statt.
 *
 * Rolle in der Pipeline:
 *   Letzter Schritt nach der Codeerzeugung, aufgerufen vom treiber/Treiber.
 */

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Struktur WerkzeugkettenOptionen
//   - Pfad und Name der Ausgabedatei (REQ-CLI-05: Name des Hauptprogramms
//     ohne Endung im aktuellen Verzeichnis, sonst --Name/-n und --Ziel/-z;
//     vom Treiber bereits zusammengesetzt).
//   - Zielplattform: nur x86-64 unter Linux (NFR-01).
//   - Pfad zur Laufzeitbibliothek („libdeutsch_laufzeit.a“), geplant relativ
//     zum Installationsort des Kompilers; Tests im Build-Baum setzen ihn
//     direkt in dieser Struktur.
//
// Klasse Werkzeugkette
//   - Operation „erzeugeBinaerdatei“: nimmt das Zwischencode-Modul und die
//     Optionen, liefert Erfolg/Misserfolg; Fehler werden über den
//     DiagnoseSammler gemeldet.
//
// ---------------------------------------------------------------------------
// Zusammenspiel mit anderen Komponenten
// ---------------------------------------------------------------------------
//
//   - treiber/Treiber ruft die Werkzeugkette nach dem
//     ZwischencodeGenerator auf.
//   - codegen/X86Codegenerator und codegen/ElfLinker (intern): erledigen
//     die eigentliche Arbeit.
//   - diagnose/DiagnoseSammler: nimmt Fehler entgegen, z. B. wenn die
//     Laufzeitbibliothek fehlt oder die Ausgabedatei nicht geschrieben
//     werden kann (Texte nur aus Fehlermeldungen.hpp, NFR-03).
//   - runtime/: Die Laufzeitbibliothek wird beim Bauen des Kompilers mit
//     demselben (beliebigen) C++20-Compiler erzeugt und mit dem Kompiler
//     installiert; ihr Pfad muss der Werkzeugkette bekannt sein (CMake kann
//     ihn als Kompilierzeitkonstante bereitstellen).
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-001: nur x86-64 unter Linux; Ausgabename nach dem Hauptprogramm
//     (NFR-01, REQ-CLI-05).
//   - F-007: eine einzige Binärdatei, keine gespeicherten Objektdateien
//     (REQ-MOD-09).

#endif // WERKZEUGKETTE_HPP

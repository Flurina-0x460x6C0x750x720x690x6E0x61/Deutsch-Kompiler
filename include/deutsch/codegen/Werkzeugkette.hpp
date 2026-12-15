#ifndef WERKZEUGKETTE_HPP
#define WERKZEUGKETTE_HPP

/**
 * @file Werkzeugkette.hpp
 * @brief Komponente: codegen – LLVM-Backend und Linkeraufruf.
 *
 * Verantwortung:
 *   Wandelt das vom LlvmIrGenerator im Speicher aufgebaute LLVM-Modul in
 *   eine native, ausführbare Datei um (NFR-01, FF-044):
 *     1. Optimierung mit dem Pass-Manager der statisch eingebundenen
 *        LLVM-Bibliotheken,
 *     2. Erzeugung einer Objektdatei über die LLVM-TargetMachine (im
 *        Kompiler selbst, ohne externes Programm),
 *     3. Linken mit dem System-Linker `ld` – dem einzigen externen
 *        Werkzeug unter Linux – zusammen mit den Objektdateien der
 *        Laufzeitbibliothek.
 *   Es wird weder `clang` noch `llc` noch ein anderer C/C++-Compiler
 *   aufgerufen; auf dem Rechner des Benutzers muss kein C++-Compiler
 *   installiert sein. Ein Zwischenschritt über eine andere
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
//   - Pfad/Name der Ausgabedatei (F-001: Name des Hauptprogramms ohne
//     Endung im aktuellen Verzeichnis).
//   - Zielplattform: vorerst nur Linux x86-64 (NFR-01); Windows später mit
//     dem MSVC-Linker als einziger externer Abhängigkeit.
//   - Optimierungsstufe (Standard -O2 für Benutzerprogramme).
//   - Pfad zur Laufzeitbibliothek (Objektdateien bzw. Archiv
//     „libdeutsch_laufzeit.a“); Standard: relativ zum Installationsort des
//     Kompilers, überschreibbar per Umgebungsvariable (z. B.
//     DEUTSCH_LAUFZEIT) für Tests im Build-Baum.
//   - Pfad zum Linker: Standard „ld“ aus dem PATH (Vorschlag: optional
//     überschreibbar, z. B. für Tests).
//   - Schalter „Zwischendateien behalten“ (für Fehlersuche).
//
// Klasse Werkzeugkette
//   - Operation „findeLinker“: sucht `ld` (siehe .cpp), meldet einen
//     verständlichen Fehler, wenn er fehlt.
//   - Operation „erzeugeBinaerdatei“: nimmt das LLVM-Modul und die
//     Optionen, liefert Erfolg/Misserfolg; Fehler werden über den
//     DiagnoseSammler gemeldet.
//
// ---------------------------------------------------------------------------
// Zusammenspiel mit anderen Komponenten
// ---------------------------------------------------------------------------
//
//   - treiber/Treiber ruft die Werkzeugkette nach dem LlvmIrGenerator auf.
//   - diagnose/DiagnoseSammler und diagnose/Meldungskatalog: Meldungen wie
//     „Der Linker ld wurde nicht gefunden“, „Linken fehlgeschlagen“.
//   - runtime/: Die Laufzeitbibliothek wird beim Bauen des Kompilers mit
//     demselben (beliebigen) C++20-Compiler erzeugt und mit dem Kompiler
//     installiert; ihr Pfad muss der Werkzeugkette bekannt sein (CMake kann
//     ihn als Kompilierzeitkonstante bereitstellen).
//   - LLVM: statisch gelinkte Bibliotheken (Target, CodeGen, Passes);
//     Versionsbereich siehe NFR-01.
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-001 (Ausgabename), F-007 (Bibliotheksartefakte). Backend und Linker
//   sind durch NFR-01/FF-044 festgelegt.

#endif // WERKZEUGKETTE_HPP

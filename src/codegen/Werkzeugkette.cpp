/**
 * @file Werkzeugkette.cpp
 * @brief Komponente: codegen – Ablauf von der Prüfung des Zwischencodes bis
 *        zur geschriebenen Binärdatei.
 */

#include "deutsch/codegen/Werkzeugkette.hpp"
#include "Zwischencode.hpp"
#include "X86Codegenerator.hpp"
#include "ElfLinker.hpp"

// ---------------------------------------------------------------------------
// Algorithmen / Ablauf
// ---------------------------------------------------------------------------
//
// 1. Zwischencode prüfen („pruefeModul“, Zwischencode.hpp); ein Fehler
//    dort ist ein interner Kompilerfehler.
// 2. Maschinencode erzeugen: X86Codegenerator liefert je Zwischencode-
//    Modul ein Objektmodul im Speicher. Der generierte Code ruft nur
//    deu_-Funktionen der Laufzeit auf, nie Funktionen der libc.
//    Bibliotheken dürfen dabei als einzelne Objektmodule vorgehalten
//    werden; gespeichert werden sie nicht (REQ-MOD-09, NFR-01).
// 3. Laufzeitbibliothek finden (Pfad aus den Optionen) und dem ElfLinker
//    übergeben.
// 4. Linken: ElfLinker verbindet Objektmodul(e) und die benötigten Teile
//    der Laufzeitbibliothek. Einsprungpunkt ist _start aus
//    Programmstart.cpp (eigener Startcode, KEIN crt1.o der
//    C-Bibliothek). Es werden keine libc, libstdc++ oder libm
//    eingebunden (NFR-01). Damit ist das erzeugte Programm unabhängig von
//    glibc/musl und vom C++-Compiler, mit dem der Kompiler gebaut wurde.
// 5. Ausgabedatei schreiben: zuerst unter einem nicht vorhersagbaren,
//    vorläufigen Namen im Zielordner, dann Ausführungsrechte setzen und
//    auf den endgültigen Namen umbenennen. So liegt unter dem endgültigen
//    Namen nie eine halb geschriebene Datei.
// 6. Aufräumen: Schlägt ein Schritt fehl, wird die vorläufige Datei
//    entfernt. Andere Zwischendateien legt der Kompiler nicht an; nach der
//    Kompilierung bleibt nur das ausführbare Programm zurück (REQ-MOD-09,
//    NFR-01).
//
// Es wird an keiner Stelle ein anderer Prozess gestartet.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Laufzeitbibliothek nicht gefunden: eigener Fehler (häufig bei
//     falscher Installation).
//   - Ausgabedatei nicht schreibbar / Verzeichnis existiert nicht.
//   - Ausgabename kollidiert mit einer Eingabedatei (z. B. Hauptprogramm
//     ohne Endung, F-008): Abbruch statt Überschreiben des Quelltexts.
//   - Windows: wird vorerst nicht unterstützt (NFR-01). Eine spätere
//     Unterstützung braucht einen eigenen Schreiber für PE/COFF; andere
//     Ziele → Fehler „nicht unterstützt“.
//   - Abbruch durch Signal (Ctrl+C): vorläufige Datei trotzdem entfernen
//     (RAII-Wächter und Signalbehandlung).
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-001, F-007.

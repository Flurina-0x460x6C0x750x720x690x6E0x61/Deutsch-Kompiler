/**
 * @file Werkzeugkette.cpp
 * @brief Komponente: codegen – Objekterzeugung mit LLVM und Linkeraufruf.
 */

#include "deutsch/codegen/Werkzeugkette.hpp"

// ---------------------------------------------------------------------------
// Algorithmen / Ablauf
// ---------------------------------------------------------------------------
//
// 1. LLVM-Ziel initialisieren (nur x86-64 wird eingebunden, NFR-01):
//    Zieltripel „x86_64-unknown-linux“; TargetMachine mit
//    Optimierungsstufe und Relocation-Modell (statisch oder PIE) anlegen.
//    Der generierte Code ruft nur deu_-Funktionen der Laufzeit auf, nie
//    Funktionen der libc. Das Datenlayout des Moduls muss zur TargetMachine
//    passen (setzt der LlvmIrGenerator).
// 2. Optimieren: Standard-Pipeline des neuen Pass-Managers für die
//    gewählte Stufe (u. a. mem2reg). Vorher Modul mit dem LLVM-Verifier
//    prüfen; ein Fehler dort ist ein interner Kompilerfehler.
// 3. Temporäre Dateien anlegen: eindeutiges Verzeichnis unter dem
//    temporären Systemverzeichnis (std::filesystem::temp_directory_path);
//    darin „programm.o“. Name nicht vorhersagbar (Sicherheit bei
//    gemeinsam genutzten /tmp-Verzeichnissen).
// 4. Objektdatei schreiben: TargetMachine::addPassesToEmitFile mit
//    Dateityp „Objekt“ (kein Assembler, kein Textformat).
// 5. `ld` finden: „ld“ im PATH (optional überschreibbar, siehe .hpp).
// 6. `ld` aufrufen mit: eigener Startcode der Laufzeit (Einsprungpunkt
//    _start aus Programmstart.cpp, KEIN crt1.o der C-Bibliothek), der
//    Objektdatei des Programms, den Objektdateien der Laufzeitbibliothek,
//    Ausgabename und „-static“. `ld` wird direkt aufgerufen (nicht über
//    einen Compilertreiber wie gcc/clang) und bindet daher keine libc,
//    libstdc++ oder libm ein (NFR-01). Damit ist das erzeugte
//    Programm unabhängig von glibc/musl und vom C++-Compiler, mit dem der
//    Kompiler gebaut wurde.
//    Der Prozess wird OHNE Shell gestartet (Argumentliste, kein
//    zusammengesetzter Befehlsstring), damit Dateinamen mit Leerzeichen
//    oder Sonderzeichen keine Probleme/Sicherheitslücken verursachen
//    (posix_spawn bzw. fork/exec).
// 7. stdout/stderr von `ld` einsammeln. Bei Exit-Code ≠ 0: Diagnose
//    „Erzeugung der Binärdatei fehlgeschlagen“ + Linkerausgabe als
//    Anhang. Da Objektdatei und Laufzeit vom Kompiler selbst stammen, ist
//    das fast immer ein interner Fehler; Hinweis auf Fehlerbericht.
// 8. Temporäres Verzeichnis löschen (außer „Zwischendateien behalten“).
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - `ld` nicht gefunden: klare Meldung mit Installationshinweis
//     (Paket „binutils“).
//   - Laufzeitbibliothek nicht gefunden: eigener Fehler (häufig bei
//     falscher Installation).
//   - Ausgabedatei nicht schreibbar / Verzeichnis existiert nicht.
//   - Ausgabename kollidiert mit einer Eingabedatei (z. B. Hauptprogramm
//     ohne Endung, F-008): Abbruch statt Überschreiben des Quelltexts.
//   - Windows: wird vorerst nicht unterstützt (NFR-01). Später erzeugt
//     LLVM eine COFF-Objektdatei, gelinkt wird mit dem MSVC-Linker als
//     einziger externer Abhängigkeit; andere Ziele → Fehler „nicht
//     unterstützt“.
//   - Abbruch durch Signal (Ctrl+C): temporäre Dateien trotzdem
//     aufräumen (RAII-Wächter für das Verzeichnis).
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-001, F-007.

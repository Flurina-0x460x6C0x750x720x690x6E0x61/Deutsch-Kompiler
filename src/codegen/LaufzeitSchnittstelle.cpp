/**
 * @file LaufzeitSchnittstelle.cpp
 * @brief Komponente: codegen (intern) – Tabelle der Laufzeitsignaturen.
 */

#include "LaufzeitSchnittstelle.hpp"

// ---------------------------------------------------------------------------
// Algorithmen / Ablauf
// ---------------------------------------------------------------------------
//
//   - Statische, zur Compile-Zeit des Kompilers feste Tabelle: je Eintrag
//     der Aufzählung LaufzeitFunktion eine LaufzeitSignatur. Kein
//     dynamischer Zustand.
//   - Die IR-Typen werden einheitlich gewählt:
//       int     → i64
//       double  → double
//       zeichen → i32
//       Zeiger (text, liste, feld, objekt, Dateiname, Bytes) → ptr
//         (opake Zeiger; alle laut NFR-01 unterstützten LLVM-Versionen
//          kennen nur noch opake Zeiger)
//       Zeilennummer → i32, Länge/Größe → i64, Modus/Elementart → i32
//   - Elementart- und Modus-Kennungen sind kleine Ganzzahlkonstanten, die
//     in Laufzeit.hpp als Aufzählungen (C-kompatibel) definiert werden. Die
//     Werte müssen hier identisch eingetragen werden.
//   - Die Deklaration im LLVM-Modul übernimmt der IrSchreiber; diese
//     Datei liefert nur die Daten.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Inkonsistenz zwischen Tabelle und Laufzeit führt erst beim Linken
//     (fehlendes Symbol) oder – schlimmer – zur Laufzeit (falsche
//     Aufrufkonvention) zu Fehlern. Daher geplant:
//       (1) Unit-Test, der für jede Funktion ein Mini-IR erzeugt und gegen
//           die Laufzeitbibliothek linkt;
//       (2) Kommentar-Querverweis in Laufzeit.hpp auf diese Datei.
//   - Windows x64 und System V x64 unterscheiden sich in der
//     Aufrufkonvention; da LLVM sie aus dem Zieltripel ableitet und alle
//     Parameter skalare Typen oder Zeiger sind (keine Structs per Wert),
//     ist keine Sonderbehandlung nötig.
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-019 (Breite von int).

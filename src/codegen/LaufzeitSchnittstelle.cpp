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
//   - Die Typen des Zwischencodes werden einheitlich gewählt:
//       int     → Ganzzahl, 64 Bit
//       double  → Gleitkommazahl, 64 Bit
//       zeichen → Ganzzahl, 32 Bit
//       Zeiger (text, liste, feld, objekt, Dateiname, Bytes) → Zeiger
//       Zeilennummer → 32 Bit, Länge/Größe → 64 Bit,
//       Modus/Elementart → 32 Bit
//   - Elementart- und Modus-Kennungen sind kleine Ganzzahlkonstanten, die
//     in Laufzeit.hpp als Aufzählungen (C-kompatibel) definiert werden. Die
//     Werte müssen hier identisch eingetragen werden.
//   - Den Eintrag im Zwischencode-Modul übernimmt der ZwischencodeErbauer; diese
//     Datei liefert nur die Daten.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Inkonsistenz zwischen Tabelle und Laufzeit führt erst beim Linken
//     (fehlendes Symbol) oder – schlimmer – zur Laufzeit (falsche
//     Aufrufkonvention) zu Fehlern. Daher geplant:
//       (1) Unit-Test, der für jede Funktion ein Mini-Programm erzeugt und gegen
//           die Laufzeitbibliothek linkt;
//       (2) Kommentar-Querverweis in Laufzeit.hpp auf diese Datei.
//   - Windows x64 und System V x64 unterscheiden sich in der
//     Aufrufkonvention. Vorerst wird nur System V x64 umgesetzt (Linux,
//     NFR-01); die Aufrufkonvention steht an einer Stelle im
//     X86Codegenerator. Alle Parameter sind skalare Typen oder Zeiger
//     (keine Structs per Wert).
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-019 (Breite von int).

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
//       int, double (Zahlen der Sprache, 32 Byte) → Zeiger auf den
//         Speicherplatz; Ergebnisse über den Zeiger „Ziel“ (REQ-SYN-01)
//       Text, Liste, Feld, Objekt, Dateiname, Bytes, Rahmen → Zeiger
//       Position, Zeile, Feldnummer → wie int (Zeiger)
//       Länge, Größe, Ergebnis eines Vergleichs → 64 Bit
//       Modus, Elementart, Rechenart, Warnen, Zahlenabfrage,
//         Meldungscode → 64 Bit
//     Funktionen, die einen Index ab 1 liefern (Suche, Zufallsauswahl),
//     geben ihn als 64-Bit-Zahl zurück; der generierte Code erweitert ihn
//     bei Bedarf.
//   - Die Kennungen für Elementart, Modus und Rechenart sind kleine
//     Ganzzahlkonstanten, die in Laufzeit.hpp als Aufzählungen
//     (C-kompatibel) definiert werden. Die Werte müssen hier identisch
//     eingetragen werden.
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
//   - Aufrufkonvention ist System V AMD64 (Linux, NFR-01); sie steht an
//     einer Stelle im X86Codegenerator. Alle Parameter sind 64-Bit-Zahlen
//     oder Zeiger (keine Structs per Wert).
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-019: 256 Bit je Zahl (REQ-SYN-01).

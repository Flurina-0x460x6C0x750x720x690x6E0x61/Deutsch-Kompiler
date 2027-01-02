/**
 * Datei:       src/diagnose/DiagnoseSammler.cpp
 * Komponente:  diagnose (Namensraum deutsch::diagnose)
 *
 * Verantwortung
 * -------------
 * Implementierung des DiagnoseSammlers (Schnittstelle siehe
 * include/deutsch/diagnose/DiagnoseSammler.hpp): Aufnahme, Sortierung,
 * formatierte Ausgabe und Bestimmung des Exit-Codes.
 */

#include "deutsch/diagnose/DiagnoseSammler.hpp"

// =============================================================================
// Algorithmen / Ablauf
// =============================================================================
//
// melde(Diagnose)
//   1. Deduplizierung: identische Diagnose (Meldung + Stelle + Text) nicht
//      doppelt aufnehmen. Das kann passieren, wenn ein Sub-Parser denselben
//      Blockinhalt bei Backtracking zweimal analysiert (Parser.cpp).
//      Besser ist, dass der Parser beim Backtracking Diagnosen zunächst in
//      einem temporären Sammler puffert und nur die der gewählten
//      Alternative übernimmt (siehe parser) – die Deduplizierung ist dann
//      nur ein Sicherheitsnetz. Meldungen ohne Stelle werden nicht
//      dedupliziert.
//   2. Zähler erhöhen und die Fehlerfamilie merken (NFR-04).
//
// ausgeben(stdout-Strom, stderr-Strom)
//   1. Stabil sortieren nach (Reihenfolge der Dateien auf der Kommandozeile,
//      ByteOffset); Diagnosen ohne Stelle im Quelltext zuerst. Diese
//      Reihenfolge ist geplant, die Spezifikation legt keine fest.
//      Ausnahme: Die Meldungen zu den Master-Tabellen behalten ihre
//      Eingangsreihenfolge, die REQ-SEM-03 vorschreibt.
//   2. Jede Diagnose als eine Meldung ausgeben: Präfix, Stelle und Text
//      stehen bereits in der Vorlage (Format siehe Header, NFR-03). Fehler
//      und Warnungen auf stderr, Hinweise auf stdout.
//   Ausgegeben werden nur die Meldungen; einen Quelltextausschnitt, Farben
//   oder eine Zusammenfassung sieht die Spezifikation nicht vor.
//
// exitCode()
//   - Keine Fehler → 0. Genau eine Familie → ihr Exit-Code (100–199 → 2,
//     200–299 → 3, ... 600–699 → 7). Mehrere Familien → 1. Fehler bei den
//     Master-Tabellen gehören zum Code 1 (REQ-SEM-03, NFR-04).

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - Dateiname in der Meldung: so, wie er auf der Kommandozeile angegeben
//   wurde; nur beim mehrfach übergebenen Hauptprogramm der absolute Pfad
//   (REQ-MOD-07).
// - Ausgabe immer in UTF-8.

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-010 (Format, Kanäle, NFR-03), F-011 (Spalten, NFR-02), F-072 (keine
//   Filter, REQ-CLI-02), F-074 (kein Limit, NFR-03), FF-120 (Präfixe und
//   Stelle, NFR-03).

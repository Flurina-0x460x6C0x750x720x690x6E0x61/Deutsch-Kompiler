/**
 * Datei:       src/diagnose/DiagnoseSammler.cpp
 * Komponente:  diagnose (Namensraum deutsch::diagnose)
 *
 * Verantwortung
 * -------------
 * Implementierung des DiagnoseSammlers (Schnittstelle siehe
 * include/deutsch/diagnose/DiagnoseSammler.hpp): Aufnahme, Filterung,
 * Sortierung und formatierte Ausgabe.
 */

#include "deutsch/diagnose/DiagnoseSammler.hpp"

// =============================================================================
// Algorithmen / Ablauf
// =============================================================================
//
// melde(Diagnose)
//   1. Ist die Diagnose eine Warnung und ihr Code abgeschaltet → verwerfen.
//   2. Ist warnungenAlsFehler gesetzt → Schwere auf Fehler anheben (Text
//      bleibt; Präfix wird beim Ausgeben angepasst).
//   3. Deduplizierung: identische Diagnose (Code + Bereich) nicht doppelt
//      aufnehmen. Das kann passieren, wenn ein Sub-Parser denselben
//      Blockinhalt bei Backtracking zweimal analysiert (Parser.cpp).
//      Besser ist, dass der Parser beim Backtracking Diagnosen zunächst in
//      einem temporären Sammler puffert und nur die der gewählten
//      Alternative übernimmt (siehe parser) – die Deduplizierung ist dann
//      nur ein Sicherheitsnetz.
//   4. Zähler erhöhen; Fehlerlimit prüfen.
//
// ausgeben(Strom)
//   1. Stabil sortieren nach (DateiId in Kompilierreihenfolge, ByteOffset);
//      Diagnosen ohne Bereich (Kommandozeile, Dateiprüfung) zuerst.
//   2. Für jede Diagnose:
//      a) Präfix je Schwere: „[FEHLER]: “, „[WARNUNG]: “, „[HINWEIS]: “
//         (NFR-03, FF-120).
//      b) „<Datei>:<Zeile>:<Spalte>: “, ohne Stelle im Quelltext nur
//         „<Datei>: “. Dateiname so, wie er auf der Kommandozeile
//         angegeben wurde.
//      c) Text.
//      d) Optional Quelltextausschnitt: Zeilentext aus der Quelldatei,
//         darunter eine Markierungszeile. Die Markierung muss Spalten in
//         Codepoints berücksichtigen und Tabulatoren in der Originalzeile
//         in die Markierungszeile übernehmen, damit sie bündig steht.
//      e) Hinweise eingerückt.
//   3. Zusammenfassung am Ende, z. B. „2 Fehler, 1 Warnung.“ (deutsche
//      Pluralformen beachten: „1 Fehler“, „1 Warnung“ / „2 Warnungen“).
//
// Farbe
//   - Nur wenn isatty(stderr) und keine Umgebungsvariable NO_COLOR gesetzt
//     ist; unter Windows abhängig von der Konsole (Plattformcode kapseln).

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - Bereich über mehrere Zeilen: nur die erste Zeile markieren, bis
//   Zeilenende.
// - Bereich der Länge 0 (z. B. fehlender Terminator am Dateiende): einen
//   einzelnen „^“ hinter das letzte Zeichen setzen.
// - Ausgabe auf stdout oder stderr: vorläufig stderr (F-010).
// - Ausgabe muss UTF-8 sein; unter Windows Konsole umstellen (gemeinsamer
//   Plattformcode mit der Laufzeit, F-064).

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-010 (Format/Strom), F-011 (Spalten), F-072 (Filter), F-074 (Limit).

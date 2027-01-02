/**
 * @file DiagnoseSammlerTest.cpp
 * @brief Tests für diagnose/DiagnoseSammler, diagnose/Diagnose und die
 *        Formatierung der Meldungen.
 *
 * Legende: [V:F-xxx] = Erwartung vorläufig, hängt von offener Frage ab.
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle
// ---------------------------------------------------------------------------
//
//   1. Leerer Sammler → keine Fehler, keine Warnungen, „hatFehler“ falsch.
//   2. Eine Warnung → „hatFehler“ falsch, Anzahl Warnungen 1.
//   3. Ein Fehler → „hatFehler“ wahr.
//   4. Format einer Warnung mit Position:
//      „[WARNUNG]: Programm.deu:3:5: String wird implizit in eine Zahl
//      konvertiert (UTF-8-Byte-Summe).“ – exakt laut REQ-SYN-02, NFR-03.
//   5. Format eines Fehlers mit Datei, Zeile, Spalte
//      „[FEHLER] a.deu:3:5: …“ [V:F-010].
//   6. Meldungen ohne Position (Dateiprüfung) → ohne Positionsteil.
//   7. Sortierung bei der Ausgabe: nach Datei, Zeile, Spalte, dann
//      Eingangsreihenfolge (stabil).
//   8. Fehlergrenze: nach 20 Fehlern wird abgebrochen und
//      „zu viele Fehler“ gemeldet [V:F-074].
//   9. Ausgabeziel stderr [V:F-010].
//  10. Jeder Eintrag im Meldungskatalog hat einen eindeutigen Code
//      (Prüfung über alle Einträge, F-072).
//  11. Platzhalter-Ersetzung in Meldungstexten (z. B. '<Erkannte
//      Codierung>') ersetzt alle Vorkommen korrekt, auch mit Umlauten.

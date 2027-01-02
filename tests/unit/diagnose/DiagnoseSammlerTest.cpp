/**
 * @file DiagnoseSammlerTest.cpp
 * @brief Tests für diagnose/DiagnoseSammler, diagnose/Diagnose,
 *        diagnose/Meldungskatalog und die Formatierung der Meldungen
 *        (NFR-03, NFR-04).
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
//   5. Format eines Fehlers mit Datei, Zeile, Spalte:
//      „[FEHLER]: a.deu:3:5: …“ (Doppelpunkt nach dem Präfix).
//   6. Meldungen ohne Stelle → „[FEHLER]: a.deu: …“; fremde Endung und
//      falscher Dateityp → Dateiname nur im Text.
//   7. Sortierung bei der Ausgabe: nach Datei, Zeile, Spalte, dann
//      Eingangsreihenfolge (stabil).
//   8. Keine Fehlergrenze: 100 Fehler → alle 100 werden ausgegeben.
//   9. Ausgabekanäle: Fehler und Warnungen auf stderr, Hinweise auf stdout.
//  10. Jeder Eintrag im Meldungskatalog: Präfix passt zur Schwere,
//      Fehlercode liegt im Bereich der Familie.
//  11. Platzhalter-Ersetzung in Meldungstexten ersetzt alle Vorkommen
//      korrekt, auch mit Umlauten; ein Argument „<Emma>“ wird nicht erneut
//      ersetzt.
//  12. <Anzahl> bei doppelter Übergabe: 2 → „zwei“, 12 → „zwölf“,
//      13 → „13“ (REQ-MOD-07).
//  13. Exit-Code: kein Fehler (auch mit Warnungen und Hinweisen) → 0; zwei
//      Dateifehler → 3; Dateifehler + Syntaxfehler → 1.

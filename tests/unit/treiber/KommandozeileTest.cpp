/**
 * @file KommandozeileTest.cpp
 * @brief Tests für treiber/Kommandozeile (Abschnitt 2: Compiler-Aufruf).
 *
 * Prüfmethode: Argumentliste → geparste Optionen bzw. Fehlerdiagnose; es
 * wird kein Prozess gestartet.
 *
 * Legende: [V:F-xxx] = Erwartung vorläufig, hängt von offener Frage ab.
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle
// ---------------------------------------------------------------------------
//
//   1. „deutsch --Hilfe“ und „deutsch -h“ → Aktion „Hilfe“.
//   2. „deutsch --Version“ und „deutsch -v“ → Aktion „Version“.
//   3. „deutsch --version“ → Fehler oder Alias [V:F-002].
//   3. „deutsch --hilfe → Fehler oder Alias [V:F-002].
//   4. „deutsch Haupt.deu“ → Hauptprogramm Haupt.deu, keine Bibliotheken.
//   5. „deutsch Haupt.deu Multiplikation.deu A.deu“ → Hauptprogramm +
//      zwei Bibliotheken, Reihenfolge erhalten.
//   6. „deutsch“ ohne Argumente → Fehler mit Hinweis auf --Hilfe, Exit-
//      Code 2 [V:F-002, F-010].
//   7. „deutsch --unbekannt“ → Fehler [V:F-002].
//   8. „deutsch -v Haupt.deu“ → Version hat Vorrang oder Fehler
//      [V:F-002].
//   9. Dieselbe Datei zweimal → Fehler oder Warnung [V:F-003].
//  10. Dateiname, der mit „-“ beginnt → als Option interpretiert; „--“
//      als Trenner [V:F-002].
//  11. Dateinamen mit Umlauten und Leerzeichen → unverändert übernommen.
//  12. Spätere Optionen „-o“, „--ziel“, „--zwischencode“ → noch nicht
//      unterstützt, Fehler „unbekannte Option“ [V:F-001].

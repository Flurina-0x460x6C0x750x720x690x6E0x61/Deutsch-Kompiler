/**
 * @file KommandozeileTest.cpp
 * @brief Tests für treiber/Kommandozeile (Abschnitt 2: Kompiler-Aufruf,
 *        REQ-CLI-01 bis REQ-CLI-05).
 *
 * Prüfmethode: Argumentliste → geparste Optionen bzw. Aufruffehler; es
 * wird kein Prozess gestartet. „Aufruffehler“ bedeutet: Hilfetext und
 * Exit-Code 2 (REQ-CLI-03).
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle
// ---------------------------------------------------------------------------
//
//   1. „deutsch --Hilfe“ und „deutsch -h“ → Aktion „Hilfe“, Hilfetext
//      wörtlich aus REQ-CLI-03, Exit-Code 0.
//   2. „deutsch --Version“ und „deutsch -v“ → Aktion „Version“, Ausgabe nur
//      „0.1.0“, Exit-Code 0 (REQ-CLI-04).
//   3. „deutsch --version“, „deutsch --hilfe“ → Aufruffehler (Optionen sind
//      case-sensitiv, REQ-CLI-02).
//   4. „deutsch Haupt.deu“ → Hauptprogramm Haupt.deu, keine Bibliotheken,
//      Programmname „Haupt“, Zielordner = Arbeitsverzeichnis (REQ-CLI-05).
//   5. „deutsch Haupt.deu Multiplikation.deu A.deu“ → Hauptprogramm +
//      zwei Bibliotheken, Reihenfolge erhalten.
//   6. „deutsch“ ohne Argumente → Aufruffehler, außer dem Hilfetext keine
//      Meldung.
//   7. „deutsch --Ziel bau“ ohne Quelldatei → wie Fall 6 (REQ-CLI-01).
//   8. „deutsch --unbekannt“ → Aufruffehler.
//   9. „deutsch Haupt.deu --Ziel bau --Name Programm“ und mit „-z“, „-n“ →
//      Zielordner „bau“, Programmname „Programm“.
//  10. „deutsch Haupt.deu --Ziel“ (Wert fehlt) → Aufruffehler.
//  11. Dieselbe Datei zweimal → hier kein Fehler; die Modulauflösung meldet
//      ihn (REQ-MOD-07).
//  12. Dateinamen mit Umlauten und Leerzeichen → unverändert übernommen.
//  13. „-o“, „--ziel“, „--zwischencode“ → Aufruffehler.

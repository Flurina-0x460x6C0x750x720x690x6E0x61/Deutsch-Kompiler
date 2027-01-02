/**
 * @file DateipruefungTest.cpp
 * @brief Tests für die Pre-Flight-Pipeline vorpruefung/Dateipruefung
 *        (REQ-FILE-01 bis REQ-FILE-05).
 *
 * Die Testdateien werden in einem temporären Verzeichnis erzeugt
 * (Hilfsfunktion aus TestRahmen.hpp), damit keine Binärdateien im
 * Repository liegen müssen.
 *
 * Legende: [V:F-xxx] = Erwartung vorläufig, hängt von offener Frage ab.
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle
// ---------------------------------------------------------------------------
//
// Endung (REQ-FILE-01/02)
//   1. „Programm.deu“, gültiges UTF-8 → keine Meldung.
//   2. „Programm.txt“, gültiges UTF-8 → Warnung
//      „[WARNUNG]: Programm.txt: Die Datei besitzt nicht die Endung
//      '.deu'.“, Fortsetzung.
//   3. „Programm.DEU“ → wie Fall 2 (Endung case-sensitiv) [V:F-008].
//   4. Datei ohne Endung → wie Fall 2 [V:F-008].
//
// Codierung (REQ-FILE-04)
//   5. „.deu“ in ISO-8859-1 mit „ä“ → Fehler
//      „Falsche Codierung. Es ist in '<…>' codiert und nicht in UTF-8.“,
//      Name der Codierung [V:F-009].
//   6. „.deu“ in UTF-16LE mit BOM → Fehler, Codierung „UTF-16LE“
//      (oder Binärdatei?) [V:F-008, F-009].
//   7. „.txt“ in ISO-8859-1 → Verhalten offen [V:F-008].
//
// Binärdateien (REQ-FILE-05)
//   8. Datei beginnt mit 0x7F 'E' 'L' 'F' → Fehler
//      „Falscher Dateityp. Es ist eine '<ELF>'.“ [V:F-009 Bezeichnung].
//   9. PNG-, PDF-, ZIP-Signatur → jeweils passender Typname [V:F-009].
//  10. Unbekannte Binärdaten mit NUL-Bytes → „unbekannte Binärdatei“
//      [V:F-009].
//
// Sonstiges
//  11. Nicht existierende Datei → Fehler mit Dateiname [V:F-008].
//  12. Leere Datei → gültig, ggf. Warnung [V:F-008].
//  13. Verzeichnis statt Datei → Fehler [V:F-008].
//  14. Reihenfolge: Binärdatei mit „.deu“-Endung → nur Binär-Fehler, kein
//      zusätzlicher Codierungsfehler [V:F-008].

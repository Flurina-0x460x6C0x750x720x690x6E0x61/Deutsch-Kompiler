/**
 * @file DateipruefungTest.cpp
 * @brief Tests für die Pre-Flight-Pipeline vorpruefung/Dateipruefung
 *        (REQ-FILE-01 bis REQ-FILE-08, ohne REQ-FILE-03).
 *
 * Die Testdateien werden in einem temporären Verzeichnis erzeugt
 * (Hilfsfunktion aus TestRahmen.hpp), damit keine Binärdateien im
 * Repository liegen müssen.
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle
// ---------------------------------------------------------------------------
//
// Endung (REQ-FILE-01/02)
//   1. „Programm.deu“, gültiges UTF-8 → keine Meldung.
//   2. „Programm.txt“, gültiges UTF-8 → WARNUNG_DATEIENDUNG_NICHT_DEU
//      („[WARNUNG]: Die Datei Programm.txt besitzt nicht die Endung
//      '.deu'.“), Fortsetzung.
//   3. „Programm.DEU“, „Programm.Deu“ → keine Meldung.
//   4. Datei ohne Endung → wie Fall 2.
//
// Codierung (REQ-FILE-04, REQ-FILE-06)
//   5. „.deu“ in ISO-8859-1 mit „ä“ → FEHLER_DATEI_NICHT_UTF8 mit dem
//      Dateinamen, ohne Angabe der Codierung.
//   6. „.deu“ in UTF-16LE mit BOM → FEHLER_DATEI_NICHT_UTF8, nicht
//      FEHLER_FALSCHER_DATEITYP (REQ-FILE-05).
//   7. „.txt“ in ISO-8859-1 → nur FEHLER_DATEI_NICHT_UTF8, keine Warnung zur
//      Endung.
//   8. Nirgends eingebundene Bibliothek in ISO-8859-1 → ebenfalls Fehler.
//   9. Datei mit UTF-8-BOM → gültig, BOM übersprungen.
//
// Binärdateien (REQ-FILE-05)
//  10. Datei beginnt mit 0x7F 'E' 'L' 'F' → FEHLER_FALSCHER_DATEITYP mit
//      Dateiname, ohne Angabe des Typs.
//  11. PNG-, PDF-, ZIP-Signatur → ebenso.
//  12. Unbekannte Daten mit NUL-Bytes ohne passende Signatur → kein falscher
//      Dateityp; bei ungültigem UTF-8 FEHLER_DATEI_NICHT_UTF8.
//  13. Signatur erst hinter den ersten 100 Bytes → kein falscher Dateityp.
//  14. Binärdatei mit „.deu“-Endung → nur FEHLER_FALSCHER_DATEITYP, kein
//      zusätzlicher Codierungsfehler.
//
// Zusammenspiel mit Laden, Parser und Modulauflösung
//  15. Nicht existierende Datei → FEHLER_DATEI_FEHLT; wird sie eingebunden →
//      FEHLER_EINGEBUNDENE_DATEI_FEHLT (REQ-FILE-07).
//  16. Verzeichnis statt Datei → wie Fall 15.
//  17. Datei ohne Leserechte → FEHLER_DATEI_KEINE_LESERECHTE, auch wenn sie
//      nirgends eingebunden wird.
//  18. Leere Bibliothek (0 Bytes, nur Leerraum, nur Anmerkung, nur BOM) →
//      HINWEIS_BIBLIOTHEK_LEER an 1:1 (REQ-FILE-08).
//  19. Leeres Hauptprogramm → FEHLER_KEIN_FESTER_ENDPUNKT (REQ-SEM-07).
//  20. Dateifehler in einer Bibliothek und Syntaxfehler im Hauptprogramm →
//      beide werden gemeldet, Exit-Code 1 (REQ-FILE-04, NFR-04).

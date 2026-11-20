/**
 * @file Utf8Test.cpp
 * @brief Tests für quelle/Utf8 (Dekodierung, Validierung, Zeichenklassen,
 *        Groß-/Kleinschreibung).
 *
 * Legende: [V:F-xxx] = Erwartung vorläufig, hängt von offener Frage ab.
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle
// ---------------------------------------------------------------------------
//
// Dekodierung / Validierung
//   1. „Flurina“ (ASCII) → 7 Codepoints, gültig.
//   2. „Größe“ → Codepoints G r ö ß e; Byte-Länge 7, Zeichenlänge 5.
//   3. Überlange Kodierung (0xC0 0xAF) → ungültig, Position Byte 0.
//   4. Abgeschnittene Folge am Dateiende (0xC3) → ungültig.
//   5. Surrogat-Codepoint (0xED 0xA0 0x80) → ungültig.
//   6. Codepoint > U+10FFFF → ungültig.
//   7. Latin-1-Byte 0xE4 („ä“ in ISO-8859-1) → ungültig, wird von der
//      Dateiprüfung als falsche Codierung gemeldet (REQ-FILE-04).
//   8. UTF-8-BOM am Anfang → wird erkannt und übersprungen [V:F-008].
//
// Zeichenklassen (für den Lexer, REQ-LEX-01)
//   9. Großbuchstaben: A–Z, Ä, Ö, Ü → „Bezeichneranfang“.
//  10. „ß“ ist KEIN Bezeichneranfang, aber Folgezeichen.
//  11. „_“ als Folgezeichen erlaubt [V:F-013].
//  12. „é“, „ẞ“ → nicht erlaubt [V:F-013].
//  13. Kombinierendes Trema (A + U+0308) → nicht als „Ä“ erkannt
//      [V:F-013, keine Normalisierung].
//
// Groß-/Kleinschreibung (gemeinsame Tabellen mit der Laufzeit, REQ-SYN-04)
//  14. „Flurina“ → „FLURINA“ / „flurina“.
//  15. „Müller“ → „MÜLLER“.
//  16. „Straße“ → „STRASSE“ [V:F-065].
//  17. Zahlen und Satzzeichen bleiben unverändert.
//
// Spaltenzählung (NFR-02)
//  18. Spalte nach „Größe “ = 7 (Codepoints, ab 1) [V:F-011].
//  19. Tabulator zählt als eine Spalte [V:F-011].

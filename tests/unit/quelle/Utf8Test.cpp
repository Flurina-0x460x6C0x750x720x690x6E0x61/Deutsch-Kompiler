/**
 * @file Utf8Test.cpp
 * @brief Tests für quelle/Utf8 (Dekodierung, Validierung, Zeichenklassen,
 *        Groß-/Kleinschreibung).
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
//   8. UTF-8-BOM am Anfang → wird erkannt und übersprungen (REQ-FILE-06).
//
// Zeichenklassen (für den Lexer, REQ-LEX-01)
//   9. Großbuchstaben: A–Z, Ä, Ö, Ü, ẞ → „Bezeichneranfang“, aber kein
//      Folgezeichen.
//  10. „ß“ ist KEIN Bezeichneranfang, aber Folgezeichen.
//  11. „_“ ist Folgezeichen, aber kein Bezeichneranfang.
//  12. „é“, „ñ“ → weder Bezeichneranfang noch Folgezeichen, außerhalb von
//      Strings nicht erlaubt (REQ-FILE-05).
//  13. Kombinierendes Trema (A + U+0308) → nicht als „Ä“ erkannt (keine
//      Normalisierung).
//  14. „€“, „$“, „₿“ → Währungssymbol (Synonyme.md, Abschnitt 10).
//  15. Alle sechs Anführungszeichenarten → als solche erkannt (REQ-LEX-03).
//
// Groß-/Kleinschreibung (gemeinsame Tabellen mit der Laufzeit, REQ-SYN-04)
//  16. „Flurina“ → „FLURINA“ / „flurina“.
//  17. „Müller“ → „MÜLLER“.
//  18. „Straße“ → „STRAẞE“; „STRAẞE“ → „straße“.
//  19. Zahlen und Satzzeichen bleiben unverändert.
//
// Spaltenzählung (NFR-02)
//  20. Spalte nach „Größe “ = 7 (Codepoints, ab 1).
//  21. Tabulator zählt als eine Spalte.
//  22. CRLF und LF zählen je als ein Zeilenumbruch.

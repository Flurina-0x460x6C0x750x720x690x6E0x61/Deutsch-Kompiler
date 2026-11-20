/**
 * @file LexerTest.cpp
 * @brief Tests für lexer/Lexer und lexer/Wortschatz (REQ-LEX-01 bis -06).
 *
 * Prüfmethode: Eingabetext → erwartete Folge von (Tokenart, Text, Zeile,
 * Spalte). Diagnosen werden über Code und Position verglichen.
 *
 * Legende: [V:F-xxx] = Erwartung vorläufig, hängt von offener Frage ab.
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle
// ---------------------------------------------------------------------------
//
// Bezeichner und Schlüsselwörter (REQ-LEX-01)
//   1. „Flurina ist 55.“ → WORT_GROSS(Flurina), WORT_KLEIN(ist),
//      ZAHL(55), TERMINATOR.
//   2. „Größe“, „Äpfel“, „Verkäufer“ → gültige großgeschriebene Wörter.
//   3. „Max_Muster“ → ein Wort [V:F-013].
//   4. „Wenn“, „Das“, „Eine“ am Satzanfang → Wort-Token; Einordnung als
//      Schlüsselwort erst im Parser [V:F-014].
//
// Pronomen (REQ-LEX-02)
//   5. „Flurina gibt ihren Namen aus.“ → „ihren“ als PRONOMEN-Token,
//      nicht verworfen [V:F-016].
//   6. „merkt sich“ → „sich“ wird als Teil der Phrase erkannt, nicht als
//      Pronomen [V:F-016].
//
// Zahlen (REQ-LEX-03)
//   7. „55,8“ → ZAHL(double 55,8).
//   8. „1, 2, 3, 55, 55,8 und 4“ (Beispiel 27) → sechs Zahlen, davon eine
//      double [V:F-018].
//   9. „-8“ → ZAHL(-8); „- 8“ → Fehler oder zwei Token [V:F-019].
//  10. „5000€“ (Beispiel 30) → ZAHL(5000), EINHEIT(€) [V:F-045].
//  11. „99999999999999999999“ → Fehler Literal-Überlauf [V:F-019].
//  12. „55.8“ → Fehler mit Hinweis auf das Dezimalkomma [V:F-018].
//
// Strings und Blöcke (REQ-LEX-03, -06, Abschnitt 3.3)
//  13. „Flurina heißt "Flurina".“ → ZITAT_DOPPELT(Flurina).
//  14. „'Apfel'“ (Beispiel 34) → ZITAT_EINFACH(Apfel).
//  15. Funktionskörper Beispiel 22: nach „merkt sich folgende Schritte:“
//      ein ZITAT_EINFACH mit dem gesamten Körper als Rohtext; innere
//      „"Emma"“ bleiben unverändert erhalten.
//  16. Beispiel 23 (`'Emma'` im Körper) → gezielte Fehlermeldung
//      [V:F-022].
//  17. Nicht geschlossenes Anführungszeichen → Fehler an der Position des
//      öffnenden Zeichens.
//  18. Typografische Anführungszeichen „…“ → Fehler mit Hinweis [V:F-020].
//
// Terminator (REQ-LEX-04, -05)
//  19. „Emma.txt notiert sich: "…".“ → DATEINAME(Emma.txt), kein
//      Terminator nach „Emma“.
//  20. „Anna hat den Wert 55. Bus hat den Wert 26.“ → zwei Terminatoren.
//  21. Punkt am Dateiende ohne folgenden Zeilenumbruch → Terminator.
//  22. Fehlender Punkt am Dateiende (Beispiel 26) → Warnung [V:F-026].
//  23. „"Wir sind zusammen 45.".“ → String enthält „45.“, danach
//      Terminator.
//
// Phrasen mit Satzzeichen (F-023)
//  24. „antwortet:“ → WORT(antwortet), DOPPELPUNKT [V:F-023].
//  25. „eine Liste. Auf der Liste stehen die Zahlen“ → Terminator wird
//      erzeugt; Zusammenführung erst im Parser [V:F-023].
//
// Positionen (NFR-02)
//  26. Zeilen-/Spaltenangaben nach Umlauten und CRLF korrekt [V:F-011].

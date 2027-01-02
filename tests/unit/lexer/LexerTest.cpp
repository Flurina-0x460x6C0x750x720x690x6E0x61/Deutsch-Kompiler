/**
 * @file LexerTest.cpp
 * @brief Tests für lexer/Lexer und lexer/Wortschatz (REQ-LEX-01 bis
 *        REQ-LEX-10).
 *
 * Prüfmethode: Eingabetext → erwartete Folge von (Tokenart, Text, Zeile,
 * Spalte). Diagnosen werden über die Meldung (Makroname aus
 * Fehlermeldungen.hpp) und die Position verglichen.
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle
// ---------------------------------------------------------------------------
//
// Bezeichner und Schlüsselwörter (REQ-LEX-01)
//   1. „Flurina ist 55.“ → WORT_GROSS(Flurina), WORT_KLEIN(ist),
//      ZAHL_GANZ(55), TERMINATOR.
//   2. „Größe“, „Äpfel“, „Verkäufer“ → je ein WORT_GROSS.
//   3. „Max_muster_2“ → ein WORT_GROSS; „Max_Muster“ und „HAllo“ → kein
//      einzelnes Wort (Großbuchstaben nur als erstes Zeichen).
//   4. „Wenn“, „Das“, „Eine“ am Satzanfang → WORT_GROSS mit ihrer
//      Wortklasse; die Einordnung als Schlüsselwort bzw. Artikel macht der
//      Parser (REQ-LEX-01a).
//   5. „é“, „ñ“ außerhalb von Strings und Anmerkungen → je Zeichen
//      FEHLER_ZEICHEN_NICHT_ERLAUBT; im String und in einer Anmerkung keine
//      Meldung (REQ-FILE-05).
//
// Pronomen (REQ-LEX-02)
//   6. „Flurina gibt ihren Namen aus.“ → „ihren“ als WORT_KLEIN mit der
//      Wortklasse PRONOMEN, nicht verworfen.
//   7. „merkt sich“ → „sich“ bleibt ein Token mit der Wortklasse PRONOMEN;
//      die Phrase erkennt der Parser.
//
// Zahlen (REQ-LEX-03)
//   8. „55,8“ → ZAHL_KOMMA(55,8).
//   9. „1, 2, 3, 55, 55,8 und 4“ (Beispiel 27) → sechs Zahlen, nur 55,8 ist
//      ZAHL_KOMMA.
//  10. „-8“ → ZAHL_GANZ(-8); „- 8“ → MINUS, ZAHL_GANZ(8).
//  11. Exponenten: „1e5“, „1E5“, „1e+5“, „1,0e1“, „1,5e3“ → ZAHL_GANZ;
//      „1,0e0“, „1,00e1“, „1,5e0“, „1e-5“, „10e-1“ → ZAHL_KOMMA.
//  12. „1,2,4“ → ZAHL_KOMMA(1,24) mit WARNUNG_ZAHL_MIT_MEHREREN_KOMMAS;
//      „1,2,4, 5“ → ZAHL_KOMMA(1,24), KOMMA, ZAHL_GANZ(5).
//  13. „5000€“, „5g“, „5km“, „5Kilo“, „5Jahre“ → ZAHL_GANZ, EINHEIT; „1e5m“
//      → ZAHL_GANZ(1e5), EINHEIT(m); „5 CHF“ → ZAHL_GANZ, EINHEIT(CHF).
//  14. Eine sehr lange Ziffernfolge → ZAHL_GANZ ohne Meldung des Lexers; den
//      Wertebereich prüft die Semantik (REQ-SYN-01).
//  15. „55.8“ → DATEINAME, keine Zahl (der Punkt ist kein Dezimaltrenner).
//  16. Zahlwörter „eins“ … „zwölf“ mit zahlwert; „null“ → gewöhnliches
//      WORT_KLEIN. Ordinalzahlen „ersten“, „zwölfter“, „13ten“ mit
//      zahlwert (REQ-LEX-09).
//
// Strings und Blöcke (REQ-LEX-03, Abschnitt 3.3)
//  17. Je ein ZITAT mit jeder der sechs Anführungszeichenarten, auch leer.
//  18. Mehrzeiliger String → ein ZITAT mit erhaltenem Zeilenumbruch.
//  19. „"Er sagt \"ja\"."“ → ein ZITAT; der Inhalt bleibt roh.
//  20. Funktionskörper (Beispiel 22): nach „merkt sich folgende Schritte:“
//      ein ZITAT(EINFACH) mit dem ganzen Körper; innere „"Emma"“ bleiben
//      unverändert erhalten.
//  21. Verschachtelung über alle sechs Arten → äußeres ZITAT bis zum
//      zugehörigen schließenden Zeichen; Sub-Lexer je Ebene mit
//      dateiabsoluten Positionen.
//  22. Nicht geschlossenes Anführungszeichen → Fehler an der Position des
//      öffnenden Zeichens.
//
// Leerraum (REQ-LEX-02a)
//  23. Zwei Leerzeichen zwischen Wörtern und nach dem Punkt →
//      FEHLER_ZU_VIELE_LEERZEICHEN, Spalte des zweiten Leerzeichens; fünf
//      Leerzeichen → nur eine Meldung.
//  24. Tabulator statt Leerzeichen → FEHLER_TABULATOR; Leerzeichen +
//      Tabulator → Tabulator-Meldung; zwei Leerzeichen + Tabulator →
//      Leerzeichen-Meldung; je eine Meldung.
//  25. Leerraum am Zeilenende → keine Meldung, auch nach dem Punkt.
//  26. Einrückung mit Leerzeichen und Tabulatoren in einem Block → keine
//      Meldung, unabhängig von der Anzahl.
//  27. Mehrere Leerzeichen und Tabulatoren in einem String → keine Meldung.
//  28. Zeilenumbruch im Satz → Flag nachZeilenumbruch am nächsten Token.
//
// Terminator und Dateinamen (REQ-LEX-04, REQ-LEX-05)
//  29. „Emma.txt notiert sich: "…".“ → DATEINAME(Emma.txt), kein
//      Terminator nach „Emma“.
//  30. „2.txt“, „emma.csv“, „/home/anna/Emma.txt“, „./Emma.txt“,
//      „/home/anna/Meine\ Dateien/Emma.txt“ → je ein DATEINAME.
//  31. „Multiplikation.Flurina“ → DATEINAME.
//  32. „Anna hat den Wert 55. Bus hat den Wert 26.“ → zwei Terminatoren.
//  33. Punkt am Dateiende ohne folgenden Zeilenumbruch → TERMINATOR.
//  34. Fehlender Punkt am Dateiende → kein TERMINATOR, keine Meldung des
//      Lexers (den Fehler meldet der Parser, REQ-LEX-06a).
//  35. „"Wir sind zusammen 45.".“ → ZITAT enthält „45.“, danach
//      TERMINATOR.
//
// Anmerkungen (REQ-LEX-07)
//  36. „Anmerkung: beliebiger Text #é“ → keine Token bis zum Zeilenende;
//      „Anmerkung:“ ohne Text → die nächste Zeile wird normal gelext.
//  37. „Anmerkung: "…".“ über mehrere Zeilen, je Anführungszeichenart; ohne
//      Punkt danach → Syntaxfehler.
//
// Phrasen mit Satzzeichen (REQ-LEX-10)
//  38. „antwortet:“ → WORT_KLEIN(antwortet), DOPPELPUNKT.
//  39. „eine Liste, auf dieser stehen die Zahlen“ → KOMMA als eigenes Token;
//      kein Terminator in der Phrase.
//
// Wortschatz (Synonyme.md)
//  40. Jedes Wertnomen aus Abschnitt 8 hat die richtige Kategorie, jedes
//      Schlüsselnomen aus Abschnitt 12 ist reserviert; „Listen“, „Euro“ und
//      „Regal“ sind es nicht.
//  41. „Zahl“ und „Text“ → reserviert als Wertnomen, nicht als
//      Schlüsselnomen (REQ-LEX-01).
//
// Positionen (NFR-02)
//  42. Zeilen und Spalten ab 1, Spalten in Codepoints, auch nach Umlauten;
//      CRLF zählt als ein Umbruch, ein Tabulator als eine Spalte.

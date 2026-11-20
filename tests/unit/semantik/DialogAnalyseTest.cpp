/**
 * @file DialogAnalyseTest.cpp
 * @brief Tests für semantik/DialogAnalyse (REQ-SEM-01, Beispiele 11–14).
 *
 * Prüfmethode: Quelltext → Antwortknoten im SemantischesModell als Folge
 * aus Textstücken und Ausdrücken (kanonische Textform, z. B.
 * „"Wir sind zusammen " + (Gelgia + Flurina) + "."“).
 *
 * Legende: [V:F-xxx] = Erwartung vorläufig, hängt von offener Frage ab.
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle
// ---------------------------------------------------------------------------
//
//   1. Beispiel 11 (Summe, 20 + 25 = 45) → „45“ wird durch den Ausdruck
//      A + B ersetzt [V:F-062 Erkennung der Operation].
//   2. Beispiel 12 (Differenz, Gelgia fragt: 25 − 20 = 5) → Ausdruck
//      Gelgia − Flurina (Frager − Gefragter).
//   3. Beispiel 13 (rechnet es aus) → zusätzlich Zuweisung
//      Flurina = Gelgia − Flurina vor der Ausgabe.
//   4. Beispiel 14 (Quotient, 25 / 20 = 1,25) → Ausdruck Gelgia / Flurina
//      vom Typ double [V:F-043, F-062].
//   5. Antwort ohne passende Zahl → Text unverändert, Warnung
//      [V:F-062].
//   6. Zwei passende Zahlen im Antwort-Text → nur die erste wird ersetzt
//      [V:F-062].
//   7. A = 2, B = 2, Antwort „4“ → Summe und Produkt passen;
//      Mehrdeutigkeit wird über den Fragetext aufgelöst oder gemeldet
//      [V:F-062].
//   8. Werte von A oder B nicht zur Compile-Zeit bekannt (aus Eingabe) →
//      keine Ersetzung, Warnung [V:F-062].
//   9. Antwort ohne vorherige Frage → reine Ausgabe [V:F-039].
//  10. Zahl im Antwort-Text als Teil eines Wortes („Raum45“) → keine
//      Ersetzung (nur ganze Zahlwörter).
//  11. Antwort mit Dezimalkomma „1,25“ wird als eine Zahl erkannt, nicht
//      als „1“ und „25“.

/**
 * @file DialogAnalyseTest.cpp
 * @brief Tests für semantik/DialogAnalyse (REQ-SEM-01, Beispiele 11–14).
 *
 * Prüfmethode: Quelltext → Anweisungen im SemantischesModell in
 * kanonischer Textform (z. B. „Flurina = Gelgia − Flurina“ vor der
 * Antwort) und Liste der Diagnosen.
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle
// ---------------------------------------------------------------------------
//
// Texte bleiben unverändert
//   1. Beispiel 11 (20 + 25 = 45) → „Wir sind zusammen 45.“ bleibt ein
//      Literal, keine Rechnung, keine Meldung.
//   2. Beispiel 12 → Text unverändert, keine Rechnung.
//   3. Antwort mit einer falschen Zahl („Wir sind zusammen 99.“) → ebenso
//      unverändert, keine Warnung.
//   4. Frager aus einer Eingabe (Wert unbekannt) → wie 1.
//   5. Antwort ohne vorherige Frage → reine Ausgabe, keine Meldung.
//
// „rechnet es aus“
//   6. Beispiel 13 („älter“, mit „und merkt sich das Ergebnis“) → vor der
//      Antwort Flurina = Gelgia − Flurina (Frager op Gefragter);
//      „<Flurina>“ gibt 5 aus.
//   7. Wie 6, aber ohne „und merkt sich das Ergebnis“ → Rechnung ohne
//      Ziel, Flurina bleibt 20.
//   8. Wie 7 mit „Faktor“ und einem Divisor aus einer Eingabe → Prüfung auf
//      Division durch 0 bleibt im Modell; Divisor sicher 0 →
//      FEHLER_DIVISION_DURCH_NULL.
//   9. Quotient, gemerkt in einer int-Variable → gerundet, mit
//      WARNUNG_GLEITKOMMAZAHL_IN_GANZZAHLVARIABLE.
//
// Fragewörter (Synonyme.md, Abschnitt 9)
//  10. „zusammen“ → Summe; „mal“ → Produkt; „mehr“, „größer“, „kürzer“ →
//      Differenz; „wievielmal“ → Quotient.
//  11. „Um welchen Faktor bin ich älter als du?“ → Quotient (Vorrang vor
//      der Differenz).
//  12. „Wie viel mehr sind wir zusammen?“ → Differenz (gleicher Rang, zuerst
//      genannt).
//  13. Fragewort nur als Teil eines anderen Worts („Malerin“) → zählt
//      nicht.
//
// Platzhalter
//  14. Beispiel 14: „<Gelgia durch Flurina>“ → Rechnung im Platzhalter,
//      Ergebnis double 1,25; der Pass fügt keine weitere Rechnung ein.

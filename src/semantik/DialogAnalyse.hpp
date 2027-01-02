#ifndef DIALOGANALYSE_HPP
#define DIALOGANALYSE_HPP
/**
 * ============================================================================
 *  Datei:        src/semantik/DialogAnalyse.hpp   (INTERN)
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Umsetzung des Teils von REQ-SEM-01, der Frage und Antwort zusammen
 *  betrifft:
 *   - Ordnet jeder Antwort mit „rechnet es aus“ die Frage („A fragt B:
 *     "..."“) zu, deren Gefragter antwortet.
 *   - Bestimmt die erfragte Rechenoperation aus den Fragewörtern
 *     (Synonyme.md, Abschnitt 9) und fügt die Rechnung „A op B“ (immer
 *     Frager op Gefragter) vor der Antwort ein:
 *       * mit „und merkt sich das Ergebnis“: B = A op B; ein Platzhalter
 *         „<B>“ gibt danach diesen Wert aus (Bsp. 13),
 *       * ohne diesen Zusatz: Die Rechnung wird ausgeführt, samt Prüfung
 *         auf Division durch 0, das Ergebnis wird verworfen.
 *   - Alles andere bleibt unverändert: Frage und Antwort werden als Text
 *     ausgegeben, auch eine Zahl, die dem Ergebnis der erfragten Rechnung
 *     entspricht. Gerechnet wird im Text nur in Platzhaltern.
 *
 *  Nicht Aufgabe dieses Passes: Platzhalter („<Name>“, „[Name]“, „<A durch
 *  B>“) in String-Literalen zerlegt der Parser in
 *  InterpolierteZeichenkette; unbekannte Namen darin meldet die
 *  Namensaufloesung (FEHLER_NICHT_EXISTIERENDE_VARIABLE).
 *
 *  Rolle in der Pipeline: nach Konstantenfaltung, vor Referenzanalyse. Die
 *  Werte von A und B müssen beim Kompilieren nicht bekannt sein, nur die
 *  Variablen selbst (REQ-SEM-01).
 *
 * ----------------------------------------------------------------------------
 *  Geplante Schnittstelle
 * ----------------------------------------------------------------------------
 *  - „analysiereDialoge“: Programm, TypKontext, DiagnoseSammler; fügt
 *    Berechnungen in den AST ein.
 *
 * ----------------------------------------------------------------------------
 *  Beispiele aus der Spezifikation (Erwartung)
 * ----------------------------------------------------------------------------
 *  - Bsp. 11, 12: Text ohne Platzhalter, unverändert ausgegeben.
 *  - Bsp. 13: „Wie viel älter“ → Differenz; Flurina = Gelgia − Flurina;
 *    „<Flurina>“ gibt 5 aus.
 *  - Bsp. 14: „<Gelgia durch Flurina>“ → Rechnung im Platzhalter, 1,25;
 *    dieser Pass fügt nichts ein. Mit „rechnet es aus“ gälte ebenfalls der
 *    Quotient („Faktor“ vor „älter“).
 *  - Eingabe 30 bei „Wie alt sind wir zusammen?“ / „Wir sind zusammen
 *    45.“ → Ausgabe „Wir sind zusammen 45.“
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  - Typpruefung/Typ.hpp: Typ der eingefügten Rechnung und Umwandlung in den
 *    Typ von B (der Pass läuft nach der Typpruefung).
 *  - codegen: übersetzt Frage und Antwort als Ausgaben mit abschließendem
 *    Zeilenumbruch.
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-062, FF-037, FF-069, FF-101 Text außerhalb der Platzhalter bleibt
 *        unverändert (REQ-SEM-01).
 *  FF-112, FF-124, FF-130 automatische Ersetzung und ihre Warnung entfallen
 *        (SF-183, SF-184).
 *  FF-112, FF-123 Eingaben werden nie als Platzhalter ausgewertet
 *        (REQ-SYN-18).
 *  FF-125, FF-131 ein Literal in Anführungszeichen bleibt ein String
 *        (REQ-SYN-01).
 *  Vergleichswörter zählen gleich viel wie andere Fragewörter (SF-187).
 */

#endif // DIALOGANALYSE_HPP

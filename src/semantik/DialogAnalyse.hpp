#pragma once
/**
 * ============================================================================
 *  Datei:        src/semantik/DialogAnalyse.hpp   (INTERN)
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Umsetzung von REQ-SEM-01 (Dialog-Interpolation & Berechnung):
 *   - Ordnet jeder Antwort („B antwortet: "..."“) die vorausgehende Frage
 *     („A fragt B: "..."“) zu.
 *   - Bestimmt die „erfragte Rechenoperation“ (Summe, Produkt, Differenz,
 *     Quotient).
 *   - Sucht im Antworttext eine Zahl, die exakt dem Ergebnis A op B
 *     entspricht, und ersetzt das Zahl-Literal durch den dynamischen
 *     Ausdruck (InterpolierteZeichenkette mit BinaerAusdruck).
 *   - Bei „B rechnet es aus, und antwortet:“ wird zusätzlich vor der
 *     Ausgabe die Zuweisung B = A op B eingefügt, und die interpolierte
 *     Zahl verweist auf B (Bsp. 13).
 *
 *  Rolle in der Pipeline: nach Konstantenfaltung (benötigt die Werte von A
 *  und B zur Compile-Zeit), vor Referenzanalyse.
 *
 * ----------------------------------------------------------------------------
 *  Geplante Schnittstelle
 * ----------------------------------------------------------------------------
 *  - „analysiereDialoge“: Programm, Ergebnis der Konstantenfaltung,
 *    TypKontext, DiagnoseSammler; ersetzt Knoten im AST.
 *  - Operationserkennung als austauschbare Strategie
 *    (OperationsErkennung): Variante „Schlüsselwörter im Fragetext“ und
 *    Variante „alle Operationen probieren“ (F-062 a/b), damit die
 *    Entscheidung ohne Umbau getroffen werden kann.
 *
 * ----------------------------------------------------------------------------
 *  Beispiele aus der Spezifikation (Erwartung)
 * ----------------------------------------------------------------------------
 *  - Bsp. 11: A = Gelgia (25), B = Flurina (20), „zusammen“ → Summe;
 *    „45“ → Ausdruck Gelgia + Flurina.
 *  - Bsp. 12: „Wie viel älter“ → Differenz; „5“ → Gelgia − Flurina.
 *  - Bsp. 13: wie 12 + Zuweisung Flurina = Gelgia − Flurina; Ausgabe
 *    verweist auf Flurina.
 *  - Bsp. 14: „Faktor“ → Quotient; „1,25“ → Gelgia / Flurina (double,
 *    F-043).
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  - Konstantenfaltung: Werte von A und B am Ort der Antwort.
 *  - Typpruefung-Hilfsfunktionen: Typ des eingefügten BinaerAusdrucks
 *    (Pass läuft nach der Typpruefung, typisiert eingefügte Knoten
 *    deshalb selbst über Typ.hpp).
 *  - codegen: übersetzt InterpolierteZeichenkette als Folge von
 *    Ausgabeaufrufen ohne Zeilenumbruch + abschließendem Zeilenumbruch.
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-062 (fast alle Detailregeln), F-043 (Quotiententyp), F-041 (Typ von
 *  B bei „rechnet es aus“), F-064 (Zahlformat bei Ausgabe).
 */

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
 *  Umsetzung von REQ-SEM-01 (Dialog-Interpolation & Berechnung):
 *   - Platzhalter: In den String-Literalen aller Ausgaben und beim
 *     Schreiben in Dateien werden „<Name>“, „[Name]“ und Rechnungen
 *     („<Gelgia durch Flurina>“, „<Gelgia + Flurina>“) in eine
 *     InterpolierteZeichenkette zerlegt; der Wert wird zur Laufzeit
 *     eingesetzt (FF-089, FF-101). Verdoppelte Klammern („[[“, „]]“,
 *     „<<“, „>>“) stehen für eine wörtliche Klammer. Ein unbekannter Name
 *     in Klammern ist ein Compile-Fehler („… wird eine nicht existierende
 *     Variable aufgerufen.“, in Bibliotheken mit Bibliotheksnamen, FF-116).
 *     Platzhalter gelten auch im Literal einer Eingabeaufforderung (FF-112)
 *     und in allen Argumenten von Funktionsaufrufen (FF-113); in
 *     Zuweisungen: offen (FF-125). Benutzereingaben werden nie
 *     interpretiert; Klammern darin werden escaped (Eingabe „<Paul>“ →
 *     intern „<<Paul>>“, Ausgabe „<Paul>“, FF-112; Wert für Länge,
 *     Vergleich usw.: offen, FF-123).
 *   - Ordnet jeder Antwort („B antwortet: "..."“) die vorausgehende Frage
 *     („A fragt B: "..."“) zu.
 *   - Bestimmt die „erfragte Rechenoperation“ für „B rechnet es aus, und
 *     antwortet:“: Produkt/Quotient vor Summe/Differenz, bei gleichem Rang
 *     das zuerst genannte Fragewort; Vergleichswörter („älter“ …) werden
 *     nur ignoriert, wenn ein Fragewort einer anderen Operation vorkommt,
 *     sonst bestimmen sie die Differenz; „mehr“/„weniger“ sind normale
 *     Differenz-Wörter (FF-101, FF-112). Vor der Ausgabe wird
 *     B = A op B eingefügt; „<B>“
 *     gibt diesen Wert aus (Bsp. 13).
 *   - Text außerhalb der Klammern wird unverändert ausgegeben, auch eine
 *     Zahl, die dem Ergebnis der erfragten Rechnung entspricht (FF-101).
 *     Die automatische Ersetzung eines solchen Zahl-Literals (F-062,
 *     FF-037) bleibt samt Warnung bestehen (FF-112), ändert den Text aber
 *     nicht. Warnungstext und Verhalten bei erst zur Laufzeit bekannten
 *     Werten: offen (FF-124).
 *
 *  Rolle in der Pipeline: nach Konstantenfaltung, vor Referenzanalyse.
 *  Die Werte von A und B müssen zur Compile-Zeit nicht bekannt sein; die
 *  Konstantenwerte braucht nur die automatische Ersetzung mit ihrer
 *  Warnung (FF-112).
 *
 * ----------------------------------------------------------------------------
 *  Geplante Schnittstelle
 * ----------------------------------------------------------------------------
 *  - „analysiereDialoge“: Programm, Ergebnis der Konstantenfaltung,
 *    TypKontext, DiagnoseSammler; ersetzt Knoten im AST.
 *  - Operationserkennung über die Fragewörter aus Synonyme.md,
 *    Abschnitt 9, mit den Vorrangregeln oben.
 *
 * ----------------------------------------------------------------------------
 *  Beispiele aus der Spezifikation (Erwartung)
 * ----------------------------------------------------------------------------
 *  - Bsp. 11, 12: Text ohne Platzhalter, unverändert ausgegeben.
 *  - Bsp. 13: „Wie viel älter“ → Differenz; Zuweisung Flurina = Gelgia −
 *    Flurina; „<Flurina>“ gibt den neuen Wert aus.
 *  - Bsp. 14: „<Gelgia durch Flurina>“ → Laufzeit-Rechnung 1,25 (double);
 *    Division durch 0 zur Laufzeit → Laufzeitfehler.
 *  - Eingabe 30 bei „Wie alt sind wir zusammen?“ / „Wir sind zusammen
 *    45.“ → Ausgabe „Wir sind zusammen 45.“ (FF-069, FF-101).
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  - Konstantenfaltung: Werte von A und B am Ort der Antwort (nur für die
 *    automatische Ersetzung, FF-112).
 *  - Typpruefung-Hilfsfunktionen: Typ des eingefügten BinaerAusdrucks
 *    (Pass läuft nach der Typpruefung, typisiert eingefügte Knoten
 *    deshalb selbst über Typ.hpp).
 *  - codegen: übersetzt InterpolierteZeichenkette als Folge von
 *    Ausgabeaufrufen ohne Zeilenumbruch + abschließendem Zeilenumbruch.
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  FF-123 (Wert escapeter Eingaben), FF-124 (Warnung der automatischen
 *  Ersetzung), FF-125 (Platzhalter in Zuweisungen, Typ).
 */

#endif // DIALOGANALYSE_HPP

/**
 * @file ParserTest.cpp
 * @brief Tests für parser/Parser (EBNF aus Abschnitt 3.2).
 *
 * Prüfmethode: Quelltext → AST als kanonischer Text (über ast/AstAusgabe)
 * → Vergleich mit erwartetem Text. Dadurch bleiben die Tests unabhängig
 * von internen Klassendetails.
 *
 * Legende: [V:F-xxx] = Erwartung vorläufig, hängt von offener Frage ab.
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle (je Grammatikregel mindestens ein Positiv- und ein
// Negativfall)
// ---------------------------------------------------------------------------
//
// Zuweisungen
//   1. Beispiel 1, 2, 5: „X heißt/ist <Literal|Bezeichner>“ → Zuweisung.
//   2. „Emma hat den Wert 0.“ → Zuweisung (Literal 0).
//   3. „Das Auto hat 100 km Reichweite.“ → Zuweisung mit Einheit und
//      value_noun; „Das“ als Artikel erkannt [V:F-014, F-045, F-046].
//   4. „Flurina wird nun der Wert 'Apfel' übergeben.“ (Beispiel 34).
//   5. „Äpfel, Bananen … und Trauben sind Obst.“ (Beispiel 33) → Liste
//      aus Strings oder Bezeichnern [V:F-036].
//
// Strukturen und Arrays
//   6. Beispiel 30, Zeile 1 → StrukturDefinition mit 4 Feldern
//      [V:F-028 Feldname „Namen“].
//   7. Beispiel 30, Zeile 2 → StrukturInstanziierung mit drei
//      Feldinitialisierungen in allen drei Formen von field_init.
//   8. Beispiel 30, Zeile 3 → struct_field_reassign.
//   9. Beispiel 28/29 → ArrayDefinition, ArraySchreiben; „ersten“ als
//      Ordinal akzeptiert [V:F-028]; „wo Zahlen“ [V:F-056].
//
// Rechnungen, I/O, Dialoge
//  10. Beispiel 15 → Berechnung(Produkt) mit Zusatz „sagt das Ergebnis“.
//  11. Beispiel 31 → Zufall mit Grenzen 5 und 100.
//  12. Beispiel 3/4 → EinAusgabe mit Modus GROSS/KLEIN.
//  13. Beispiel 17–19 → Eingabe mit/ohne Prompt.
//  14. Beispiel 11–13 → Frage + Antwort; „rechnet es aus, und
//      antwortet:“ [V:F-027 für „berechnet es“].
//
// Kontrollstrukturen
//  15. Beispiel 6 → WennAnweisung; „gibt er ihren Wert aus“
//      [V:F-031].
//  16. Beispiel 7 → nachgestellte Bedingung mit „dies“.
//  17. Beispiel 8 → Zählschleife mit Einzelaktion.
//  18. Beispiel 9 → Zählschleife mit Block aus zwei Anweisungen
//      (Sub-Parser), letzte ohne Punkt vor dem schließenden „"“.
//  19. Beispiel 10 → Bedingungsschleife.
//  20. Beispiele 35–39 → bis zur Klärung Syntaxfehler mit verständlicher
//      Meldung [V:F-029, F-030, F-033, F-034].
//
// Funktionen und Module
//  21. Beispiel 21 → FunktionsDefinition (Parameter Zahl1, Zahl2 laut
//      REQ-SYN-07), Aufruf; „zwei“ als Zahlwort [V:F-019].
//  22. Beispiel 22 → Parameternamen Emma/Gelgia.
//  23. Beispiel 24 → Aufruf mit „merkt sich die Zahl, welches Flurina
//      zurückgibt“; Modulimport [V:F-027 „/aufgerufen“].
//  24. Beispiel 20/25 → Einstiegspunkt erkannt.
//
// Listen und Dateien
//  25. Beispiel 27 → alle fünf Listenoperationen [V:F-023 bei „eine
//      Liste. Auf der Liste …“].
//  26. Beispiel 26 → drei Dateioperationen + Lesen.
//
// Mehrdeutigkeiten und Fehlererholung
//  27. „X ist 5.“ vs. „X ist eine Person, …“ → richtige Alternative
//      [V:F-035].
//  28. „X übergibt Y die Zahlen …“ vs. „X übergibt Y eine Liste.“
//      [V:F-035].
//  29. Zwei fehlerhafte Anweisungen hintereinander → zwei Fehler,
//      Synchronisation am Terminator [V:F-074].
//  30. Unbekanntes Verb → Fehler mit Zeile/Spalte des Verbs (NFR-02).

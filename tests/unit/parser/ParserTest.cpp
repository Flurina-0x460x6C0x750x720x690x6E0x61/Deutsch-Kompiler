/**
 * @file ParserTest.cpp
 * @brief Tests für parser/Parser (EBNF aus Abschnitt 3.2).
 *
 * Prüfmethode: Quelltext → AST als kanonischer Text (über ast/AstAusgabe)
 * → Vergleich mit erwartetem Text. Dadurch bleiben die Tests unabhängig
 * von internen Klassendetails. Die Beispielnummern verweisen auf Abschnitt 6
 * der Spezifikation; von Alternativen mit „/“ wird jede einzeln geprüft.
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle (je Grammatikregel mindestens ein Positiv- und ein
// Negativfall)
// ---------------------------------------------------------------------------
//
// Zuweisungen
//   1. Beispiel 1, 2, 5: „X heißt/ist <Literal|Bezeichner>“ → Zuweisung; ein
//      Wort ohne Anführungszeichen wird VariablenRef, nie ein String.
//   2. „Emma hat den Wert 0.“ → Zuweisung (Literal 0); „hat den Wert von
//      Paul“ und „besitzt den Wert 26“ → dieselbe Verbgruppe.
//   3. „Das Auto hat 100 km Reichweite.“ → Zuweisung mit Einheit und
//      Wertnomen; „Das“ als Artikel erkannt (REQ-LEX-01a).
//   4. „Flurina wird nun der Wert "Apfel" übergeben.“ (Beispiel 34).
//   5. Beispiel 33 → ListenZuweisung aus fünf Strings; „Anna und Paula sind
//      5.“ → Zuweisung mit PluralSubjekt (REQ-LEX-09).
//   6. „Paul hat den Wert von Emma + 2.“ → Zuweisung, dann Berechnung auf
//      Paul; „… von <Emma + 2>.“ → eine Zuweisung mit BinaerAusdruck;
//      „Paul heißt Emma + 2.“ → Verkettung (REQ-SYN-01).
//   7. „Paul ist <Emma>.“ → FEHLER_ZUWEISUNG_OHNE_WERT.
//   8. „Anna ist ein Text.“ → Deklaration; „Anna ist eine Liste.“ →
//      ListeAnlegen; „X ist minus -3.“ → Literal 3.
//   9. „Flurina hat sie in "Paul" umbenannt.“ → Umbenennung (REQ-SYN-11).
//
// Strukturen und Arrays
//  10. Beispiel 30, Satz 1 → StrukturDefinition mit vier Feldern („Namen“,
//      „Alter“, „Wohnort“, „Kontostand“).
//  11. Beispiel 30, Satz 2 → StrukturInstanz mit drei Feldinitialisierungen
//      in allen drei Formen von field_init; „5000€“ mit Einheit.
//  12. Beispiel 30, Satz 3 → FeldAenderung mit Feld „Namen“.
//  13. Beispiele 28, 29, 40 → ArrayDefinition (BUCHSTABEN, ZAHLEN,
//      ZEICHENKETTEN) und ElementZuweisung; „Eine Tafel besteht aus 5
//      Feldern.“ → eindimensionales Array trotz „Eine“.
//  14. Schreiben ohne Arrayname → Syntaxfehler; „Die Position 2 des Arrays
//      Regal ist 5.“, „Die Position 2 von der Liste Flurina ist 5.“, „Das
//      Feld Alter der Struktur Paul ist 5.“ → ElementZuweisung.
//  15. array_read und value_read → Zuweisung mit ElementZugriff.
//
// Rechnungen, I/O, Dialoge
//  16. Beispiel 15 → Berechnung(Produkt) mit Flag „sagt das Ergebnis“;
//      Beispiel 41 → Quotient mit „aus und merkt sich das Ergebnis“.
//  17. Beispiel 42 → zwei Berechnungen, die zweite mit ImplizitesErgebnis.
//  18. Syntaxfehler: „addiert A und B zusammen“, „dividiert A und B“,
//      „berechnet das Produkt A und B“ (REQ-SYN-14).
//  19. Beispiele 31, 32 → ZufallsAnweisung mit Grenzen 5 und 100 bzw. 5,0
//      und 100,0.
//  20. Beispiele 3, 4 → Ausgabe mit Schreibweise GROSS/KLEIN.
//  21. „Anna sagt: "Hallo".“ → Ausgabe; „Anna sagt "Hallo".“ und „Anna
//      sagt.“ → Syntaxfehler (REQ-SYN-18).
//  22. Beispiele 17–19 → Eingabe mit/ohne Prompt.
//  23. Beispiele 11–14 → Frage + Antwort; Beispiel 13 mit „rechnet es aus
//      und merkt sich das Ergebnis, und Flurina antwortet:“ und
//      gleichwertig „berechnet es“, ohne den Namen vor „antwortet:“ →
//      Syntaxfehler; Beispiel 14 → InterpolierteZeichenkette mit
//      BinaerAusdruck(QUOTIENT).
//  24. Platzhalter: „"<A + B * C>"“ → Punkt vor Strich; „"\<A\>"“ → reiner
//      Text; „"\q"“ → FEHLER_UNBEKANNTE_ESCAPE_SEQUENZ.
//
// Kontrollstrukturen
//  25. Beispiel 6 → Wenn mit einem Zweig; „gibt er ihren Wert aus“ →
//      Ausgabe mit PronomenRef als Subjekt.
//  26. Beispiel 7 → Ausgabe mit nachgestellter Bedingung und DiesRef.
//  27. Beispiel 8 → Schleife (DO_WHILE, ZAEHLEN_BIS) mit Einzelaktion.
//  28. Beispiel 9 → Schleife (WHILE, ZAEHLEN_BIS) mit Block aus zwei
//      Anweisungen; fehlt der letzte Punkt vor dem schließenden Zeichen →
//      FEHLER_ABSCHLIESSENDER_PUNKT_FEHLT.
//  29. Beispiel 10 → Schleife (DO_WHILE, BEDINGUNG, Vergleich ohne „als“).
//  30. Beispiel 35 → zwei Zuweisungen aus einem „und“-Satz; Wenn mit „dann“.
//  31. Beispiel 36 → drei Teile: Zweig mit Bedingung, „sonst … falls …“ mit
//      fehlendem Vergleichspartner; zweiter Satz mit PluralSubjekt
//      (DIE_ZWEI). „sonst“ ohne Bedingung nur als letzter Zweig.
//  32. Beispiele 37–39 → gleich, „den gleichen Wert wie“, ungleich, „gleich
//      groß ist wie“, „oder“; Vorrang „und“ vor „oder“, Klammern zuerst.
//  33. Beispiele 43, 44 → SchleifenSteuerung WEITER bzw. ABBRUCH, jeweils
//      mit „übersprungen“ und „abgebrochen“.
//  34. Beispiel 45 → DO_WHILE mit Verlust („verliert den Wert 2“).
//  35. Verschachtelte Blöcke in allen sechs Anführungszeichenarten; leerer
//      Block ohne Warnung (Beispiel 46, REQ-LEX-06a).
//  36. „solange dass …“ → Syntaxfehler; „Sagt Anna ihren Wert.“ am
//      Satzanfang → Syntaxfehler (Inversion, REQ-LEX-01a).
//
// Funktionen und Module
//  37. Beispiel 21 → FunktionsDefinition mit den Parametern A und B
//      (REQ-SYN-07), FunktionsRechnung mit WerteRef(ZAHLEN, 2), Aufruf.
//  38. Beispiele 22, 23 → Parameternamen Emma und Gelgia.
//  39. Beispiel 24 → Aufruf mit Ziel; im Hauptprogramm ModulImport (mit
//      „eingebunden“ und mit „aufgerufen“) und QualifizierterName.
//  40. Parameter-Phrasen: „welcher "Anna" heißt“, „wobei diese "Anna"
//      heißt“, „wobei der erste "Paul" und der dritte "Anna" heißen“ →
//      unbenannte Parameter A und B.
//  41. Benannte Argumente: „Zug werden "eins" für Zug.Bus und "zwei" für
//      Zug.Hallo übergeben.“
//  42. Beispiele 20, 25 → Einstiegspunkt erkannt.
//  43. Funktionsdefinition, Modulimport oder Einstiegspunkt in einem Block →
//      Syntaxfehler; Rückgabe außerhalb einer Funktion → Syntaxfehler.
//
// Programm- und Funktionsende (REQ-SEM-07)
//  44. Alle sechs Schreibweisen → Programmende bzw. Funktionsende.
//  45. Beliebiger Text, auch mit ungültigen Zeichen, hinter „Das Programm
//      endet hier.“ → keine Meldung, keine Knoten; ebenso „Das Programm
//      endet hier und Anna sagt 5.“.
//  46. „Das Programm endet hier.“ im Funktionskörper →
//      FEHLER_PROGRAMMENDE_IN_FUNKTION; „Die Funktion endet hier.“ außerhalb
//      → FEHLER_FUNKTIONSENDE_AUSSERHALB_FUNKTION.
//
// Listen, Bewegung und Dateien
//  47. Beispiel 27 → ListeUebergeben (sechs Elemente), ListeZeigen,
//      ListeLetztesLoeschen, ListeHinzufuegen, ListeWertHerausnehmen; die
//      Form „eine Liste, auf der die Zahlen … stehen“ ist gleichwertig.
//  48. „übergibt Emma ihre Liste“ → ListeWeitergeben; „nimmt aus sich an
//      Position 2 heraus“, „liest aus Flurina die Stelle 2“, „liest aus dem
//      Regal die Zahl 5“ → ListePositionHerausnehmen, ListeStelleLesen,
//      WertSuchen.
//  49. Befoerderung mit und ohne „immer“; „Pauls Alter wird um 1 erhöht.“ →
//      Erhoehung mit FeldZugriff (REQ-SYN-16).
//  50. Beispiel 26 → drei DateiSchreiben (ANHAENGEN, UEBERSCHREIBEN,
//      ANHAENGEN) und DateiLesen.
//
// Mehrdeutigkeiten und Fehlererholung
//  51. „X ist 5.“ vs. „X ist eine Person, …“ → längste vollständige
//      Ableitung (Abschnitt 3.2).
//  52. „X übergibt Y die Zahlen … und merkt sich …“ vs. „X übergibt Y eine
//      Liste, …“ vs. „X übergibt Y "Hallo".“.
//  53. Zwei fehlerhafte Anweisungen hintereinander → zwei Fehler; es gibt
//      keine Obergrenze (NFR-03).
//  54. Unbekanntes Verb oder Tippfehler im Verb → Syntaxfehler mit Datei,
//      Zeile und Spalte (NFR-02, NFR-04).
//  55. Zeilenumbruch im Satz, auch direkt vor einem öffnenden
//      Anführungszeichen → FEHLER_ZEILENUMBRUCH_IM_SATZ am Satzanfang;
//      Umbruch im String oder Block → keine Meldung (REQ-LEX-02a).
//  56. „anna ist 5.“ → FEHLER_VARIABLENNAME_KLEIN_GESCHRIEBEN.

/**
 * @file TyppruefungTest.cpp
 * @brief Tests für semantik/Typpruefung, semantik/Namensaufloesung,
 *        semantik/Pronomenaufloesung und semantik/Referenzanalyse
 *        (REQ-SYN-01 bis REQ-SYN-18, REQ-LEX-02, REQ-LEX-09, REQ-MOD-05).
 *
 * Prüfmethode: Quelltext → SemantischesModell; Typen von Symbolen und
 * Liste der Diagnosen werden verglichen.
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle
// ---------------------------------------------------------------------------
//
// Typinferenz (REQ-SYN-01)
//   1. „Flurina ist 55.“ → int; „Flurina heißt "Flurina".“ → str.
//   2. „Anna ist 5,0.“ → double; „Anna ist 1,5e3.“ → int; „Anna hat 5 km
//      Reichweite.“ → double; „Anna ist 20 Jahre alt.“ → int.
//   3. Beispiel 27: „1, 2, 3, 55, 55,8 und 4“ → list<double> mit Warnung.
//   4. Beispiel 33 → list<str>.
//   5. Beispiel 28 → Array aus str, Beispiel 29 → Array aus double.
//   6. Beispiel 30 → Person: Wohnort str, Alter int, Kontostand double;
//      Namen erhält zuerst den Variablennamen „Paul“.
//   7. „Emma ist eine Zahl. Emma ist "1,25".“ → double ab der Deklaration;
//      nie zugewiesen → double.
//   8. „Emma ist 5. Paul hat den Wert von Emma / 2.“ → Paul int mit Wert 2
//      und Warnung; mit „<Emma / 2>“ → double 2,5.
//   9. „Anna ist 25. Anna ist ein Text.“ →
//      FEHLER_TYPWECHSEL_BESTEHENDER_VARIABLE.
//
// Konvertierungen (REQ-SYN-02)
//  10. Beispiel 34: "Apfel" an int-Variable → 488 mit
//      WARNUNG_STRING_IN_ZAHL_BYTE_SUMME in Zeile 3; "22" →
//      WARNUNG_STRING_IN_ZAHL.
//  11. Beispiel 2: „Paul heißt Flurina.“ → "55" mit
//      WARNUNG_ZAHL_BEI_HEISST_IN_TEXT; „Paul heißt Flurina + 2.“ → "552",
//      eine Warnung.
//  12. int an double-Variable → ohne Warnung; 2,5 an int → 2 und 3,5 → 4,
//      jeweils mit Warnung.
//  13. Einzelwert an Strukturvariable → FEHLER_EINZELWERT_FUER_STRUKTUR.
//  14. String aus einer Eingabe als Zahl → keine Warnung des Kompilers,
//      Kennzeichen für die Warnung zur Laufzeit.
//
// Rechnen mit Texten (REQ-SYN-14)
//  15. "Anna" + "Paul" → str; "Anna" + 2 → Zahl 384; "22" + "3" → "223".
//  16. "Paul" − "Anna" → Zahl 20; "22" mal 3 → Zahl 66; "22b" mal 3 → str.
//  17. „multipliziert diese zwei Texte“ mit einer Zahl unter den Werten →
//      FEHLER_MULTIPLIZIERT_DIESE_TEXTE_ZAHL.
//
// Namen und Scopes
//  18. Lesen einer unbekannten Variable → Fehler (REQ-SYN-09).
//  19. Name zugleich Funktion und Variable → Fehler (REQ-SYN-01).
//  20. Zwei Funktionen „Flurina“ mit 2 und 3 Parametern → erlaubt; zwei mit
//      gleicher Arität und verschiedenen Typen → Fehler.
//  21. Zu viele/zu wenige Argumente → FEHLER_ZU_VIELE_PARAMETER,
//      FEHLER_ZU_WENIGE_PARAMETER.
//  22. Variable im Schleifenblock definiert, danach gelesen → Fehler; in der
//      Bedingung einer do-while-Schleife → erlaubt (REQ-SYN-08).
//  23. Parameter mit dem Namen einer Top-Level-Variable →
//      FEHLER_TOP_LEVEL_VARIABLE_ERNEUT_DEFINIERT.
//  24. „Paul“ und „Pauls“ als Variablen → Fehler (REQ-LEX-09).
//  25. A.B.Flurina → FEHLER_AUFRUF_UEBER_ZYKLUS (REQ-MOD-10).
//
// Funktionen (REQ-SYN-07)
//  26. Beispiel mit „vier Parameter“ aus REQ-SYN-07 → Anna int, Auto double,
//      Haus double, Baum str, Rückgabetyp void.
//  27. Beispiele 21–25: Parameter ohne Zuweisung → double.
//  28. Zuordnung nach Typen: (int, int, double, str, int, str) mit den
//      Argumenten (int, int, int, double, str, str) → ohne Umwandlung.
//  29. Aufruf vor der Definition → Fehler; Rekursion ohne veränderte
//      Variable in einer Wenn-Bedingung → Fehler.
//  30. Unbenannte Parameter: „A“, „B“ …; Namen aus Blacklist.txt und
//      reservierte Wörter („Es“) werden übersprungen.
//
// Pronomen, Wertnomen, Plural-Subjekte (REQ-LEX-02, REQ-SYN-10, REQ-LEX-09)
//  31. „Emma sagt seinen Wert.“ (falsches Genus) → keine Meldung.
//  32. „Paul sagt sein Alter.“ bei Struktur Person → Feldzugriff Alter.
//  33. „Paul sagt sein Tank.“ (kein Feld, kein Wertnomen) →
//      FEHLER_UNBEKANNTER_BEZEICHNER.
//  34. „Flurina ist 55. Flurina sagt ihren Namen.“ →
//      WARNUNG_ZAHL_FUER_WERTNOMEN_IN_TEXT mit „Name“.
//  35. Beispiel 36: „die zwei“ → Anna und Paula; ohne zwei Variablen im
//      Block → FEHLER_PLURAL_SUBJEKT_KEINE_ZWEI_VARIABLEN.
//
// Referenzen (REQ-SYN-03)
//  36. Beispiel 27: „Flurina zeigt Emma diese Liste.“ → Referenz;
//      „übergibt“ → tiefe Kopie.
//  37. „Emma schenkt Flurina ihre Liste.“ → Emma danach leer; Liste direkt
//      in der Anweisung → nicht geleert.
//  38. Äußere Referenz auf eine lokale Liste → Kopie am Scope-Ende.
//
// Vergleiche / Schleifen
//  39. Vergleich str mit int („größer“) → Umwandlung mit Warnung; „länger“
//      mit zwei Strings → Länge, ohne Warnung (REQ-SYN-15).
//  40. Zählschleife über double-Variable → erlaubt, Schrittweite 1,0
//      (REQ-SEM-02).
//  41. Beispiel 10 (Variable im Körper nie verändert, kein „bis“/„als“) →
//      Warnung.
//
// Bewegung (REQ-SYN-16)
//  42. Beispiel 9: 2 km auf int-Variable → Warnung; ganze Liste erhöhen →
//      FEHLER_GANZE_LISTE_ERHOEHT; „immer“ außerhalb einer Schleife →
//      FEHLER_IMMER_AUSSERHALB_SCHLEIFE.

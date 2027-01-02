/**
 * @file KonstantenfaltungTest.cpp
 * @brief Tests für semantik/Konstantenfaltung (REQ-SEM-03, REQ-SEM-07,
 *        REQ-SYN-01, REQ-SYN-02, REQ-SYN-12 bis REQ-SYN-14).
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle
// ---------------------------------------------------------------------------
//
// Zufallsgrenzen (REQ-SEM-03)
//   1. „zwischen 5 und 100“ (Beispiel 31) → effektiver Bereich [6, 99],
//      keine Faltung.
//   2. „zwischen 5 und 7“ → konstante Faltung zu 6.
//   3. „zwischen 5 und 6“ → FEHLER_ZUFALL_KEINE_GANZZAHL_IM_BEREICH.
//   4. „zwischen 7 und 5“ und „zwischen 5 und 5“ → derselbe Fehler, Grenzen
//      in der geschriebenen Reihenfolge.
//   5. „zwischen 5,0 und 100,0“ (Beispiel 32) → double, effektiv
//      [5,0 + 10^-70, 100,0 − 10^-70].
//   6. „zwischen 5,0 und 5,2“ → gültig (Breite genau 0,2); „zwischen 5,0
//      und 5,1“ → FEHLER_ZUFALL_BEREICH_ZU_SCHMAL.
//   7. „zwischen 5,0 und 7,0“ → keine Faltung bei double.
//   8. Gemischte Grenzen „zwischen 5 und 7,5“ → double; „zwischen 5 und
//      5,1“ → FEHLER_ZUFALL_BEREICH_ZU_SCHMAL.
//   9. Negative Grenzen „zwischen -10 und -8“ → Faltung zu −9.
//
// Bekannte und unbekannte Werte
//  10. „Flurina ist 20. Gelgia ist 25.“ → Werte bekannt; nach
//      „Flurina fragt nach einer Zahl.“ → Wert unbekannt.
//  11. Nach einer Schleife oder einem Zweig mit unbekannter Bedingung →
//      dort veränderte Variablen unbekannt.
//  12. Byte-Summe: "Apfel" → 65+112+102+101+108 = 488; "Ä" → 195+132 = 327;
//      "Anna" → 382; " e5 " → 218; "   " → 0.
//  13. Top-Level-Variable einer Bibliothek („Anna ist 5.“) → Wert 0 bis zur
//      ersten ausgeführten Zuweisung (REQ-SYN-08).
//
// Fehler, die beim Kompilieren feststehen
//  14. Division durch 0 (Literal oder bekannte Variable) →
//      FEHLER_DIVISION_DURCH_NULL; Divisor aus Eingabe → keine Meldung.
//  15. Überlauf einer Ganzzahl- bzw. Kommazahlrechnung → Fehler.
//  16. „Anna ist -5. Max rechnet Anna mal "Ich" …“ →
//      FEHLER_TEXT_WENIGER_ALS_NULL_MAL, auch wenn Anna danach 6 wird.
//  17. Position 4 einer Liste mit 3 Elementen, fehlender Wert beim Lesen und
//      beim Herausnehmen, Löschen und „wählt … aus“ bei leerer Liste → je
//      der passende Fehler.
//
// Erreichbarkeit (REQ-SEM-03, REQ-SEM-07)
//  18. Zufall nur in einem Zweig mit sicher falscher Bedingung, in einer nie
//      aufgerufenen Funktion oder hinter einer sicheren Endlosschleife →
//      keine Werte-Arrays.
//  19. Zufall in einem Zweig, der von einer Eingabe abhängt, im Körper einer
//      do-while-Schleife oder in einer über zwei Funktionen aufgerufenen
//      Funktion → beide Werte-Arrays.

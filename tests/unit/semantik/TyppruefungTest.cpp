/**
 * @file TyppruefungTest.cpp
 * @brief Tests für semantik/Typpruefung, semantik/Namensaufloesung und
 *        semantik/Pronomenaufloesung (REQ-SYN-01, -02, -03, REQ-LEX-02).
 *
 * Prüfmethode: Quelltext → SemantischesModell; Typen von Symbolen und
 * Liste der Diagnosen werden verglichen.
 *
 * Legende: [V:F-xxx] = Erwartung vorläufig, hängt von offener Frage ab.
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle
// ---------------------------------------------------------------------------
//
// Typinferenz (REQ-SYN-01)
//   1. „Flurina ist 55.“ → int; „Flurina heißt "Flurina".“ → str.
//   2. „Anna ist 5,0.“ → double [V:F-041].
//   3. Beispiel 27: „1, 2, 3, 55, 55,8 und 4“ → list<double>.
//   4. Beispiel 33 → list<str> [V:F-036].
//   5. Beispiel 28 → array<zeichen>, Beispiel 29 → array<int> [V:F-056].
//   6. Beispiel 30 → struct Person mit Feldtypen aus Instanziierung
//      [V:F-040, F-053].
//
// Konvertierungen (REQ-SYN-02)
//   7. Beispiel 34: str an int-Variable → Warnung
//      „[WARNUNG]: <Datei>:2:<Spalte>: String wird implizit in eine Zahl
//      konvertiert (UTF-8-Byte-Summe).“ und Konvertierungsknoten im Modell.
//   8. Zahl an str-Variable → Konvertierung ohne Warnung.
//   9. int an double-Variable → implizit [V:F-041]; double an int →
//      Warnung [V:F-041].
//  10. Einzelwert an Strukturvariable → erstes kompatibles Feld + Warnung
//      (REQ-SYN-02); kein kompatibles Feld → Fehler [V:F-054].
//
// Namen und Scopes
//  11. Verwendung einer unbekannten Variable („Paul sagt seinen Namen.“
//      ohne Deklaration) → Fehler [V:F-048].
//  12. Funktionsname als Variable verwenden → Fehler (REQ-SYN-01)
//      [V:F-049].
//  13. Überladung: zwei Funktionen „Flurina“ mit 2 und 3 Parametern →
//      erlaubt; zwei mit gleicher Arität → Fehler [V:F-050].
//  14. Aufruf mit falscher Argumentanzahl → Fehler [V:F-051].
//  15. Variable im Schleifenblock deklariert, danach verwendet → erlaubt
//      [V:F-047].
//
// Pronomen (REQ-LEX-02)
//  16. „Emma sagt seinen Wert.“ (falsches Genus) → keine Meldung.
//  17. „Paul sagt sein Alter.“ bei struct Person → Feldzugriff Alter
//      [V:F-015, F-017].
//  18. „Paul sagt sein Tank.“ (Feld existiert nicht) → Fehler oder
//      Zeiger-Fallback [V:F-017].
//
// Referenzen (REQ-SYN-03)
//  19. Beispiel 27: „Flurina zeigt Emma diese Liste.“ → Emma ist Alias
//      von Flurina; „übergibt“ → tiefe Kopie [V:F-058].
//
// Vergleiche / Schleifen
//  20. Vergleich str mit int → Fehler oder Konvertierung [V:F-032].
//  21. Zählschleife über double-Variable → Fehler [V:F-060].
//  22. Bedingungsschleife, deren Variable im Körper nie verändert wird
//      (Beispiel 10) → Warnung „Endlosschleife“ [V:F-060].

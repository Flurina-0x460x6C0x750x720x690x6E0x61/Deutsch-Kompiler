/**
 * @file LlvmIrGeneratorTest.cpp
 * @brief Tests für codegen/LlvmIrGenerator, IrSchreiber, Namensmangling
 *        und LaufzeitSchnittstelle.
 *
 * Prüfmethode: Kleine Quelltexte → IR-Text; geprüft werden charakteristische
 * Ausschnitte (enthält Aufruf X, enthält Vergleich Y) statt des gesamten
 * Textes, damit Formatänderungen nicht alle Tests brechen. Zusätzlich
 * Gültigkeitsprüfung jedes erzeugten Moduls mit dem LLVM-Verifier (im
 * Kompiler eingebunden, kein externes Werkzeug nötig).
 *
 * Legende: [V:F-xxx] = Erwartung vorläufig, hängt von offener Frage ab.
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle
// ---------------------------------------------------------------------------
//
// Grundgerüst
//   1. Leeres Programm → enthält „main“, Aufrufe deu_programmstart und
//      deu_programmende, Zieltripel des Hosts.
//   2. Nur verwendete Laufzeitfunktionen werden deklariert.
//   3. Zwei Module → Initialisierer in topologischer Reihenfolge
//      [V:F-006].
//
// Anweisungen
//   4. Beispiel 1 → String-Konstante „Flurina“, Aufruf deu_ausgabe_text.
//   5. Beispiel 3 → Ausgabemodus GROSS.
//   6. Beispiel 8 → Schleife mit Vergleich „kleiner gleich“ und Inkrement
//      um 1 am Ende des Rumpfs (REQ-SEM-02).
//   7. Beispiel 10 → Schleife ohne Inkrement [V:F-032].
//   8. Beispiel 15 → Multiplikation i64.
//   9. Quotient zweier int → double-Division + Prüfung auf 0 [V:F-043].
//  10. Beispiel 21 → Funktion mit zwei Parametern, Rückgabe [V:F-050].
//  11. Beispiel 27 → deu_liste_tiefe_kopie für „übergibt“, nur
//      deu_behalte für „zeigt“ [V:F-058].
//
// IrSchreiber
//  12. String mit Umlauten → Hex-Escapes, Bytelänge korrekt.
//  13. double-Konstante 0,1 → exakte Hexdarstellung.
//  14. Code nach „ret“ → neuer Block, IR bleibt gültig.
//
// Namensmangling
//  15. „Verkäufer“ und „Verkaeufer“ → unterschiedliche Symbole.
//  16. Überladene Funktionen (2 und 3 Parameter) → unterschiedliche
//      Symbole [V:F-050].
//  17. Kein erzeugter Name beginnt mit „deu_“.
//
// Konsistenz Kompiler ↔ Laufzeit
//  18. Für jede LaufzeitFunktion wird ein Mini-Programm erzeugt und gegen
//      die Laufzeitbibliothek gelinkt (benötigt nur `ld`; fehlt er, wird
//      der Test als „übersprungen“ gemeldet).
//
// Fehlerort (F-070)
//  19. Aufrufe, die fehlschlagen können, erhalten Dateiname und Zeile als
//      letzte Argumente.

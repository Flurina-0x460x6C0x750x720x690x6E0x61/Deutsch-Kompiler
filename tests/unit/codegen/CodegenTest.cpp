/**
 * @file CodegenTest.cpp
 * @brief Tests für codegen/ZwischencodeGenerator, Zwischencode,
 *        X86Codegenerator, ElfLinker, Namensmangling und
 *        LaufzeitSchnittstelle.
 *
 * Prüfmethode: Kleine Quelltexte → Zwischencode als Text; geprüft werden
 * charakteristische Ausschnitte (enthält Aufruf X, enthält Vergleich Y)
 * statt des gesamten Textes, damit Formatänderungen nicht alle Tests
 * brechen. Zusätzlich Gültigkeitsprüfung jedes erzeugten Moduls mit dem
 * eigenen Prüfer des Zwischencodes. Codegenerator und Linker werden an
 * Bytefolgen und an ausgeführten Mini-Programmen geprüft. Es wird kein
 * externes Werkzeug benötigt.
 *
 * Legende: [V:F-xxx] = Erwartung vorläufig, hängt von offener Frage ab.
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle
// ---------------------------------------------------------------------------
//
// Grundgerüst
//   1. Leeres Programm → enthält den Programmeinstieg mit Aufrufen
//      deu_programmstart und deu_programmende.
//   2. Nur verwendete Laufzeitfunktionen werden als extern eingetragen.
//   3. Zwei Module → Initialisierer in topologischer Reihenfolge
//      [V:F-006].
//
// Anweisungen
//   4. Beispiel 1 → String-Konstante „Flurina“, Aufruf deu_ausgabe_text.
//   5. Beispiel 3 → Ausgabemodus GROSS.
//   6. Beispiel 8 → Schleife mit Vergleich „kleiner gleich“ und Inkrement
//      um 1 am Ende des Rumpfs (REQ-SEM-02).
//   7. Beispiel 10 → Schleife ohne Inkrement [V:F-032].
//   8. Beispiel 15 → Multiplikation von Ganzzahlen.
//   9. Quotient zweier int → Gleitkommadivision + Prüfung auf 0 [V:F-043].
//  10. Beispiel 21 → Funktion mit zwei Parametern, Rückgabe [V:F-050].
//  11. Beispiel 27 → deu_liste_tiefe_kopie für „übergibt“, nur
//      deu_behalte für „zeigt“ [V:F-058].
//
// Zwischencode
//  12. String mit Umlauten → Hex-Escapes in der Textform, Bytelänge
//      korrekt.
//  13. Gleitkommakonstante 0,1 → exaktes Bitmuster.
//  14. Code nach einer Rückgabe → neuer Block, Zwischencode bleibt gültig.
//  15. Prüfer: Block ohne Abschlussbefehl, unbekanntes Sprungziel und
//      unpassende Typen werden erkannt.
//
// X86Codegenerator
//  16. Kodierer: ausgewählte Befehle (mov, add, imul, cmp, jcc, call, ret,
//      addsd, cvtsi2sd) → erwartete Bytefolgen, auch mit r8–r15 (REX).
//  17. Direktwert außerhalb von 32 Bit → mov mit 64-Bit-Direktwert.
//  18. Aufruf mit mehr als sechs Ganzzahlargumenten → Rest auf dem Stapel,
//      Stapel vor dem call auf 16 Bytes ausgerichtet.
//  19. Sprungziele innerhalb einer Funktion sind nach dem zweiten
//      Durchlauf eingetragen; Aufrufe erzeugen Verschiebungen.
//
// ElfLinker
//  20. Ein Objektmodul mit _start → gültige ELF-Datei (Kopf, Segmente,
//      Einsprungadresse); Programm läuft und endet mit dem erwarteten
//      Exit-Code.
//  21. Jede unterstützte Verschiebungsart → erwarteter Wert an der Stelle.
//  22. Undefiniertes Symbol, doppelt definiertes Symbol, unbekannte
//      Verschiebungsart, abgeschnittenes Archiv → Fehler, keine
//      Ausgabedatei.
//  23. Aus dem Archiv werden nur benötigte Mitglieder übernommen.
//  24. Nach einem Fehler und nach Erfolg bleibt außer dem Programm keine
//      Datei zurück (REQ-MOD-09).
//
// Namensmangling
//  25. „Verkäufer“ und „Verkaeufer“ → unterschiedliche Symbole.
//  26. Überladene Funktionen (2 und 3 Parameter) → unterschiedliche
//      Symbole [V:F-050].
//  27. Kein erzeugter Name beginnt mit „deu_“.
//
// Konsistenz Kompiler ↔ Laufzeit
//  28. Für jede LaufzeitFunktion wird ein Mini-Programm erzeugt und mit dem
//      eigenen Linker gegen die Laufzeitbibliothek gelinkt.
//  29. Die Laufzeitbibliothek benötigt kein Symbol aus libc, libstdc++,
//      libgcc oder compiler-rt (Linken aller Mitglieder ohne undefinierte
//      Symbole).
//
// Fehlerort (F-070)
//  30. Aufrufe, die fehlschlagen können, erhalten Dateiname und Zeile als
//      letzte Argumente.

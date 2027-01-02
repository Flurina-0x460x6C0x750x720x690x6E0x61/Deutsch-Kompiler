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
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle
// ---------------------------------------------------------------------------
//
// Grundgerüst
//   1. Hauptprogramm nur mit „Das Programm endet hier.“ → Programmeinstieg
//      mit deu_programmstart und deu_programmende; Exit-Code 0 (REQ-SEM-07).
//   2. Nur verwendete Laufzeitfunktionen werden als extern eingetragen.
//   3. Beispiel 24 in beiden Reihenfolgen → nur der Top-Level-Code des
//      Hauptprogramms wird erzeugt, nie der der Bibliothek; kein
//      Initialisierer für Module (REQ-MOD-08).
//   4. Exportierte Top-Level-Variable einer Bibliothek („Anna ist 5.“) →
//      beginnt mit dem Standardwert 0 (REQ-SYN-08).
//   5. Bibliothek: Code nach dem Marker erscheint nicht im Zwischencode
//      (REQ-MOD-06); Text hinter „Das Programm endet hier.“ nie.
//   6. „Das Programm endet hier.“ in einer Verzweigung → deu_programmende in
//      diesem Block; „Die Funktion endet hier.“ → Rücksprung mit dem
//      Standardwert des Rückgabetyps (REQ-SEM-07).
//
// Anweisungen
//   7. Beispiel 1 → String-Konstante „Flurina“, Aufruf deu_ausgabe_text,
//      danach genau ein deu_ausgabe_zeilenende.
//   8. Beispiel 3 → Ausgabemodus GROSS.
//   9. Beispiel 8 → do-while-Schleife mit Vergleich „kleiner gleich“ und
//      Schritt + 1 am Ende des Rumpfs (REQ-SEM-02).
//  10. Beispiel 10 → do-while-Schleife mit Vergleich „kleiner“, ohne
//      Schritt (REQ-SEM-02).
//  11. „solange“ vor dem Rumpf → Prüfung vor dem ersten Durchlauf.
//  12. Weiter in einer Schleife mit Schritt → Sprung auf den Schritt;
//      Abbruch → Sprung auf das Ende.
//  13. „verliert dabei“ ohne „immer“ → nur im ersten Durchlauf je Betreten,
//      mit „immer“ → in jedem Durchlauf (REQ-SYN-16).
//  14. Beispiel 15 → deu_int_multipliziere.
//  15. Quotient zweier int → beide Operanden nach double,
//      deu_double_dividiere; Ergebnis double (REQ-SYN-14).
//  16. Beispiel 21 → eine Funktion mit zwei Parametern und Rückgabe; die
//      Parametertypen kommen aus dem Modell (REQ-SYN-01).
//  17. Beispiel 27 → deu_objekt_tiefe_kopie für „übergibt“, derselbe Zeiger
//      für „zeigt“ (REQ-SYN-03).
//  18. „schenkt“ eine Liste → Kopie und deu_liste_leeren für die Quelle.
//  19. Array-Zugriff → Zeile und Feldnummer ab 1, wie im Quelltext
//      (REQ-SYN-12).
//  20. Umwandlung String → Zahl: Warnen = 0, wenn der Inhalt beim
//      Kompilieren feststeht, sonst 1 (REQ-SYN-02).
//  21. Zahlenabfrage in eine Textvariable → deu_eingabe_text mit
//      Zahlenabfrage = 1 (REQ-SYN-18).
//
// Speicherverwaltung (REQ-SYN-03)
//  22. Funktion mit lokalem Text → deu_rahmen_betreten am Anfang,
//      deu_rahmen_verlassen vor jedem Rücksprung.
//  23. Referenz von außen auf eine lokale Liste → tiefe Kopie vor dem
//      Scope-Ende.
//
// Zufallszahlen (REQ-SEM-03)
//  24. Keine Zufallsanweisung, oder nur in einer nie aufgerufenen Funktion
//      bzw. in einem nachweislich nie ausgeführten Zweig → keine
//      Werte-Arrays; fehlende Master-Tabellen sind dann kein Fehler.
//  25. Zufallsanweisung in einem Zweig, der von einer Eingabe abhängt →
//      beide Werte-Arrays mit je 250 001 Werten.
//  26. Werte-Array = Werte der Master-Tabelle in der Reihenfolge der
//      Sprung-Indizes ab einem beliebigen Startindex.
//  27. Je Fehlerart eine fehlerhafte Master-Tabelle → passendes Makro
//      FEHLER_MASTERTABELLE_*, Exit-Code 1; beide leer → nur
//      FEHLER_MASTERTABELLEN_BEIDE_LEER; beide fehlerhaft → zuerst
//      Ganzzahlen, dann Gleitkommazahlen.
//  28. „zwischen 5 und 7“ → Konstante 6, kein Aufruf von deu_zufall_int.
//
// Zwischencode
//  29. String mit Umlauten → Hex-Escapes in der Textform, Bytelänge
//      korrekt.
//  30. Gleitkommakonstante 0,1 → exaktes Bitmuster in binary256.
//  31. Ganzzahlkonstante, die nicht in 64 Bit passt → alle 32 Byte korrekt.
//  32. Code nach einer Rückgabe → neuer Block, Zwischencode bleibt gültig.
//  33. Prüfer: Block ohne Abschlussbefehl, unbekanntes Sprungziel und
//      unpassende Typen werden erkannt.
//
// X86Codegenerator
//  34. Kodierer: ausgewählte Befehle (mov, lea, add, imul, cmp, jcc, call,
//      ret) → erwartete Bytefolgen, auch mit r8–r15 (REX).
//  35. Direktwert außerhalb von 32 Bit → mov mit 64-Bit-Direktwert.
//  36. Aufruf mit mehr als sechs Argumenten → Rest auf dem Stapel, Stapel
//      vor dem call auf 16 Bytes ausgerichtet.
//  37. Sprungziele innerhalb einer Funktion sind nach dem zweiten
//      Durchlauf eingetragen; Aufrufe erzeugen Verschiebungen.
//
// ElfLinker
//  38. Ein Objektmodul mit _start → gültige ELF-Datei (Kopf, Segmente,
//      Einsprungadresse); Programm läuft und endet mit dem erwarteten
//      Exit-Code.
//  39. Jede unterstützte Verschiebungsart → erwarteter Wert an der Stelle.
//  40. Undefiniertes Symbol, doppelt definiertes Symbol, unbekannte
//      Verschiebungsart, abgeschnittenes Archiv → Fehler, keine
//      Ausgabedatei.
//  41. Aus dem Archiv werden nur benötigte Mitglieder übernommen.
//  42. Nach einem Fehler und nach Erfolg bleibt außer dem Programm keine
//      Datei zurück (REQ-MOD-09).
//
// Namensmangling
//  43. „Verkäufer“ und „Verkaeufer“ → unterschiedliche Symbole.
//  44. Überladene Funktionen (2 und 3 Parameter) → unterschiedliche
//      Symbole (REQ-SYN-01).
//  45. Kein erzeugter Name beginnt mit „deu_“.
//  46. Funktions- und Bibliotheknamen kommen in den Bytes des fertigen
//      Programms nicht vor (REQ-MOD-05).
//
// Konsistenz Kompiler ↔ Laufzeit
//  47. Für jede LaufzeitFunktion wird ein Mini-Programm erzeugt und mit dem
//      eigenen Linker gegen die Laufzeitbibliothek gelinkt.
//  48. Die Laufzeitbibliothek benötigt kein Symbol aus libc, libstdc++,
//      libgcc oder compiler-rt (Linken aller Mitglieder ohne undefinierte
//      Symbole).
//
// Laufzeitfehler (REQ-SEM-06)
//  49. Kein Laufzeitaufruf erhält Dateiname oder Zeile; der Pfad der
//      Quelldatei kommt im fertigen Programm nicht vor.

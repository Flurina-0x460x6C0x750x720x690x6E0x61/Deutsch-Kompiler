/**
 * ============================================================================
 *  Datei:        src/semantik/Typ.cpp
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Implementierung von TypKontext (Internierung) und der
 *  Konvertierungs-/Promotionsregeln aus Typ.hpp.
 *
 * ----------------------------------------------------------------------------
 *  Algorithmen / Ablauf
 * ----------------------------------------------------------------------------
 *  TypKontext (Internierung)
 *   - Primitive Typen (GANZZAHL, KOMMAZAHL, ZEICHENKETTE, ZEICHEN, KEIN,
 *     UNBEKANNT, FEHLER) existieren genau einmal.
 *   - Zusammengesetzte Typen werden über einen Schlüssel (Art +
 *     Elementtyp-Zeiger [+ Zeilen/Spalten]) in einer Hashtabelle gesucht
 *     und bei Bedarf angelegt. Strukturtypen werden NICHT strukturell,
 *     sondern nominal interniert (Modul + Name).
 *   - Der Kontext lebt so lange wie das SemantischesModell (der Codegen
 *     braucht die Typen noch).
 *
 *  Konvertierungsmatrix (Vorschlag gemäß Fragen, endgültig nach Klärung)
 *     von \ nach   | int            | double        | str
 *     -------------+----------------+---------------+------------------
 *     int          | identisch      | INT_ZU_DOUBLE | ZAHL_ZU_STRING
 *     double       | DOUBLE_ZU_INT* | identisch     | ZAHL_ZU_STRING
 *     str          | BYTESUMME*     | BYTESUMME*    | identisch
 *   (* = warnungspflichtig; Text der Bytesummen-Warnung ist durch
 *    REQ-SYN-02 wörtlich vorgegeben: „String wird implizit in eine Zahl
 *    konvertiert (UTF-8-Byte-Summe).“)
 *   - Listen: list<int> → list<double> nur als Promotion des
 *     Listen-Literals bei der Erstzuweisung; bei bestehender Variable
 *     (statischer Typ) ist die Änderung des Listentyps UNZULAESSIG
 *     (F-057), einzelne Elemente werden beim Einfügen konvertiert.
 *   - Struktur ← Einzelwert: STRUKTUR_FALLBACK (Feldwahl erfolgt in der
 *     Typpruefung, da sie die Feldliste kennt, REQ-SYN-02, F-054).
 *   - Alles andere: UNZULAESSIG → Fehler in der Typpruefung.
 *
 *  gemeinsamerTyp
 *   - FEHLER absorbiert; UNBEKANNT wird durch den anderen Typ ersetzt;
 *     int/double → double; gleiche Typen → selbst; sonst kein gemeinsamer
 *     Typ (Rückgabe „keiner“, Aufrufer meldet Fehler, F-041).
 *
 *  ergebnistypRechnung
 *   - SUMME/DIFFERENZ/PRODUKT: gemeinsamer numerischer Typ.
 *   - QUOTIENT: double (F-043 Vorschlag a) – alternativ int/int → int.
 *   - Operanden vom Typ str (FF-137, REQ-SYN-14): Summe → str
 *     (Verkettung, Zahl → Text mit Warnung); Differenz/Quotient zweier
 *     Texte → Bytesummen ohne Warnung verrechnen, Ergebnis str; Produkt →
 *     str (erster Text wiederholt). Bei „ist“ dagegen vorher Bytesumme
 *     mit Warnung, Ergebnis numerisch; ebenso, wenn das Subjekt schon
 *     eine Zahl ist (FF-139). Text mit Zahl bei −/÷: Bytesumme ohne
 *     Warnung, Ergebnis str; Produkt mit Zahl zuerst wiederholt ebenfalls
 *     den Text (FF-139).
 *
 *  Deutsche Typnamen
 *   - „Ganzzahl“, „Kommazahl“, „Zeichenkette“, „Zeichen“, „Liste von
 *     <Elementtyp im Plural>“, „Feld <Z>×<S> von ...“, Strukturname,
 *     „Funktion“, „nichts“. Plural-Formen als kleine Tabelle.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - double → int: Abschneiden zur Null; Werte außerhalb des int-Bereichs
 *    (NaN, ±∞, > 2^63) → Laufzeitfehler oder undefiniert? Vorschlag:
 *    Laufzeitfehler (F-019, F-070).
 *  - Bytesumme eines leeren Strings = 0 (F-042).
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-041 (gesamte Matrix), F-042, F-043, F-044, F-057.
 */

#include "deutsch/semantik/Typ.hpp"

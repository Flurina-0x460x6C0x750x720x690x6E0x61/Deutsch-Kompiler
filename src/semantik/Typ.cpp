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
 *   - Primitive Typen (GANZZAHL, KOMMAZAHL, ZEICHENKETTE, KEIN, UNBEKANNT,
 *     FEHLER) existieren genau einmal.
 *   - Zusammengesetzte Typen werden über einen Schlüssel (Art +
 *     Elementtyp-Zeiger [+ Zeilen/Felder]) in einer Hashtabelle gesucht
 *     und bei Bedarf angelegt. Strukturtypen werden NICHT strukturell,
 *     sondern nominal interniert (Modul + Name).
 *   - Der Kontext lebt so lange wie das SemantischesModell (der Codegen
 *     braucht die Typen noch).
 *
 *  Konvertierungsmatrix (REQ-SYN-02)
 *     von \ nach   | int             | double          | str
 *     -------------+-----------------+-----------------+----------------
 *     int          | identisch       | INT_ZU_DOUBLE   | ZAHL_ZU_STRING
 *     double       | DOUBLE_ZU_INT   | identisch       | ZAHL_ZU_STRING
 *     str          | STRING_ZU_ZAHL  | STRING_ZU_ZAHL  | identisch
 *   - INT_ZU_DOUBLE: ohne Warnung; Ausnahme: gemischte Liste anlegen und
 *     Hinzufügen zu einer Liste (REQ-SYN-01).
 *   - DOUBLE_ZU_INT: zur geraden Zahl gerundet (2,5 → 2; 3,5 → 4; −2,5 →
 *     −2), immer mit Warnung.
 *   - STRING_ZU_ZAHL: ein Zahl-String wird zu seiner Zahl; jeder andere
 *     String zur Summe seiner vorzeichenlosen UTF-8-Bytes; ein String nur
 *     aus Leerraum zu 0. Bei Ziel double wird eine Ganzzahl danach in
 *     double umgewandelt, bei Ziel int ein double-Wert gerundet. Immer mit
 *     Warnung.
 *   - ZAHL_ZU_STRING: Dezimaldarstellung, Dezimalkomma; gewarnt wird, wo
 *     die Spezifikation es vorsieht („heißt“, Wertnomen, Argumente, „diese
 *     … Texte“, Listen, Suche; siehe Typpruefung).
 *   - Listen, Arrays: einzelne Elemente werden in den festen Elementtyp
 *     umgewandelt; der Typ der Liste bzw. des Arrays ändert sich nie.
 *   - Struktur ← Einzelwert: UNZULAESSIG, bei jeder Zuweisungsform
 *     (FEHLER_EINZELWERT_FUER_STRUKTUR, REQ-SYN-11).
 *   - Alles andere: UNZULAESSIG → Fehler in der Typpruefung.
 *
 *  zahlStringTyp (REQ-SYN-02, REQ-LEX-03)
 *   - Führender und nachstehender Leerraum (Leerzeichen, Tabulatoren) und
 *     ein führendes „+“ sind erlaubt; der Rest muss ein Zahl-Literal sein
 *     (EBNF number_literal), auch mit Exponent.
 *   - Typ wie beim Literal: ohne Exponent double, wenn ein Komma vorkommt;
 *     mit Exponent double, wenn nach dem Verschieben des Kommas
 *     geschriebene Nachkommastellen übrig bleiben („1e5“ → int, „1e-5“ →
 *     double, „1,0e1“ → int).
 *
 *  gemeinsamerTyp (Elementtyp einer gemischten Liste, REQ-SYN-01)
 *   - FEHLER absorbiert; UNBEKANNT wird durch den anderen Typ ersetzt;
 *     gleiche Typen → selbst; int/double → double; sobald ein str dabei
 *     ist → str (int direkt nach str, nicht über double).
 *
 *  ergebnistypRechnung (REQ-SYN-14)
 *   - Zwei Zahlen: SUMME/DIFFERENZ/PRODUKT int bei zwei int, sonst double;
 *     QUOTIENT immer double.
 *   - SUMME mit Texten: lauter Texte → str (aneinandergehängt); Ausnahme:
 *     lauter Zahl-Strings, mindestens einer mit Leerraum → Zahl. Ist ein
 *     Operand eine Zahl → Zahl.
 *   - DIFFERENZ/QUOTIENT mit Texten: jeder Text wird zur Zahl → Zahl.
 *   - PRODUKT: Zahl-Strings zählen als Zahl; mit mindestens einem Text, der
 *     kein Zahl-String ist → str (Wiederholung).
 *   - Der Ergebnistyp kann damit vom INHALT eines Strings abhängen; der
 *     Inhalt kommt aus der Konstantenfaltung (siehe Typpruefung).
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - Werte außerhalb des Wertebereichs: Compile-Fehler, wenn es beim
 *    Kompilieren feststeht, sonst Laufzeitfehler mit Exit-Code 7
 *    (REQ-SYN-01). NaN kann nicht entstehen; ein Betrag unter dem kleinsten
 *    normalisierten Wert wird 0,0.
 *  - Byte-Summe des leeren Strings = 0.
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-019, F-070 Überlauf ist ein Fehler (REQ-SYN-01, REQ-SEM-06).
 *  F-041 Matrix und Banker's Rounding (REQ-SYN-02).
 *  F-042 UTF-8-Bytes (REQ-SYN-02).
 *  F-043, F-044 Ergebnistypen und Reihenfolge (REQ-SYN-14).
 *  F-054 kein Struktur-Fallback mehr, Einzelwert ist ein Fehler
 *        (REQ-SYN-11).
 *  F-057 Elementtyp von Listen (REQ-SYN-01, REQ-SYN-13).
 *  FF-137, FF-139 Rechnen mit Texten: abgelöst durch REQ-SYN-14.
 */

#include "deutsch/semantik/Typ.hpp"

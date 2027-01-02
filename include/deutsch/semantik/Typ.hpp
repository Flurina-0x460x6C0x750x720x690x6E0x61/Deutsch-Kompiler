#ifndef TYP_HPP
#define TYP_HPP
/**
 * ============================================================================
 *  Datei:        include/deutsch/semantik/Typ.hpp
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Repräsentation der Typen der Sprache und der Regeln für Promotion und
 *  implizite Konvertierung (REQ-SYN-01, REQ-SYN-02). Reine Typalgebra, ohne
 *  Kenntnis des AST.
 *
 *  Rolle in der Pipeline: Grundlage für Typpruefung, Symboltabelle und
 *  Codegenerierung (Abbildung auf Typen des Zwischencodes und
 *  Laufzeitdarstellungen).
 *
 * ----------------------------------------------------------------------------
 *  Geplante Typen und Schnittstellen
 * ----------------------------------------------------------------------------
 *  - TypArt (Aufzählung):
 *      GANZZAHL     – `int`, 256 Bit mit Vorzeichen (REQ-SYN-01)
 *      KOMMAZAHL    – `double`, IEEE 754 binary256 als Software-
 *                     Implementierung; 70 Nachkommastellen bei einer
 *                     Stelle vor dem Komma, je weiterer Stelle eine
 *                     weniger (REQ-SYN-01)
 *      ZEICHENKETTE – `str`, UTF-8; auch für einzelne Buchstaben, einen
 *                     eigenen Zeichentyp gibt es nicht (REQ-LEX-03)
 *      LISTE        – `list<T>`, T = GANZZAHL, KOMMAZAHL oder ZEICHENKETTE
 *      ARRAY        – ein- oder zweidimensional, feste Größe (Zeilen ×
 *                     Felder), Elementtyp (REQ-SYN-12)
 *      STRUKTUR     – benannter Strukturtyp mit Feldliste (REQ-SYN-11)
 *      FUNKTION     – Parameter- und Rückgabetypen (nur für Symbole)
 *      KEIN         – „void“ (Funktion ohne Rückgabe, REQ-SYN-07)
 *      UNBEKANNT    – noch nicht ermittelt (während des Backtrackings);
 *                     kommt nach der Typpruefung nicht mehr vor
 *      FEHLER       – Ergebnis eines fehlerhaften Ausdrucks; unterdrückt
 *                     Folgefehler (jede Operation mit FEHLER ergibt
 *                     stillschweigend FEHLER)
 *  - Typ: unveränderliches Wertobjekt bzw. internierter Zeiger. Empfehlung:
 *    Typen werden in einem Typkontext (TypKontext) interniert, sodass
 *    Gleichheit ein Zeigervergleich ist.
 *  - StrukturTyp: Name, Modul, geordnete Feldliste (Name, Typ), Quellbereich
 *    der Definition. Felder in Deklarationsreihenfolge (maßgeblich für „Wert
 *    suchen und lesen“, REQ-SYN-11).
 *  - Einheiten sind NICHT Teil des Typs. Sie stehen im AST und werden nicht
 *    geprüft; km, m, g, kilo, Kilo und Währungen machen den Wert aber zum
 *    `double`, Jahr/Jahre nicht (REQ-SYN-02, REQ-SYN-17).
 *  - Konvertierungsart (Aufzählung, Ergebnis der Regelabfrage):
 *      IDENTISCH, INT_ZU_DOUBLE, DOUBLE_ZU_INT, ZAHL_ZU_STRING,
 *      STRING_ZU_ZAHL (Zahl-String oder UTF-8-Byte-Summe), UNZULAESSIG.
 *    Ob und mit welchem Text gewarnt wird, hängt vom Zusammenhang ab
 *    (Zuweisung, „heißt“, Wertnomen, Argument, Suche, Wiederholung eines
 *    Texts …) und wird deshalb in der Typpruefung entschieden.
 *  - Abfragefunktionen (Prosa):
 *      * gemeinsamerTyp(a, b): Elementtyp gemischter Listen in Richtung
 *        int → double → str (REQ-SYN-01)
 *      * konvertierung(von, nach): liefert Konvertierungsart
 *      * istNumerisch, standardwert (0; 0,0; "", REQ-SYN-01)
 *      * zahlStringTyp(Text): `int`, `double` oder „kein Zahl-String“
 *        (REQ-SYN-02, REQ-LEX-03)
 *      * ergebnistypRechnung(Rechenart, a, b) nach REQ-SYN-14
 *      * Typname für Diagnosen. Die Spezifikation setzt in den Meldungen
 *        <Typ …> ein, legt die Schreibweise der Typnamen aber nicht fest.
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  - semantik/Symboltabelle speichert pro Symbol einen Typ.
 *  - semantik/Typpruefung fragt Konvertierungsregeln ab und fügt
 *    Konvertierungen in den AST ein.
 *  - codegen bildet Typen auf Typen des Zwischencodes ab (Ganzzahl,
 *    Gleitkommazahl, Zeiger auf Laufzeitobjekte) – siehe
 *    codegen/ZwischencodeGenerator.
 *  - ast speichert nur undurchsichtige Verweise auf Typen.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - Leere Liste: list<UNBEKANNT>, bis der erste zugeordnete Wert den Typ
 *    per Backtracking festlegt; nicht deterministisch ermittelbar →
 *    list<str> (REQ-SYN-13).
 *  - Verschachtelte Strukturen sind in Version 1 nicht vorgesehen
 *    (REQ-SYN-11).
 *  - Gleichnamige Strukturtypen in verschiedenen Modulen sind
 *    verschiedene Typen (Identität über Modul + Name, REQ-MOD-07).
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-005 Strukturen werden qualifiziert angesprochen (REQ-MOD-05).
 *  F-019 int mit 256 Bit, double als binary256 (REQ-SYN-01).
 *  F-040 Feldtyp aus der ersten Zuweisung, sonst str (REQ-SYN-01).
 *  F-041 jede Umwandlung zwischen int, double und str ist zulässig; eine
 *        Variable wechselt ihren Typ nie (REQ-SYN-01, REQ-SYN-02).
 *  F-042 Summe der UTF-8-Bytes, nicht der Codepoints (REQ-SYN-02).
 *  F-043 Division ergibt immer double (REQ-SYN-14).
 *  F-045 Einheiten (REQ-SYN-17).
 *  F-050 Parametertypen aus dem Funktionskörper, keine generischen
 *        Parameter (REQ-SYN-07).
 *  F-053 keine verschachtelten Strukturen (REQ-SYN-11).
 *  F-056 Buchstaben sind Strings; Arrays ein- oder zweidimensional
 *        (REQ-LEX-03, REQ-SYN-12).
 *  F-073 Fachbegriffe in Meldungen (NFR-03).
 */

#endif // TYP_HPP

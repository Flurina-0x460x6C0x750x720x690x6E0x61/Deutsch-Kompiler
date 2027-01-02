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
 *  Codegenerierung (Abbildung auf Typen des Zwischencodes und Laufzeitdarstellungen).
 *
 * ----------------------------------------------------------------------------
 *  Geplante Typen und Schnittstellen
 * ----------------------------------------------------------------------------
 *  - TypArt (Aufzählung):
 *      GANZZAHL     – `int`, vorgeschlagen 64 Bit mit Vorzeichen (F-019)
 *      KOMMAZAHL    – `double`, IEEE-754 binary64
 *      ZEICHENKETTE – `str`, UTF-8, referenzgezählt zur Laufzeit
 *      ZEICHEN      – Element von Buchstaben-Arrays (Bsp. 28); intern ein
 *                     Unicode-Codepoint oder ein UTF-8-String der Länge 1
 *                     (Entscheidung abhängig von F-056)
 *      LISTE        – `list<T>` mit Elementtyp
 *      FELD2D       – `array` (2D, feste Zeilen/Spalten, Elementtyp)
 *      STRUKTUR     – benannter Strukturtyp mit Feldliste
 *      FUNKTION     – Parameter- und Rückgabetypen (nur für Symbole)
 *      KEIN         – „void“ (Funktion ohne Rückgabe, F-050)
 *      UNBEKANNT    – noch nicht inferiert (Feld ohne Initialisierung,
 *                     F-040; Parameter vor Instanziierung, F-050)
 *      FEHLER       – Ergebnis eines fehlerhaften Ausdrucks; unterdrückt
 *                     Folgefehler (jede Operation mit FEHLER ergibt
 *                     stillschweigend FEHLER)
 *  - Typ: unveränderliches Wertobjekt bzw. internierter Zeiger. Empfehlung:
 *    Typen werden in einem Typkontext (TypKontext) interniert, sodass
 *    Gleichheit ein Zeigervergleich ist und list<list<int>> nur einmal
 *    existiert.
 *  - StrukturTyp: Name, Modul, geordnete Feldliste (Name, Typ – evtl.
 *    UNBEKANNT bis zur ersten Initialisierung, F-040), Quellbereich der
 *    Definition. Felder in Deklarationsreihenfolge (relevant für den
 *    Struktur-Fallback „erstes kompatibles Feld“, REQ-SYN-02).
 *  - Einheit (optional am Typ oder nur am Wert, F-045): Vorerst NICHT Teil
 *    des Typs; Platzhalter für eine spätere Einheitenprüfung.
 *  - Konvertierungsart (Aufzählung, Ergebnis der Regelabfrage):
 *      IDENTISCH, INT_ZU_DOUBLE, DOUBLE_ZU_INT, ZAHL_ZU_STRING,
 *      STRING_ZU_ZAHL_BYTESUMME, LISTENELEMENT_PROMOTION, STRUKTUR_FALLBACK,
 *      UNZULAESSIG
 *    plus Flag „warnungspflichtig“ und Code der Warnung.
 *  - Abfragefunktionen (Prosa):
 *      * gemeinsamerTyp(a, b): kleinster gemeinsamer Typ (int+double →
 *        double; für Listen-Literale, REQ-SYN-01; str+Zahl → UNZULAESSIG
 *        bzw. nach F-041 zu entscheiden)
 *      * konvertierung(von, nach): liefert Konvertierungsart
 *      * istNumerisch, istVergleichbar(a, b), istAusgebbar
 *      * ergebnistypRechnung(Rechenart, a, b): z. B. QUOTIENT → immer
 *        double nach Vorschlag F-043 (a)
 *      * Typname für Diagnosen auf Deutsch („Ganzzahl“, „Kommazahl“,
 *        „Zeichenkette“, „Liste von Ganzzahlen“ ...), F-073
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
 *  - Leere Liste ohne Elementtyp: list<UNBEKANNT> bis zum ersten Einfügen.
 *  - Rekursive Strukturtypen sind nicht vorgesehen (keine Verschachtelung,
 *    F-053).
 *  - Gleichnamige Strukturtypen in verschiedenen Modulen sind
 *    verschiedene Typen (Identität über Modul + Name, F-005).
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-019 Bitbreite von int; F-041 Konvertierungsmatrix; F-042 Byte- vs.
 *  Codepoint-Summe; F-043 Ergebnistyp der Division; F-045 Einheiten im
 *  Typ; F-050 generische Parameter (UNBEKANNT bis Instanziierung);
 *  F-056 Darstellung von ZEICHEN.
 */

#endif // TYP_HPP

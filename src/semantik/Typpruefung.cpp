/**
 * ============================================================================
 *  Datei:        src/semantik/Typpruefung.cpp   (INTERN)
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Implementierung der Typinferenz/-prüfung (siehe Header).
 *
 * ============================================================================
 *  1. Grundverfahren
 * ============================================================================
 *  - Vorwärts-Inferenz in Quelltextreihenfolge (kein Hindley-Milner nötig:
 *    jede Variable erhält ihren Typ bei der ersten Zuweisung, die textuell
 *    vor jeder Verwendung liegt, F-047).
 *  - Ausdrücke werden bottom-up typisiert (Besucher liefert Typ des
 *    Kindes, Elternregel kombiniert).
 *  - Ausdruck vom Typ FEHLER → keine weitere Meldung (Folgefehler).
 *  - Konvertierungen werden als Konvertierungsknoten um den Ausdruck
 *    gelegt; Warnungen tragen die Position des konvertierten Ausdrucks.
 *    Format der Bytesummen-Warnung exakt nach REQ-SYN-02:
 *    „[WARNUNG]: <Datei>:<Zeile>:<Spalte>: String wird implizit in eine
 *    Zahl konvertiert (UTF-8-Byte-Summe).“ – die Formatierung übernimmt
 *    diagnose (NFR-03, FF-120).
 *
 * ============================================================================
 *  2. Regeln im Detail
 * ============================================================================
 *  Zuweisung
 *   - Erstzuweisung: Symboltyp := Werttyp. Literal 5 → int, 5,0 → double
 *     (F-041), String → str, unquotiertes Wort je nach F-036.
 *   - „hat 100 km Reichweite“: Wertnomen dekorativ, Typ der Zahl (F-046).
 *   - Folgezuweisung: Konvertierung(Werttyp → Symboltyp). Bsp. 34:
 *     Flurina (int) ← 'Apfel' → Bytesumme + Warnung (F-042: Bytes, nicht
 *     Codepoints).
 *   - Struktur-Ziel: Struktur-Fallback: erstes Feld, dessen Typ identisch
 *     ist; sonst erstes Feld mit zulässiger Konvertierung; Warnung
 *     „Wert wird dem Feld <F> zugewiesen“; kein Feld → Fehler (F-054).
 *   - Umbenennung (F-055, Vorschlag): Ziel muss str (oder Struktur mit
 *     Namensfeld) sein.
 *   - „ist“ wandelt Strings in Zahlen um – außer bei Feldern von
 *     Strukturen und Arrays: dort entscheidet der Feldtyp (FF-096).
 *     „sein Wohnort ist "Salzburg"“ bleibt str; „Anna ist der Wert, der im
 *     … vom Spielbrett steht“ gibt Anna bei der Erstzuweisung den
 *     Elementtyp (FF-116); hat Anna schon einen Typ, wird der Wert mit
 *     Warnung umgewandelt – Typen wechseln nie (FF-126).
 *   - „heißt“ und Synonyme weisen immer einen Text zu; eine Zahl wird mit
 *     Warnung „Die Zahl <Wert> wird bei „heißt“ in einen Text
 *     umgewandelt.“ umgewandelt; ein Wert in Anführungszeichen ist schon
 *     ein String, ohne Warnung (FF-125, FF-131, FF-134). <Wert> bei erst
 *     zur Laufzeit bekanntem Wert: 0 bzw. 0,0 (FF-136; Eingabe bereits
 *     gespeichert: ebenfalls 0 bzw. 0,0, FF-138). Bei „Paul heißt
 *     Emma + 2.“ steht das Ergebnis („222“) in der Warnung (FF-138).
 *   - „Paul heißt Emma + 2.“ hängt als Text an („"222"“), auch mit
 *     „plus“ und „und“ (FF-142); folgt auf „und“ eine vollständige
 *     Anweisung, sind es zwei Anweisungen (FF-144, Parser); eine
 *     Warnung für den ganzen Satz (FF-135 – FF-137). „Paul heißt
 *     <Emma + 2>.“ rechnet zuerst („"24"“).
 *     „Paul heißt Emma.“ → Wert von Emma als String (Bsp. 2).
 *   - „diese <n> Zahlen“: n muss der Parameteranzahl entsprechen, sonst
 *     Fehler; Text-Parameter mit Warnung umwandeln (FF-132).
 *   - Wertnomen passt nicht zum Variablentyp (Zahl mit „Namen“
 *     ausgegeben): Konvertierung nur für diese Verwendung, mit Warnung
 *     (FF-096).
 *   - Plural-Subjekt (FF-099): Ergebnis erhalten alle Subjekte; jedes wird
 *     einzeln nach diesen Regeln geprüft.
 *
 *  Strukturen (F-040, F-053)
 *   - Feldtyp UNBEKANNT wird bei der ersten Initialisierung festgelegt
 *     (programmweit, Quelltextreihenfolge). Spätere abweichende Typen →
 *     Konvertierung mit Warnung.
 *   - Nicht initialisierte Felder: Standardwert-Vermerk + Warnung;
 *     bleibt ein Feldtyp programmweit UNBEKANNT → Fehler „Typ von Feld
 *     <F> nicht ableitbar“ (oder Standard str, F-040).
 *   - Wert mit Einheit „5000€“: Typ der Zahl; Einheit wird ignoriert
 *     (F-045).
 *
 *  Berechnungen (F-043, F-044)
 *   - Texte (FF-137): Addition verkettet (Zahl → Text mit Warnung);
 *     Subtraktion/Division mit Texten über Bytesummen ohne
 *     Umwandlungswarnung, Ergebnis Text; Multiplikation wiederholt den
 *     Text (auch „3 mal "Anna"“; 0 oder "" → "", Gleitkommazahl zur
 *     geraden Zahl gerundet, negativ → Fehler „Es wird versucht einen
 *     Text weniger als null mal auszugeben.“; erst zur Laufzeit negativ →
 *     Laufzeitfehler, Exit-Code 8, FF-141; maßgeblich ist der Wert bei
 *     der Multiplikation, FF-143); bei −, ·, ÷ Warnung „Es wird mit
 *     Texten subtrahiert.“ usw. (FF-139). Bei „ist“ oder wenn das Subjekt schon eine Zahl ist:
 *     str → Bytesumme + Warnung, dann rechnen.
 *     Liste/Struktur → Fehler.
 *   - Ergebnistyp: Typ.hpp „ergebnistypRechnung“; Subjekt erhält ihn bei
 *     Erstzuweisung, sonst Konvertierung.
 *
 *  Vergleiche (F-032)
 *   - int/double gemischt → double; str/str → lexikographisch nach Bytes
 *     (Vorschlag); andere → Fehler.
 *   - Synonyme (älter/schwerer ...) ohne Einfluss.
 *
 *  Schleifen (F-060)
 *   - Laufvariable muss deklariert und int sein (double → Fehler gemäß
 *     Vorschlag); Grenze numerisch.
 *   - Bedingungsschleife: Prüfen, ob Laufvariable im Körper verändert
 *     wird (Symbolflag „wurdeVeraendert“ innerhalb des Körpers); wenn
 *     nicht → Warnung „Endlosschleife“ (Bsp. 10 ist laut Spez. bewusst
 *     endlos – Warnung ja/nein offen).
 *
 *  Zufall (F-063)
 *   - Beide Grenzen int → int; mindestens eine double → double.
 *   - Prüfung B − A < 2 (int) bzw. Regel für double gemäß Klärung; leeres
 *     Intervall → Fehler. Die Faltung bei B − A == 2 macht die
 *     Konstantenfaltung.
 *   - Zufallsauswahl: Ergebnistyp = Elementtyp der Liste.
 *
 *  Eingabe (F-066) – Typtabelle nach Wertnomen (Vorschlag):
 *     Zahl, Alter, Wert, Ergebnis → int; Gewicht, Größe, Reichweite →
 *     double; Eingabe, Namen → str.
 *
 *  Listen (F-057)
 *   - Hinzufügen: Element → Elementtyp konvertieren (int → double ok,
 *     str → Zahl nur mit Warnung oder Fehler).
 *   - „löscht die letzte Zahl“ auf list<str> → Warnung (Wortwahl) oder
 *     erlaubt.
 *   - Herausnehmen: Vergleichstyp wie bei Vergleichen.
 *
 *  Arrays (F-056)
 *   - Element passend zur Elementart (Buchstaben → ZEICHEN, Zahlen →
 *     int); Indizes 1..10 gegen Dimension prüfen → Compile-Fehler bei
 *     Überschreitung.
 *
 *  Bewegung (F-068)
 *   - Akteur und Ziel numerisch (bzw. Struktur mit Feld = Wertnomen).
 *
 *  Funktionen (F-050, F-052)
 *   - Argumente → Parameter (REQ-SYN-07): zuerst benannte Argumente
 *     („für Zug.Hallo“), dann die übrigen nach Typen (n-tes Argument eines
 *     Typs → n-ter Parameter dieses Typs), dann der Rest der Reihe nach an
 *     die noch freien Parameter (FF-104, FF-114). Passt ein Argumenttyp
 *     nicht zum Parametertyp, wird immer umgewandelt (REQ-SYN-02); eine
 *     abweichende Anzahl von Argumenten eines Typs ist KEIN Fehler mehr
 *     (FF-104).
 *   - Generische Instanziierung (Vorschlag a): Beim Typprüfen eines
 *     Aufrufs werden die Argumenttypen bestimmt; existiert noch keine
 *     Instanz für diese Typkombination, wird der Funktionskörper mit
 *     diesen Parametertypen geprüft (eigener Typzustand pro Instanz) und
 *     die Instanz registriert. Rekursion (falls erlaubt) erfordert einen
 *     „in Bearbeitung“-Marker; rekursiver Aufruf ohne bekannten
 *     Rückgabetyp → Fehler „Rückgabetyp nicht ableitbar“.
 *   - Rückgabetyp = gemeinsamer Typ aller Rückgaben; keine Rückgabe →
 *     KEIN; Verwendung eines KEIN-Ergebnisses („merkt sich“) → Fehler.
 *   - ImplizitesErgebnis: „das Ergebnis“ = Typ der zuletzt berechneten
 *     FunktionsRechnung; „das Produkt“ ohne vorherige Multiplikation →
 *     Produkt aller Parameter (Vorschlag F-052).
 *   - Funktionen, die nie aufgerufen werden: Körper trotzdem einmal mit
 *     Parametertyp int prüfen (um Fehler zu finden), aber keine Instanz
 *     erzeugen.
 *
 * ============================================================================
 *  3. Randfälle
 * ============================================================================
 *  - Ausgabe von Listen/Arrays/Strukturen: erlaubt? (F-064) – bis zur
 *    Klärung Fehler „kann nicht ausgegeben werden“.
 *  - Datei lesen → str; Datei schreiben nur String-Literale laut EBNF.
 *  - Antwort „rechnet es aus“ ändert den Typ von B nicht (statische
 *    Typisierung): Quotient in int-Variable → DOUBLE_ZU_INT mit Warnung
 *    (Bsp. 14 – Konflikt F-062/F-043).
 *
 * ============================================================================
 *  4. Abhängigkeiten von offenen Fragen
 * ============================================================================
 *  Siehe Header; zusätzlich F-032, F-062, F-064.
 */

#include "Typpruefung.hpp"

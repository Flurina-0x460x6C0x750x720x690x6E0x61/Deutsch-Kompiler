/**
 * ============================================================================
 *  Datei:        src/semantik/DialogAnalyse.cpp   (INTERN)
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Implementierung der Dialog-Interpolation (REQ-SEM-01, siehe Header).
 *
 * ----------------------------------------------------------------------------
 *  Algorithmus
 * ----------------------------------------------------------------------------
 *  1. Zuordnung Frage ↔ Antwort
 *     - Durchlauf in Quelltextreihenfolge; die zuletzt gesehene Frage wird
 *       als „offen“ gemerkt (pro Scope/Block).
 *     - Eine Antwort gehört zur offenen Frage, wenn der Antwortende der
 *       Gefragte ist. Vorschlag (F-062): Die Antwort muss die direkt
 *       folgende Anweisung sein; sonst keine Interpolation + Warnung.
 *     - Antwort ohne Frage → reine Textausgabe.
 *
 *  2. Operation bestimmen (Strategie gemäß F-062)
 *     a) Schlüsselworttabelle über den Fragetext (Groß-/Kleinschreibung
 *        ignorieren, ganze Wörter):
 *          „zusammen“, „insgesamt“                 → SUMME
 *          „mal“, „Produkt“                         → PRODUKT
 *          „älter“, „jünger“, „schwerer“, „leichter“,
 *          „mehr“, „weniger“, „Unterschied“         → DIFFERENZ
 *          „Faktor“, „wievielmal“                   → QUOTIENT
 *        „Faktor“ hat Vorrang vor „älter“ (Bsp. 14: „Um welchen Faktor bin
 *        ich älter“). Kein Treffer → keine Interpolation, Warnung.
 *     b) Alternativ: alle vier Operationen berechnen; die erste, deren
 *        Ergebnis im Antworttext vorkommt, gewinnt; mehrere → Warnung.
 *
 *  3. Werte bestimmen
 *     - Werte von A (Frager) und B (Gefragter) aus der Konstantenfaltung
 *       an der Stelle der Antwort. Unbekannt → keine Interpolation,
 *       Warnung „Antwort kann zur Compile-Zeit nicht geprüft werden“
 *       (F-062). Ergebnis = A op B (REQ-SEM-01: immer Frager op
 *       Gefragter).
 *
 *  4. Zahlen im Antworttext finden
 *     - Antworttext mit derselben Zahlregel wie der Lexer scannen
 *       (Ziffernfolgen, optional Dezimalkomma direkt zwischen Ziffern,
 *       optional Minus). Ein Punkt direkt nach der Zahl („45.“) gehört
 *       nicht zur Zahl.
 *     - Vergleich: int exakt; double mit Toleranz nach Klärung (Vorschlag:
 *       auf zwei Nachkommastellen gerundet gleich).
 *     - Erste passende Zahl wird ersetzt (Vorschlag); weitere passende
 *       Zahlen bleiben Text, mit Hinweis.
 *
 *  5. AST umbauen
 *     - ZeichenketteLiteral → InterpolierteZeichenkette aus drei Teilen:
 *       Text davor, Ausdruck, Text danach.
 *     - Ausdruck: BinaerAusdruck(op, VariablenRef A, VariablenRef B);
 *       bei „rechnet es aus“ stattdessen VariablenRef B, und VOR die
 *       Antwort wird eine synthetisierte Zuweisung B = A op B eingefügt
 *       (inkl. Typkonvertierung in den Typ von B, ggf. Warnung).
 *     - Alle neuen Knoten erhalten den Quellbereich der Zahl im String
 *       (Spalte = Position innerhalb des String-Literals).
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - Mehrdeutigkeit der Operationen bei gleichen Ergebnissen (A = B = 2).
 *  - Negative Ergebnisse, die im Text ohne Minus stehen („5 Jahre
 *    jünger“) – keine Übereinstimmung; Vorschlag: Betrag vergleichen?
 *    (Teil von F-062).
 *  - Fragen/Antworten in Schleifen: Werte unbekannt → keine Interpolation.
 *  - Ausgabeformat der interpolierten Zahl: muss zur Schreibweise im
 *    Quelltext passen („1,25“) – abhängig von F-064.
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-062 (gesamter Algorithmus), F-041/F-043 (Typ von B), F-064.
 */

#include "DialogAnalyse.hpp"

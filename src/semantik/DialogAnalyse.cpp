/**
 * ============================================================================
 *  Datei:        src/semantik/DialogAnalyse.cpp   (INTERN)
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Implementierung der Dialog-Analyse (REQ-SEM-01, siehe Header).
 *
 * ----------------------------------------------------------------------------
 *  Algorithmus
 * ----------------------------------------------------------------------------
 *  1. Zuordnung Frage ↔ Antwort
 *     - Nur für Antworten mit „rechnet es aus“ (oder einem Synonym) nötig.
 *       Antworten ohne diesen Zusatz sind reine Ausgaben, auch ohne
 *       vorherige Frage.
 *     - Durchlauf in Quelltextreihenfolge; gemerkt wird je Gefragtem die
 *       zuletzt gesehene Frage. Zu ihr gehört die Antwort des Gefragten.
 *     - „rechnet es aus“ ohne passende Frage: Welche Operation gilt, legt
 *       die Spezifikation nicht fest; geplant ist ein Fehler.
 *
 *  2. Operation bestimmen (Synonyme.md, Abschnitt 9)
 *     - Ganze Wörter im Fragetext suchen:
 *          „zusammen“, „Summe“                       → SUMME
 *          „mal“, „Produkt“                          → PRODUKT
 *          „mehr“, „weniger“, „Differenz“ und alle
 *          Vergleichswörter („älter“, „schwerer“,
 *          „größer“, „jünger“, „kürzer“ …)           → DIFFERENZ
 *          „Faktor“, „wievielmal“, „Quotient“,
 *          „geteilt“                                 → QUOTIENT
 *     - Jedes Fragewort zählt gleich. Fragewörter mehrerer Operationen:
 *       PRODUKT und QUOTIENT vor SUMME und DIFFERENZ, bei gleichem Rang die
 *       zuerst genannte („Um welchen Faktor bin ich älter“ → QUOTIENT).
 *     - Steht in der Frage oder Antwort eine Rechnung in einem Platzhalter,
 *       gibt diese die Operation an.
 *     - Kein Fragewort: nicht festgelegt; geplant wie „ohne passende Frage“.
 *
 *  3. AST ergänzen
 *     - Mit „und merkt sich das Ergebnis“: vor der Antwort Berechnung mit
 *       Ziel B und BinaerAusdruck(op, A, B), samt Umwandlung in den Typ von
 *       B und ihrer Warnung (Quotient in int-Variable → gerundet,
 *       REQ-SYN-02).
 *     - Ohne diesen Zusatz: dieselbe Berechnung ohne Ziel. Codegen darf sie
 *       nicht weglassen, da die Division durch 0 geprüft wird.
 *     - Texte als Werte von A oder B: Regeln wie bei jeder Rechnung
 *       (REQ-SYN-14).
 *     - Die neuen Knoten erhalten den Quellbereich von „rechnet es aus“.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - Divisor sicher 0 → FEHLER_DIVISION_DURCH_NULL, sonst Prüfung zur
 *    Laufzeit (REQ-SYN-14).
 *  - Fragen und Antworten in Schleifen: keine Besonderheit, da die Werte
 *    erst zur Laufzeit gebraucht werden. Im Körper steht die Rechnung in
 *    jedem Durchlauf.
 *  - Kommt die Frage nicht auf jedem Weg vor der Antwort vor (z. B. nur in
 *    einem Zweig), zählt die letzte Frage im Quelltext (geplant).
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-039 Antwort ohne Frage ist erlaubt (REQ-SEM-01).
 *  F-041, F-043 Typ von B bleibt, Division ergibt double (REQ-SYN-01,
 *        REQ-SYN-14).
 *  F-062 Fragewörter statt Vergleich der Ergebnisse, keine Ersetzung im
 *        Antworttext (REQ-SEM-01).
 *  F-064 Ausgabeformat mit Dezimalkomma (REQ-SYN-18).
 */

#include "DialogAnalyse.hpp"

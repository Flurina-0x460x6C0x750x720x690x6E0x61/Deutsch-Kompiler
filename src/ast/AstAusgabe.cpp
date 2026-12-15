/**
 * ============================================================================
 *  Datei:        src/ast/AstAusgabe.cpp
 *  Komponente:   ast
 *  Namespace:    deutsch::ast
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Implementierung des Textdumps aus AstAusgabe.hpp.
 *
 * ----------------------------------------------------------------------------
 *  Algorithmus / Ablauf
 * ----------------------------------------------------------------------------
 *  - Ein interner Besucher (konstanter RekursiverBesucher) hält die aktuelle
 *    Einrückungstiefe und den Ausgabestrom.
 *  - Für jeden Knoten:
 *      1. Einrückung schreiben,
 *      2. Knotenname (aus der Namensfunktion der KnotenArt),
 *      3. optional Position „[Zeile:Spalte]“,
 *      4. knotenspezifische Attribute in fester Reihenfolge als
 *         „Schlüssel=Wert“ (z. B. Ziel, Verb, Einheit, Wertnomen,
 *         Schreibweise),
 *      5. optional Annotationen „: <Typ>“, „#<SymbolId>“, „=<Konstante>“,
 *      6. Zeilenende, Tiefe erhöhen, Kinder besuchen, Tiefe verringern.
 *  - Benannte Kindrollen (z. B. „Bedingung:“, „Körper:“, „Sonst:“) werden
 *    als eigene Zwischenzeilen ausgegeben, damit die Struktur eindeutig ist.
 *  - Zahlen: ganzzahlig unverändert; Komma-Zahlen in der Quellschreibweise
 *    (Dezimalkomma), damit der Dump zur Sprache passt und unabhängig von
 *    der C++-Locale ist (keine Ausgabe über locale-abhängige Streams).
 *
 * ----------------------------------------------------------------------------
 *  Randfälle und Fehlerbedingungen
 * ----------------------------------------------------------------------------
 *  - Null-Kinder (optionale Teile wie fehlende inline_condition) werden
 *    ausgelassen, nicht als „null“ ausgegeben.
 *  - FehlerAnweisung wird als „<Fehler>“ mit Position ausgegeben.
 *  - Sehr lange Strings werden nicht gekürzt (Tests sollen exakt sein).
 *
 * ----------------------------------------------------------------------------
 *  Tests
 * ----------------------------------------------------------------------------
 *  tests/unit/ast: Dump kleiner, handgebauter Bäume; tests für Parser
 *  verwenden den Dump als Golden-Vergleich.
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-064: Falls das Ausgabeformat für double festgelegt wird, sollte der
 *         Dump dieselbe Schreibweise verwenden (Konsistenz der Tests).
 */

#include "deutsch/ast/AstAusgabe.hpp"

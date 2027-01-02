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
 *  - Zahlen: Ganzzahlen und Gleitkommazahlen in der Schreibweise der Ausgabe
 *    (Dezimalkomma, kürzeste exakte Darstellung, REQ-SYN-18), unabhängig
 *    von der C++-Locale (keine Ausgabe über locale-abhängige Streams).
 *
 * ----------------------------------------------------------------------------
 *  Randfälle und Fehlerbedingungen
 * ----------------------------------------------------------------------------
 *  - Null-Kinder (optionale Teile wie fehlende inline_condition) werden
 *    ausgelassen, nicht als „null“ ausgegeben.
 *  - FehlerAnweisung und FehlerAusdruck werden als „<Fehler>“ mit Position
 *    ausgegeben.
 *  - Sehr lange Strings werden nicht gekürzt (Tests sollen exakt sein).
 *
 * ----------------------------------------------------------------------------
 *  Tests
 * ----------------------------------------------------------------------------
 *  tests/unit/parser verwendet den Dump als Golden-Vergleich. Geplant ist
 *  zusätzlich tests/unit/ast (gibt es noch nicht): Dump kleiner,
 *  handgebauter Bäume.
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-064: Das Ausgabeformat für `double` steht in REQ-SYN-18; der Dump
 *         verwendet dieselbe Schreibweise.
 */

#include "deutsch/ast/AstAusgabe.hpp"

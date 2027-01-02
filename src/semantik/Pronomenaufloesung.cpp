/**
 * ============================================================================
 *  Datei:        src/semantik/Pronomenaufloesung.cpp   (INTERN)
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Implementierung des Pronomen-Passes (siehe Header).
 *
 * ----------------------------------------------------------------------------
 *  Algorithmus
 * ----------------------------------------------------------------------------
 *  Ein RekursiverBesucher mit Zustand:
 *   - aktuellesSubjekt: Subjekt der gerade besuchten Anweisung (Zuweisung:
 *     Ziel; Ausgabe: Sprecher; Berechnung: Subjekt; Strukturinstanz:
 *     Variable).
 *   - bedingungsSubjekt: Subjekt der Bedingung der umgebenden
 *     Wenn-Anweisung (für Pronomen als Subjekt der Aktion).
 *   - Stapel der Blöcke; je Block die Liste der bisherigen Sätze mit den
 *     darin genannten Variablen (für „die zwei“/„beide“).
 *
 *  Pro Anweisung:
 *   1. Subjekt bestimmen (Pronomen-Subjekt → bedingungsSubjekt).
 *   2. „die zwei“/„beide“: Variablen der Bedingung desselben Satzes; sonst
 *      die Sätze des aktuellen Blocks rückwärts durchgehen, bis zwei
 *      verschiedene Variablen gefunden sind. Blockgrenzen werden nicht
 *      überschritten (REQ-LEX-09).
 *   3. Alle PronomenInfo/PronomenRef der Anweisung auf das Subjekt setzen,
 *      DiesRef auf den ausgegebenen Ausdruck.
 *   4. Muster „Pronomen + Bezeichner“ → FeldZugriff-Knoten mit Basis =
 *      Subjekt-Referenz erzeugen (Ersetzung im AST).
 *   5. Muster „Pronomen + Wertnomen“ (Synonyme.md, Abschnitt 8) → als „Feld
 *      oder Wertnomen“ markieren.
 *   6. Genannte Variablen in die Satzliste des Blocks eintragen.
 *
 *  Abschluss (Hilfsfunktion, von der Typpruefung aufgerufen, sobald der Typ
 *  des Subjekts bekannt ist):
 *   - Subjekt ist eine Struktur mit Feld gleichen Namens → FeldZugriff.
 *   - Sonst Wertnomen → Wert der Variable, bei unpassendem Typ mit
 *     Umwandlung und Warnung (REQ-SYN-10, siehe Typpruefung).
 *   - Sonst FEHLER_UNBEKANNTER_BEZEICHNER.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - „es“ und „sich“ in festen Phrasen („rechnet es aus“, „merkt sich“)
 *    erreichen diesen Pass nicht (vom Parser als Phrasenteil verbraucht,
 *    REQ-LEX-02).
 *  - Mehrere Pronomen in einer Anweisung („Paul hat seinen Namen in ...
 *    geändert“) beziehen sich alle auf dasselbe Subjekt.
 *  - Mit „und“ verbundene Anweisungen hat der Parser bereits getrennt
 *    (EBNF statement). Für die Suche nach „die zwei“ zählen sie zusammen
 *    als ein Satz; der Parser vermerkt dafür die Satzgrenze.
 *  - Plural-Subjekt mit Pronomen („Anna und Paula sagen ihren Wert.“): Das
 *    Pronomen bezieht sich auf alle Subjekte; die Werte werden in einer
 *    Zeile ausgegeben (REQ-LEX-09).
 *  - Pronomen in Strings werden nicht betrachtet; in Platzhaltern stehen
 *    nur Namen und Rechnungen (EBNF placeholder).
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-015, F-017, F-028, F-031, F-061 – siehe Header.
 */

#include "Pronomenaufloesung.hpp"

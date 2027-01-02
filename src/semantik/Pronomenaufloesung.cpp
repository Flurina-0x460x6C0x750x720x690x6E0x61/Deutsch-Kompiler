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
 *   - aktuellesSubjekt: Bezeichner des Subjekts der gerade besuchten
 *     Anweisung (bei Zuweisung: Ziel; Ausgabe: Sprecher; Berechnung:
 *     Subjekt; Strukturinstanz: Variable; Funktionskörper: Funktionsname).
 *   - vorherigesSubjekt: Subjekt der zuletzt abgeschlossenen Anweisung bzw.
 *     der Bedingung eines Wenn (für Personalpronomen als Subjekt).
 *   - Stapel für Blöcke: beim Betreten eines Blocks wird der Zustand
 *     gesichert und das Bedingungssubjekt als vorherigesSubjekt gesetzt;
 *     beim Verlassen wiederhergestellt.
 *
 *  Pro Anweisung:
 *   1. Subjekt bestimmen (bei Pronomen-Subjekt: vorherigesSubjekt; fehlt
 *      es → Fehler E-SEM „Pronomen ohne Bezug“).
 *   2. Alle PronomenInfo/PronomenRef/DiesRef der Anweisung auf das Subjekt
 *      setzen.
 *   3. Muster „Pronomen + Bezeichner“ → FeldZugriff-Knoten mit Basis =
 *      Subjekt-Referenz erzeugen (Ersetzung im AST).
 *   4. Muster „Pronomen + Wertnomen“ bei Wertnomen, die zugleich mögliche
 *      Feldnamen sind („Alter“, „Namen“, „Gewicht“, „Größe“, „Reichweite“,
 *      ...) → Ausdruck als „offen“ markieren; Finalisierung nach der
 *      Typpruefung:
 *        - Subjekt ist Struktur mit Feld gleichen Namens → FeldZugriff,
 *        - sonst Wertnomen dekorativ (Wert des Subjekts).
 *   5. Subjekt als vorherigesSubjekt merken.
 *
 *  Finalisierungsfunktion (separat, nach Typpruefung aufgerufen):
 *   - Offene Markierungen gemäß Schritt 4 auflösen.
 *   - FeldZugriff auf nicht existierendes Feld: je nach Entscheidung F-017
 *     → Fehler „Struktur <T> hat kein Feld <F>“ (mit Vorschlag per
 *     Editierdistanz) oder Zeiger-Fallback mit Warnung.
 *   - FeldZugriff auf Nicht-Struktur → Wert der Variable (Spez.), mit
 *     Warnung.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - „es“ in festen Phrasen („rechnet es aus“) erreicht diesen Pass nicht
 *    (vom Parser als Phrasenteil verbraucht).
 *  - Mehrere Pronomen in einer Anweisung („Paul hat seinen Namen in ...
 *    geändert“) beziehen sich alle auf dasselbe Subjekt.
 *  - Pronomen in Frage/Antwort-Texten sind Teil von Strings und werden
 *    nicht betrachtet.
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-015, F-017, F-031, F-061.
 */

#include "Pronomenaufloesung.hpp"

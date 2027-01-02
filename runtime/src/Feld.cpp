/**
 * @file Feld.cpp
 * @brief Komponente: Laufzeitbibliothek – Felder fester Größe (Arrays).
 *
 * Verantwortung:
 *   Ein- und zweidimensionale Arrays mit fester Größe aus EBNF `array_def`
 *   („Ein Spielbrett besteht aus 3 * 3 Feldern ...“, „Ein Regal besteht aus
 *   5 Feldern.“): Lesen, Schreiben und Suchen (REQ-SYN-12, Beispiele 28,
 *   29, 40).
 *
 * Rolle in der Pipeline:
 *   Laufzeitgegenstück zu ArrayDefinition, ElementZuweisung, ElementZugriff
 *   und WertSuchen im AST, soweit sie Arrays betreffen.
 */

#include "deutsch_laufzeit/Laufzeit.hpp"

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Feldobjekt: Objektkopf + Elementart (INT, DOUBLE, TEXT) + Zeilenanzahl +
// Feldanzahl je Zeile + Elemente in zeilenweiser Anordnung. Die Elementart
// bestimmt der Kompiler: „Buchstaben“, „Zeichenketten“, „Text“ → TEXT,
// „Zahlen“ → DOUBLE, „Ganzzahlen“ → INT, ohne Angabe aus der ersten
// Zuweisung (REQ-SYN-12).
//
// Funktionen:
//   - deu_feld_neu(Zeilen, Felder, Elementart): Initialwerte "" bei Texten,
//     0 bei INT, 0,0 bei DOUBLE. Ein eindimensionales Array hat eine Zeile.
//   - deu_feld_setze_*(Feld, Zeile, Feldnummer, Wert)
//   - deu_feld_lies_int/_double(Ziel, Feld, Zeile, Feldnummer),
//     deu_feld_lies_text(Feld, Zeile, Feldnummer)
//     Zeile und Feldnummer zählen ab 1; die Laufzeit prüft sie und rechnet
//     erst danach in den Index (Zeile - 1) * Felder + (Feldnummer - 1) um.
//     Bei eindimensionalen Arrays übergibt der Kompiler die Zeile 1.
//   - deu_feld_suche_*(Feld, Wert, Anzeige): erstes Vorkommen, Zeile für
//     Zeile; liefert den laufenden Index ab 1. Das Array bleibt
//     unverändert.
//
// „5 * 9 Feldern“ = 5 Zeilen mit je 9 Feldern (REQ-SYN-12).
//
// ---------------------------------------------------------------------------
// Zusammenspiel mit anderen Komponenten
// ---------------------------------------------------------------------------
//
//   - Speicher.cpp (Allokation), Fehler.cpp (Grenzverletzungen). Ausgegeben
//     werden nur einzelne Felder („gibt das erste Feld aus“): Der
//     generierte Code liest das Feld und ruft deu_ausgabe_* auf.
//   - Umwandlung in die Elementart (samt Warnung) und Umwandlung des
//     gesuchten Werts erledigt der generierte Code (REQ-SYN-02,
//     REQ-SYN-13).
//   - Der Kompiler meldet einen Index außerhalb der Grenzen bereits selbst,
//     wenn er beim Kompilieren feststeht.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Index außerhalb: LAUFZEITFEHLER_ARRAYINDEX_AUSSERHALB, Exit-Code 8.
//     Die Spezifikation legt nicht fest, welche Zahl bei zweidimensionalen
//     Arrays als <Länge des Arrays> gilt; geplant ist die Grenze der
//     verletzten Angabe (Anzahl der Zeilen bzw. der Felder je Zeile).
//   - Gesuchter Wert nicht enthalten: LAUFZEITFEHLER_WERT_NICHT_IM_ARRAY,
//     Exit-Code 8.
//   - Texte werden Byte für Byte verglichen, Zahlen nach ihrem Wert.
//   - Größe 0 oder negativ: muss der Kompiler ablehnen; in der Laufzeit
//     interner Fehler.
//   - Produkt Zeilen × Felder zu groß → Überlaufprüfung vor der
//     Allokation, sonst Speichermangel (Fehler.cpp).
//   - Herausnehmen gibt es bei Arrays nicht (feste Größe, REQ-SYN-12).
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-056: Dimensionen, Zählung ab 1, Elementtypen, Initialwerte,
//     Lesezugriff; Buchstaben sind Strings (REQ-SYN-12, REQ-LEX-03).
//   - F-064: Ausgabe einzelner Felder (REQ-SYN-12, REQ-SYN-18).

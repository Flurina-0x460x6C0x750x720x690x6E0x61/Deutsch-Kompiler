/**
 * @file Feld.cpp
 * @brief Komponente: Laufzeitbibliothek – zweidimensionale Felder (Arrays).
 *
 * Verantwortung:
 *   Feste, nicht in der Größe veränderbare 2D-Felder aus EBNF `array_def`
 *   („Ein Spielbrett besteht aus 3 * 3 Feldern ...“) und Schreibzugriff
 *   aus `array_write` (Beispiele 28, 29).
 *
 * Rolle in der Pipeline:
 *   Laufzeitgegenstück zu ArrayDefinition/ArraySchreiben im AST.
 */

#include "deutsch_laufzeit/Laufzeit.hpp"

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Feldobjekt: Objektkopf + Elementart (ZEICHEN für „wo Buchstaben ...“,
// INT für „wo Zahlen ...“) + Zeilenanzahl + Spaltenanzahl + Elemente in
// zeilenweiser Anordnung (Index = Zeile * Spalten + Spalte).
//
// Funktionen:
//   - deu_feld_neu(Zeilen, Spalten, Elementart): Initialwerte vorläufig
//     Leerzeichen (Zeichen) bzw. 0 (Zahlen) – F-056.
//   - deu_feld_setze_*(Feld, Zeile, Spalte, Wert, Fehlerort): Indizes sind
//     NULLBASIERT; die Umrechnung von Ordinalzahlen („im ersten Feld in der
//     zweiten Zeile“ → Zeile 1, Spalte 0) erfolgt im Kompiler.
//   - deu_feld_lies_*: vorbereitet für einen späteren Lesezugriff, der in
//     der Spezifikation noch fehlt (F-056).
//
// Dimensionsreihenfolge (vorläufig nach Beispiel 29): „5 * 9 Feldern“ =
// 5 Zeilen × 9 Spalten; „Feld“ = Spalte, „Zeile“ = Zeile.
//
// ---------------------------------------------------------------------------
// Zusammenspiel mit anderen Komponenten
// ---------------------------------------------------------------------------
//
//   - Speicher.cpp (Allokation), Fehler.cpp (Grenzverletzungen),
//     Ausgabe.cpp (eventuelle Ausgabe ganzer Felder, F-064).
//   - Semantik prüft literale Indizes bereits zur Compile-Zeit; die
//     Laufzeitprüfung ist eine zweite Sicherung.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Größe 0 oder negativ: sollte der Kompiler ablehnen; die Laufzeit
//     meldet trotzdem einen Laufzeitfehler.
//   - Produkt Zeilen × Spalten zu groß → Überlaufprüfung vor der
//     Allokation, sonst Speichermangel-Fehler.
//   - Index außerhalb → Laufzeitfehler mit Fehlerort.
//   - Mehrere Zeichen in ein Zeichenfeld schreiben (F-056): Kompiler
//     entscheidet; Laufzeit speichert genau einen Codepoint.
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-056 (gesamte Array-Semantik), F-064.

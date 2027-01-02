#ifndef ZWISCHENCODE_HPP
#define ZWISCHENCODE_HPP

/**
 * @file Zwischencode.hpp
 * @brief Komponente: codegen (intern) – eigener Zwischencode des Kompilers
 *        und sein Erbauer.
 *
 * Verantwortung:
 *   Definiert den Zwischencode zwischen AST und Maschinencode (NFR-01:
 *   AST → Zwischencode → eigener Codegenerator → eigener Linker) und
 *   kapselt seinen Aufbau, damit der ZwischencodeGenerator nur noch
 *   „semantische“ Operationen aufruft (z. B. „addiere zwei Ganzzahlen“,
 *   „springe bedingt“, „rufe Funktion auf“). Der Zwischencode ist ein
 *   einfacher Drei-Adress-Code mit Basisblöcken und entsteht im Speicher;
 *   er wird an kein externes Werkzeug übergeben. Eine Textform entsteht
 *   nur auf Wunsch (Entwickleroption --zwischencode, Tests).
 *   Der Zwischencode ist unabhängig von x86-64; alles Maschinenabhängige
 *   steht in X86Codegenerator.
 *
 * Rolle in der Pipeline:
 *   Hilfsschicht unterhalb des ZwischencodeGenerator und Eingabe des
 *   X86Codegenerator; nicht Teil der öffentlichen Schnittstelle (liegt
 *   deshalb unter src/, nicht unter include/).
 */

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Datenstrukturen
//   - ZwischencodeModul: Funktionen, globale Variablen, Konstanten
//     (String-Pool), Liste der externen Funktionen (Laufzeit).
//   - ZcFunktion: Name (aus Namensmangling), Parameter, lokale Slots,
//     Liste der Basisblöcke.
//   - ZcBlock: Folge von Befehlen, endet mit genau einem Abschlussbefehl
//     (Sprung, bedingter Sprung, Rückgabe).
//   - ZcBefehl: Operation + bis zu zwei Operanden + Ziel. Operationen
//     (sinngemäß): Rechenarten für Ganzzahl und Gleitkommazahl, Vergleiche,
//     Laden/Speichern (lokaler Slot, globale Variable, Strukturfeld),
//     Umwandlungen (Ganzzahl ↔ Gleitkommazahl), Aufruf, Sprünge, Rückgabe.
//   - ZcTyp: die wenigen Maschinentypen des Zwischencodes (Ganzzahl,
//     Gleitkommazahl, Zeichen, Zeiger); Breiten laut Typabbildung im
//     ZwischencodeGenerator.
//   - „Wert“-Handle: virtuelles Register oder Konstante, jeweils mit Typ.
//     Die Zuordnung zu Maschinenregistern und Stapelplätzen geschieht erst
//     im X86Codegenerator.
//
// Klasse ZwischencodeErbauer
//   - Besitzt das ZwischencodeModul während des Aufbaus und liefert das
//     fertige Modul an die Werkzeugkette weiter.
//   - Vergibt lesbare Namen für Basisblöcke (Präfixe wie „wenn_dann“,
//     „schleife_kopf“, „schleife_rumpf“, „schleife_ende“ + Zähler) und
//     nummeriert die virtuellen Register.
//   - Operationen (sinngemäß): Funktion beginnen/beenden, Block beginnen,
//     Befehle anhängen, lokalen Slot anlegen.
//   - String-Konstanten-Pool: gleicher Inhalt → gleiche globale Konstante
//     (Deduplizierung).
//
// Prüfer und Textausgabe
//   - „pruefeModul“: prüft die Regeln des Zwischencodes (jeder Block endet
//     mit einem Abschlussbefehl, Typen der Operanden passen, Sprungziele
//     existieren). Ein Verstoß ist ein interner Kompilerfehler.
//   - „druckeModul“: stabile, zeilenweise Textform für Tests und
//     --zwischencode.
//
// ---------------------------------------------------------------------------
// Zusammenspiel mit anderen Komponenten
// ---------------------------------------------------------------------------
//
//   - Aufgebaut wird der Zwischencode ausschließlich vom
//     ZwischencodeGenerator.
//   - Gelesen wird er vom X86Codegenerator (über die Werkzeugkette).
//   - Symbolnamen kommen bereits fertig vom Namensmangling.
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   Keine (eigener Zwischencode festgelegt durch NFR-01).

#endif // ZWISCHENCODE_HPP

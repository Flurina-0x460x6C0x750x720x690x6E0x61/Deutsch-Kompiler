/**
 * @file Zwischencode.cpp
 * @brief Komponente: codegen (intern) – Aufbau, Prüfung und Textausgabe des
 *        eigenen Zwischencodes.
 *
 * Verantwortung: siehe Zwischencode.hpp.
 */

#include "Zwischencode.hpp"

// ---------------------------------------------------------------------------
// Algorithmen / Ablauf
// ---------------------------------------------------------------------------
//
// Lokale Variablen:
//   - Jede lokale Variable und jeder Parameter erhält einen lokalen Slot
//     der Funktion. Slots werden einmal je Funktion angelegt (nicht je
//     Schleifendurchlauf); der X86Codegenerator legt sie im Stapelrahmen
//     der Funktion ab.
//   - Zwischenergebnisse stehen in virtuellen Registern. Jedes virtuelle
//     Register wird genau einmal beschrieben; Variablen, die mehrfach
//     beschrieben werden, laufen über Laden/Speichern ihres Slots. Eine
//     SSA-Form mit Phi-Befehlen wird dadurch nicht benötigt.
//
// Basisblöcke:
//   - Jeder Block muss mit genau einem Abschlussbefehl enden. Der Erbauer
//     merkt sich, ob der aktuelle Block bereits abgeschlossen ist; beginnt
//     ein neuer Block ohne Abschlussbefehl im alten, wird automatisch ein
//     unbedingter Sprung eingefügt. Nach einer Rückgabe erzeugter Code
//     (z. B. Anweisungen nach „gibt ... zurück“, F-050) landet in einem
//     neuen, unerreichbaren Block, damit der Zwischencode gültig bleibt
//     („pruefeModul“ prüft das vor der Erzeugung des Maschinencodes).
//
// String-Konstanten:
//   - Inhalt wird als UTF-8-Bytefolge in eine konstante globale Bytefolge
//     gelegt. Länge in Bytes (nicht Zeichen) plus abschließendes Nullbyte.
//   - Zusätzlich wird die Bytelänge separat an die Laufzeit übergeben,
//     damit Strings mit eingebetteten Nullbytes nicht abgeschnitten werden.
//   - Deduplizierung über eine Tabelle Inhalt → globaler Name.
//
// Gleitkommakonstanten:
//   - Werden mit ihrem exakten Bitmuster gespeichert (kein Umweg über
//     Text), damit keine Rundung entsteht.
//     Hinweis: Der Zahlenbereich der Sprache (REQ-SYN-01) geht über
//     double hinaus; die passende Darstellung wird mit der Typabbildung im
//     ZwischencodeGenerator festgelegt.
//
// Textausgabe:
//   - Eine Zeile je Befehl, Blocknamen als Marken, Strings mit Hex-Escapes
//     für alle Bytes außerhalb von ASCII. Die Ausgabe ist deterministisch
//     (gleiche Eingabe → gleicher Text), damit Tests Ausschnitte
//     vergleichen können.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Leere Funktion: erhält trotzdem einen Eintrittsblock mit Rückgabe.
//   - Sehr lange Strings (Dateiinhalte als Literal) – keine Grenze.
//   - Programmierfehler im Generator (Befehl außerhalb einer Funktion,
//     Typen passen nicht) → Assertion im Debug-Build, sonst Fehler aus
//     „pruefeModul“.
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-020 (Inhalte von Strings, Escape-Sequenzen der Quellsprache sind
//   bereits vom Lexer aufgelöst).

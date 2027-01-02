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
//   - Zahlen der Sprache (32 Byte) stehen immer in einem Slot, auch
//     Zwischenergebnisse; Laufzeitaufrufe erhalten die Adresse des Slots.
//   - Übrige Zwischenergebnisse (Zeiger, Maschinenzahlen) stehen in
//     virtuellen Registern. Jedes virtuelle
//     Register wird genau einmal beschrieben; Variablen, die mehrfach
//     beschrieben werden, laufen über Laden/Speichern ihres Slots. Eine
//     SSA-Form mit Phi-Befehlen wird dadurch nicht benötigt.
//
// Basisblöcke:
//   - Jeder Block muss mit genau einem Abschlussbefehl enden. Der Erbauer
//     merkt sich, ob der aktuelle Block bereits abgeschlossen ist; beginnt
//     ein neuer Block ohne Abschlussbefehl im alten, wird automatisch ein
//     unbedingter Sprung eingefügt. Nach einem Abschlussbefehl erzeugter
//     Code (z. B. Anweisungen nach „gibt ... zurück“) landet in einem
//     neuen, unerreichbaren Block, damit der Zwischencode gültig bleibt
//     („pruefeModul“ prüft das vor der Erzeugung des Maschinencodes). Text
//     hinter „Das Programm endet hier.“ und „Die Funktion endet hier.“
//     kommt hier nicht an, er wird nicht kompiliert (REQ-SEM-07).
//
// String-Konstanten:
//   - Inhalt wird als UTF-8-Bytefolge in eine konstante globale Bytefolge
//     gelegt. Länge in Bytes (nicht Zeichen) plus abschließendes Nullbyte.
//   - Zusätzlich wird die Bytelänge separat an die Laufzeit übergeben,
//     damit Strings mit eingebetteten Nullbytes nicht abgeschnitten werden.
//   - Deduplizierung über eine Tabelle Inhalt → globaler Name.
//
// Zahlkonstanten:
//   - 32 Byte, mit exaktem Bitmuster gespeichert (256-Bit-Ganzzahl bzw.
//     binary256, REQ-SYN-01). Der Kompiler rechnet auch intern nie über
//     den 64-Bit-double von C++, damit keine Rundung entsteht.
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
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-020: Escape-Sequenzen und Platzhalter in Strings sind bereits vom
//     Parser ausgewertet (REQ-LEX-03).

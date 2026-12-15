/**
 * @file IrSchreiber.cpp
 * @brief Komponente: codegen (intern) – Aufbau des IR über die LLVM-API.
 *
 * Verantwortung: siehe IrSchreiber.hpp.
 */

#include "IrSchreiber.hpp"

// ---------------------------------------------------------------------------
// Algorithmen / Ablauf
// ---------------------------------------------------------------------------
//
// Lokale Variablen:
//   - Werden als alloca im Eintrittsblock angelegt (nicht in
//     Schleifenrümpfen – sonst wächst der Stack pro Durchlauf). Dafür
//     setzt der Schreiber einen zweiten IRBuilder an den Anfang des
//     Eintrittsblocks.
//   - Die Umwandlung in SSA-Register übernimmt der Pass-Manager der
//     eingebundenen LLVM-Bibliotheken (mem2reg, ab -O1) in der
//     Werkzeugkette.
//
// Basisblöcke:
//   - Jeder Block muss mit genau einem Terminator enden. Der Schreiber
//     merkt sich, ob der aktuelle Block bereits terminiert ist; beginnt
//     ein neuer Block ohne Terminator im alten, wird automatisch ein
//     unbedingter Sprung eingefügt. Nach „ret“ erzeugter Code (z. B.
//     Anweisungen nach „gibt ... zurück“, F-050) landet in einem neuen,
//     unerreichbaren Block, damit das IR gültig bleibt (der LLVM-Verifier
//     prüft das vor der Objekterzeugung).
//
// String-Konstanten:
//   - Inhalt wird als UTF-8-Bytefolge in ein konstantes globales Array
//     gelegt (ConstantDataArray). Länge in Bytes (nicht Zeichen) plus
//     abschließendes Nullbyte.
//   - Zusätzlich wird die Bytelänge separat an die Laufzeit übergeben,
//     damit Strings mit eingebetteten Nullbytes nicht abgeschnitten werden.
//   - Deduplizierung über eine Tabelle Inhalt → globaler Name.
//
// Gleitkommakonstanten:
//   - Werden als APFloat bzw. ConstantFP aus dem exakten Bitmuster
//     erzeugt (kein Umweg über Text), damit keine Rundung entsteht.
//     Hinweis: Der Zahlenbereich der Sprache (REQ-SYN-01) geht über
//     double hinaus; der passende LLVM-Typ wird mit der Typabbildung im
//     LlvmIrGenerator festgelegt.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Leere Funktion: erhält trotzdem einen Eintrittsblock mit „ret“.
//   - Sehr lange Strings (Dateiinhalte als Literal) – keine Grenze.
//   - Programmierfehler im Generator (Befehl außerhalb einer Funktion,
//     Typen passen nicht) → Assertion im Debug-Build.
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-020 (Inhalte von Strings, Escape-Sequenzen der Quellsprache sind
//   bereits vom Lexer aufgelöst).

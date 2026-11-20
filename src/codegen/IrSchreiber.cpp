/**
 * @file IrSchreiber.cpp
 * @brief Komponente: codegen (intern) – Implementierung der IR-Textausgabe.
 *
 * Verantwortung: siehe IrSchreiber.hpp.
 */

// ---------------------------------------------------------------------------
// Algorithmen / Ablauf
// ---------------------------------------------------------------------------
//
// SSA-Namen:
//   - Pro Funktion ein Zähler; temporäre Werte erhalten fortlaufende
//     Nummern. Achtung: LLVM verlangt bei unbenannten Werten lückenlose
//     Nummerierung in Definitionsreihenfolge (inklusive unbenannter
//     Blöcke). Um Fehler zu vermeiden, werden alle Werte und Blöcke
//     BENANNT (z. B. Präfix „t“ + Zahl); dann ist die Reihenfolge egal.
//   - Lokale Variablen werden als alloca im Eintrittsblock angelegt
//     (nicht in Schleifenrümpfen – sonst wächst der Stack pro Durchlauf).
//     Dafür hält der Schreiber einen separaten Puffer für den
//     Eintrittsblock, der beim Abschluss der Funktion vorangestellt wird.
//     Optimierung zu SSA-Registern übernimmt clang (mem2reg) bei -O1+.
//
// Basisblöcke:
//   - Jeder Block muss mit genau einem Terminator enden. Der Schreiber
//     merkt sich, ob der aktuelle Block bereits terminiert ist; beginnt
//     ein neuer Block ohne Terminator im alten, wird automatisch ein
//     unbedingter Sprung eingefügt. Nach „ret“ erzeugter Code (z. B.
//     Anweisungen nach „gibt ... zurück“, F-050) landet in einem neuen,
//     unerreichbaren Block, damit das IR gültig bleibt.
//
// String-Konstanten:
//   - Inhalt wird als UTF-8-Bytefolge ausgegeben. Druckbare ASCII-Zeichen
//     außer Backslash und Anführungszeichen erscheinen direkt, alle anderen
//     Bytes (Umlaute, Steuerzeichen, Zeilenumbrüche) als Backslash plus
//     zwei Hexziffern. Länge in Bytes (nicht Zeichen) plus abschließendes
//     Nullbyte.
//   - Zusätzlich wird die Bytelänge separat an die Laufzeit übergeben,
//     damit Strings mit eingebetteten Nullbytes nicht abgeschnitten werden.
//   - Deduplizierung über eine Tabelle Inhalt → globaler Name.
//
// Gleitkommakonstanten:
//   - LLVM verlangt für double eine exakte Darstellung; Werte wie 0,1 sind
//     nicht exakt darstellbar und müssen in Hexform (64-Bit-Bitmuster)
//     ausgegeben werden. Der Schreiber gibt daher alle double-Konstanten
//     im Hexformat aus.
//
// Namen in Anführungszeichen:
//   - Enthält ein Name Zeichen außerhalb von [A-Za-z0-9._$], wird er in
//     Anführungszeichen gesetzt. Das Namensmangling vermeidet das im
//     Normalfall bereits.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Leere Funktion: erhält trotzdem einen Eintrittsblock mit „ret“.
//   - Sehr lange Strings (Dateiinhalte als Literal) – keine Grenze, aber
//     Puffer effizient aufbauen (Anhängen statt Kopieren).
//   - Programmierfehler im Generator (Befehl außerhalb einer Funktion,
//     Typen passen nicht) → Assertion im Debug-Build.
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-020 (Inhalte von Strings, Escape-Sequenzen der Quellsprache sind
//   bereits vom Lexer aufgelöst), F-071.

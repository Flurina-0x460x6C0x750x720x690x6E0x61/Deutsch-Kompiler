/**
 * @file Namensmangling.cpp
 * @brief Komponente: codegen (intern) – Implementierung des Namensmanglings.
 */

#include "Namensmangling.hpp"

// ---------------------------------------------------------------------------
// Algorithmen / Ablauf
// ---------------------------------------------------------------------------
//
// ASCII-sichere Umschreibung eines Bezeichners:
//   - [A-Za-z0-9] bleiben unverändert.
//   - Umlaute und ß werden NICHT als „ae/oe/ue/ss“ umgeschrieben, weil das
//     Kollisionen erzeugt (Bezeichner „Mueller“ und „Müller“ wären gleich).
//     Stattdessen: Unterstrich als Fluchtzeichen + Codepoint in Hex +
//     Unterstrich (z. B. ä → „_e4_“). Ein echter Unterstrich im Bezeichner
//     (F-013: laut EBNF erlaubt) wird verdoppelt („__“), damit die
//     Umschreibung umkehrbar und kollisionsfrei bleibt.
//   - Für Lesbarkeit in Fehlermeldungen des eigenen Linkers kann ein
//     Rückübersetzer (Demangler) für Diagnosen bereitgestellt werden.
//
// Längenpräfixe:
//   - Jeder Namensteil (Modul, Name) wird mit seiner Länge in Bytes nach
//     der Umschreibung präfixiert. Damit sind Modul „Ab“ + Name „C“ und
//     Modul „A“ + Name „BC“ unterscheidbar.
//
// Typkürzel für Überladungen:
//   - Rekursiv über die Typstruktur: Liste von double → „ld“.
//   - Strukturtypen: „S“ + Längenpräfix + Name.
//   - Funktionen ohne Parameter erhalten das Kürzel „v“.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Kollision mit Symbolen der C-Bibliothek („main“, „printf“, „exit“):
//     ausgeschlossen, da alle erzeugten Namen mit „deu“ + Kennbuchstabe
//     beginnen. Einzige Ausnahme ist „main“, das der Generator direkt
//     erzeugt.
//   - Windows/COFF: Symbolnamen sind auf keine praxisrelevante Länge
//     begrenzt; keine Sonderbehandlung nötig (Windows erst in einer
//     späteren Version, NFR-01).
//   - Gleichnamige Funktionen in verschiedenen Modulen: durch Modulpräfix
//     unterscheidbar; ob der Aufruf eindeutig ist, entscheidet die
//     Semantik (F-005).
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-005, F-013, F-050.

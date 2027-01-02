/**
 * @file Namensmangling.cpp
 * @brief Komponente: codegen (intern) – Implementierung des Namensmanglings.
 */

#include "Namensmangling.hpp"

// ---------------------------------------------------------------------------
// Algorithmen / Ablauf
// ---------------------------------------------------------------------------
//
//   1. Schlüssel bilden: Art, Bibliothek, Name und bei Funktionen die Anzahl
//      der Parameter. Die Teile werden getrennt verglichen, nicht als
//      zusammengesetzter Text; „Ab“ + „C“ und „A“ + „BC“ sind daher
//      verschieden.
//   2. Ist der Schlüssel bekannt, den vorhandenen Symbolnamen liefern, sonst
//      die nächste laufende Nummer der Art vergeben.
//   3. Die Nummern folgen der Reihenfolge, in der der ZwischencodeGenerator
//      die Definitionen durchläuft. Bei gleicher Eingabe entstehen so
//      gleiche Namen.
//
//   Bezeichner dürfen Umlaute, ß, ẞ, Ziffern und Unterstriche enthalten
//   (REQ-LEX-01). Da nur die Nummer im Symbolnamen steht, ist keine
//   Umschreibung in ASCII nötig, und „Mueller“ und „Müller“ können nicht
//   zusammenfallen.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Gleichnamige Funktionen in verschiedenen Bibliotheken: verschiedene
//     Schlüssel. Ob ein Aufruf zulässig ist, hat die Semantik bereits
//     geprüft (REQ-MOD-05 bis REQ-MOD-07).
//   - Funktion mit gleichem Namen und anderer Anzahl von Parametern: eigener
//     Symbolname (REQ-SYN-01).
//   - Lokale Variablen und Parameter erhalten keine Symbolnamen.
//   - Texte im Programm (Ausgaben, Dateinamen) sind keine Namen und bleiben
//     unverändert, auch wenn sie wie ein Funktionsname lauten.
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-005: keine Namen im Klartext (REQ-MOD-05).
//   - F-013: Zeichen in Bezeichnern (REQ-LEX-01).
//   - F-050: Arität statt Parametertypen (REQ-SYN-01).

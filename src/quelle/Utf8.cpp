/**
 * Datei:       src/quelle/Utf8.cpp
 * Komponente:  quelle (Namensraum deutsch::quelle::utf8)
 *
 * Verantwortung
 * -------------
 * Implementierung der UTF-8-Hilfsfunktionen aus include/deutsch/quelle/Utf8.hpp.
 */

#include "deutsch/quelle/Utf8.hpp"

// =============================================================================
// Algorithmen / Ablauf
// =============================================================================
//
// Dekodierung / Validierung (nach RFC 3629)
//   - Startbyte bestimmt die Länge:
//       0xxxxxxx → 1 Byte, 110xxxxx → 2, 1110xxxx → 3, 11110xxx → 4.
//   - Folgebytes müssen die Form 10xxxxxx haben.
//   - Abzulehnen sind:
//       * überlange Kodierungen (z. B. C0/C1 als Startbyte, E0 mit
//         Folgebyte < A0, F0 mit Folgebyte < 90),
//       * Surrogate U+D800–U+DFFF (ED mit Folgebyte ≥ A0),
//       * Codepoints > U+10FFFF (F4 mit Folgebyte ≥ 90, Startbytes F5–FF),
//       * abgeschnittene Sequenzen am Dateiende.
//   - validiere läuft linear und liefert den Offset des ersten Fehlers. Er
//     dient nur intern und den Tests: FEHLER_DATEI_NICHT_UTF8 nennt keine
//     Stelle (REQ-FILE-04, NFR-03).
//   - Ungültige Sequenzen bei dekodiere: Ergebnis „ungültig“, Länge 1,
//     damit Aufrufer weiterlaufen können (sollte nach der Vorprüfung nie
//     vorkommen).
//
// Klassifikation
//   - ASCII-Bereich über einfache Bereichsprüfungen.
//   - Umlaute als feste Codepoints: Ä U+00C4, Ö U+00D6, Ü U+00DC,
//     ä U+00E4, ö U+00F6, ü U+00FC, ß U+00DF, ẞ U+1E9E.
//   - Währungssymbole als feste Tabelle (Synonyme.md, Abschnitt 10).
//   - Keine Abhängigkeit von <locale> oder <cctype> (locale-abhängig und
//     byteweise – damit würden Umlaute zerstört, REQ-SYN-04).
//
// Groß-/Kleinschreibung
//   - Codepointweise über eine kleine statische Tabelle; Latin-1-
//     Supplement: Groß = Klein − 0x20 für U+00E0–U+00FE außer U+00F7 (÷);
//     U+00FF (ÿ) → U+0178.
//   - ß → ẞ bei zuGross; ẞ → ß bei zuKlein (REQ-SYN-04).
//   - Alle nicht abgedeckten Codepoints bleiben unverändert.

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - NUL-Bytes sind gültiges UTF-8. Die Vorprüfung wertet sie nicht als
//   Binärdatei; außerhalb von Strings meldet der Lexer sie als nicht
//   erlaubtes Zeichen (REQ-FILE-05).
// - Kombinierende Zeichen (A + U+0308): werden einzeln gezählt und sind
//   keine deutschen Buchstaben → FEHLER_ZEICHEN_NICHT_ERLAUBT außerhalb von
//   Strings; es wird nicht normalisiert (REQ-LEX-01).
// - zuGross/zuKlein auf ungültigem UTF-8: Bytes unverändert kopieren.

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-011: Zählung in Codepoints (NFR-02).
// - F-013: Zeichenmenge der Bezeichner, keine Normalisierung (REQ-LEX-01).
// - F-065: ß → ẞ (REQ-SYN-04).

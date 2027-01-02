#ifndef UTF8_HPP
#define UTF8_HPP
/**
 * Datei:       include/deutsch/quelle/Utf8.hpp
 * Komponente:  quelle (Namensraum deutsch::quelle::utf8)
 *
 * Verantwortung
 * -------------
 * Hilfsfunktionen für UTF-8 ohne externe Bibliotheken: Validierung,
 * Dekodierung einzelner Codepoints, Zeichenklassifikation für den Lexer und
 * Groß-/Kleinschreibungs-Abbildung für deutsche Buchstaben.
 *
 * Rolle in der Pipeline
 * ---------------------
 * - Vorprüfung: Validierung der vollständigen Datei (REQ-FILE-04).
 * - Quelldatei: Zählen von Codepoints für Spaltenangaben (NFR-02).
 * - Lexer: Dekodieren und Klassifizieren (Großbuchstabe? Buchstabe? Ziffer?
 *   Leerraum? Währungssymbol? außerhalb von Strings erlaubt?) für
 *   REQ-LEX-01 und REQ-FILE-05.
 * - Konstantenfaltung / Semantik: Byte-Summe für String→Zahl (REQ-SYN-02)
 *   ist trivial und braucht diese Datei nicht; die Groß-/Klein-Tabellen
 *   können aber zur Compile-Zeit-Faltung von Ausgaben verwendet werden.
 *
 * Hinweis: Die Laufzeitbibliothek (runtime/) benötigt dieselbe Groß-/Klein-
 * Abbildung (REQ-SYN-04), ist aber bewusst unabhängig vom Kompiler. Die
 * Tabellen sollten daher in beiden Komponenten aus derselben Definition
 * stammen (z. B. eine gemeinsame, rein datenhaltige Tabelle, die von beiden
 * eingebunden wird) oder durch Tests auf Gleichheit geprüft werden.
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Typ Codepoint – vorzeichenlose 32-Bit-Ganzzahl.
//
// Struktur DekodierErgebnis
//   - Codepoint, Länge in Bytes (1–4), Flag „gültig“.
//
// Funktion dekodiere(Sicht, Offset) → DekodierErgebnis
//   - Dekodiert genau einen Codepoint ab Offset.
//
// Funktion validiere(Bytes) → optional ByteOffset des ersten Fehlers
//   - Leer bei gültigem UTF-8; sonst Offset der ersten ungültigen Sequenz.
//
// Funktion zaehleCodepoints(Sicht) → Anzahl
//
// Funktion kodiere(Codepoint, Ziel) – hängt die UTF-8-Kodierung an.
//
// Klassifikation (alle mit Codepoint als Eingabe):
//   - istGrossbuchstabe – A–Z, Ä, Ö, Ü, ẞ (REQ-LEX-01).
//   - istKleinbuchstabe – a–z, ä, ö, ü, ß.
//   - istBuchstabe – beide zusammen; andere Buchstaben (é, ñ …) sind
//     außerhalb von Strings nicht zulässig.
//   - istZiffer – nur ASCII 0–9.
//   - istBezeichnerStart / istBezeichnerFolge – der reguläre Ausdruck
//     [A-ZÄÖÜẞ][a-zäöüß0-9_]* aus REQ-LEX-01, zentral an EINER Stelle.
//     Großbuchstaben sind nur als erstes Zeichen erlaubt, der Unterstrich
//     überall außer als erstes.
//   - istWhitespace – Leerzeichen, Tabulator, LF, CR. Das geschützte
//     Leerzeichen (U+00A0) gehört nicht dazu.
//   - istAnfuehrungszeichen – die sechs zulässigen Arten " ' ´ ` „ “ » «
//     mit Art und Rolle (öffnend/schließend), REQ-LEX-03.
//   - istWaehrungssymbol – Unicode-Kategorie Sc, Stand Unicode 15.0
//     (Synonyme.md, Abschnitt 10).
//   - istImQuelltextErlaubt – außerhalb von Strings und Anmerkungen nur
//     deutsche Buchstaben, Ziffern, Satzzeichen, Leerraum und
//     Währungssymbole (REQ-FILE-05); alles andere meldet der Lexer mit
//     FEHLER_ZEICHEN_NICHT_ERLAUBT.
//
// Groß-/Kleinschreibung (REQ-SYN-04):
//   - zuGross(Text) / zuKlein(Text) – ganze Zeichenketten, locale-
//     unabhängig, ASCII + Latin-1-Supplement (ä↔Ä, ö↔Ö, ü↔Ü, é↔É ...; in
//     Strings ist jedes Zeichen erlaubt).
//   - ß ↔ ẞ: zuGross liefert „ẞ“, nicht „SS“. Die Anzahl der Codepoints
//     bleibt gleich, die Byte-Länge nicht (ß 2 Bytes, ẞ 3 Bytes).

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// Wird von quelle/Quelldatei, vorpruefung/Dateipruefung, lexer/Lexer und
// semantik/Konstantenfaltung verwendet. Hat selbst keine Abhängigkeiten.

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-011: Gezählt werden Codepoints, keine Grapheme (NFR-02).
// - F-013: Nur deutsche Buchstaben, Ziffern und Unterstrich; ẞ ist als erstes
//   Zeichen zulässig; keine Unicode-Normalisierung (REQ-LEX-01).
// - F-020: Sechs Anführungszeichenarten, auch typografische (REQ-LEX-03).
// - F-065: ß wird zu ẞ (REQ-SYN-04).

#endif // UTF8_HPP

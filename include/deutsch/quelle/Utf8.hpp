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
 * - Vorprüfung: Validierung (REQ-FILE-04) mit Angabe der ersten ungültigen
 *   Stelle.
 * - Quelldatei: Zählen von Codepoints für Spaltenangaben (F-011).
 * - Lexer: Dekodieren und Klassifizieren (Großbuchstabe? Buchstabe? Ziffer?
 *   Whitespace?) für REQ-LEX-01.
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
//   - istGrossbuchstabe – A–Z, Ä, Ö, Ü (REQ-LEX-01); ob weitere
//     (É, ẞ) zählen, hängt von F-013 ab.
//   - istKleinbuchstabe – a–z, ä, ö, ü, ß.
//   - istBuchstabe, istZiffer (nur ASCII 0–9).
//   - istBezeichnerStart / istBezeichnerFolge – die vom Lexer verwendete
//     Regel, zentral an EINER Stelle definiert, damit F-013 nur hier
//     umgesetzt werden muss (Folgezeichen: Buchstaben, Ziffern, ggf. „_“).
//   - istWhitespace – Leerzeichen, Tabulator, LF, CR; ggf. geschütztes
//     Leerzeichen U+00A0 (zu entscheiden; Vorschlag: als Whitespace mit
//     Warnung).
//   - istTypografischesAnfuehrungszeichen – „ “ ” » « ‚ ‘ ’ für gezielte
//     Fehlermeldungen (F-020).
//
// Groß-/Kleinschreibung:
//   - zuGross(Text) / zuKlein(Text) – ganze Zeichenketten, locale-
//     unabhängig, ASCII + Latin-1-Supplement (ä↔Ä, ö↔Ö, ü↔Ü, é↔É ...).
//   - Sonderfall ß: zuGross liefert „SS“ (Vorschlag F-065 (a)); dadurch
//     kann sich die Länge ändern.

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// Wird von quelle/Quelldatei, vorpruefung/Dateipruefung, lexer/Lexer und
// semantik/Konstantenfaltung verwendet. Hat selbst keine Abhängigkeiten.

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-013: genaue Zeichenmenge für Bezeichner (Unterstrich, andere
//   Buchstaben, Normalisierung NFC/NFD).
// - F-065: ß → „SS“ oder „ẞ“; Umfang der Tabellen.
// - F-011: Zählen von Codepoints vs. Graphemen.

#endif // UTF8_HPP

#ifndef QUELLPOSITION_HPP
#define QUELLPOSITION_HPP
/**
 * Datei:       include/deutsch/quelle/Quellposition.hpp
 * Komponente:  quelle (Namensraum deutsch::quelle)
 *
 * Verantwortung
 * -------------
 * Beschreibt Positionen und Bereiche im Quelltext. Diese kleinen Werttypen
 * werden von praktisch jeder Komponente verwendet (Token, AST-Knoten,
 * Diagnosen, Zeileninformation im generierten Code) und sind deshalb die
 * unterste Schicht des Kompilers. Die Datei ist bewusst header-only geplant;
 * es gibt keine zugehörige .cpp-Datei.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Der Lexer erzeugt für jedes Token einen Quellbereich, der Parser überträgt
 * Bereiche auf AST-Knoten (Bereich eines Knotens = Vereinigung der Bereiche
 * seiner Token), die Semantik und der Codegenerator verwenden sie für
 * Diagnosen (NFR-02) bzw. für Laufzeitfehlermeldungen (F-070).
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Typ DateiId
//   - Kleine, ganzzahlige, undurchsichtige Kennung einer Quelldatei innerhalb
//     der Quellverwaltung (siehe Quelldatei.hpp). Wird statt eines Pfades
//     gespeichert, damit Positionen klein und billig kopierbar bleiben.
//   - Ein reservierter Wert „keine Datei“ dient für Diagnosen ohne
//     Quelltextbezug (z. B. Kommandozeilenfehler).
//
// Struktur Quellposition
//   - Felder: DateiId, Zeile, Spalte, ByteOffset.
//   - Zeile und Spalte beginnen bei 1 (Vorschlag F-011 (a)).
//   - Spalte zählt Unicode-Codepoints ab Zeilenanfang (nicht Bytes);
//     ein Tabulator zählt als eine Spalte (abhängig von F-011).
//   - ByteOffset ist der Offset ab Dateianfang in Bytes (nach Entfernen eines
//     eventuellen BOM, siehe Quelldatei.cpp). Er dient dem schnellen Zugriff
//     auf den Quelltext, z. B. zum Ausschneiden der fehlerhaften Zeile.
//   - Vergleichsoperationen (gleich, kleiner) über (DateiId, ByteOffset),
//     damit Diagnosen in Quelltextreihenfolge sortiert werden können.
//
// Struktur Quellbereich
//   - Felder: Anfang (Quellposition, inklusiv) und Ende (Quellposition,
//     exklusiv). Beide liegen in derselben Datei.
//   - Hilfsfunktion „vereinige“: kleinster Bereich, der zwei Bereiche
//     umfasst (für zusammengesetzte AST-Knoten).
//   - Hilfsfunktion „istLeer“ und „enthaelt(Position)“.
//
// Positionen in Sub-Parser-Kontexten
//   - Inhalte von Zitat-Token ("..." bzw. '...') werden vom Parser erneut
//     gelext (Anweisungsblöcke, Funktionskörper, Spezifikation 3.3). Damit
//     Diagnosen im Blockinhalt trotzdem auf die richtige Stelle der
//     Originaldatei zeigen, startet der Sub-Lexer mit der Quellposition des
//     ersten Zeichens nach dem öffnenden Anführungszeichen. Es gibt also
//     KEINE virtuellen Dateien; alle Positionen beziehen sich immer auf die
//     Originaldatei.

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - quelle/Quelldatei: wandelt ByteOffset ↔ (Zeile, Spalte) um.
// - lexer/Token: jedes Token besitzt einen Quellbereich.
// - ast: jeder Knoten besitzt einen Quellbereich.
// - diagnose/Diagnose: Primärbereich und optionale Zusatzbereiche.
// - codegen: Zeilennummern werden als Konstanten an Laufzeitfunktionen
//   übergeben (F-070), damit Laufzeitfehler eine Zeile nennen können.

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - Position am Dateiende (EOF): Zeile = letzte Zeile, Spalte = eins hinter
//   dem letzten Zeichen; wird für „fehlender Statement-Terminator“
//   gebraucht (F-026).
// - Leere Datei: einzige gültige Position ist (1, 1, Offset 0).
// - Bereiche über mehrere Zeilen (mehrzeilige Strings/Blöcke) sind erlaubt.

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-011: Zählweise der Spalten (Codepoints vs. Bytes vs. Grapheme),
//   Tabulatorbreite. Die Struktur bleibt gleich, nur die Berechnung in
//   Quelldatei.cpp ändert sich.
// - F-070: Ob Laufzeitfehler auch Spalten nennen sollen.

#endif // QUELLPOSITION_HPP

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
 * Diagnosen) und sind deshalb die unterste Schicht des Kompilers. Die Datei
 * ist bewusst header-only geplant; es gibt keine zugehörige .cpp-Datei.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Der Lexer erzeugt für jedes Token einen Quellbereich, der Parser überträgt
 * Bereiche auf AST-Knoten (Bereich eines Knotens = Vereinigung der Bereiche
 * seiner Token), die Semantik und der Codegenerator verwenden sie für
 * Diagnosen (NFR-02). In das erzeugte Programm gelangen keine Positionen:
 * Laufzeitfehler nennen weder Datei noch Zeile (REQ-SEM-06).
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Typ DateiId
//   - Kleine, ganzzahlige, undurchsichtige Kennung einer Quelldatei innerhalb
//     der Quellverwaltung (siehe Quelldatei.hpp). Wird statt eines Pfades
//     gespeichert, damit Positionen klein und billig kopierbar bleiben.
//   - Ein reservierter Wert „keine Datei“ dient für Diagnosen, die keine
//     einzelne Quelldatei betreffen (gleichnamige Bibliotheken, REQ-MOD-07;
//     Master-Tabellen, REQ-SEM-03).
//
// Struktur Quellposition
//   - Felder: DateiId, Zeile, Spalte, ByteOffset.
//   - Zeile und Spalte beginnen bei 1 (NFR-02).
//   - Spalte zählt Unicode-Codepoints ab Zeilenanfang (nicht Bytes);
//     ein Tabulator zählt als eine Spalte (NFR-02).
//   - ByteOffset ist der Offset ab Dateianfang in Bytes (nach Entfernen eines
//     eventuellen BOM, siehe Quelldatei.cpp).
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
//   - Inhalte von Zitat-Token (alle sechs Anführungszeichenarten) werden vom
//     Parser erneut gelext, wenn sie ein Block oder ein Funktionskörper sind
//     (Spezifikation 3.3). Damit Diagnosen im Blockinhalt trotzdem auf die
//     richtige Stelle der Originaldatei zeigen, startet der Sub-Lexer mit
//     der Quellposition des ersten Zeichens nach dem öffnenden
//     Anführungszeichen. Es gibt also KEINE virtuellen Dateien; alle
//     Positionen beziehen sich immer auf die Originaldatei, auch bei
//     verschachtelten Blöcken.

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - quelle/Quelldatei: wandelt ByteOffset ↔ (Zeile, Spalte) um.
// - lexer/Token: jedes Token besitzt einen Quellbereich.
// - ast: jeder Knoten besitzt einen Quellbereich.
// - diagnose/Diagnose: Stelle der Meldung (<Zeile>:<Spalte> = Anfang des
//   Bereichs, NFR-03).

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - Position am Dateiende (EOF): Zeile = letzte Zeile, Spalte = eins hinter
//   dem letzten Zeichen; wird für FEHLER_ABSCHLIESSENDER_PUNKT_FEHLT
//   gebraucht (REQ-LEX-06, REQ-LEX-06a).
// - Leere Datei: einzige gültige Position ist (1, 1, Offset 0); sie steht
//   auch in HINWEIS_BIBLIOTHEK_LEER (REQ-FILE-08).
// - Bereiche über mehrere Zeilen (mehrzeilige Strings/Blöcke) sind erlaubt.

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-011: Zählung ab 1 in Unicode-Codepoints, Tabulator = eine Spalte
//   (NFR-02).
// - F-026: Der Punkt am Dateiende ist Pflicht (REQ-LEX-06a).
// - F-070: Laufzeitfehler nennen weder Zeile noch Spalte (REQ-SEM-06).

#endif // QUELLPOSITION_HPP

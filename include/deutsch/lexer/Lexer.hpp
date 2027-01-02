#ifndef LEXER_HPP
#define LEXER_HPP
/**
 * Datei:       include/deutsch/lexer/Lexer.hpp
 * Komponente:  lexer (Namensraum deutsch::lexer)
 *
 * Verantwortung
 * -------------
 * Lexikalische Analyse: zerlegt den UTF-8-Quelltext einer Quelldatei (oder
 * den Inhalt eines ZITAT-Tokens) in Token gemäß REQ-LEX-01 bis REQ-LEX-10.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Nach der Vorprüfung, vor dem Parser. Der Lexer wird pro Datei einmal für
 * die oberste Ebene aufgerufen und vom Parser zusätzlich für jeden Block und
 * jeden Funktionskörper erneut (Sub-Parser-Prinzip aus Spezifikation 3.3).
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Struktur LexerKontext
//   - ebene: OBERSTE_EBENE oder INNERHALB_ZITAT (Block oder
//     Funktionskörper). Bestimmt, ob Leerraum am Zeilenanfang als
//     Einrückung ignoriert wird (REQ-LEX-02a).
//   - umschliessendeZitate: Arten der umgebenden Anführungszeichen, von
//     außen nach innen. Verschachtelte Blöcke verwenden unterschiedliche
//     Arten, daher sind bis zu sechs Ebenen möglich; die Reihenfolge ist
//     frei (Abschnitt 3.3). Ein Funktionskörper steht immer in '...'.
//   Ein Zitat darf nicht die Art eines umschließenden Blocks verwenden:
//   Dessen schließendes Zeichen würde den äußeren Block beenden. Der äußere
//   Lexer hat das Zitat dann schon dort abgeschlossen; der innere bekommt
//   das Zeichen nicht zu sehen.
//
// Klasse Lexer
//   - Konstruktor: Sicht auf den Text, Startposition (Quellposition – bei
//     Sub-Lexing die Position direkt hinter dem öffnenden Anführungs-
//     zeichen), LexerKontext, Referenz auf den Wortschatz.
//   - Methode alleToken() → vollständige Tokenliste inklusive DATEIENDE.
//     Der Parser arbeitet auf einem Vektor (wahlfreier Zugriff für
//     Lookahead und Backtracking, Abschnitt 3.2) statt auf einem Strom.
//   - Methode naechstesToken() → einzelnes Token (intern verwendet; für
//     Tests ebenfalls öffentlich).
//   - Vorgemerkte Diagnosen: Der Lexer übergibt seine Diagnosen nicht selbst
//     dem DiagnoseSammler, sondern liefert sie mit ihrer Position zusammen
//     mit der Tokenliste. Der Parser übernimmt nur die Diagnosen vor dem
//     Programm- bzw. Funktionsende; der Text dahinter wird ignoriert und
//     führt zu keiner Meldung (REQ-SEM-07).
//
// Freie Funktion lexe(Quelldatei, Wortschatz) → Tokenliste + Diagnosen
//   - Bequemlichkeit für parser/parseDatei (oberste Ebene).

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - quelle/Utf8: Dekodieren und Klassifizieren.
// - lexer/Wortschatz: Wortklassen, Ordinal- und Zahlwortwerte, Einheiten und
//   Währungen.
// - diagnose: Makros aus Fehlermeldungen.hpp, Familie „Lexik und
//   Formatierung“ (NFR-04); welche Meldungen der Lexer erzeugt, steht in
//   src/lexer/Lexer.cpp.
// - parser: konsumiert die Tokenliste und ruft für Blöcke und
//   Funktionskörper erneut den Lexer auf.

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-013: Bezeichner nach `[A-ZÄÖÜẞ][a-zäöüß0-9_]*` (REQ-LEX-01).
// - F-014 / F-016: neutrale Wort-Token, Pronomen als Token (REQ-LEX-01a,
//   REQ-LEX-02).
// - F-018: Dezimalkomma; weitere Kommas mit Warnung (REQ-LEX-03).
// - F-019: Exponenten, Vorzeichen, Zahlwörter, 256 Bit (REQ-LEX-03,
//   REQ-SYN-01).
// - F-020: mehrzeilige Strings, feste Liste der Escape-Sequenzen
//   (REQ-LEX-03).
// - F-021 / F-022: sechs Zitatarten, Verschachtelung über verschiedene Arten;
//   im Funktionskörper keine einfachen Anführungszeichen (Abschnitt 3.3).
// - F-023: Phrasen gleicht der Parser ab; Whitespace-Regeln in REQ-LEX-02a,
//   REQ-LEX-10.
// - F-024: FILE_TOKEN mit beliebiger Endung und Pfaden (REQ-LEX-05).
// - F-025: Kommentare nur mit „Anmerkung:“ (REQ-LEX-07).
// - F-026: Der Punkt ist überall Pflicht (REQ-LEX-06, REQ-LEX-06a).
// - F-045: Einheit direkt an der Zahl erlaubt (REQ-LEX-03, REQ-SYN-17).

#endif // LEXER_HPP

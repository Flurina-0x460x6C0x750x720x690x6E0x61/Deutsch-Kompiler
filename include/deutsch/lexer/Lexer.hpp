#ifndef LEXER_HPP
#define LEXER_HPP
/**
 * Datei:       include/deutsch/lexer/Lexer.hpp
 * Komponente:  lexer (Namensraum deutsch::lexer)
 *
 * Verantwortung
 * -------------
 * Lexikalische Analyse: zerlegt den UTF-8-Quelltext einer Quelldatei (oder
 * den Inhalt eines Zitat-Tokens) in Token gemäß REQ-LEX-01 bis REQ-LEX-06.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Nach der Vorprüfung, vor dem Parser. Der Lexer wird pro Datei einmal für
 * die oberste Ebene aufgerufen und vom Parser zusätzlich für jeden
 * Anweisungsblock ("...") und Funktionskörper ('...') erneut, jeweils im
 * passenden Zitatmodus (Sub-Parser-Prinzip aus Spezifikation 3.3).
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Aufzählung Zitatmodus – bestimmt, welche Anführungszeichen Strings bzw.
// Blöcke begrenzen (Spezifikation 3.3):
//   - Normal            – oberste Ebene. "..." → ZITAT_DOPPELT (String oder
//                         Block), '...' → ZITAT_EINFACH (String oder
//                         Funktionskörper).
//   - Anweisungsblock   – Inhalt eines "..."-Blocks. Strings stehen in
//                         '...'; ein " ist hier ein Fehler (keine
//                         Verschachtelung, F-021).
//   - Funktionskörper   – Inhalt eines '...'-Körpers. Strings und
//                         Parameternamen stehen in "..."; ein ' ist ein
//                         Fehler (F-022 – gezielte Meldung, da die
//                         Beispiele 23–25 genau das tun).
//   Der Lexer liefert in allen Modi rohe Zitat-Token; der Modus bestimmt nur,
//   welche Anführungszeichen erlaubt sind und welche Fehlermeldung kommt.
//
// Klasse Lexer
//   - Konstruktor: Sicht auf den Text, Startposition (Quellposition – bei
//     Sub-Lexing die Position direkt hinter dem öffnenden Anführungs-
//     zeichen), Zitatmodus, Referenz auf Wortschatz und DiagnoseSammler.
//   - Methode alleToken() → vollständige Tokenliste inklusive DATEIENDE.
//     Der Parser arbeitet auf einem Vektor (wahlfreier Zugriff für
//     Lookahead und Backtracking, F-035) statt auf einem Strom.
//   - Methode naechstesToken() → einzelnes Token (intern verwendet; für
//     Tests ebenfalls öffentlich).
//
// Freie Funktion lexe(Quelldatei, Wortschatz, DiagnoseSammler) → Tokenliste
//   - Bequemlichkeit für den Treiber (Modus Normal).

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - quelle/Utf8: Dekodieren und Klassifizieren.
// - lexer/Wortschatz: Wortklassen, Ordinal- und Zahlwortwerte.
// - diagnose: E-LEX-xxx, W-LEX-xxx.
// - parser: konsumiert die Tokenliste und ruft für Zitat-Token erneut den
//   Lexer im passenden Modus auf.

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-013 Bezeichnerzeichen, F-014/F-016 Klassifikationsstrategie,
//   F-018 Dezimalkomma, F-019 Zahlen, F-020 Strings/Escapes,
//   F-021/F-022 Zitatmodi, F-023 Phrasen mit Satzzeichen,
//   F-024 Dateinamen, F-025 Kommentare, F-026 Terminator,
//   F-045 Einheitensymbol.

#endif // LEXER_HPP

#ifndef TOKEN_HPP
#define TOKEN_HPP
/**
 * Datei:       include/deutsch/lexer/Token.hpp
 * Komponente:  lexer (Namensraum deutsch::lexer)
 *
 * Verantwortung
 * -------------
 * Definition des Token-Modells, das der Lexer erzeugt und der Parser
 * konsumiert.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Schnittstelle zwischen lexikalischer und syntaktischer Analyse.
 *
 * Grundsatzentscheidung (vorläufig, siehe F-014 (b), F-016 (a))
 * --------------------------------------------------------------
 * Wegen der natürlichsprachlichen Syntax klassifiziert der Lexer Wörter
 * NICHT endgültig als Schlüsselwort oder Bezeichner. Er liefert neutrale
 * Wort-Token (WORT_GROSS / WORT_KLEIN) und hängt eine Wortklassen-Info aus
 * dem Wortschatz an (Pronomen? Artikel? Einheit? Wertnomen? Ordinalzahl?
 * Zahlwort? Phrasenwort?). Der Parser entscheidet kontextabhängig. Damit
 * lassen sich großgeschriebene Schlüsselwörter am Satzanfang („Wenn“,
 * „Das Modul“) und kleingeschriebene Bezeichner-Kandidaten im Array-Kontext
 * („wird a hineingeschrieben“, F-036) behandeln.
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Aufzählung TokenArt
//   WORT_GROSS      – Wort mit Großbuchstaben am Anfang (Bezeichner-
//                     Kandidat nach REQ-LEX-01, kann aber auch
//                     großgeschriebenes Grammatikwort sein).
//   WORT_KLEIN      – Wort mit Kleinbuchstaben am Anfang (Schlüsselwort,
//                     Verb, Pronomen, Artikel ...).
//   ZAHL_GANZ       – Ganzzahl-Literal, optional mit Minus (z. B. „-8“).
//   ZAHL_KOMMA      – Dezimalzahl mit Komma („55,8“, F-018).
//   ZITAT_DOPPELT   – roher Inhalt zwischen "..." (String ODER
//                     Anweisungsblock – entscheidet der Parser, F-021).
//   ZITAT_EINFACH   – roher Inhalt zwischen '...' (String ODER
//                     Funktionskörper, REQ-LEX-03).
//   DATEINAME       – FILE_TOKEN „<Bezeichner>.txt“ (REQ-LEX-05, F-024).
//   TERMINATOR      – Punkt, dem Whitespace oder Dateiende folgt
//                     (REQ-LEX-04).
//   KOMMA           – Satz-/Listenkomma.
//   DOPPELPUNKT     – „:“ (z. B. „antwortet:“, „merkt sich folgende
//                     Schritte:“, F-023).
//   STERN           – „*“ in „3 * 3 Feldern“.
//   SCHRAEGSTRICH   – „/“ (nur falls „eingebunden/aufgerufen“ wörtlich
//                     gemeint ist, F-027).
//   MINUS           – alleinstehendes „-“ (nicht direkt vor Ziffer).
//   EINHEIT_SYMBOL  – „€“ (auch direkt an Ziffern: „5000€“, F-045).
//   DATEIENDE       – Ende des Token-Stroms.
//   FEHLER          – unbekanntes Zeichen; Diagnose wurde bereits gemeldet,
//                     der Parser behandelt das Token wie eine Störung und
//                     synchronisiert.
//
// Aufzählung Wortklasse (Bitmenge; ein Wort kann mehreren Klassen angehören,
// z. B. „sie“ = Pronomen, „Alter“ = Wertnomen UND möglicher Bezeichner)
//   PRONOMEN, ARTIKEL, EINHEIT, WERTNOMEN, ORDINALZAHL, ZAHLWORT,
//   PHRASENWORT (kommt in einer Grammatikphrase vor), KOMPARATOR,
//   KOMMUNIKATIONSVERB (sagt, ruft, flüstert ... – relevant für die
//   String/Block-Entscheidung, F-021).
//
// Struktur Token
//   - art          – TokenArt.
//   - text         – Originaltext als Sicht in die Quelldatei (bei Zitaten:
//                    Inhalt OHNE Anführungszeichen).
//   - normiert     – kleingeschriebene Form des Wortes zum Phrasenvergleich
//                    („Wenn“ → „wenn“); bei anderen Arten leer.
//   - wortklassen  – Bitmenge aus dem Wortschatz.
//   - bereich      – Quellbereich (bei Zitaten INKLUSIVE Anführungszeichen;
//                    zusätzlich Startposition des Inhalts für den
//                    Sub-Lexer, siehe Quellposition.hpp).
//   - zahlwert     – bei ZAHL_GANZ: 64-Bit-Ganzzahl, bei ZAHL_KOMMA: double
//                    (F-019); bei Zahlwörtern („zwei“) setzt der Lexer
//                    zusätzlich diesen Wert, die Art bleibt WORT_KLEIN.
//   - nachWhitespace – ob vor dem Token Whitespace stand (benötigt für die
//                    Unterscheidung „55,8“ vs. „55, 8“ und für gezielte
//                    Fehlermeldungen).
//
// Funktion beschreibe(TokenArt) → deutscher Name für Fehlermeldungen
// („Punkt“, „Zeichenkette“, „Zahl“, ...).
// Funktion alsText(Token) → Darstellung für Debug-Ausgaben / Tests.

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - lexer/Lexer erzeugt Token; lexer/Wortschatz liefert wortklassen.
// - parser verwendet „normiert“ und „wortklassen“ zum Phrasenabgleich.
// - Token halten Sichten auf den Quelltext; die Quellverwaltung muss daher
//   bis zum Ende des Parsens leben (sie lebt über den gesamten Lauf).

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-014 / F-016: Klassifikationsstrategie (neutrale Wort-Token).
// - F-018 / F-019: Zahlenarten, Zahlwörter, Wertebereich.
// - F-021 / F-022: Zitat-Token statt fertiger Strings.
// - F-023: Doppelpunkt/Komma als eigene Token.
// - F-024: DATEINAME.
// - F-027: SCHRAEGSTRICH.

#endif // TOKEN_HPP

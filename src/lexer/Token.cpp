/**
 * Datei:       src/lexer/Token.cpp
 * Komponente:  lexer (Namensraum deutsch::lexer)
 *
 * Verantwortung
 * -------------
 * Hilfsfunktionen rund um das Token-Modell (Schnittstelle siehe
 * include/deutsch/lexer/Token.hpp): lesbare Namen der Token-Arten für
 * Fehlermeldungen und eine stabile Textdarstellung für Tests.
 */

#include "deutsch/lexer/Token.hpp"

// =============================================================================
// Algorithmen / Ablauf
// =============================================================================
//
// beschreibe(TokenArt)
//   - Feste Zuordnung zu deutschen Bezeichnungen, z. B.:
//       WORT_GROSS    → „Bezeichner“ (im Fehlerkontext meist passend)
//       WORT_KLEIN    → „Wort“
//       ZAHL_GANZ     → „Ganzzahl“
//       ZAHL_KOMMA    → „Kommazahl“
//       ZITAT_DOPPELT → „Text in doppelten Anführungszeichen“
//       ZITAT_EINFACH → „Text in einfachen Anführungszeichen“
//       DATEINAME     → „Dateiname“
//       TERMINATOR    → „Punkt (Satzende)“
//       DATEIENDE     → „Dateiende“
//   - Die Texte gehören eigentlich in den Meldungskatalog; da sie nur
//     Bausteine sind, bleiben sie hier, werden aber ebenfalls getestet.
//
// alsText(Token) – Testdarstellung
//   - Format pro Token eine Zeile: „<Zeile>:<Spalte> <ART> <Text>“, z. B.
//       1:1 WORT_GROSS Flurina
//       1:9 WORT_KLEIN heißt
//       1:15 ZITAT_DOPPELT Flurina
//       1:24 TERMINATOR .
//   - Dieses Format ist Grundlage der „Golden-File“-Tests des Lexers
//     (tests/unit/lexer): Eingabe .deu → erwartete Tokenliste. Es muss
//     deshalb stabil bleiben; Änderungen erfordern Anpassung der
//     Referenzdateien.
//   - Steuerzeichen und Zeilenumbrüche im Text werden escaped dargestellt
//     (\n, \t), damit eine Zeile pro Token bleibt.

// =============================================================================
// Randfälle
// =============================================================================
//
// - Zitat-Token mit mehrzeiligem Inhalt (Anweisungsblöcke): nur escaped
//   ausgeben, nicht kürzen (Tests sollen den vollen Inhalt sehen).

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-073: Fachbegriffe in den deutschen Bezeichnungen.

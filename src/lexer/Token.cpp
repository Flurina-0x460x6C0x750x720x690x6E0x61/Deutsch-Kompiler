/**
 * Datei:       src/lexer/Token.cpp
 * Komponente:  lexer (Namensraum deutsch::lexer)
 *
 * Verantwortung
 * -------------
 * Hilfsfunktionen rund um das Token-Modell (Schnittstelle siehe
 * include/deutsch/lexer/Token.hpp): lesbare Namen der Token-Arten für
 * Meldungen und eine stabile Textdarstellung für Tests.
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
//       ZAHL_KOMMA    → „Gleitkommazahl“
//       ZITAT         → „Text in Anführungszeichen“
//       DATEINAME     → „Dateiname“
//       EINHEIT       → „Einheit“
//       TERMINATOR    → „Punkt (Satzende)“
//       DATEIENDE     → „Dateiende“
//     Rechenzeichen und Klammern werden mit ihrem Zeichen genannt.
//   - Vollständige Meldungstexte stehen in
//     include/deutsch/diagnose/Fehlermeldungen.hpp (NFR-03). Diese
//     Bezeichnungen sind nur Bausteine und bleiben hier, werden aber
//     ebenfalls getestet.
//
// alsText(Token) – Testdarstellung
//   - Format pro Token eine Zeile: „<Zeile>:<Spalte> <ART> <Text>“, z. B.
//       1:1 WORT_GROSS Flurina
//       1:9 WORT_KLEIN heißt
//       1:15 ZITAT(DOPPELT) Flurina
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
// - ZITAT-Token mit mehrzeiligem Inhalt (Blöcke, Funktionskörper,
//   mehrzeilige Strings): nur escaped ausgeben, nicht kürzen (Tests sollen
//   den vollen Inhalt sehen).

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-073: Meldungen auf Deutsch; im Alltag international verwendete
//   Fachbegriffe (z. B. „String“) werden nicht eingedeutscht (NFR-03).

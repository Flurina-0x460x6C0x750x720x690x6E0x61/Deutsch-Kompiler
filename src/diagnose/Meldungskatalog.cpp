/**
 * Datei:       src/diagnose/Meldungskatalog.cpp
 * Komponente:  diagnose (Namensraum deutsch::diagnose)
 *
 * Verantwortung
 * -------------
 * Ordnet jeder Meldung des Kompilers ihre Textvorlage, ihre Schwere und
 * ihren internen Fehlercode zu. Die Texte selbst stehen als Makros in
 * include/deutsch/diagnose/Fehlermeldungen.hpp, die Codes in
 * include/deutsch/diagnose/Fehlercodes.hpp (NFR-03, NFR-04).
 */

#include "deutsch/diagnose/Fehlermeldungen.hpp"

// =============================================================================
// Algorithmen / Ablauf
// =============================================================================
//
// Datenhaltung
//   - Ein statisches, zur Compile-Zeit initialisiertes Array (constexpr) mit
//     einem Eintrag je Wert der Aufzählung Meldung (siehe Diagnose.hpp):
//     Vorlage (Makro), Schwere, Fehlercode. Keine dynamische
//     Initialisierung, damit keine Initialisierungsreihenfolge-Probleme
//     entstehen.
//   - Die Aufzählung ist zugleich der Index; der C++-Compiler prüft damit,
//     dass nur existierende Meldungen verwendet werden.
//   - Der Katalog enthält nur Meldungen des Kompilers. Die Makros für das
//     erzeugte Programm (LAUFZEITFEHLER_*, WARNUNG_LAUFZEIT_*,
//     HINWEIS_EINGABE*) verwendet die Laufzeitbibliothek.
//
// Fehlercodes
//   - Die Spezifikation legt je Familie nur den Bereich fest (NFR-04);
//     einzelne Codes je Meldung sind noch nicht vergeben.
//
// Konsistenzprüfungen (als Unit-Test, nicht zur Laufzeit)
//   - Präfix der Vorlage passt zur Schwere.
//   - Fehlercode jedes Fehlers liegt im Bereich seiner Familie.
//   - Die Texte stimmen Zeichen für Zeichen mit der Spezifikation überein;
//     die erwarteten Texte stehen dafür zusätzlich im Testcode, damit eine
//     versehentliche Änderung auffällt.
//
// Texte (NFR-03)
//   - UTF-8, Deutsch. Fachbegriffe, die in deutschsprachigen Fachkreisen
//     international verwendet werden (z. B. „String“), bleiben, alle anderen
//     werden eingedeutscht.
//   - Vorgegebene Texte der Spezifikation werden wörtlich übernommen.

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - Neue Meldung ohne Katalogeintrag ist ein Programmierfehler, der durch
//   die Indizierung über die Aufzählung schon beim Bauen auffällt.
// - Für einige Meldungen legt die Spezifikation noch keinen Text fest (z. B.
//   Syntaxfehler ohne eigenen Text, mehrfache Einbindung in derselben Datei,
//   REQ-MOD-04). Sie erhalten erst dann ein Makro.

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-010: Format und Präfixe (NFR-03), Fehlerfamilien (NFR-04).
// - F-072: Meldungen wie in der Spezifikation, dokumentiert in
//   Fehlermeldungen.md; keine abschaltbaren Warnungen.
// - F-073: Sprache der Meldungen (NFR-03).

/**
 * Datei:       src/diagnose/Meldungskatalog.cpp
 * Komponente:  diagnose (Namensraum deutsch::diagnose)
 *
 * Verantwortung
 * -------------
 * Enthält die eigentliche Tabelle aller Meldungsvorlagen (Schnittstelle und
 * Liste der Codes siehe include/deutsch/diagnose/Meldungskatalog.hpp).
 */

#include "deutsch/diagnose/Meldungskatalog.hpp"

// =============================================================================
// Algorithmen / Ablauf
// =============================================================================
//
// Datenhaltung
//   - Ein statisches, zur Compile-Zeit initialisiertes Array von
//     Meldungsvorlagen (constexpr, sortiert nach Code). Keine dynamische
//     Initialisierung, damit keine Initialisierungsreihenfolge-Probleme
//     entstehen.
//   - Nachschlagen per Binärsuche über den Code; alternativ eine
//     Aufzählung (enum class Meldung) als Index, aus der der Text-Code
//     abgeleitet wird – dann prüft der C++-Compiler, dass nur existierende
//     Meldungen verwendet werden. Empfehlung: enum class als Index, Code-
//     Zeichenkette als Feld der Vorlage.
//
// Konsistenzprüfungen (als Unit-Test, nicht zur Laufzeit)
//   - Codes eindeutig und im Schema <E|W|H>-<BEREICH>-<NNN>.
//   - Präfix des Codes passt zur Schwere.
//   - Anzahl der Platzhalter in der Vorlage = anzahlArgumente.
//   - Die wörtlich spezifizierten Texte (wortlautNormiert = true) stimmen
//     Zeichen für Zeichen mit der Spezifikation überein; die erwarteten
//     Texte stehen dafür zusätzlich im Testcode, damit eine versehentliche
//     Änderung auffällt.
//
// Texte
//   - Alle Texte UTF-8, deutsch, vollständige Sätze mit Punkt.
//   - Fachbegriffe eingedeutscht: „Bezeichner“ statt „Identifier“,
//     „Zeichenkette“ statt „String“ – AUSNAHME: wörtlich spezifizierte Texte
//     (REQ-SYN-02 verwendet „String“) bleiben unverändert (F-073).
//   - Anführungszeichen in Meldungen: einfache gerade Anführungszeichen wie
//     in der Spezifikation ('...').

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - Neue Meldung ohne Katalogeintrag ist ein Programmierfehler, der durch
//   die enum-Indizierung schon beim Bauen auffällt.

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-010, F-072, F-073 (siehe Header).

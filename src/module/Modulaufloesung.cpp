/**
 * Datei:       src/module/Modulaufloesung.cpp
 * Komponente:  module (Namensraum deutsch::module)
 *
 * Verantwortung
 * -------------
 * Implementierung der Modulauflösung (Schnittstelle und Ablauf siehe
 * include/deutsch/module/Modulaufloesung.hpp). Hier nur ergänzende Details.
 */

#include "deutsch/module/Modulaufloesung.hpp"

// =============================================================================
// Implementierungsdetails
// =============================================================================
//
// Datenstrukturen
//   - Modultabelle als std::unordered_map von Bibliothekname (std::string)
//     auf die Liste der Modulindizes; Module selbst in einem std::vector
//     (stabile Indizes, die der Abhängigkeitsgraph als Knotennummern
//     verwendet).
//   - Vergleich der Bibliotheknamen exakt (case-sensitiv), da Bezeichner
//     case-sensitiv sind.
//
// Doppelte Übergabe (REQ-MOD-07)
//   - Doppelt ist eine Bibliothek bei zwei Dateien mit gleichem
//     Bibliotheknamen ebenso wie bei derselben Datei, die mehrfach übergeben
//     wurde (auch einmal relativ, einmal absolut). Beides erkennt schon der
//     Bibliothekname; der absolute Pfad wird nur gebraucht, um das mehrfach
//     übergebene Hauptprogramm zu erkennen.
//   - <Anzahl> zählt jede Übergabe, auch bei gleichem Pfad (Zahlwort bis
//     zwölf, siehe Diagnose.cpp).
//   - <Datei 1>, <Datei 2> ... stehen so da, wie sie übergeben wurden, in der
//     Reihenfolge der Übergabe.
//
// Hauptprogramm
//   - Index 0 = erste übergebene Datei (REQ-CLI-01). Der Marker „Dieses
//     Programm wird nur dann ausgeführt, …“ ist optional (REQ-MOD-08); den
//     festen Endpunkt prüft nicht diese Datei (REQ-SEM-07).

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - Eine Datei bindet sich selbst oder das Hauptprogramm ein: erlaubt, keine
//   Meldung (REQ-MOD-10).
// - Bibliothek mit fremder Endung (REQ-FILE-02): Name ohne Endung; Datei
//   „Mathe.txt“ heißt also „Mathe“ (REQ-MOD-01).
// - Bibliothekname, der ein reserviertes Wort ist („Liste.deu“): zulässig
//   (REQ-LEX-01, REQ-MOD-01).
// - Dateiname, der kein Bezeichner ist („mathe.deu“): kann nicht eingebunden
//   werden (EBNF module_import) → HINWEIS_BIBLIOTHEK_NICHT_EINGEBUNDEN.
// - Einbindung hinter dem festen Endpunkt: existiert nicht (REQ-SEM-07).
// - Binden mehrere Dateien dieselbe fehlende Datei ein, legt die
//   Spezifikation nicht fest, welche im Text steht; geplant: eine Meldung je
//   einbindender Datei.

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-003 (REQ-MOD-01 bis REQ-MOD-03), F-004 (REQ-MOD-04, REQ-MOD-07,
//   REQ-MOD-10), F-005 (REQ-MOD-05), F-007 (REQ-MOD-09).
// - F-069: Marker optional (REQ-MOD-08); fester Endpunkt Pflicht
//   (REQ-SEM-07).
// - F-074: Nur die festgelegten Texte, keine Vorschläge ähnlicher Namen
//   (NFR-03).

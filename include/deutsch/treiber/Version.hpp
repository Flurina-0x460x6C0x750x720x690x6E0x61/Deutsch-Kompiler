#ifndef VERSION_HPP
#define VERSION_HPP
/**
 * Datei:       include/deutsch/treiber/Version.hpp
 * Komponente:  treiber (Namensraum deutsch::treiber)
 *
 * Verantwortung
 * -------------
 * Stellt die Versionsinformationen des Kompilers bereit, die bei
 * `deutsch --Version` bzw. `deutsch -v` ausgegeben werden (Abschnitt 2 der
 * Spezifikation) und dem Schema aus REQ-VER-01 (Semantic Versioning
 * MAJOR.MINOR.PATCH) folgen. Header-only geplant; keine .cpp-Datei.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Keine Pipeline-Phase; wird von treiber/Kommandozeile bzw. treiber/Treiber
 * für die Versionsausgabe gelesen. Kann zusätzlich als Kommentar in die
 * Textform des Zwischencodes geschrieben werden (Nachvollziehbarkeit).
 */

// =============================================================================
// Geplante Inhalte
// =============================================================================
//
// - Kompilerversion MAJOR, MINOR, PATCH als Ganzzahl-Konstanten und als
//   Zeichenkette „0.1.0“.
// - Version des Sprachstandards (.deu) – ob identisch mit der
//   Kompilerversion, ist offen (F-012).
// - Optional: Git-Commit-Kennung und Build-Typ (Debug/Release).
//
// Quelle der Werte
//   - Einzige Quelle ist die Projektversion in der obersten CMakeLists.txt
//     (`project(... VERSION 0.1.0)`). Geplant ist, sie per
//     target_compile_definitions oder über eine mit configure_file erzeugte
//     Header-Datei im Build-Verzeichnis (z. B. VersionGeneriert.hpp) an den
//     Code zu übergeben. Diese Datei hier bindet die generierte Datei dann
//     ein und bietet eine stabile Schnittstelle. Die generierte Datei wird
//     NICHT eingecheckt (liegt im Build-Verzeichnis).
//
// Ausgabeformat (Vorschlag, F-002 (c))
//   deutsch 0.1.0 (Sprachstandard 0.1.0)

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-012: Startversion, Verhältnis Kompiler-/Sprachversion.
// - F-002: Format der Versionsausgabe.

#endif // VERSION_HPP

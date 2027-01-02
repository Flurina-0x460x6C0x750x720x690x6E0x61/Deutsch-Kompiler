#ifndef VERSION_HPP
#define VERSION_HPP
/**
 * Datei:       include/deutsch/treiber/Version.hpp
 * Komponente:  treiber (Namensraum deutsch::treiber)
 *
 * Verantwortung
 * -------------
 * Stellt die Versionsnummer des Kompilers bereit, die bei
 * `deutsch --Version` bzw. `deutsch -v` ausgegeben wird (REQ-CLI-04) und dem
 * Schema aus REQ-VER-01 (Semantic Versioning MAJOR.MINOR.PATCH) folgt.
 * Header-only geplant; keine .cpp-Datei.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Keine Pipeline-Phase; wird von treiber/Kommandozeile bzw. treiber/Treiber
 * für die Versionsausgabe gelesen.
 */

// =============================================================================
// Geplante Inhalte
// =============================================================================
//
// - Version MAJOR, MINOR, PATCH als Ganzzahl-Konstanten und als Zeichenkette
//   „0.1.0“ (Startversion, REQ-VER-02). „1.0.0“ wird erst vergeben, wenn alle
//   Referenzprogramme das erwartete Ergebnis liefern (REQ-VER-02).
// - Spezifikation, Sprachstandard (.deu) und Kompiler folgen demselben Schema
//   (REQ-VER-01); eine getrennte Sprachversion wird nicht ausgegeben.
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
// Ausgabeformat (REQ-CLI-04)
//   Ausschließlich die Versionsnummer, ohne Programmnamen und ohne Zusätze:
//   0.1.0

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-002: Nur die Versionsnummer (REQ-CLI-04).
// - F-012: Start mit 0.1.0 (REQ-VER-02).

#endif // VERSION_HPP

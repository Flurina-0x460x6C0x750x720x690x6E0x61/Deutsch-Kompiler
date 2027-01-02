#ifndef KOMMANDOZEILE_HPP
#define KOMMANDOZEILE_HPP
/**
 * Datei:       include/deutsch/treiber/Kommandozeile.hpp
 * Komponente:  treiber (Namensraum deutsch::treiber)
 *
 * Verantwortung
 * -------------
 * Auswertung der Kommandozeilenargumente gemäß Abschnitt 2 der
 * Spezifikation (REQ-CLI-01 bis REQ-CLI-05):
 *
 *   deutsch <Hauptprogramm.deu> [<Bibliothek1.deu> ... <BibliothekN.deu>]
 *           [--Ziel, -z <Zielordner>] [--Name, -n <Name>]
 *   deutsch --Hilfe | -h
 *   deutsch --Version | -v
 *
 * Erzeugt eine unveränderliche Konfiguration (Aufrufkonfiguration), mit der
 * der Treiber den Lauf steuert. Führt selbst KEINE Dateioperationen aus.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Allererster Schritt nach main().
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Aufzählung Aktion
//   - Kompilieren, HilfeZeigen, VersionZeigen.
//
// Struktur Aufrufkonfiguration
//   - aktion
//   - hauptprogramm (Pfad) – erste übergebene Datei (REQ-CLI-01).
//   - bibliotheken (Liste von Pfaden) – alle weiteren Dateien in der
//     angegebenen Reihenfolge. Sie ist nur für die Dateien eines Zyklus und
//     für Meldungstexte von Bedeutung (REQ-CLI-01, REQ-MOD-07, REQ-MOD-10).
//   - zielordner – Standard: das Verzeichnis, in dem der Kompiler aufgerufen
//     wird (REQ-CLI-05).
//   - programmname – Standard: Dateiname des Hauptprogramms ohne Endung
//     (REQ-CLI-05).
//
// Weitere Optionen gibt es nicht. Neue Optionen gehören zuerst in die
// Spezifikation, weil CLI-Flags zur Kompatibilitätszusage zählen
// (REQ-VER-01).
//
// Funktion werteAus(Argumentliste) → Aufrufkonfiguration oder Aufruffehler.
//   Bei falschen oder fehlenden Argumenten gibt der Treiber den Hilfetext aus
//   und endet mit EXITCODE_CLI_UND_AUFRUFFEHLER (REQ-CLI-03).
//
// Funktion hilfetext() → fester Text aus REQ-CLI-03.

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - apps/deutsch/main.cpp wandelt argc/argv in eine Liste von
//   Zeichenketten und ruft werteAus auf (über den Treiber).
// - treiber/Version für die Versionsausgabe.
// - diagnose/Fehlercodes.hpp für die Familie CLI- und Aufruffehler.

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-001: Ausgabe mit --Ziel/-z und --Name/-n einstellbar; einzige
//   Zielplattform ist Linux x86-64 (REQ-CLI-05, NFR-01).
// - F-002, FF-043: --Hilfe und --Version mit großem Anfangsbuchstaben,
//   case-sensitiv; Hilfetext festgelegt (REQ-CLI-02 bis REQ-CLI-04).
// - F-072: Keine Optionen zur Warnungssteuerung (REQ-CLI-02).
// - FF-007, FF-049: Hilfetext mit Exit-Code 0, wenn verlangt, sonst 2
//   (REQ-CLI-03).

#endif // KOMMANDOZEILE_HPP

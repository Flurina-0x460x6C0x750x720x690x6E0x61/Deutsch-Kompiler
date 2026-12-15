#ifndef KOMMANDOZEILE_HPP
#define KOMMANDOZEILE_HPP
/**
 * Datei:       include/deutsch/treiber/Kommandozeile.hpp
 * Komponente:  treiber (Namensraum deutsch::treiber)
 *
 * Verantwortung
 * -------------
 * Auswertung der Kommandozeilenargumente gemäß Abschnitt 2 der
 * Spezifikation:
 *
 *   deutsch <Hauptprogramm> <Bibliothek 1> ... <Bibliothek n>
 *   deutsch --hilfe | -h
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
//   - hauptprogramm (Pfad) – erstes Nicht-Options-Argument.
//   - bibliotheken (Liste von Pfaden) – alle weiteren Argumente in der
//     angegebenen Reihenfolge (die Reihenfolge ist für die
//     deterministische topologische Sortierung relevant).
//   - Vorbereitet, aber noch NICHT spezifiziert (F-001):
//       ausgabedatei (-o), ziel (linux/windows), entwickleroptionen
//       (--ast, --llvm-ir, --nur-pruefen, --behalte-zwischendateien),
//       Diagnoseeinstellungen (F-072: Warnungen abschalten, als Fehler).
//     Diese Felder bekommen Standardwerte; Optionen dafür werden erst nach
//     Klärung freigeschaltet, weil CLI-Flags laut REQ-VER-01 Teil der
//     Kompatibilitätszusage sind.
//
// Funktion werteAus(Argumentliste, DiagnoseSammler) → optional
//   Aufrufkonfiguration. Bei Fehlern (unbekannte Option, kein
//   Hauptprogramm) wird eine Diagnose E-CLI-xxx gemeldet und nichts
//   zurückgegeben.
//
// Funktion hilfetext() → deutscher Hilfetext (Inhalt offen, F-002).

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - apps/deutsch/main.cpp wandelt argc/argv in eine Liste von
//   Zeichenketten und ruft werteAus auf (über den Treiber).
// - treiber/Version für die Versionsausgabe.
// - diagnose für Aufruffehler (ohne Quellbereich).

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-001: Ausgabedatei, Zielplattform, weitere Optionen.
// - F-002: Schreibweise --Version/--version, Verhalten bei Kombinationen,
//   unbekannten Optionen, leerem Aufruf; Hilfetext.
// - F-072: Optionen zur Warnungssteuerung.

#endif // KOMMANDOZEILE_HPP

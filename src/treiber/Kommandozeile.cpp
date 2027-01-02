/**
 * Datei:       src/treiber/Kommandozeile.cpp
 * Komponente:  treiber (Namensraum deutsch::treiber)
 *
 * Verantwortung
 * -------------
 * Implementierung der Argumentauswertung (Schnittstelle siehe
 * include/deutsch/treiber/Kommandozeile.hpp). Bewusst ohne externe
 * Bibliothek (kein getopt, kein CLI11), da die Optionsmenge klein ist und
 * die Schreibweise („--Version“) von üblichen Konventionen abweicht.
 */

#include "deutsch/treiber/Kommandozeile.hpp"

// =============================================================================
// Algorithmen / Ablauf
// =============================================================================
//
// 1. Argumente (ohne Programmname) der Reihe nach durchgehen.
// 2. Exakter Vergleich (case-sensitiv, REQ-CLI-02) mit den Optionen:
//      „-h“, „--Hilfe“    → Aktion HilfeZeigen
//      „-v“, „--Version“  → Aktion VersionZeigen
//      „-z“, „--Ziel“     → nächstes Argument ist der Zielordner
//      „-n“, „--Name“     → nächstes Argument ist der Programmname
//    Andere Schreibweisen („--hilfe“, „--version“) sind falsche Argumente.
// 3. Jedes andere mit „-“ beginnende Argument und eine Option ohne den
//    nötigen Wert → falsches Argument.
// 4. Erstes übriges Argument → Hauptprogramm, alle weiteren → Bibliotheken
//    (REQ-CLI-01).
// 5. Keine Quelldatei, aber auch weder Hilfe noch Version → fehlende
//    Argumente, auch wenn nur --Ziel oder --Name angegeben ist (REQ-CLI-01).
//
// Folgen (REQ-CLI-03)
//   - Falsche oder fehlende Argumente: Hilfetext, Exit-Code 2. Fehlen nur die
//     Quelldateien, erscheint außer dem Hilfetext keine Meldung.
//   - --Hilfe/-h: derselbe Hilfetext, Exit-Code 0.
//   - --Version/-v: nur die Versionsnummer (REQ-CLI-04), Exit-Code 0.
//
// Der Hilfetext wird wörtlich aus REQ-CLI-03 übernommen.

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - Die Spezifikation legt nicht fest, was bei einer Kombination von Hilfe,
//   Version und Dateien oder bei einer doppelt angegebenen Option gilt.
//   Geplant: Hilfe vor Version vor Kompilieren; doppelte Option → falsches
//   Argument.
// - Dieselbe Datei mehrfach angegeben → hier noch kein Fehler (Pfade sind
//   nur Zeichenketten); gemeldet wird er von der Modulauflösung
//   (REQ-MOD-07).
// - Eine Datei, deren Name mit „-“ beginnt, wird mit Pfad übergeben
//   („./-Test.deu“).
// - Argumente mit Nicht-UTF-8-Bytes (Linux erlaubt beliebige Bytes in
//   Dateinamen) – als Bytes durchreichen; für Meldungen ersatzweise
//   darstellen.

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-001 (--Ziel, --Name, REQ-CLI-05), F-002 (Schreibweise und Hilfetext,
//   REQ-CLI-02, REQ-CLI-03), F-072 (keine Warnungsoptionen, REQ-CLI-02).

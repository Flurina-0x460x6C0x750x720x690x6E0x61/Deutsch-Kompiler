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
// 2. Exakter Vergleich (case-sensitiv) mit den bekannten Optionen:
//      „-h“, „--hilfe“    → Aktion HilfeZeigen
//      „-v“, „--Version“  → Aktion VersionZeigen
//    Ob „--version“ (klein) als Alias akzeptiert wird, hängt von F-002 ab;
//    bis dahin: unbekannte Option, aber mit Hinweis „Meintest du
//    ‚--Version‘?“.
// 3. „--“ beendet die Optionsauswertung (danach gelten auch mit „-“
//    beginnende Argumente als Dateinamen) – übliche Konvention, schadet
//    nicht.
// 4. Jedes andere mit „-“ beginnende Argument → E-CLI-002.
// 5. Erstes übriges Argument → Hauptprogramm, alle weiteren → Bibliotheken.
// 6. Priorität bei Kombinationen (Vorschlag, F-002): Hilfe vor Version vor
//    Kompilieren. Werden Hilfe/Version zusammen mit Dateien angegeben,
//    werden die Dateien ignoriert (mit Warnung) – zu bestätigen.
// 7. Keine Argumente → E-CLI-001 plus Kurzhilfe-Hinweis „deutsch --hilfe“.
//
// Der Hilfetext (Vorschlag)
//   Aufruf:
//     deutsch <Hauptprogramm> [<Bibliothek> ...]
//     deutsch --hilfe | -h       Zeigt diese Hilfe an.
//     deutsch --Version | -v     Zeigt die Version an.
//   Plus kurzer Hinweis auf Modulnamen = Dateiname ohne .deu (F-003).

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - Dieselbe Datei mehrfach angegeben → hier noch kein Fehler (Pfade sind
//   nur Zeichenketten); erkannt in der Quellverwaltung über kanonische
//   Pfade.
// - Argumente mit Nicht-UTF-8-Bytes (Linux erlaubt beliebige Bytes in
//   Dateinamen) – als Bytes durchreichen; für Meldungen ersatzweise
//   darstellen.
// - Unter Windows müssen Argumente als UTF-16 (wmain / GetCommandLineW)
//   gelesen und nach UTF-8 gewandelt werden, sonst gehen Umlaute in
//   Dateinamen verloren (gehört zu main.cpp bzw. Plattformcode).

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-001, F-002, F-072.

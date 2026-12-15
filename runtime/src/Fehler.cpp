/**
 * @file Fehler.cpp
 * @brief Komponente: Laufzeitbibliothek – Laufzeitfehler.
 *
 * Verantwortung:
 *   Einheitliche Meldung und Behandlung von Fehlern, die erst während der
 *   Programmausführung auftreten (Division durch 0, leere Liste, Datei
 *   fehlt, ungültige Eingabe bei EOF, Indexfehler, Speichermangel).
 *
 * Rolle in der Pipeline:
 *   Wird vom generierten Code (deu_fehler_division_null) und von allen
 *   anderen Laufzeitmodulen aufgerufen.
 */

#include "deutsch_laufzeit/Laufzeit.hpp"

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Funktionen (kehren nie zurück):
//   - deu_laufzeitfehler(Meldungscode, Dateiname, Zeile)
//   - deu_fehler_division_null(Dateiname, Zeile) – Kurzform für den
//     häufigsten vom Codegenerator erzeugten Fall (F-043).
//
// Meldungskatalog der Laufzeit: Tabelle Meldungscode → deutscher Text,
// z. B. „Division durch null.“, „Die Liste ist leer.“, „Die Datei '…'
// konnte nicht geöffnet werden.“, „Nicht genügend Speicher.“. Getrennt
// vom Meldungskatalog des Kompilers, aber gleiche Konventionen (F-073).
//
// ---------------------------------------------------------------------------
// Algorithmen / Ablauf
// ---------------------------------------------------------------------------
//
//   1. Ausgabepuffer von stdout leeren (damit bisherige Ausgaben vor der
//      Fehlermeldung erscheinen).
//   2. Meldung auf stderr, ohne Datei- und Zeilenangabe aus dem
//      .deu-Quelltext (REQ-SEM-06, FF-071), z. B.
//        [LAUFZEITFEHLER]: Du hast versucht durch 0 zu teilen
//      Alle Laufzeitfehler beginnen mit [LAUFZEITFEHLER]: (FF-109); Texte
//      der Dateifehler: REQ-SYN-06. Ein Fehlerort wird daher nicht
//      für die Meldung gebraucht (höchstens intern zur Fehlersuche).
//   3. Programm beenden: Exit-Code 8 (Laufzeitfehler), bei Dateifehlern
//      Exit-Code 3 (REQ-SEM-06, NFR-04, FF-087).
//   Division durch 0 ist nur dann ein Laufzeitfehler, wenn der Divisor
//   erst zur Laufzeit 0 wird (z. B. aus einer Eingabe); eine Division
//   durch die Konstante 0 meldet bereits der Kompiler (FF-098).
//   Keine C++-Ausnahmen über die C-Schnittstelle hinweg; die Laufzeit wird
//   ohne Ausnahmen gebaut bzw. fängt sie intern ab.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Fehler während der Fehlerausgabe (stderr geschlossen): trotzdem mit
//     dem vorgesehenen Exit-Code (8 bzw. 3) beenden, keine Rekursion.
//   - Speichermangel: Meldung ohne weitere Allokation ausgeben (statischer
//     Text).
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   FF-121 (fehlende Datei beim Lesen).

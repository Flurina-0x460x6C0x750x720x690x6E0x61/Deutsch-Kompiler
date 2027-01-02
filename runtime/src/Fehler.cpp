/**
 * @file Fehler.cpp
 * @brief Komponente: Laufzeitbibliothek – Laufzeitfehler und Warnungen.
 *
 * Verantwortung:
 *   Einheitliche Meldung und Behandlung von Fehlern, die erst während der
 *   Programmausführung entstehen (REQ-SEM-06), und Ausgabe der Warnungen
 *   zur Laufzeit (REQ-SYN-02, REQ-SYN-14). Was schon beim Kompilieren
 *   deterministisch feststeht, meldet der Kompiler.
 *
 * Rolle in der Pipeline:
 *   Wird von allen anderen Laufzeitmodulen aufgerufen, vom generierten Code
 *   nur dort, wo er selbst prüft (siehe unten).
 */

#include "deutsch_laufzeit/Laufzeit.hpp"

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Exportierte Funktion (kehrt nie zurück):
//   - deu_laufzeitfehler(Meldungscode, Anzeige): Anzeige ist der Text für
//     <Wert> bzw. null. Der generierte Code ruft sie auf bei einer Rückgabe
//     ohne vorherige Rechnung (LAUFZEITFEHLER_RUECKGABE_OHNE_ERGEBNIS,
//     REQ-SYN-14) und bei der erfolglosen Suche in einer Struktur
//     (LAUFZEITFEHLER_WERT_NICHT_IN_STRUKTUR, REQ-SYN-11).
//
// Interne Funktionen für die anderen Module:
//   - Laufzeitfehler mit eingesetzten Platzhaltern (<Literal>, <Index>,
//     <Länge ...>, <Dateiname>, <Wert>).
//   - Warnung zur Laufzeit; kehrt zurück.
//
// Texte: wörtlich die Makros LAUFZEITFEHLER_* und WARNUNG_LAUFZEIT_* aus
// include/deutsch/diagnose/Fehlermeldungen.hpp (NFR-03). Der Header enthält
// nur Makros und kann deshalb geplant auch von der Laufzeit eingebunden
// werden, damit es jeden Text nur einmal gibt.
//
// Zuordnung Meldung → Exit-Code (REQ-SEM-06, NFR-04):
//   - Dateifehler (LAUFZEITFEHLER_DATEI_*): 3, interne Codes 200–299.
//   - Zahl oder Rechenergebnis außerhalb des Wertebereichs
//     (LAUFZEITFEHLER_*_AUSSERHALB_WERTEBEREICH): 7, interne Codes 600–699.
//   - alle übrigen (Division durch 0, Listen, Arrays, Strukturen, Rückgabe
//     ohne Ergebnis, Text weniger als null mal): 8, interne Codes 700–799.
//   Die benötigten Codes fügt der Kompiler fest in das Programm ein.
//
// ---------------------------------------------------------------------------
// Algorithmen / Ablauf
// ---------------------------------------------------------------------------
//
//   Laufzeitfehler:
//     1. Ausgabepuffer von stdout leeren (damit bisherige Ausgaben vor der
//        Fehlermeldung erscheinen).
//     2. Meldung auf stderr, Präfix [LAUFZEITFEHLER]:, ohne Datei, Zeile
//        und Namen von Variablen oder Listen.
//     3. Programm mit dem Exit-Code der Meldung beenden.
//   Warnung zur Laufzeit: Schritt 1, dann sofort der Text mit dem Präfix
//   [WARNUNG]: auf stderr; das Programm läuft weiter.
//   Hinweise bei Eingaben sind keine Fehler; sie gibt Eingabe.cpp auf
//   stdout aus (REQ-SYN-18).
//   Die Laufzeit wird ohne C++-Ausnahmen gebaut (NFR-01).
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Fehler während der Fehlerausgabe (stderr geschlossen): trotzdem mit
//     dem vorgesehenen Exit-Code beenden, keine Rekursion.
//   - Speichermangel: Laufzeitfehler (Exit-Code 8), ohne weitere Allokation
//     ausgegeben (statischer Text); Text in der Spezifikation noch nicht
//     festgelegt.
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-043: Division durch 0 (REQ-SYN-14).
//   - F-070: Format, Exit-Codes, keine Zeilenangabe (REQ-SEM-06).
//   - F-073: deutsche Texte, zentral gespeichert (NFR-03).

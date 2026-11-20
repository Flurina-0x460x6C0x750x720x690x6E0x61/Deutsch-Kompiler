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
//   2. Meldung auf stderr im vorläufigen Format (F-070):
//        [LAUFZEITFEHLER] <Datei>:<Zeile>: <Text>
//      Fehlt der Fehlerort (interne Aufrufe), ohne Datei/Zeile.
//   3. Programm mit Exit-Code 1 beenden (vorläufig).
//   Keine C++-Ausnahmen über die C-Schnittstelle hinweg; die Laufzeit wird
//   ohne Ausnahmen gebaut bzw. fängt sie intern ab.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Fehler während der Fehlerausgabe (stderr geschlossen): trotzdem mit
//     Exit-Code 1 beenden, keine Rekursion.
//   - Speichermangel: Meldung ohne weitere Allokation ausgeben (statischer
//     Text).
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-043, F-057, F-066, F-067, F-070 (Format, Exit-Code), F-073 (Sprache).

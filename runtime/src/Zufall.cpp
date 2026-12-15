/**
 * @file Zufall.cpp
 * @brief Komponente: Laufzeitbibliothek – Zufallszahlen (REQ-SEM-03).
 *
 * Verantwortung:
 *   Tabellenbasierter Zufallszahlengenerator für
 *   „sagt eine zufällige Zahl zwischen A und B“ (Beispiel 31, 32) und für
 *   die Zufallsauswahl „wählt ein ... aus“ (Beispiel 33).
 *
 * Rolle in der Pipeline:
 *   Der Kompiler berechnet die EFFEKTIVEN Grenzen (int: [A+1, B−1],
 *   double: [A+0,1; B−0,1]), prüft leere Intervalle und faltet den Fall
 *   B − A == 2 zu einer Konstante (semantik/Konstantenfaltung). Die
 *   Laufzeit erhält nur noch min_eff und max_eff.
 */

#include "deutsch_laufzeit/Laufzeit.hpp"

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Funktionen:
//   - deu_zufall_int(min_eff, max_eff) → int
//       Abbildung laut Spezifikation: min_eff + (r_int mod (max_eff −
//       min_eff + 1)). Modulo-Bias wird vorläufig in Kauf genommen (F-063).
//   - deu_zufall_double(min_eff, max_eff) → double
//       Ablauf laut REQ-SEM-03 (FF-070, FF-090, FF-103): Ganzzahl g aus
//       dem ganzzahligen Teil des Bereichs (Ganzzahl-Werte), Bruchteil b
//       in (0, 1) (Gleitkomma-Werte). Liegt g + b außerhalb von
//       [min_eff, max_eff], b := (b / 10) + Bruchteil(min_eff); liegt die
//       Summe danach noch über max_eff, ein zweites Mal auf das Ergebnis
//       anwenden; hilft auch das nicht (oder ist max_eff ganzzahlig), neue
//       Ganzzahl g wählen und den zuletzt berechneten Bruchteil behalten.
//       Keine lineare Abbildung min_eff + r · (max_eff − min_eff).
//   - Interne Funktion für Listenindex [0, Länge − 1] (Liste.cpp).
//
// Interne Struktur „Generator“:
//   Laut REQ-SEM-03 erzeugt der KOMPILER aus den Master-Tabellen
//   (Mastertabelle_Ganzzahl.txt, Mastertabelle_Gleitkommazahl.txt;
//   Einträge Index, Sprung-Index, Wert) je ein Werte-Array (Ablauf
//   „Index → Sprung-Index → nächster Index“, zeitabhängiger Startindex)
//   und bettet nur diese Werte-Arrays in das erzeugte Programm ein. Die
//   Laufzeit enthält keine Master-Tabelle und keinen eigenen Generator:
//     - Bei der ersten Zufallszahl wird der Index in das Werte-Array aus
//       der Systemzeit abgeleitet (analog srand(time(NULL))).
//     - Jede weitere Zufallszahl: Zähler + 1; nach Index 250 000 weiter
//       bei 0 (FF-070, FF-090).
//
// ---------------------------------------------------------------------------
// Algorithmen / Ablauf – Seed
// ---------------------------------------------------------------------------
//
//   - Der erste Index hängt nur von der Systemzeit ab (FF-090).
//   - Es gibt keine Umgebungsvariable DEUTSCH_ZUFALL_SEED (entfällt laut
//     FF-103), auch nicht für Tests; Zufallsausgaben werden in Tests nur
//     auf den effektiven Bereich geprüft.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - min_eff > max_eff: darf nicht vorkommen (Kompiler prüft); im
//     Debug-Build interner Fehler.
//   - max_eff − min_eff + 1 läuft über (extreme int-Grenzen): mit
//     vorzeichenloser 64-Bit-Arithmetik rechnen.
//   - Leere Liste bei Zufallsauswahl: Laufzeitfehler (Liste.cpp).
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   Keine (REQ-SEM-03 ist mit FF-103 vollständig festgelegt).

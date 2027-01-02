/**
 * @file Zufall.cpp
 * @brief Komponente: Laufzeitbibliothek – Zufallszahlen (REQ-SEM-03).
 *
 * Verantwortung:
 *   Liest Werte aus den beiden Werte-Arrays des Programms und bildet sie ab
 *   für „sagt eine zufällige Zahl zwischen A und B“ (Beispiele 31, 32) und
 *   für die Zufallsauswahl „wählt ein ... aus“ (Beispiel 33).
 *
 * Rolle in der Pipeline:
 *   Der Kompiler prüft die Breite des Bereichs, faltet den Fall B − A == 2
 *   (nur Ganzzahlen) zu einer Konstante (semantik/Konstantenfaltung) und
 *   erzeugt aus den Master-Tabellen die Werte-Arrays
 *   (codegen/ZwischencodeGenerator). Effektive Grenzen: Ganzzahlen
 *   [A+1, B−1], sonst [A + 10^-70, B − 10^-70].
 */

#include "deutsch_laufzeit/Laufzeit.hpp"

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
//   - deu_zufall_int(Ziel, min_eff, max_eff):
//       min_eff + (r mod (max_eff − min_eff + 1)), r aus dem Werte-Array der
//       Ganzzahlen.
//   - deu_zufall_double(Ziel, Untergrenze, Obergrenze): geschriebene
//       Grenzen A und B; Ablauf siehe unten.
//   - Interne Funktion für die Zufallsauswahl: r mod Länge (Liste.cpp).
//
// Zustand: je Werte-Array ein eigener Zähler.
//
// ---------------------------------------------------------------------------
// Algorithmen / Ablauf – nächster Wert eines Werte-Arrays
// ---------------------------------------------------------------------------
//
//   - Das Programm enthält nur die Werte-Arrays (je 250 001 Werte), keine
//     Master-Tabelle und keine Sprung-Indizes. Jeder Start desselben
//     Programms verwendet dieselben Arrays.
//   - Erster Wert aus einem Array: Index aus der Systemzeit, analog
//     srand(time(NULL)).
//   - Jeder weitere Wert aus demselben Array: Zähler + 1; nach dem Index
//     250 000 weiter bei 0.
//   - Es gibt keine Umgebungsvariable und keine andere Einstellung für
//     einen Seed, auch nicht für Tests.
//
// ---------------------------------------------------------------------------
// Algorithmen / Ablauf – Gleitkommazahl
// ---------------------------------------------------------------------------
//
//   1. Ganzzahl g aus dem ganzzahligen Teil des Bereichs (Werte-Array der
//      Ganzzahlen); eine ganzzahlige Obergrenze gehört nicht dazu
//      („zwischen 5,0 und 100,0“: 5 bis 99). Bruchteil b in (0, 1) aus dem
//      Werte-Array der Gleitkommazahlen. Ergebnis ist g + b.
//   2. Liegt g + b unter der effektiven Untergrenze:
//      b := (b / 10) + Bruchteil der effektiven Untergrenze.
//   3. Liegt g + b über der effektiven Obergrenze: dieselbe Formel, höchstens
//      zweimal hintereinander auf das jeweils letzte b.
//   4. Noch immer darüber: neue Ganzzahl g (kann dieselbe sein), b bleibt;
//      dann wieder ab Schritt 2.
//   5. Nach einer neuen Ganzzahl und zwei weiteren Anwendungen noch immer
//      darüber: neuer Bruchteil b zur aktuellen Ganzzahl; dann wieder ab
//      Schritt 2.
//   Anteile eines berechneten Bruchteils unter 10^-70 werden abgeschnitten,
//   nicht gerundet.
//
//   Genauigkeit (REQ-SEM-03): Grenzen und Bruchteil behalten 10^-70,
//   unabhängig von den Stellen der Ganzzahl. Dass eine Gleitkommazahl je
//   weiterer Stelle vor dem Komma eine Nachkommastelle weniger hat
//   (REQ-SYN-01), wirkt erst nach dem Addieren und ist für die Wahl
//   unerheblich. Umsetzung: g und b getrennt halten, die Grenzen exakt
//   vergleichen und erst am Ende addieren.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Zu schmaler Bereich: kommt nicht vor, der Kompiler meldet ihn
//     (FEHLER_ZUFALL_KEINE_GANZZAHL_IM_BEREICH,
//     FEHLER_ZUFALL_BEREICH_ZU_SCHMAL).
//   - max_eff − min_eff + 1 kann bei extremen Grenzen den Wertebereich
//     überschreiten: vorzeichenlos mit 256 Bit rechnen.
//   - Leere Liste bei der Zufallsauswahl: Laufzeitfehler (Liste.cpp).
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-063: Werte-Arrays, Zähler, Grenzen, kein Seed (REQ-SEM-03).

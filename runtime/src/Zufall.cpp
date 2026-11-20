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

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Funktionen:
//   - deu_zufall_int(min_eff, max_eff) → int
//       Abbildung laut Spezifikation: min_eff + (r_int mod (max_eff −
//       min_eff + 1)). Modulo-Bias wird vorläufig in Kauf genommen (F-063).
//   - deu_zufall_double(min_eff, max_eff) → double
//       Abbildung: min_eff + r_double · (max_eff − min_eff), r_double in
//       [0, 1]. Auflösung (beliebig oder 0,1-Schritte) offen (F-063).
//   - Interne Funktion für Listenindex [0, Länge − 1] (Liste.cpp).
//
// Interne Struktur „Generator“ (austauschbar!):
//   Die Spezifikation beschreibt eine Master-Tabelle mit Einträgen
//   (Index, Sprung-Index, Wert), die bei Programmstart über die Systemzeit
//   in eine int- und eine double-Tabelle überführt wird. Die
//   Detailspezifikation („separates Dokument“) liegt NICHT vor (F-063).
//   Daher wird der Generator hinter einer kleinen internen Schnittstelle
//   gekapselt (initialisieren(Seed), naechsteGanzzahl(), naechsteGleitzahl()):
//     - Platzhalter-Umsetzung bis zur Lieferung des Dokuments: ein
//       einfacher, gut dokumentierter Generator (z. B. SplitMix64 /
//       xoshiro256**) – NUR als Übergangslösung, ausdrücklich zu ersetzen.
//     - Zielumsetzung: Master-Tabelle als konstante Daten in der Laufzeit,
//       Ablauf „Index → Sprung-Index → nächster Index“, Startindex aus der
//       Systemzeit; Überführung in int- und double-Tabelle in
//       deu_programmstart.
//
// ---------------------------------------------------------------------------
// Algorithmen / Ablauf – Seed
// ---------------------------------------------------------------------------
//
//   - Standard: Systemzeit (hochauflösend) bei Programmstart.
//   - Für reproduzierbare Tests: Umgebungsvariable DEUTSCH_ZUFALL_SEED
//     überschreibt die Systemzeit (vorläufiger Vorschlag aus F-063). Die
//     Integrationstests setzen sie immer.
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
//   F-063 (gesamter Generator, Grenzen, Seed).

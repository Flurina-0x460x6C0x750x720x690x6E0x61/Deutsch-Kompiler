/**
 * Datei:       src/module/Modulaufloesung.cpp
 * Komponente:  module (Namensraum deutsch::module)
 *
 * Verantwortung
 * -------------
 * Implementierung der Modulauflösung (Schnittstelle und Ablauf siehe
 * include/deutsch/module/Modulaufloesung.hpp). Hier nur ergänzende Details.
 */

#include "deutsch/module/Modulaufloesung.hpp"

// =============================================================================
// Implementierungsdetails
// =============================================================================
//
// Datenstrukturen
//   - Modultabelle als std::unordered_map von Modulname (std::string) auf
//     Modulindex; Module selbst in einem std::vector (stabile Indizes, die
//     der Abhängigkeitsgraph als Knotennummern verwendet).
//   - Vergleich der Modulnamen exakt (case-sensitiv), da Bezeichner
//     case-sensitiv sind. Problem: Auf case-insensitiven Dateisystemen
//     (Windows) könnten „multiplikation.deu“ und „Multiplikation.deu“
//     dieselbe Datei sein → Duplikatprüfung zusätzlich über den kanonischen
//     absoluten Pfad (std::filesystem::weakly_canonical).
//
// Fehlermeldungen mit Vorschlägen
//   - Bei E-MOD-001 Editierdistanz (Levenshtein, Codepoint-basiert) zu
//     allen bekannten Modulnamen berechnen; bei Distanz ≤ 2 Hinweis
//     „Meintest du ‚<Name>‘?“ (F-074).
//
// Erreichbarkeit
//   - Iterative Tiefensuche mit explizitem Stapel (keine Rekursion, damit
//     auch pathologische Eingaben keinen Stapelüberlauf erzeugen).
//   - Zyklen stören hier nicht (besuchte Knoten markieren); die
//     Zyklusmeldung erfolgt im Abhängigkeitsgraphen.
//
// Hauptprogramm
//   - Index 0 = erstes Kommandozeilenargument (Abschnitt 2 der
//     Spezifikation). Ob das Hauptprogramm einen Einstiegspunkt-Marker
//     haben MUSS, prüft die Semantik (F-006/F-069), nicht diese Datei.

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - Selbstimport („Das Modul Hauptprogramm wird eingebunden.“ im
//   Hauptprogramm): wird als Kante auf sich selbst eingetragen und im
//   Graphen als Zyklus der Länge 1 gemeldet (F-004).
// - Modulname einer Datei mit fremder Endung (REQ-FILE-02): Stamm des
//   Dateinamens; Datei „Mathe.txt“ hieße also „Mathe“ (F-003).
// - Modulname, der kein gültiger Bezeichner ist („mathe.deu“): kann nie
//   eingebunden werden → W-MOD-001 mit erklärendem Hinweis.

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-003, F-004, F-005, F-007.

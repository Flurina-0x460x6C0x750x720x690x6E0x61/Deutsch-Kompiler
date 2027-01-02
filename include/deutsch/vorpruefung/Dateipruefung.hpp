#ifndef DATEIPRUEFUNG_HPP
#define DATEIPRUEFUNG_HPP
/**
 * Datei:       include/deutsch/vorpruefung/Dateipruefung.hpp
 * Komponente:  vorpruefung (Namensraum deutsch::vorpruefung)
 *
 * Verantwortung
 * -------------
 * Umsetzung der „Pre-Flight Pipeline“ aus Abschnitt 2 der Spezifikation:
 * Jede Eingabedatei wird geprüft, BEVOR sie lexikalisch analysiert wird.
 *   - REQ-FILE-01  Endung .deu prüfen.
 *   - REQ-FILE-02  Fremde Endung: UTF-8-Text → Warnung und weiter.
 *   - REQ-FILE-04  .deu-Datei nicht in UTF-8 → Abbruch mit erkannter
 *                  Codierung.
 *   - REQ-FILE-05  Binärdatei (Magic Bytes) → sofortiger Abbruch mit
 *                  erkanntem Dateityp.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Zwischen Kommandozeile und Lexer. Der Treiber lädt die rohen Bytes über
 * die Quellverwaltung, ruft die Dateiprüfung auf und registriert die Datei
 * nur bei Erfolg als Quelldatei. Die Abhängigkeitsauflösung (REQ-FILE-03)
 * gehört NICHT hierher, sondern zu module/Abhaengigkeitsgraph, weil sie
 * die geparsten Importanweisungen benötigt.
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Aufzählung Pruefergebnis
//   - Gueltig                 – Datei wird kompiliert.
//   - GueltigMitWarnung       – fremde Endung, aber UTF-8 (REQ-FILE-02).
//   - Binaerdatei             – Abbruch (REQ-FILE-05).
//   - FalscheCodierung        – Abbruch (REQ-FILE-04).
//
// Struktur Pruefbericht
//   - ergebnis, erkannterTyp (Text für E-DAT-002), erkannteCodierung
//     (Text für E-DAT-001), hatteBom, Offset des ersten UTF-8-Fehlers
//     (für einen optionalen Hinweis).
//
// Funktion pruefeDatei(Pfad, rohe Bytes, DiagnoseSammler) → Pruefbericht
//   - Meldet die passenden Diagnosen selbst und liefert das Ergebnis, damit
//     der Treiber entscheiden kann.
//
// Hilfsfunktionen (öffentlich, damit einzeln testbar)
//   - hatDeuEndung(Pfad)
//   - erkenneBinaertyp(Bytes) → optional Typname
//   - erkenneCodierung(Bytes) → Name der vermuteten Codierung

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - quelle/Utf8: validiere.
// - quelle/Quelldatei: Laden der Bytes (Ladefehler werden dort erkannt,
//   nicht hier).
// - diagnose: W-DAT-001, E-DAT-001, E-DAT-002 (wörtliche Texte, siehe
//   Meldungskatalog).
// - treiber/Treiber: ruft die Prüfung für Hauptprogramm UND alle
//   Bibliotheken auf. Sie gilt nicht für Dateien, die das erzeugte Programm
//   zur Laufzeit liest (Emma.txt) – siehe F-008.

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-008: Reihenfolge der Prüfungen, Verhalten bei fremder Endung UND
//   falscher Codierung, Groß-/Kleinschreibung der Endung, leere Datei, BOM.
// - F-009: Liste der Magic Bytes, Kodierungsheuristik, ausgegebene Namen.
// - F-010: Dateiname in den Meldungen.

#endif // DATEIPRUEFUNG_HPP

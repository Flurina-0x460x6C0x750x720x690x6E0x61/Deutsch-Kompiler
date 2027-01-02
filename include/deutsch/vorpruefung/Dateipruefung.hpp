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
 *   - REQ-FILE-01  Endung .deu prüfen (Groß-/Kleinschreibung egal).
 *   - REQ-FILE-02  Fremde oder keine Endung: UTF-8-Text → Warnung und weiter.
 *   - REQ-FILE-04  Datei nicht in UTF-8 → Fehler, unabhängig von der Endung.
 *   - REQ-FILE-05  Binärdatei (Magic Bytes) → Fehler, vor der UTF-8-Prüfung.
 *   - REQ-FILE-06  UTF-8-BOM zulässig.
 * Ein Fehler bricht den Lauf nicht sofort ab: Alle übergebenen Dateien
 * werden geprüft, die fehlerfreien auch geparst; erst danach endet der
 * Kompiler (REQ-FILE-04, NFR-03).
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
//   - Gueltig                 – Datei wird geparst.
//   - GueltigMitWarnung       – fremde Endung, aber UTF-8 (REQ-FILE-02).
//   - Binaerdatei             – Fehler, Datei wird nicht geparst
//                               (REQ-FILE-05).
//   - FalscheCodierung        – Fehler, Datei wird nicht geparst
//                               (REQ-FILE-04).
//
// Struktur Pruefbericht
//   - ergebnis, hatteBom. Erkannter Dateityp und erkannte Codierung werden
//     nicht gemeldet; die Spezifikation schreibt ihre Angabe nicht vor.
//
// Funktion pruefeDatei(Pfad, rohe Bytes, DiagnoseSammler) → Pruefbericht
//   - Meldet die passenden Diagnosen selbst und liefert das Ergebnis, damit
//     der Treiber entscheiden kann, ob die Datei registriert wird.
//
// Hilfsfunktionen (öffentlich, damit einzeln testbar)
//   - hatDeuEndung(Pfad)
//   - istBinaerdatei(erste 100 Bytes)
//   - hatFremdeBom(Bytes) – BOM für UTF-16 oder UTF-32

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - quelle/Utf8: validiere.
// - quelle/Quelldatei: Laden der Bytes (Ladefehler werden dort erkannt,
//   nicht hier).
// - diagnose: WARNUNG_DATEIENDUNG_NICHT_DEU, FEHLER_DATEI_NICHT_UTF8,
//   FEHLER_FALSCHER_DATEITYP (Familie Dateifehler, Exit-Code 3).
// - lexer/Lexer: meldet Zeichen, die es im Deutschen nicht gibt
//   (FEHLER_ZEICHEN_NICHT_ERLAUBT, REQ-FILE-05), da erst dort feststeht, was
//   String und Anmerkung ist; nicht geschlossene Klammern und
//   Anführungszeichen melden Lexer und Parser als Syntaxfehler.
// - module/Modulaufloesung: fehlende und unlesbare Dateien (REQ-FILE-07),
//   Hinweis zu leeren Bibliotheken (REQ-FILE-08).
// - treiber/Treiber: ruft die Prüfung für Hauptprogramm UND alle
//   Bibliotheken auf, auch für nirgends eingebundene. Dateien, die das
//   erzeugte Programm zur Laufzeit liest (Emma.txt), prüft die
//   Laufzeitbibliothek auf UTF-8 (REQ-SYN-06).

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-008: Magic Bytes vor UTF-8; nicht UTF-8 ist bei jeder Endung ein
//   Fehler; .DEU und .Deu sind gültig; BOM zulässig; leere Dateien nach
//   REQ-FILE-08 (REQ-FILE-01 bis REQ-FILE-08).
// - F-009: Gängige Magic Bytes in den ersten 100 Bytes; Dateityp und
//   Codierung müssen nicht genannt werden (REQ-FILE-04, REQ-FILE-05).
// - F-010: Dateiname steht in jeder Meldung (NFR-03).

#endif // DATEIPRUEFUNG_HPP

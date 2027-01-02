#ifndef DIAGNOSESAMMLER_HPP
#define DIAGNOSESAMMLER_HPP
/**
 * Datei:       include/deutsch/diagnose/DiagnoseSammler.hpp
 * Komponente:  diagnose (Namensraum deutsch::diagnose)
 *
 * Verantwortung
 * -------------
 * Zentrale Sammelstelle für alle Diagnosen eines Kompilerlaufs. Zählt
 * Fehler, Warnungen und Hinweise, bestimmt den Exit-Code aus den
 * Fehlerfamilien und formatiert die Ausgabe für die Konsole.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Der Treiber erzeugt genau einen DiagnoseSammler und reicht ihn als
 * Referenz an jede Phase weiter. An den Abbruchpunkten fragt der Treiber
 * hatFehler() ab (siehe Treiber.cpp).
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Klasse DiagnoseSammler
//   - Konstruktor erhält eine Referenz auf die Quellverwaltung (für
//     Dateinamen).
//   - Methode melde(Diagnose) – nimmt eine Diagnose auf. Es gibt keine
//     Obergrenze: Der Parser läuft vollständig durch und sammelt alle
//     Meldungen (NFR-03).
//   - Methode hatFehler / anzahlFehler / anzahlWarnungen / anzahlHinweise.
//   - Methode exitCode – ohne Fehler EXITCODE_ERFOLG; stammen alle Fehler aus
//     derselben Familie, deren Exit-Code; sonst
//     EXITCODE_ALLGEMEINER_KOMPILIERFEHLER (NFR-04). Warnungen und Hinweise
//     zählen nicht.
//   - Methode alle – Zugriff auf alle gesammelten Diagnosen (für Tests).
//   - Methode ausgeben(Strom für stdout, Strom für stderr) – formatiert alle
//     Diagnosen: Fehler und Warnungen auf stderr, Hinweise auf stdout
//     (NFR-03).

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - Alle Phasen melden hierher.
// - treiber/Treiber löst die Ausgabe aus und verwendet exitCode().
// - Tests verwenden einen Sammler ohne Ausgabe und prüfen alle().

// =============================================================================
// Ausgabeformat (NFR-03)
// =============================================================================
//
//   [FEHLER]: Hauptprogramm.deu:3:7: <Text>
//   [WARNUNG]: Hauptprogramm.deu:5:1: <Text>
//   [HINWEIS]: Hauptprogramm.deu:5:1: <Text>
//   [FEHLER]: Bibliothek.deu: <Text>      (Meldung ohne Stelle im Quelltext)
//
// Das Format gilt für alle Meldungen des Kompilers; der Dateiname steht
// immer in der Meldung, auch bei nur einer übergebenen Datei. Ausnahmen:
//   - Fremde Endung und falscher Dateityp: Dateiname im Text statt davor
//     (REQ-FILE-02, REQ-FILE-05).
//   - Gleichnamige Bibliotheken: alle Dateinamen im Text (REQ-MOD-07).
//   - Mehrfach übergebenes Hauptprogramm: absoluter Pfad (REQ-MOD-07).
//   - Master-Tabellen: keine Quelldatei, keine Stelle (REQ-SEM-03).
// Welche Form gilt, zeigt die Vorlage in Fehlermeldungen.hpp, die das Präfix
// und die Platzhalter <Datei>, <Zeile> und <Spalte> bereits enthält.

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-010, FF-120: Format, Präfixe, Ausgabekanäle, Sammeln (NFR-03).
// - F-011: Spalten in Codepoints ab 1 (NFR-02).
// - F-072: Keine Optionen zur Steuerung von Warnungen (REQ-CLI-02).
// - F-074: Vollständig durchlaufen und sammeln, kein Fehlerlimit (NFR-03).
// - FF-007, FF-049, FF-076: Exit-Code nach Familie, mehrere Familien → 1
//   (NFR-04).

#endif // DIAGNOSESAMMLER_HPP

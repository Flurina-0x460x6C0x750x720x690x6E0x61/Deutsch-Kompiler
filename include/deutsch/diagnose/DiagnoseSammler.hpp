#ifndef DIAGNOSESAMMLER_HPP
#define DIAGNOSESAMMLER_HPP
/**
 * Datei:       include/deutsch/diagnose/DiagnoseSammler.hpp
 * Komponente:  diagnose (Namensraum deutsch::diagnose)
 *
 * Verantwortung
 * -------------
 * Zentrale Sammelstelle für alle Diagnosen eines Kompilerlaufs. Zählt
 * Fehler und Warnungen, setzt ein Fehlerlimit durch und formatiert die
 * Ausgabe für die Konsole.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Der Treiber erzeugt genau einen DiagnoseSammler und reicht ihn als
 * Referenz an jede Phase weiter. Nach jeder Phase fragt der Treiber
 * hatFehler() ab und entscheidet über den Abbruch (siehe Treiber.cpp).
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Klasse DiagnoseSammler
//   - Konstruktor erhält eine Referenz auf die Quellverwaltung (für
//     Dateinamen und Zeilenausschnitte) und Einstellungen (siehe unten).
//   - Methode melde(Diagnose) – nimmt eine Diagnose auf. Wird das
//     Fehlerlimit überschritten, wird eine einmalige Meldung „zu viele
//     Fehler, Abbruch“ ergänzt und ein Abbruch-Flag gesetzt.
//   - Methode hatFehler / anzahlFehler / anzahlWarnungen.
//   - Methode sollAbbrechen – true nach Erreichen des Fehlerlimits; Lexer
//     und Parser prüfen das, um nicht endlos Folgefehler zu erzeugen.
//   - Methode alle – Zugriff auf alle gesammelten Diagnosen (für Tests).
//   - Methode ausgeben(Ausgabestrom) – formatiert alle Diagnosen.
//   - Optional: Methode sofortAusgeben-Modus (Diagnosen werden direkt beim
//     Melden geschrieben, nützlich bei Abstürzen); Standard ist gesammelte
//     Ausgabe am Ende jeder Phase.
//
// Struktur DiagnoseEinstellungen
//   - fehlerlimit (Vorschlag 20, F-074)
//   - warnungenAlsFehler (F-072)
//   - abgeschalteteWarnungen (Menge von Codes, F-072)
//   - mitQuelltextausschnitt (Zeile + Markierung ^~~~ unter dem Bereich)
//   - farbig (nur wenn stderr ein Terminal ist; abschaltbar)

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - Alle Phasen melden hierher.
// - treiber/Treiber gibt am Ende aus und bildet den Exit-Code.
// - Tests verwenden einen Sammler ohne Ausgabe und prüfen alle().

// =============================================================================
// Ausgabeformat (NFR-03, FF-120)
// =============================================================================
//
//   [FEHLER]: Hauptprogramm.deu:3:7: <Text>
//   [WARNUNG]: Hauptprogramm.deu:5:1: <Text>
//   [HINWEIS]: Hauptprogramm.deu:5:1: <Text>
//   [FEHLER]: Bibliothek.deu: <Text>      (Meldung ohne Stelle im Quelltext)
//
// Das Format gilt für alle Meldungen des Kompilers; der Dateiname steht
// immer dabei, auch bei nur einer übergebenen Datei. Die Texte der
// Spezifikation enthalten keine Angabe „In der Zeile …“ mehr.

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-010: Präfix, Format, stdout/stderr, Sammeln vs. Abbruch.
// - F-072: Warnungen als Fehler, Abschalten.
// - F-074: Fehlerlimit, Folgefehler.
// - F-011: Spaltenangabe.

#endif // DIAGNOSESAMMLER_HPP

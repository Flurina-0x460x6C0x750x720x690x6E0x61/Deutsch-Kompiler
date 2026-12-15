#ifndef DIAGNOSE_HPP
#define DIAGNOSE_HPP
/**
 * Datei:       include/deutsch/diagnose/Diagnose.hpp
 * Komponente:  diagnose (Namensraum deutsch::diagnose)
 *
 * Verantwortung
 * -------------
 * Datenmodell einer einzelnen Kompilermeldung (Fehler, Warnung, Hinweis).
 * Eine Diagnose ist ein reiner Wert: Sie wird von einer Komponente erzeugt,
 * dem DiagnoseSammler übergeben und später formatiert ausgegeben.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Querschnittsfunktion: Vorprüfung, Lexer, Parser, Modulgraph, Semantik,
 * Codegenerator und Werkzeugkette melden Probleme ausschließlich über
 * Diagnosen – niemals durch direkte Ausgabe auf stdout/stderr und nicht
 * über Ausnahmen. Dadurch sind alle Komponenten ohne Konsolenausgabe
 * testbar (Unit-Tests prüfen die erzeugten Diagnosen).
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Aufzählung Schwere
//   - Fehler   – Kompilierung schlägt fehl (Exit-Code ≠ 0), Pipeline bricht
//                nach der aktuellen Phase ab.
//   - Warnung  – Ausgabe mit Präfix „[WARN]“ (spezifiziert), Kompilierung
//                wird fortgesetzt.
//   - Hinweis  – Zusatzinformation zu einer vorangehenden Fehler-/
//                Warnungsmeldung (z. B. „Erste Definition steht hier“,
//                „Meintest du ‚hineingeschrieben‘?“, F-074).
//
// Typ Meldungscode
//   - Kennung aus dem Meldungskatalog (z. B. „E-LEX-001“, „W-TYP-001“).
//     Ermöglicht Tests ohne Abhängigkeit vom Wortlaut und das spätere
//     gezielte Abschalten von Warnungen (F-072).
//
// Struktur Diagnose
//   - schwere          – siehe oben.
//   - code             – Meldungscode.
//   - bereich          – optionaler Quellbereich (fehlt z. B. bei
//                        Kommandozeilenfehlern oder bei den Datei-Meldungen
//                        der Vorprüfung, die nur eine DateiId haben).
//   - datei            – optionale DateiId, falls kein Bereich vorliegt,
//                        aber trotzdem eine Datei betroffen ist.
//   - text             – fertig formatierter deutscher Meldungstext (die
//                        Platzhalter des Katalogs sind bereits ersetzt).
//   - hinweise         – Liste von untergeordneten Hinweisen (jeweils Text
//                        und optional Bereich).
//
// Fabrikfunktionen (geplant)
//   - erzeuge(Code, Bereich, Argumente...) – sucht die Vorlage im
//     Meldungskatalog, setzt die Argumente in die Platzhalter ein und
//     übernimmt die im Katalog hinterlegte Schwere. Komponenten sollen
//     Diagnosen nur auf diesem Weg erzeugen, damit Texte nicht verstreut im
//     Quelltext stehen (F-073).

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - diagnose/Meldungskatalog liefert Vorlagen und Standard-Schwere.
// - diagnose/DiagnoseSammler sammelt, zählt, sortiert und gibt aus.
// - quelle/Quellposition liefert Bereich und DateiId.

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - Warnungen, die laut Spezifikation eine Zeilennummer im Text enthalten
//   (REQ-SYN-02: „Zeile <N>: ...“), erhalten zusätzlich einen Bereich; die
//   doppelte Angabe muss beim Formatieren vermieden werden (siehe
//   DiagnoseSammler.cpp, abhängig von F-010).
// - Laufzeitfehler des erzeugten Programms sind KEINE Diagnosen; sie werden
//   von der Laufzeitbibliothek ausgegeben (F-070).

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-010: Präfixe für Fehler/Hinweise, Format mit Datei/Zeile/Spalte.
// - F-072: Abschaltbarkeit von Warnungen (Codes vorgesehen).
// - F-073: Sprache der Meldungen.

#endif // DIAGNOSE_HPP

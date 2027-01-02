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
// Aufzählung Schwere (NFR-03)
//   - Fehler   – Präfix „[FEHLER]:“, stderr. Es wird kein Programm erzeugt;
//                der Exit-Code richtet sich nach der Fehlerfamilie (NFR-04).
//   - Warnung  – Präfix „[WARNUNG]:“, stderr. Die Kompilierung wird
//                fortgesetzt.
//   - Hinweis  – Präfix „[HINWEIS]:“, stdout. Eigenständige Meldung mit
//                derselben Schwere wie eine Warnung (z. B.
//                HINWEIS_BIBLIOTHEK_LEER), kein Zusatz zu einer anderen
//                Meldung.
//
// Aufzählung Meldung
//   - Ein Eintrag je Meldung des Kompilers, benannt wie ihr Makro in
//     Fehlermeldungen.hpp. Ermöglicht Tests ohne Abhängigkeit vom Wortlaut.
//     diagnose/Meldungskatalog.cpp ordnet jedem Eintrag Textvorlage, Schwere
//     und internen Fehlercode zu.
//
// Struktur Diagnose
//   - schwere          – siehe oben.
//   - meldung          – Eintrag der Aufzählung Meldung.
//   - fehlercode       – interner Fehlercode (Fehlercodes.hpp, NFR-04); bei
//                        Fehlern bestimmt seine Familie den Exit-Code.
//   - bereich          – optionaler Quellbereich (fehlt bei Meldungen ohne
//                        Stelle im Quelltext, NFR-03).
//   - datei            – optionale Datei, falls kein Bereich vorliegt, aber
//                        trotzdem eine Datei betroffen ist. Fehlende oder
//                        abgewiesene Dateien haben keine DateiId; dann steht
//                        hier der Pfad, wie er übergeben wurde.
//   - text             – fertiger Meldungstext (die Platzhalter der Vorlage
//                        sind bereits ersetzt).
//
// Fabrikfunktionen (geplant)
//   - erzeuge(Meldung, Bereich, Argumente...) – sucht die Vorlage, setzt die
//     Argumente in die Platzhalter ein und übernimmt Schwere und Fehlercode
//     aus dem Meldungskatalog. Komponenten sollen Diagnosen nur auf diesem
//     Weg erzeugen, damit Texte nicht verstreut im Quelltext stehen
//     (NFR-03).

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - diagnose/Fehlermeldungen.hpp enthält alle Texte, Fehlercodes.hpp die
//   Fehlercodes und Exit-Codes.
// - diagnose/Meldungskatalog.cpp verbindet Meldung, Text, Schwere und Code.
// - diagnose/DiagnoseSammler sammelt, zählt, sortiert und gibt aus.
// - quelle/Quellposition liefert Bereich und DateiId.

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - Verweist ein Text auf eine zweite Stelle (z. B. „in der Zeile <Zeile der
//   Funktion>“, REQ-SYN-07), steht sie als Argument im Text; die Stelle der
//   Meldung selbst steht nur davor (NFR-03).
// - Laufzeitfehler, Laufzeitwarnungen und Eingabehinweise des erzeugten
//   Programms sind KEINE Diagnosen; sie werden von der Laufzeitbibliothek
//   ausgegeben (REQ-SEM-06, REQ-SYN-18).

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-010: Präfixe, Format und Ausgabekanäle (NFR-03), Exit-Codes (NFR-04).
// - F-070: Laufzeitfehler gehören nicht zu den Diagnosen (REQ-SEM-06).
// - F-072: Alle Meldungen stehen in Fehlermeldungen.hpp und werden in
//   Fehlermeldungen.md dokumentiert; Optionen zum Abschalten von Warnungen
//   gibt es nicht (NFR-03, REQ-CLI-02).
// - F-073: Deutsch; international übliche Fachbegriffe bleiben (NFR-03).
// - F-074: Alle Meldungen werden gesammelt (NFR-03).

#endif // DIAGNOSE_HPP

#ifndef ASTAUSGABE_HPP
#define ASTAUSGABE_HPP
/**
 * ============================================================================
 *  Datei:        include/deutsch/ast/AstAusgabe.hpp
 *  Komponente:   ast
 *  Namespace:    deutsch::ast
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Erzeugt eine deterministische, menschenlesbare Textdarstellung eines
 *  (optional annotierten) AST. Zweck:
 *    - Golden-Tests für Parser und Semantik (Vergleich mit erwarteten
 *      Textdateien in tests/),
 *    - Entwickler-Option `--ast` des Treibers (vorgeschlagen in F-001 (c)),
 *    - Fehlersuche.
 *
 *  Rolle in der Pipeline: Diagnosewerkzeug, nicht Teil der Übersetzung.
 *
 * ----------------------------------------------------------------------------
 *  Geplante Schnittstelle
 * ----------------------------------------------------------------------------
 *  - Funktion „gibAstAus“: nimmt ein Programm (Wurzel) bzw. beliebigen
 *    Knoten, einen Ausgabestrom und Optionen; schreibt den Baum.
 *  - Optionen (Struktur AstAusgabeOptionen):
 *      * mitPositionen     – Zeile:Spalte je Knoten anzeigen (für Tests
 *                            abschaltbar, damit Formatänderungen der
 *                            Quelle nicht jeden Test brechen)
 *      * mitAnnotationen   – Typen, Symbol-Ids, Konstantenwerte,
 *                            Konvertierungen (nach der Semantik)
 *      * mitOriginaltext   – ursprüngliche Phrase/Synonym anzeigen
 *  - Funktion „astAlsText“: Bequemlichkeitsvariante, liefert std::string.
 *
 *  Format (Vorschlag, eingerückter Baum, zwei Leerzeichen pro Ebene):
 *      Programm „Hauptprogramm“
 *        Zuweisung [1:1] Ziel=Flurina Verb=ist
 *          ZahlLiteral 20 : int
 *        Ausgabe [2:1] Sprecher=Flurina Schreibweise=normal
 *  (Dies ist ein Ausgabeformat, kein Code.)
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  Nutzt AstBesucher (konstante Variante) und die Namensfunktionen der
 *  Aufzählungen aus Ast.cpp. Typnamen für Annotationen werden über einen
 *  optional übergebenen Formatierer bezogen, damit ast nicht von semantik
 *  abhängt (Inversion: der Treiber/Test übergibt einen Formatierer aus
 *  semantik/Typ).
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - Zeichenketten werden mit sichtbaren Escapes ausgegeben (Zeilenumbruch
 *    als ⏎ bzw. \n), damit Golden-Dateien zeilenstabil bleiben.
 *  - Unaufgelöste Knoten (UnquotiertesWort, PronomenRef) werden
 *    gekennzeichnet, damit Tests vor und nach der Semantik sinnvoll sind.
 *  - Ausgabe muss unabhängig von Zeigeradressen sein (keine Adressen,
 *    nur Ids).
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-001: Ob `--ast` eine offizielle CLI-Option wird.
 */

#endif // ASTAUSGABE_HPP

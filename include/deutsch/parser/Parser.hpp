#ifndef PARSER_HPP
#define PARSER_HPP
/**
 * ============================================================================
 *  Datei:        include/deutsch/parser/Parser.hpp
 *  Komponente:   parser (Syntaxanalyse)
 *  Namespace:    deutsch::parser
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Überführt den Tokenstrom einer Quelldatei anhand der EBNF (Spez. 3.2) in
 *  einen AST (ast::Programm). Meldet syntaktische Fehler mit Datei, Zeile
 *  und Spalte (NFR-02) und läuft nach einem Fehler weiter, damit alle Fehler
 *  eines Laufs gemeldet werden (NFR-03).
 *
 *  Rolle in der Pipeline
 *  ---------------------
 *    Quelle → Vorprüfung → Lexer → [Parser] → AST → Modulgraph/Semantik
 *  Der Parser ist pro Datei unabhängig; Modulimporte werden nur als
 *  ModulImport-Knoten erfasst, nicht aufgelöst (das macht die Komponente
 *  module).
 *
 * ----------------------------------------------------------------------------
 *  Geplante Typen und Schnittstellen
 * ----------------------------------------------------------------------------
 *  - Klasse Parser
 *      * Konstruktion mit: Quelldatei (für Sub-Lexing von Blöcken), der
 *        vollständigen Tokenliste samt vorgemerkten Lexerdiagnosen, dem
 *        ParserKontext und einem DiagnoseSammler.
 *      * Hauptoperation „parseProgramm“: liefert ein ast::Programm (immer,
 *        auch bei Fehlern – dann mit FehlerAnweisung-Knoten); ob Fehler
 *        auftraten, ist am DiagnoseSammler abzulesen.
 *      * Keine weiteren öffentlichen Operationen; Regeln sind privat.
 *  - Struktur ParserKontext
 *      * inFunktion: Funktionskörper oder ein Block darin,
 *      * inBlock, inSchleife (loop_control, REQ-SEM-02),
 *      * umschließende Anführungszeichenarten (Abschnitt 3.3).
 *  - Bequemlichkeitsfunktion „parseDatei“: Quelldatei + Sammler → Programm
 *    (erzeugt intern Lexer und Parser).
 *  Es gibt genau eine Grammatik: die EBNF mit den Synonymen aus
 *  Synonyme.md. Ein strenger oder erweiterter Modus ist nicht vorgesehen.
 *
 *  Grundsätzliche Strategie (Details in Parser.cpp):
 *   - Handgeschriebener rekursiver Abstieg, eine private Methode pro
 *     EBNF-Produktion bzw. Produktionsgruppe.
 *   - Anweisungsdispatch: über das erste Token (Satzanfang wie
 *     Wenn/Solange/Eine/Ein/Im/Das/Die, Zitat, Dateiname, Zahl) und sonst
 *     über das Verb und die Wörter um das Verb herum (REQ-LEX-08).
 *   - Begrenztes Backtracking innerhalb EINER Anweisung über
 *     Rücksetzpunkte (Phrasenabgleich). Es gilt die längste vollständige
 *     Ableitung, bei Gleichstand die zuerst genannte Alternative
 *     (Abschnitt 3.2). Über Anweisungsgrenzen hinweg wird nie
 *     zurückgesetzt.
 *   - Zitat-Token aller sechs Arten werden nach dem Zusammenhang als String
 *     oder als Block gedeutet; Blöcke und Funktionskörper verarbeitet ein
 *     Sub-Parser auf dem erneut gelexten Inhalt (Abschnitt 3.3).
 *   - Strings wertet der Parser aus: Escape-Sequenzen (REQ-LEX-03) und
 *     Platzhalter (REQ-SEM-01).
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel mit anderen Komponenten
 * ----------------------------------------------------------------------------
 *  - lexer: Token, TokenArt, Lexer (für Sub-Lexing), Wortschatz
 *    (Wortklassen und Phrasentabellen aus Synonyme.md).
 *  - ast: erzeugt Knoten.
 *  - diagnose: Makros aus Fehlermeldungen.hpp; Syntaxfehler gehören zur
 *    Familie „Syntax und Grammatik“ (NFR-04).
 *  - parser/Phrasenabgleich (intern): Abgleich mehrwortiger Phrasen.
 *  - Keine Abhängigkeit zu semantik: Der Parser kennt keine Symboltabelle.
 *    Er löst keine Pronomen und Plural-Subjekte auf und entscheidet nicht,
 *    ob ein Name eine Variable, eine Funktion oder ein Feld ist.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle und Fehlerbedingungen (Überblick)
 * ----------------------------------------------------------------------------
 *  - Leere Datei → leeres Programm; der fehlende feste Endpunkt ist nur im
 *    Hauptprogramm ein Fehler (REQ-SEM-07), eine leere Bibliothek ergibt
 *    einen Hinweis (REQ-FILE-08). Beides meldet nicht der Parser, weil er
 *    die Rolle der Datei nicht kennt.
 *  - Fehlender Punkt am Ende der Datei oder eines Blocks →
 *    FEHLER_ABSCHLIESSENDER_PUNKT_FEHLT (REQ-LEX-06, REQ-LEX-06a).
 *  - Satz, auf den keine Regel passt (z. B. unbekanntes Verb) →
 *    Syntaxfehler.
 *  - Nicht geschlossene Zitate meldet der Lexer, nicht geschlossene
 *    Klammern der Parser (REQ-FILE-05).
 *  - Text hinter „Das Programm endet hier.“ bzw. „Die Funktion endet hier.“
 *    wird ignoriert und führt zu keiner Meldung (REQ-SEM-07).
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-014, F-016, F-021, F-022, F-023, F-026, F-029–F-040, F-044, F-051,
 *  F-055, F-056, F-060, F-061, F-068, F-069, F-074 – Ergebnisse siehe
 *  src/parser/Parser.cpp, Abschnitt 10.
 */

#endif // PARSER_HPP

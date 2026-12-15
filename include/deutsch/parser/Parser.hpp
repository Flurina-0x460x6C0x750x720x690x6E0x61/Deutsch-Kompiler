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
 *  einen AST (ast::Programm). Meldet syntaktische Fehler mit Zeile und
 *  Spalte (NFR-02) und erholt sich nach Fehlern, um mehrere Fehler pro Lauf
 *  melden zu können (F-074).
 *
 *  Rolle in der Pipeline
 *  ---------------------
 *    Quelle → Vorprüfung → Lexer → [Parser] → AST → Modulgraph/Semantik
 *  Der Parser ist pro Datei unabhängig; Modulimporte werden nur als
 *  ModulImport-Knoten erfasst, nicht aufgelöst (das macht die Komponente module).
 *
 * ----------------------------------------------------------------------------
 *  Geplante Typen und Schnittstellen
 * ----------------------------------------------------------------------------
 *  - Klasse Parser
 *      * Konstruktion mit: Quelldatei (für Sub-Lexing von Blöcken), dem
 *        bereits erzeugten Tokenstrom (bzw. einem Lexer-Objekt, das bei
 *        Bedarf Token liefert) und einem DiagnoseSammler.
 *      * Hauptoperation „parseProgramm“: liefert ein ast::Programm (immer,
 *        auch bei Fehlern – dann mit FehlerAnweisung-Knoten); ob Fehler
 *        auftraten, ist am DiagnoseSammler abzulesen.
 *      * Keine weiteren öffentlichen Operationen; Regeln sind privat.
 *  - Struktur ParserOptionen
 *      * maximaleFehlerzahl (Vorschlag 20, F-074)
 *      * strengeEbnf: Wenn gesetzt, werden nur EBNF-Konstrukte akzeptiert;
 *        sonst auch die als „vorgesehen“ markierten Erweiterungen aus den
 *        Beispielen (F-029, F-030, F-033, F-034). Bis zur Klärung von
 *        F-029 ist der Standard „streng“.
 *      * toleranterTerminatorAmDateiende (F-026)
 *  - Bequemlichkeitsfunktion „parseDatei“: Quelldatei + Sammler → Programm
 *    (erzeugt intern Lexer und Parser).
 *
 *  Grundsätzliche Strategie (Details in Parser.cpp):
 *   - Handgeschriebener rekursiver Abstieg, eine private Methode pro
 *     EBNF-Produktion bzw. Produktionsgruppe.
 *   - Anweisungsdispatch: über das erste Token (Satzanfangs-Schlüsselwort
 *     wie Wenn/Eine/Ein/Im/Das Modul/Dieses Programm, Zitat-Token,
 *     Dateiname, Zahl/Liste) und, wenn das erste Token ein Bezeichner ist,
 *     über das Verb an zweiter Stelle (ist, heißt, hat, sagt, gibt,
 *     berechnet, übergibt, nimmt, ...).
 *   - Begrenztes Backtracking innerhalb EINER Anweisung über
 *     Rücksetzpunkte (Phrasenabgleich, F-035). Über Anweisungsgrenzen
 *     hinweg wird nie zurückgesetzt.
 *   - "..."- und '...'-Zitat-Token werden kontextabhängig als String oder
 *     als Block interpretiert; Blöcke werden von einem Sub-Parser (neue
 *     Parser-Instanz auf erneut gelextem Blockinhalt im passenden
 *     Zitatmodus) verarbeitet (Spez. 3.3).
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel mit anderen Komponenten
 * ----------------------------------------------------------------------------
 *  - lexer: Token, TokenArt, Lexer (für Sub-Lexing mit Zitatmodus
 *    Anweisungsblock bzw. Funktionskörper), Wortschatz (Wortklassen:
 *    Pronomen, Artikel, Einheiten, Wertnomen, Ordinalzahlen, Verben).
 *  - ast: erzeugt Knoten.
 *  - diagnose: meldet Fehler/Warnungen mit Codes aus dem Meldungskatalog
 *    (E-SYN-xxx, W-SYN-xxx).
 *  - parser/Phrasenabgleich (intern): Abgleich mehrwortiger Phrasen.
 *  - Keine Abhängigkeit zu semantik: Der Parser entscheidet NICHT, ob ein
 *    unquotiertes Wort eine Variable ist (F-036) und löst keine Pronomen
 *    auf (F-017); beides geschieht in der Semantik.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle und Fehlerbedingungen (Überblick)
 * ----------------------------------------------------------------------------
 *  - Leere Datei → leeres Programm (Warnung abhängig von F-008).
 *  - Fehlender Terminator am Dateiende (F-026).
 *  - Unbekanntes Verb nach einem Bezeichner → Fehler mit Vorschlägen
 *    (Editierdistanz zu bekannten Verben, F-074).
 *  - Nicht geschlossene Zitate meldet bereits der Lexer.
 *  - Verschachtelte Blöcke sind syntaktisch unmöglich (F-021) – der
 *    Parser erkennt typische Versuche und gibt eine gezielte Meldung aus.
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-014, F-016, F-021, F-022, F-023, F-026, F-029–F-040, F-044, F-051,
 *  F-055, F-056, F-060, F-061, F-068, F-069, F-074 – Details siehe
 *  src/parser/Parser.cpp.
 */

#endif // PARSER_HPP

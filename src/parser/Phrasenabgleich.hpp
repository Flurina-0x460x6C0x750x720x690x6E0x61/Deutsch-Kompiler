#ifndef PHRASENABGLEICH_HPP
#define PHRASENABGLEICH_HPP
/**
 * ============================================================================
 *  Datei:        src/parser/Phrasenabgleich.hpp   (INTERN)
 *  Komponente:   parser
 *  Namespace:    deutsch::parser::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Hilfsschicht zwischen Tokenstrom und Parser-Regeln. Die Grammatik
 *  besteht großteils aus mehrwortigen festen Phrasen („berechnet das
 *  Produkt von“, „wird nun der Wert“, „merkt sich folgende Schritte“).
 *  Dieses Modul gleicht solche Phrasen gegen den Tokenstrom ab und
 *  verwaltet Rücksetzpunkte für das Backtracking (REQ-LEX-10, Abschnitt
 *  3.2). Nicht öffentlich: nur Parser.cpp nutzt es.
 *
 *  Rolle in der Pipeline: Teil der Syntaxanalyse.
 *
 * ----------------------------------------------------------------------------
 *  Geplante Typen und Schnittstellen
 * ----------------------------------------------------------------------------
 *  - Phrase: Folge von Phrasenelementen; jedes Element ist
 *      * ein festes Wort mit genau den Formen, die Synonyme.md nennt
 *        (einschließlich der Pluralform des Verbs, REQ-LEX-09),
 *      * ein Satzzeichen-Token (KOMMA, DOPPELPUNKT); ein TERMINATOR kommt
 *        in keiner Phrase vor (REQ-LEX-10),
 *      * eine Lücke für Operanden („zählt … dazu“, „zieht … ab“), die eine
 *        Regel des Parsers füllt.
 *    Zusätzlich: Flag „erstes Wort großschreibungsunabhängig“ für
 *    Satzanfänge (REQ-LEX-01a).
 *  - Phrasentabelle: Sicht auf die Phrasentabellen des Wortschatzes
 *    (PhrasenId → alle gleichbedeutenden Phrasen). Die Wörter selbst werden
 *    nur im Wortschatz gepflegt; die Synonymlisten sind abschließend
 *    (REQ-LEX-08).
 *  - Tokenleser: Lesezeiger über einen Tokenpuffer mit Operationen
 *      * aktuelles Token / Vorschau um k Token,
 *      * „passt Phrase?“ (ohne Verbrauch) und „verbrauche Phrase“ (bei
 *        Erfolg Zeiger hinter die Phrase, sonst unverändert),
 *      * Pronomen-Übersprung-Modus (REQ-LEX-02): Pronomen-Token, die in
 *        der Phrase nicht vorkommen, werden beim Abgleich ignoriert und
 *        gesammelt (für PronomenInfo).
 *  - Ruecksetzpunkt: gespeicherter Lesezeiger + Länge des
 *    Diagnose-Zwischenpuffers. Beim Zurücksetzen werden auch vorläufige
 *    Diagnosen der verworfenen Alternative verworfen (Diagnosen werden
 *    während eines Versuchs nur vorgemerkt).
 *  - WeitesterFehler: merkt sich die Position und erwartete Phrase der
 *    Alternative, die am weitesten kam; sie bestimmt die Position des
 *    Syntaxfehlers (geplant).
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  - lexer/Token, lexer/Wortschatz (Phrasen, Synonyme, Wortklassen).
 *  - diagnose/DiagnoseSammler (endgültige Meldungen erst nach Abschluss
 *    eines Versuchs).
 *  - parser/Parser: nutzt Tokenleser und Phrasentabelle in allen Regeln.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - Phrasen, die Präfix anderer Phrasen sind („sagt“ vs. „sagt eine
 *    zufällige Zahl zwischen“): Es gilt die längste vollständige
 *    Ableitung des ganzen Satzes (Abschnitt 3.2); die längere Phrase wird
 *    deshalb zuerst versucht.
 *  - Gleiche Verben mit verschiedener Bedeutung („nimmt“, „gibt“,
 *    „übergibt“) unterscheiden sich durch die Wörter um das Verb herum
 *    (REQ-LEX-08).
 *  - Großschreibung innerhalb von Phrasen ist exakt (außer erstem Wort am
 *    Satzanfang); „Zahl“ und „Zahlen“ sind verschiedene Wörter.
 *  - Zeilenumbrüche und überzähliger Leerraum in einer Phrase sind Fehler
 *    (REQ-LEX-02a). Der Abgleich beachtet sie nicht, damit es keine
 *    Folgefehler gibt; die Meldung kommt vom Lexer bzw. aus parseSatz.
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-014: Großschreibung am Satzanfang (REQ-LEX-01a).
 *  F-016: Pronomen überspringen, feste Phrasen haben Vorrang (REQ-LEX-02).
 *  F-023: Phrasen gleicht der Parser ab; kein Punkt in Phrasen
 *         (REQ-LEX-10).
 *  F-027: Synonyme abschließend in Synonyme.md (REQ-LEX-08).
 *  F-028: alle Flexionsformen der Ordinalzahlen (REQ-LEX-09).
 *  F-035: längste vollständige Ableitung, dann die zuerst genannte
 *         Alternative (Abschnitt 3.2).
 *  F-074: Alle Fehler sammeln (NFR-03); Wortvorschläge sind nicht
 *         vorgesehen.
 */

#endif // PHRASENABGLEICH_HPP

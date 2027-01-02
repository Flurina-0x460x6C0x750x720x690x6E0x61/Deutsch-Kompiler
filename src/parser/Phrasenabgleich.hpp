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
 *  Produkt“, „wird nun der Wert“, „merkt sich folgende Schritte“). Dieses
 *  Modul gleicht solche Phrasen gegen den Tokenstrom ab, verwaltet
 *  Rücksetzpunkte für Backtracking und liefert Vorschläge bei Tippfehlern.
 *  Nicht öffentlich: nur Parser.cpp nutzt es.
 *
 *  Rolle in der Pipeline: Teil der Syntaxanalyse.
 *
 * ----------------------------------------------------------------------------
 *  Geplante Typen und Schnittstellen
 * ----------------------------------------------------------------------------
 *  - Phrase: Folge von Phrasenelementen; jedes Element ist
 *      * ein festes Wort (mit erlaubten Flexions-/Schreibvarianten, z. B.
 *        „hineingeschrieben“ | „hinengeschrieben“, „tuschelt“ |
 *        „tuscheln“ je nach F-027),
 *      * ein Satzzeichen-Token (KOMMA, DOPPELPUNKT, TERMINATOR – letzterer
 *        nur für den Sonderfall „eine Liste. Auf der Liste ...“, F-023).
 *    Zusätzlich: Flag „erstes Wort großschreibungsunabhängig“ für
 *    Satzanfänge (F-014).
 *  - Phrasentabelle: Sammlung aller benannten Phrasen (PhrasenId → Phrase),
 *    statisch initialisiert aus der EBNF. Eine zentrale Tabelle statt
 *    verstreuter Wortvergleiche erleichtert MINOR-Erweiterungen
 *    (REQ-VER-01: „zusätzliche Verben“) und F-027 (Synonyme).
 *  - Tokenleser: Lesezeiger über einen Tokenpuffer mit Operationen
 *      * aktuelles Token / Vorschau um k Token,
 *      * „passt Phrase?“ (ohne Verbrauch) und „verbrauche Phrase“ (bei
 *        Erfolg Zeiger hinter die Phrase, sonst unverändert),
 *      * Pronomen-Übersprung-Modus (F-016): Pronomen-Token, die in der
 *        Phrase nicht vorkommen, werden beim Abgleich ignoriert und
 *        gesammelt (für PronomenInfo).
 *  - Ruecksetzpunkt: gespeicherter Lesezeiger + Länge des
 *    Diagnose-Zwischenpuffers. Beim Zurücksetzen werden auch vorläufige
 *    Diagnosen der verworfenen Alternative verworfen (Diagnosen werden
 *    während eines Versuchs nur vorgemerkt).
 *  - WeitesterFehler: merkt sich die Position und erwartete Phrase der
 *    Alternative, die am weitesten kam (für verständliche Meldungen).
 *  - Vorschlagssuche: Editierdistanz (Levenshtein auf Codepoints) eines
 *    unbekannten Wortes zu allen Wörtern der in diesem Kontext erwarteten
 *    Phrasen.
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  - lexer/Token, lexer/Wortschatz (Varianten, Wortklassen).
 *  - diagnose/DiagnoseSammler (endgültige Meldungen erst nach Abschluss
 *    eines Versuchs).
 *  - parser/Parser: nutzt Tokenleser und Phrasentabelle in allen Regeln.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - Phrasen, die Präfix anderer Phrasen sind („sagt“ vs. „sagt eine
 *    zufällige Zahl zwischen“): Die längere Phrase wird zuerst versucht.
 *  - Großschreibung innerhalb von Phrasen ist exakt (außer erstem Wort am
 *    Satzanfang); „Zahl“ und „Zahlen“ sind verschiedene Wörter.
 *  - Phrasen über Zeilenumbrüche hinweg sind erlaubt (Whitespace ist für
 *    den Abgleich irrelevant, F-023).
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-014 (Satzanfangsgroßschreibung), F-016 (Pronomen-Übersprung),
 *  F-023 (Satzzeichen in Phrasen), F-027 (Synonyme/Schreibvarianten),
 *  F-028 (Flexionsformen von Ordinalzahlen), F-035 (Backtracking),
 *  F-074 (Vorschläge).
 */

#endif // PHRASENABGLEICH_HPP

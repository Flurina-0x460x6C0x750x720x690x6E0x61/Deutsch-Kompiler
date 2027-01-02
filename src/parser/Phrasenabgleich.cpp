/**
 * ============================================================================
 *  Datei:        src/parser/Phrasenabgleich.cpp   (INTERN)
 *  Komponente:   parser
 *  Namespace:    deutsch::parser::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Implementierung von Phrasentabelle, Tokenleser und Rücksetzpunkten
 *  (siehe Phrasenabgleich.hpp).
 *
 * ----------------------------------------------------------------------------
 *  Algorithmen / Ablauf
 * ----------------------------------------------------------------------------
 *  Phrasentabelle
 *   - Wird einmal beim ersten Gebrauch aus dem Wortschatz aufgebaut
 *     (statische lokale Initialisierung, threadsicher seit C++11).
 *     Schlüssel: Aufzählung PhrasenId (z. B. BERECHNET_PRODUKT_VON,
 *     WIRD_NUN_DER_WERT, EINE_LISTE_AUF_DIESER, EINE_LISTE_AUF_DER,
 *     MERKT_SICH_FOLGENDE_SCHRITTE, EINSTIEGSPUNKT, PROGRAMMENDE,
 *     FUNKTIONSENDE, SOLANGE_BIS, ...).
 *   - Jede Phrase wird als Liste von Elementen abgelegt; Singular- und
 *     Pluralform eines Verbs als kleine Menge. Wörter liegen als UTF-8 vor,
 *     der Vergleich erfolgt bytegenau (keine Normalisierung, REQ-LEX-01).
 *
 *  Abgleich „passtPhrase(Phrase, ab Index)“
 *   1. Für jedes Phrasenelement:
 *      a) Pronomen-Token im Strom überspringen, wenn das Element kein
 *         Pronomen ist und der Übersprung-Modus aktiv ist (REQ-LEX-02);
 *         übersprungene Pronomen in eine Liste aufnehmen.
 *      b) Vergleich Token ↔ Element (Wort: Text ∈ zulässige Formen; erstes
 *         Element am Satzanfang mit Großschreibungs-Toleranz für den
 *         ersten Buchstaben, REQ-LEX-01a; Satzzeichen: TokenArt-Vergleich).
 *      c) Bei Misserfolg: Index des fehlgeschlagenen Elements und Token
 *         an WeitesterFehler melden; Ergebnis „passt nicht“.
 *   2. Bei Erfolg: Endindex und gesammelte Pronomen zurückgeben.
 *   Komplexität: linear in der Phrasenlänge; Phrasen sind kurz.
 *
 *  Rücksetzpunkte
 *   - Erzeugen: aktuellen Index und Größe des vorläufigen Diagnosepuffers
 *     sichern.
 *   - Zurücksetzen: Index wiederherstellen, vorläufige Diagnosen auf die
 *     gesicherte Größe kürzen.
 *   - Bestätigen: vorläufige Diagnosen bleiben (werden am Ende der
 *     Anweisung an den DiagnoseSammler übergeben).
 *   - Kosten: Da Rücksetzen nur innerhalb einer Anweisung erfolgt und
 *     Anweisungen kurz sind, ist das schlimmstenfalls quadratische
 *     Verhalten pro Anweisung unkritisch. Kein Memoisieren (Packrat)
 *     nötig; falls doch nötig, Memo-Tabelle pro Anweisung.
 *
 *  WeitesterFehler
 *   - Speichert (Tokenindex, Menge erwarteter Elemente). Bei gleichem Index
 *     werden die Erwartungsmengen vereinigt. Sie dienen der Position des
 *     Syntaxfehlers und der Fehlersuche; der Text der Meldung ist in der
 *     Spezifikation noch nicht festgelegt (NFR-04).
 *
 * ----------------------------------------------------------------------------
 *  Randfälle und Fehlerbedingungen
 * ----------------------------------------------------------------------------
 *  - Abgleich am Ende der Datei oder des Blocks: DATEIENDE passt auf kein
 *    Element → Syntaxfehler an dieser Stelle.
 *  - Ein TERMINATOR beendet jeden Abgleich; keine Phrase reicht über einen
 *    Punkt hinweg (REQ-LEX-10).
 *  - Pronomen, die selbst Teil der Phrase sind („merkt sich“): Übersprung
 *    darf das Phrasenelement nicht „wegspringen“ – daher wird vor dem
 *    Überspringen immer erst der direkte Vergleich versucht.
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-013: keine Unicode-Normalisierung (REQ-LEX-01).
 *  F-016, F-023, F-027, F-028, F-035, F-074: Ergebnisse siehe Header.
 */

#include "Phrasenabgleich.hpp"

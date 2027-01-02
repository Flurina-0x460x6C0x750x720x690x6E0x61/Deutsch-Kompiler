/**
 * ============================================================================
 *  Datei:        src/parser/Phrasenabgleich.cpp   (INTERN)
 *  Komponente:   parser
 *  Namespace:    deutsch::parser::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Implementierung von Phrasentabelle, Tokenleser, Rücksetzpunkten und
 *  Vorschlagssuche (siehe Phrasenabgleich.hpp).
 *
 * ----------------------------------------------------------------------------
 *  Algorithmen / Ablauf
 * ----------------------------------------------------------------------------
 *  Phrasentabelle
 *   - Wird einmal beim ersten Gebrauch aufgebaut (statische lokale
 *     Initialisierung, threadsicher seit C++11). Schlüssel: Aufzählung
 *     PhrasenId (z. B. BERECHNET_DAS_PRODUKT, WIRD_NUN_DER_WERT,
 *     EINE_LISTE_AUF_DER_LISTE, MERKT_SICH_FOLGENDE_SCHRITTE,
 *     EINSTIEGSPUNKT, SOLANGE_BIS, SOLANGE_DAS, ...).
 *   - Jede Phrase wird als Liste von Elementen abgelegt; Wortvarianten als
 *     kleine Mengen. Wörter liegen als UTF-8 vor, der Vergleich erfolgt
 *     bytegenau (keine Normalisierung, F-013).
 *
 *  Abgleich „passtPhrase(Phrase, ab Index)“
 *   1. Für jedes Phrasenelement:
 *      a) Pronomen-Token im Strom überspringen, wenn das Element kein
 *         Pronomen ist und der Übersprung-Modus aktiv ist (F-016);
 *         übersprungene Pronomen in eine Liste aufnehmen.
 *      b) Vergleich Token ↔ Element (Wort: Text ∈ Varianten; erstes
 *         Element am Satzanfang mit Großschreibungs-Toleranz für den
 *         ersten Buchstaben; Satzzeichen: TokenArt-Vergleich).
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
 *     werden die Erwartungsmengen vereinigt → Meldung „erwartet ‚zusammen‘
 *     oder ‚und‘, gefunden ‚plus‘“.
 *
 *  Vorschlagssuche
 *   - Levenshtein-Distanz auf Codepoint-Ebene (Umlaute zählen als ein
 *     Zeichen), Schwelle: max(1, Wortlänge/4). Ergebnis: bis zu drei
 *     Kandidaten, sortiert nach Distanz, dann alphabetisch (deterministisch).
 *
 * ----------------------------------------------------------------------------
 *  Randfälle und Fehlerbedingungen
 * ----------------------------------------------------------------------------
 *  - Abgleich am Dateiende: DATEIENDE-Token passt auf kein Element →
 *    Fehler „unerwartetes Dateiende“, Position = Ende der letzten Zeile.
 *  - Sonderfall F-023: Die Phrase EINE_LISTE_AUF_DER_LISTE enthält ein
 *    TERMINATOR-Element; nur in dieser Phrase darf der Abgleich einen
 *    Terminator verbrauchen.
 *  - Pronomen, die selbst Teil der Phrase sind („merkt sich“): Übersprung
 *    darf das Phrasenelement nicht „wegspringen“ – daher wird vor dem
 *    Überspringen immer erst der direkte Vergleich versucht.
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-016, F-023, F-027, F-028, F-035, F-074 (siehe Header).
 */

#include "Phrasenabgleich.hpp"

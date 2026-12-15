#ifndef PRONOMENAUFLOESUNG_HPP
#define PRONOMENAUFLOESUNG_HPP
/**
 * ============================================================================
 *  Datei:        src/semantik/Pronomenaufloesung.hpp   (INTERN)
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Erster Semantik-Pass. Bestimmt für jedes Pronomen, jedes „dies“ und
 *  jedes Pronomen-Subjekt, auf welche Entität es sich bezieht, und
 *  wandelt Pronomen-Attributzugriffe („ihr Tank“, „sein Alter“) in
 *  vorläufige FeldZugriff-Knoten um (REQ-LEX-02).
 *
 *  Rolle in der Pipeline: nach dem Parser, vor der Namensaufloesung.
 *
 * ----------------------------------------------------------------------------
 *  Geplante Schnittstelle
 * ----------------------------------------------------------------------------
 *  - Funktion „loesePronomenAuf“: Eingabe ein ast::Programm und der
 *    DiagnoseSammler; verändert den AST.
 *  - Ergebnisvermerke am AST:
 *      * PronomenInfo.bezug → Knoten des Bezugssubjekts (nicht besitzend)
 *      * PronomenRef/DiesRef → Bezugsbezeichner (als Name; das Symbol
 *        setzt erst die Namensaufloesung)
 *      * Markierung „Feld-oder-Wertnomen offen“ an Ausdrücken der Form
 *        Pronomen + Wertnomen, deren Wertnomen auch ein Feldname sein
 *        könnte (F-015); wird nach der Typpruefung finalisiert.
 *
 * ----------------------------------------------------------------------------
 *  Regeln (Vorschlag gemäß F-017 a)
 * ----------------------------------------------------------------------------
 *  - Possessivpronomen (ihr/ihren/sein/seinen/...) beziehen sich auf das
 *    grammatische Subjekt der aktuellen Anweisung.
 *  - Personalpronomen als Subjekt (er/sie/es) beziehen sich auf das
 *    Subjekt der unmittelbar vorangehenden Bedingung bzw. Anweisung
 *    (Bsp. 6: „Wenn Flurina größer als 25 ist, gibt er ihren Wert aus“).
 *  - „sich“ (Bsp. 27 „nimmt aus sich“) = Subjekt.
 *  - „dies“ in inline_condition = Subjekt der Ausgabeanweisung (F-061).
 *  - Genus wird NICHT geprüft (REQ-LEX-02, „erste vollwertige Version“).
 *  - Pronomen + Bezeichner: FeldZugriff(Subjekt, Bezeichner). Ob das Feld
 *    existiert, wird erst nach der Typpruefung bekannt; dann entweder
 *    Feldzugriff, „gesamte Struktur als Zeiger“ (Spez.) oder Fehler
 *    (Vorschlag F-017 a).
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  - ast: liest PronomenInfo-Einträge, die der Parser gesammelt hat
 *    (übersprungene Pronomen, F-016).
 *  - Namensaufloesung/Typpruefung: vollenden die Auflösung.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle und Fehlerbedingungen
 * ----------------------------------------------------------------------------
 *  - Pronomen-Subjekt ohne vorherigen Satz → Fehler „Pronomen ohne Bezug“.
 *  - Pronomen in Blöcken: Bezug innerhalb des Blocks; erstes Pronomen-
 *    Subjekt im Block bezieht sich auf das Subjekt der umgebenden
 *    Bedingung.
 *  - Pronomen im Funktionskörper beziehen sich auf den Funktionsnamen
 *    (Subjekt, F-049).
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-015 (Feld vs. Wertnomen), F-016 (welche Pronomen der Parser liefert),
 *  F-017 (Bezugsregeln, Zeiger-Fallback), F-031 (Pronomen als Subjekt in
 *  Wenn-Einzelaktion), F-061 („dies“).
 */

#endif // PRONOMENAUFLOESUNG_HPP

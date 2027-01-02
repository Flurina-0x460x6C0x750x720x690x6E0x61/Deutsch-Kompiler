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
 *  Erster Semantik-Pass. Bestimmt für jedes Pronomen, jedes „dies“, jedes
 *  Pronomen-Subjekt und jedes Plural-Subjekt „die zwei“/„beide“, worauf es
 *  sich bezieht, und wandelt Pronomen-Attributzugriffe („ihr Tank“, „sein
 *  Alter“) in vorläufige FeldZugriff-Knoten um (REQ-LEX-02, REQ-LEX-09).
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
 *      * PronomenRef → Bezugsbezeichner (als Name; das Symbol setzt erst
 *        die Namensaufloesung)
 *      * DiesRef → Ausdruck, den die Anweisung ausgibt
 *      * PluralSubjekt → Liste der gemeinten Variablen (derzeit zwei,
 *        erweiterbar)
 *      * Markierung „Feld oder Wertnomen“ an Ausdrücken der Form Pronomen +
 *        Wort; wird in der Typpruefung entschieden, sobald die Struktur des
 *        Subjekts bekannt ist.
 *
 * ----------------------------------------------------------------------------
 *  Regeln
 * ----------------------------------------------------------------------------
 *  - Ein Pronomen bezieht sich auf das Subjekt des Satzes; „sich“ (Bsp. 27
 *    „nimmt aus sich“) ebenso (REQ-LEX-02).
 *  - Ein Pronomen als Subjekt in der Aktion einer Wenn-Anweisung bezieht
 *    sich auf das Subjekt der Bedingung (Bsp. 6: „Wenn Flurina größer als
 *    25 ist, gibt er ihren Wert aus“).
 *  - „dies“ in der nachgestellten Bedingung ist das, was die Anweisung
 *    ausgibt, nicht das Subjekt: in „Flurina sagt sein Alter, wenn dies
 *    kleiner als 0 ist.“ das Alter (REQ-SEM-04).
 *  - Das Genus wird nicht geprüft und nicht gemeldet (REQ-LEX-02).
 *  - Pronomen + Wort (REQ-LEX-02, REQ-SYN-10): gleichnamiges Feld, falls
 *    das Subjekt eine Struktur mit diesem Feld ist; sonst die gesamte
 *    Variable, wenn das Wort dazu passt (Wertnomen); sonst
 *    FEHLER_UNBEKANNTER_BEZEICHNER.
 *  - „die zwei“/„beide“ (REQ-LEX-09): die Variablen der Bedingung desselben
 *    Satzes. Enthält der Satz keine zwei verschiedenen, wird Satz für Satz
 *    zurückgegangen, höchstens bis zum Anfang des Blocks, außerhalb eines
 *    Blocks bis zum Dateianfang. Nicht gefunden →
 *    FEHLER_PLURAL_SUBJEKT_KEINE_ZWEI_VARIABLEN, unabhängig vom Typ der
 *    gefundenen Variable.
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  - ast: liest PronomenInfo-Einträge, die der Parser gesammelt hat
 *    (übersprungene Pronomen, REQ-LEX-02).
 *  - Namensaufloesung/Typpruefung: vollenden die Auflösung.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle und Fehlerbedingungen
 * ----------------------------------------------------------------------------
 *  - Ein Pronomen-Subjekt außerhalb der Aktion einer Wenn-Anweisung („Er
 *    sagt 5.“ als eigener Satz) sieht die EBNF nicht vor (subject); der
 *    Parser meldet einen Syntaxfehler.
 *  - Im Funktionskörper gilt dieselbe Regel: Bezug ist das Subjekt des
 *    Satzes, z. B. der Funktionsname oder ein Parameter.
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-015 Feld geht vor Wertnomen (REQ-SYN-10).
 *  F-016 Pronomen kommen als Token und werden übersprungen, wo die
 *        Grammatik sie nicht vorschreibt (REQ-LEX-02).
 *  F-017 Bezug auf das Subjekt, kein Zeiger; Tippfehler im Feldnamen ist ein
 *        Fehler (REQ-LEX-02).
 *  F-028 Plural-Subjekte (REQ-LEX-09).
 *  F-031 Pronomen als Subjekt nach einer Bedingung (REQ-LEX-02).
 *  F-049 das Subjekt im Funktionskörper muss nicht der Funktionsname sein
 *        (SF-139).
 *  F-061 „dies“ ist das Ausgegebene (REQ-SEM-04).
 */

#endif // PRONOMENAUFLOESUNG_HPP

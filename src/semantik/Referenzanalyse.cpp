/**
 * ============================================================================
 *  Datei:        src/semantik/Referenzanalyse.cpp   (INTERN)
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Implementierung der Kopier-/Referenzkennzeichnung (siehe Header).
 *
 * ----------------------------------------------------------------------------
 *  Algorithmus
 * ----------------------------------------------------------------------------
 *  1. Besucher über alle Anweisungen (Module und Funktionen).
 *  2. Für jede „Wertübergabe“ (Zuweisung, Listenoperation, Argument,
 *     Rückgabe) mit zusammengesetztem Typ sowie für Referenz-Parameter:
 *       - Verb/Anweisungsart → Weitergabeart nach der Regeltabelle im
 *         Header.
 *       - REFERENZ: Zielsymbol als Referenz auf das Quellsymbol markieren.
 *         Änderungen über einen der beiden Namen wirken auf dieselbe
 *         Instanz.
 *  3. Scope-Ende (REQ-SYN-03):
 *       - Für jeden Funktions- und Block-Scope die lokalen Symbole
 *         bestimmen, auf die eine Referenz aus einem äußeren Scope zeigen
 *         kann.
 *       - An jedem Ausgang des Scopes (Ende, Rückgabe, „Die Funktion endet
 *         hier.“, continue, break) vermerken, dass diese Referenzen vorher
 *         eine tiefe Kopie erhalten.
 *       - Steht beim Kompilieren nicht fest, ob die Referenz an diesem
 *         Ausgang auf das lokale Objekt zeigt, entscheidet das erzeugte
 *         Programm.
 *       - Mehrere äußere Referenzen auf dasselbe lokale Objekt: Ob sie
 *         danach eine gemeinsame oder je eine eigene Kopie haben, legt die
 *         Spezifikation nicht fest.
 *  4. Top-Level-Symbole leben bis zum Programmende.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - Ketten (A zeigt B, B zeigt C) → alle auf die ursprüngliche Instanz
 *    zurückführen.
 *  - „… schenkt … ihre Liste“ mit einer Quelle, die keine Liste ist: Der
 *    Wert wird angehängt (Typpruefung), danach erhält die Quelle den
 *    Standardwert ihres Typs (REQ-SYN-13).
 *  - Pronomen und Wertnomen erzeugen nie eine Referenz; „ihr Tank“ ist das
 *    Feld oder der Wert der Variable (REQ-LEX-02).
 *  - Zyklen sind derzeit nicht möglich (keine verschachtelten Strukturen,
 *    REQ-SYN-11); der Garbage Collector käme auch mit Zyklen zurecht.
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-017, F-053 keine Zeiger, keine verschachtelten Strukturen (REQ-LEX-02,
 *        REQ-SYN-11).
 *  F-047, F-057, F-058, F-059 – siehe Header.
 */

#include "Referenzanalyse.hpp"

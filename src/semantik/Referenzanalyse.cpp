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
 *  1. Besucher über alle Anweisungen (Module und Funktionsinstanzen).
 *  2. Für jede „Wertübergabe“ (Zuweisung, Listenoperation, Argument,
 *     Rückgabe) mit zusammengesetztem Typ:
 *       - Verb/Anweisungsart → Weitergabeart nach der Regeltabelle im
 *         Header.
 *       - REFERENZ: Zielsymbol als Alias des Quellsymbols markieren.
 *         Folgezuweisungen an das Alias-Symbol (z. B. „Emma ist ...“)
 *         lösen den Alias (Vorschlag) – Diagnose-Hinweis, da das für
 *         Nutzer überraschend sein kann.
 *  3. Lebensdauer (für Codegen, RAII-artig mit Referenzzählung):
 *       - Für jeden Funktions-Scope die Liste der lokalen Symbole mit
 *         zusammengesetztem Typ bestimmen; der Codegen verringert deren
 *         Referenzzähler an jedem Ausgang der Funktion.
 *       - Globale Symbole leben bis Programmende (Freigabe optional am
 *         Ende von main, für Speicherprüfwerkzeuge wie Valgrind sinnvoll).
 *  4. Escape-Prüfung (nur falls F-058 echte Kopien verlangt):
 *       - Referenz auf lokales Objekt fließt in Rückgabewert oder globale
 *         Variable → an dieser Stelle KOPIE_TIEF statt REFERENZ setzen und
 *         Hinweis ausgeben.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - Alias-Ketten (A zeigt B, B zeigt C) → alle auf die ursprüngliche
 *    Instanz zurückführen.
 *  - Referenz auf Strukturfeld (Pronomen-Zeiger-Fallback, F-017) – nur
 *    relevant, falls der Fallback eingeführt wird.
 *  - Zyklen sind mangels verschachtelter Container nicht möglich
 *    (F-053, F-057); sollte sich das ändern, reicht Referenzzählung nicht
 *    mehr (F-059).
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-017, F-047, F-053, F-057, F-058, F-059.
 */

#include "Referenzanalyse.hpp"

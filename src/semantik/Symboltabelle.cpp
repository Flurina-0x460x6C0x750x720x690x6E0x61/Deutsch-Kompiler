/**
 * ============================================================================
 *  Datei:        src/semantik/Symboltabelle.cpp
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Implementierung der Symboltabelle aus Symboltabelle.hpp.
 *
 * ----------------------------------------------------------------------------
 *  Datenstrukturen
 * ----------------------------------------------------------------------------
 *  - Symbole in einem std::vector (Index = SymbolId); dadurch stabile Ids
 *    und deterministische Iteration in Deklarationsreihenfolge.
 *  - Scopes ebenfalls in einem Vektor; jeder Scope hält drei Hashtabellen
 *    (eine pro Namensraum) von Name → SymbolId bzw. → Index der
 *    Überladungsmenge. Für deterministische Diagnosen niemals über
 *    Hashtabellen iterieren, sondern über die Symbolliste.
 *  - Aktueller Scope als Stapel von Scope-Indizes.
 *
 * ----------------------------------------------------------------------------
 *  Algorithmen
 * ----------------------------------------------------------------------------
 *  suche(Name, Namensraum):
 *   Vom aktuellen Scope über die Eltern bis zum Modul-Scope; danach in den
 *   importierten Modul-Scopes (Reihenfolge = Importreihenfolge). Findet
 *   sich ein Name in mehreren importierten Modulen → Mehrdeutigkeit an den
 *   Aufrufer melden (F-005).
 *
 *  deklariere:
 *   Prüft nur den aktuellen Scope im angegebenen Namensraum. Bei
 *   FUNKTIONEN wird statt eines Konflikts das Symbol der
 *   Überladungsmenge hinzugefügt; ein Konflikt entsteht nur bei gleicher
 *   Signatur (Arität, F-050).
 *
 *  importiere:
 *   Gemäß Vorschlag F-005 (a): Funktionen und Strukturtypen des
 *   importierten Moduls werden sichtbar, nicht transitiv; Variablen nicht.
 *   Umsetzung als Verweisliste im Modul-Scope (keine Kopie der Symbole),
 *   damit Symbol-Ids eindeutig bleiben.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - Funktion-Scope einer Funktion mit Parametern Zahl1/Zahl2 (REQ-SYN-07)
 *    – gleiche Namen in verschiedenen Funktionen sind unabhängig.
 *  - Parametername gleich globaler Variable (Bsp. 24: Parameter „Emma“,
 *    Variable „Emma“ im Hauptprogramm, anderes Modul) – kein Konflikt.
 *  - Implizites Ergebnis (F-052) wird pro Funktions-Scope höchstens einmal
 *    angelegt.
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-005, F-047, F-049, F-050, F-052.
 */

#include "deutsch/semantik/Symboltabelle.hpp"

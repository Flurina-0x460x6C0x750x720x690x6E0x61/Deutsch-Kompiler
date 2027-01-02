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
 *   Vom aktuellen Scope über die Eltern bis zum Modul-Scope der eigenen
 *   Datei. Aus einer Funktion heraus zählen im Modul-Scope nur
 *   Top-Level-Variablen, die vor der Funktion definiert wurden
 *   (REQ-SYN-08). Andere Module werden nie durchsucht.
 *
 *  sucheQualifiziert(Bibliothekname, Name):
 *   Nur wenn die Datei die Bibliothek selbst einbindet; sucht Funktionen,
 *   Strukturtypen und Top-Level-Variablen, die vor dem Marker definiert
 *   sind (REQ-MOD-05, REQ-MOD-06). Ein Name mit zwei Bibliotheknamen
 *   (A.B.<Name>) ist immer ein Fehler (FEHLER_AUFRUF_UEBER_ZYKLUS,
 *   REQ-MOD-10).
 *
 *  deklariere:
 *   Prüft den aktuellen Scope im angegebenen Namensraum. Bei FUNKTIONEN
 *   wird das Symbol der Überladungsmenge hinzugefügt; ein Konflikt entsteht
 *   nur bei gleicher Arität (REQ-SYN-01). Den Konflikt mit einer
 *   Top-Level-Variable oder zwischen Funktion und Variable meldet die
 *   Namensaufloesung, da sie alle Top-Level-Namen der Datei kennt.
 *
 *  Einbindungen:
 *   Verweisliste im Modul-Scope (Bibliothekname → Modul-Scope), keine Kopie
 *   der Symbole. Damit bleiben Symbol-Ids eindeutig, und die Definitionen
 *   einer mehrfach eingebundenen Bibliothek gibt es nur einmal
 *   (REQ-MOD-04). Einbindungen sind nicht transitiv und dürfen Zyklen
 *   bilden (REQ-MOD-05, REQ-MOD-10).
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - Gleiche Parameternamen in verschiedenen Funktionen (z. B. die
 *    automatisch vergebenen „A“, „B“, REQ-SYN-07) sind unabhängig.
 *  - Ein Parameter mit dem Namen einer Top-Level-Variable DERSELBEN Datei
 *    ist ein Fehler (REQ-SYN-08). Bsp. 24: Parameter „Emma“ in der
 *    Bibliothek und Variable „Emma“ im Hauptprogramm kollidieren nicht.
 *  - Die Bedingung einer do-while-Schleife wird noch im Scope des
 *    Schleifenkörpers aufgelöst, die einer while-Schleife davor
 *    (REQ-SYN-08).
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-005 qualifizierter Zugriff, nicht transitiv (REQ-MOD-05).
 *  F-047 Scope-Modell (REQ-SYN-08).
 *  F-049, F-050 Namen und Überladung (REQ-SYN-01).
 *  F-052 Ergebnisse der letzten Rechnung sind keine Symbole (REQ-SYN-14).
 */

#include "deutsch/semantik/Symboltabelle.hpp"

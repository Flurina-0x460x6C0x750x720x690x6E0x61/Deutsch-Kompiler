#ifndef SYMBOLTABELLE_HPP
#define SYMBOLTABELLE_HPP
/**
 * ============================================================================
 *  Datei:        include/deutsch/semantik/Symboltabelle.hpp
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Verwaltung aller benannten Entitäten (Variablen, Parameter, Funktionen,
 *  Strukturtypen, Arrays) mit ihren Gültigkeitsbereichen (REQ-SYN-08).
 *
 *  Rolle in der Pipeline: Wird von der Namensaufloesung aufgebaut, von
 *  allen späteren Pässen gelesen und vom Codegen für Speicherorte und
 *  Symbolnamen genutzt.
 *
 * ----------------------------------------------------------------------------
 *  Geplante Typen und Schnittstellen
 * ----------------------------------------------------------------------------
 *  - SymbolId: stabiler Ganzzahl-Index (für AST-Annotationen, AstAusgabe,
 *    deterministische Ausgabe).
 *  - SymbolArt: VARIABLE (auch Listen, Arrays und Strukturvariablen),
 *    PARAMETER, FUNKTION_UEBERLADUNG, STRUKTURTYP.
 *  - Symbol: Name, Art, Typ, Quellbereich der Deklaration, besitzendes
 *    Modul, Gültigkeitsbereich, laufende Nummer der Definition (für
 *    „davor definiert“ und die Reihenfolge bei „diese … Texte“,
 *    REQ-SYN-14), Flags: istTopLevel, istExportiert (nicht hinter dem
 *    Marker, REQ-MOD-06), istReferenz (Verweis auf ein anderes Symbol oder
 *    Referenz-Parameter, REQ-SYN-03), nurDeklariert (noch ohne Wert,
 *    REQ-SYN-01), wurdeGelesen, wurdeVeraendert (Warnung zur nie
 *    veränderten Schleifenvariable, REQ-SEM-02).
 *  - Ueberladungsmenge: alle Funktionssymbole eines Namens in einem Modul,
 *    unterschieden nur nach Arität (REQ-SYN-01). Überladungsmengen
 *    verschiedener Module werden nicht zusammengeführt, da Funktionen
 *    anderer Bibliotheken qualifiziert angesprochen werden (REQ-MOD-05).
 *  - Gueltigkeitsbereich (Scope): Art {MODUL, FUNKTION, BLOCK},
 *    Eltern-Scope, Tabelle Name → SymbolId je Namensraum. Schleifen und
 *    Verzweigungen bilden eigene Scopes: Eine dort definierte Variable
 *    gilt nur dort (REQ-SYN-08).
 *  - Namensraum (Aufzählung): WERTE (Variablen/Parameter), FUNKTIONEN,
 *    TYPEN (Strukturtypen). Die Trennung dient nur der Verwaltung: Ein Name
 *    darf in einer Datei nicht zugleich Funktion und Variable sein
 *    (REQ-SYN-01).
 *  - Symboltabelle: besitzt alle Symbole und Scopes des Gesamtprogramms
 *    (REQ-MOD-09). Operationen (Prosa):
 *      * Scope betreten/verlassen
 *      * deklariere(Name, Namensraum, Symbol) → Erfolg oder vorhandenes
 *        Symbol
 *      * suche(Name, Namensraum) – vom aktuellen Scope nach außen bis zum
 *        Modul-Scope der eigenen Datei
 *      * sucheLokal(Name, Namensraum) – nur aktueller Scope
 *      * sucheQualifiziert(Bibliothekname, Name) – nur in Bibliotheken, die
 *        die Datei selbst einbindet (REQ-MOD-05)
 *      * sichtbareWerte(Funktion, Stelle) – Parameter, bis dahin
 *        definierte Variablen und sichtbare Top-Level-Variablen, in dieser
 *        Reihenfolge (WerteRef, REQ-SYN-14)
 *      * alleSymbole (deterministisch in Deklarationsreihenfolge)
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  - semantik/Namensaufloesung: einziger Schreiber (Deklarationen).
 *  - semantik/Typpruefung: aktualisiert Typen (UNBEKANNT → inferiert).
 *  - semantik/Referenzanalyse: liest und setzt Referenz-Beziehungen.
 *  - codegen: vergibt pro Symbol Speicherort (globale Variable, lokaler Slot)
 *    und gemangelten Namen (codegen/Namensmangling).
 *
 * ----------------------------------------------------------------------------
 *  Randfälle und Fehlerbedingungen
 * ----------------------------------------------------------------------------
 *  - Keine Verdeckung (REQ-SYN-08): Eine Zuweisung im inneren Block an
 *    einen außen sichtbaren Namen ändert die äußere Variable. Ein Parameter
 *    oder eine im Block definierte Variable mit dem Namen einer
 *    Top-Level-Variable ist ein Fehler, auch wenn diese erst später
 *    definiert wird (FEHLER_TOP_LEVEL_VARIABLE_ERNEUT_DEFINIERT).
 *  - Eine Funktion sieht nur Top-Level-Variablen, die vor ihr definiert
 *    wurden (REQ-SYN-08).
 *  - Eine exportierte Top-Level-Variable gibt es im Programm genau einmal;
 *    alle einbindenden Dateien arbeiten mit derselben Variable
 *    (REQ-SYN-08).
 *  - Namen sind case-sensitiv und werden bytegenau verglichen, ohne
 *    Unicode-Normalisierung (REQ-LEX-01).
 *  - „<Name>“ und „<Name>s“ dürfen nicht beide Variablen sein (Genitiv,
 *    REQ-LEX-09); die Prüfung macht die Namensaufloesung.
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-005 qualifizierter Zugriff, keine Übernahme in den globalen Namensraum
 *        (REQ-MOD-05 bis REQ-MOD-07).
 *  F-013 Schreibweise der Bezeichner (REQ-LEX-01).
 *  F-047 Scopes je Funktion, Schleife und Verzweigung, keine Verdeckung
 *        (REQ-SYN-08).
 *  F-049 kein Name ist zugleich Funktion und Variable (REQ-SYN-01).
 *  F-050 Überladung nur über die Arität (REQ-SYN-01).
 *  F-052 Ergebnis der letzten Rechnung (REQ-SYN-14); kein eigenes Symbol.
 *  F-056 der Arrayname ist bei jedem Zugriff Pflicht (REQ-SYN-12).
 */

#endif // SYMBOLTABELLE_HPP

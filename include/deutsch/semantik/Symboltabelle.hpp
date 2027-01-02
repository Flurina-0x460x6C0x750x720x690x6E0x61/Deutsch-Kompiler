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
 *  Verwaltung aller benannten Entitäten (Variablen, Funktionen,
 *  Strukturtypen, Arrays) mit ihren Gültigkeitsbereichen und getrennten
 *  Namensräumen (REQ-SYN-01: „Funktionsnamen besitzen einen eigenen
 *  Namensraum“).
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
 *  - SymbolArt: VARIABLE, PARAMETER, IMPLIZITES_ERGEBNIS (F-052),
 *    FUNKTION_UEBERLADUNG, STRUKTURTYP, ARRAY (Arrays sind Variablen mit
 *    Typ FELD2D; eigene Art nur, falls F-056 das „zuletzt definierte
 *    Array“ benötigt).
 *  - Symbol: Name, Art, Typ, Quellbereich der Deklaration, besitzendes
 *    Modul, Gültigkeitsbereich, Flags (istGlobal, istReferenz/Alias auf
 *    anderes Symbol (REQ-SYN-03), wurdeGelesen, wurdeVeraendert – für
 *    Warnungen wie „Schleifenvariable nie verändert“, F-060).
 *  - Ueberladungsmenge: alle Funktionssymbole eines Namens (pro Modul bzw.
 *    nach Import zusammengeführt), unterschieden nach Arität (und ggf.
 *    Parametertypen, F-050).
 *  - Gueltigkeitsbereich (Scope): Art {MODUL, FUNKTION} (Vorschlag F-047 a:
 *    Blöcke bilden keinen Scope; Erweiterung um BLOCK vorbereitet),
 *    Eltern-Scope, Tabelle Name → SymbolId je Namensraum.
 *  - Namensraum (Aufzählung): WERTE (Variablen/Parameter/Arrays),
 *    FUNKTIONEN, TYPEN (Strukturtypen).
 *  - Symboltabelle: besitzt alle Symbole und Scopes eines Programms
 *    (über alle Module, F-007 Gesamtprogramm). Operationen (Prosa):
 *      * Scope betreten/verlassen
 *      * deklariere(Name, Namensraum, Symbol) → Erfolg oder vorhandenes
 *        Symbol (für Fehlermeldung „bereits deklariert in Zeile N“)
 *      * suche(Name, Namensraum) – vom aktuellen Scope nach außen
 *      * sucheLokal(Name, Namensraum) – nur aktueller Scope
 *      * importiere(Modul-Scope A in Modul-Scope B) gemäß F-005
 *      * alleSymbole (deterministisch in Deklarationsreihenfolge)
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  - semantik/Namensaufloesung: einziger Schreiber (Deklarationen).
 *  - semantik/Typpruefung: aktualisiert Typen (UNBEKANNT → inferiert).
 *  - semantik/Referenzanalyse: liest Alias-Beziehungen.
 *  - codegen: vergibt pro Symbol Speicherort (globale Variable, lokaler Slot)
 *    und gemangelten Namen (codegen/Namensmangling).
 *
 * ----------------------------------------------------------------------------
 *  Randfälle und Fehlerbedingungen
 * ----------------------------------------------------------------------------
 *  - Gleicher Name als Funktion und Variable: laut REQ-SYN-01 eigene
 *    Namensräume, aber „dürfen nicht als Variablen überschrieben werden“ –
 *    die Tabelle unterstützt beides; die Regel (Fehler oder erlaubt)
 *    setzt die Namensaufloesung um (F-049).
 *  - Verdeckung globaler Variablen durch lokale (F-047): Tabelle erlaubt
 *    es, Namensaufloesung warnt.
 *  - Namen sind case-sensitiv und werden bytegenau verglichen (F-013).
 *  - Kollisionen beim Import (F-005): Rückgabe beider Symbole, damit die
 *    Meldung beide Orte nennen kann.
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-005 Import-/Sichtbarkeitsregeln; F-047 Scope-Modell; F-049
 *  Funktions-/Variablennamensraum; F-050 Überladungskriterien;
 *  F-056 Array-Bezug.
 */

#endif // SYMBOLTABELLE_HPP

/**
 * ============================================================================
 *  Datei:        src/semantik/Namensaufloesung.cpp   (INTERN)
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Implementierung der zweiphasigen Namensauflösung (siehe Header).
 *
 * ----------------------------------------------------------------------------
 *  Phase A – Deklarationen sammeln
 * ----------------------------------------------------------------------------
 *  Für jedes Modul in topologischer Reihenfolge, nur oberste Ebene:
 *   - StrukturDefinition → Strukturtyp im Namensraum TYPEN; Felder mit Typ
 *     UNBEKANNT (F-040). Doppelte Feldnamen → Fehler. Doppelte
 *     Typdefinition → Fehler mit Verweis auf erste Definition.
 *   - FunktionsDefinition → Funktionssymbol in der Überladungsmenge des
 *     Namens; Arität aus der ParameterDeklaration; Parameternamen
 *     (explizit oder Zahl1..ZahlN, REQ-SYN-07). Gleiche Arität doppelt →
 *     Fehler (F-050).
 *   - ModulImport → Import-Verweis des importierten Modul-Scopes (das
 *     Modul ist dank topologischer Reihenfolge bereits bearbeitet).
 *
 * ----------------------------------------------------------------------------
 *  Phase B – Verwendungen auflösen
 * ----------------------------------------------------------------------------
 *  Besucher in Quelltextreihenfolge (wichtig, damit „Verwendung vor
 *  Deklaration“ erkannt wird, F-047):
 *   - Bei deklarierenden Anweisungen: zuerst die Wert-Ausdrücke auflösen
 *     (rechte Seite), DANN das Ziel deklarieren. Dadurch ist
 *     „Paul heißt Paul.“ (Bsp. 3) bei unbekanntem Paul ein Fehler bzw. nach
 *     F-036 a ein String „Paul“ – das Python-Äquivalent („Flurina“) ist
 *     nicht ableitbar (F-029).
 *   - Funktionskörper: neuen FUNKTION-Scope betreten; Parameter
 *     deklarieren; implizite Ergebnisvariable bei erster FunktionsRechnung
 *     anlegen (F-052); Subjekt im Körper muss Funktionsname sein, sonst
 *     Fehler/Warnung gemäß F-049; ParameterRef („diese zwei Zahlen“) auf
 *     die Parameter expandieren (Arität ≠ 2 bei „diese zwei Zahlen“ →
 *     Fehler, F-051).
 *   - Zuweisung im Funktionskörper an einen Namen, der global existiert:
 *     Vorschlag F-047 a → lokale Variable + Warnung „verdeckt globale
 *     Variable“.
 *   - Blöcke: kein eigener Scope (F-047 a); Deklarationen im Block gelten
 *     danach weiter. Warnung, falls eine Variable NUR in einem bedingten
 *     Block deklariert und danach gelesen wird („möglicherweise nicht
 *     initialisiert“).
 *   - Frage/Antwort: Frager/Gefragter müssen existieren.
 *   - DateiLesen/DateiSchreiben: Dateiname ist kein Symbol (F-024).
 *
 * ----------------------------------------------------------------------------
 *  Randfälle und Fehlerbedingungen
 * ----------------------------------------------------------------------------
 *  - Bezeichner in FehlerAnweisungen: als „bekannt mit Typ FEHLER“
 *    vormerken, um Folgefehler zu unterdrücken.
 *  - Reservierte Wörter als Variablennamen (F-014/F-015) – Warnung.
 *  - Ähnliche Namen für Vorschläge: Editierdistanz ≤ 2 über alle sichtbaren
 *    Symbole des Namensraums.
 *  - Name ist Strukturtyp und wird als Wert verwendet → Fehler „<X> ist ein
 *    Strukturtyp, keine Variable“.
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-005, F-029 (Bsp. 3), F-036, F-047, F-048, F-049, F-050, F-051, F-052,
 *  F-056.
 */

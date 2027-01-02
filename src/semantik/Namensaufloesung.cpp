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
 *     explizit oder automatisch für die unbenannten, der Reihe nach:
 *     „A“…„Z“, „Ä“, „Ö“, „Ü“, „ẞ“, dann „Aa“, „Ab“ … „Aß“, „Ba“ …, bei
 *     jeder Länge mit Umlauten und „ß“ nach „z“ („Aaa“ … „Aaz“, „Aaä“ …),
 *     unbegrenzt; „Ss“ und alle Namen, die mit „Ss“ beginnen, sowie Namen,
 *     die einem reservierten Wort, Schlüsselwort oder Pronomen gleichen
 *     („Es“, „Im“ …), werden übersprungen (REQ-SYN-07, FF-078, FF-095,
 *     FF-108, FF-119). Gleiche Arität doppelt → Fehler (F-050).
 *   - ModulImport → Import-Verweis des importierten Modul-Scopes (das
 *     Modul ist dank topologischer Reihenfolge bereits bearbeitet).
 *
 * ----------------------------------------------------------------------------
 *  Phase B – Verwendungen auflösen
 * ----------------------------------------------------------------------------
 *  Besucher in Quelltextreihenfolge (wichtig, damit „Verwendung vor
 *  Deklaration“ erkannt wird, F-047):
 *   - Deklaration ohne Wert („Anna ist ein Text.“, „… eine Zahl.“,
 *     „… eine Gleitkommazahl.“) deklariert mit Standardwert ("", 0, 0,0);
 *     Lesen vor der ersten Zuweisung → Warnung „Die Variable <Name> hat
 *     hier noch keinen Wert.“ (FF-140).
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
 *     Gleicht ein fest angegebener Dateiname „<Modul>.<Funktion>“ oder
 *     „<Modul>.<Struktur>“ eines eingebundenen Moduls → Fehler „Der
 *     Dateiname <D> ist gleich wie die Funktion/Struktur <N> des Moduls
 *     <M>.“ (REQ-MOD-05, FF-092); gilt auch für Pfade in Anführungszeichen
 *     (FF-106). Absolute Pfade kollidieren nie, relative nur, wenn nur der
 *     Dateiname dasteht; die Meldung nennt den Pfad wie im Quelltext
 *     (FF-117); mit ausdrücklichem „./“ keine Kollision (FF-128).
 *   - „X und Y sind …“: Sind alle Elemente vor „sind“ bekannte Variablen,
 *     Zuweisung mit Plural-Subjekt, sonst Listenbildung (FF-099).
 *   - Top-Level-Variablen einer Bibliothek (REQ-SYN-08, FF-088, FF-100):
 *     Für jede Bibliotheksfunktion ermitteln, ob sie – direkt oder über
 *     andere Funktionen (auch anderer Bibliotheken) – eine Top-Level-
 *     Variable ihrer Bibliothek verwendet (Aufrufgraph, transitive
 *     Hülle). Verwendung im Hauptprogramm → Fehler, nur Einbindung bzw.
 *     Aufruf aus einer im Hauptprogramm unbenutzten Funktion einer
 *     anderen Bibliothek → Warnung (Texte: REQ-SYN-08). Gilt für jede
 *     Verwendung, auch nur schreibend (FF-122).
 *   - Parameter, die vor dem Lesen ihres übergebenen Werts geschrieben
 *     werden (auch ohne späteres Lesen) → Warnung „Die Variable
 *     <Parametername>, die der Funktion <Funktionsname> übergeben wird,
 *     wird geschrieben, bevor der übergebene Wert verwendet wird.“ an der
 *     Schreibstelle; in jeder Funktion, auch im Hauptprogramm (REQ-SYN-08,
 *     FF-111, FF-122).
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

#include "Namensaufloesung.hpp"

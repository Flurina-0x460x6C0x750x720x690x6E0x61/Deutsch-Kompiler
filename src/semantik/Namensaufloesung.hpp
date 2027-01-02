#ifndef NAMENSAUFLOESUNG_HPP
#define NAMENSAUFLOESUNG_HPP
/**
 * ============================================================================
 *  Datei:        src/semantik/Namensaufloesung.hpp   (INTERN)
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Baut die Symboltabelle auf und verbindet jede Verwendung eines Namens
 *  mit ihrem Symbol. Entscheidet über implizite Deklarationen (F-048),
 *  über die Deutung unquotierter Wörter (F-036), ergänzt das Zielarray bei
 *  array_write (F-056) und ordnet Funktionsaufrufen ihre
 *  Überladungsmengen zu (F-050, F-051).
 *
 *  Rolle in der Pipeline: nach Pronomenaufloesung, vor Typpruefung.
 *
 * ----------------------------------------------------------------------------
 *  Geplante Schnittstelle
 * ----------------------------------------------------------------------------
 *  - „sammleDeklarationen“ (Phase A): über alle Module; legt
 *    Funktionssymbole (mit Arität) und Strukturtypen an; verknüpft
 *    Importe zwischen Modul-Scopes (F-005).
 *  - „loeseNamenAuf“ (Phase B): pro Modul; deklariert Variablen,
 *    Parameter, implizite Ergebnisvariablen; setzt Symbol-Annotationen.
 *  - Beide erhalten Symboltabelle, TypKontext (nur zum Anlegen von
 *    Strukturtypen) und DiagnoseSammler.
 *
 * ----------------------------------------------------------------------------
 *  Regeln
 * ----------------------------------------------------------------------------
 *  Deklarierende Anweisungen (Vorschlag F-048 a) – Subjekt bzw. Ziel wird
 *  angelegt, falls unbekannt:
 *    Zuweisung, ListenZuweisung, StrukturInstanz, ArrayDefinition,
 *    Berechnung, ZufallsAnweisung, Eingabe, DateiLesen,
 *    ZufallsAuswahlAnweisung, AufrufAnweisung mit „merkt sich“,
 *    ListeUebergeben (Empfänger; Geber nach F-057 ebenfalls?),
 *    ListeZeigen (Ziel als Referenz), Antwort mit „rechnet es aus“
 *    (nur Zuweisung an existierende Variable).
 *  Lesende Verwendung eines unbekannten Namens → Fehler
 *    „<Name> ist nicht bekannt“ + Vorschlag ähnlicher Namen.
 *
 *  UnquotiertesWort (F-036, Vorschlag a): existiert eine sichtbare Variable
 *  dieses Namens → VariablenRef, sonst ZeichenketteLiteral + Warnung
 *  „wird als Text interpretiert“. Bei Entscheidung (b) immer VariablenRef.
 *
 *  ArraySchreiben ohne Zielarray (F-056): zuletzt (in Quelltextreihenfolge)
 *  definiertes Array im aktuellen Scope; keines vorhanden → Fehler; mehr
 *  als ein Array im Programm → Warnung „Zielarray ist mehrdeutig“.
 *
 *  Funktionen (F-049, F-050, F-051):
 *   - Name als Funktion und Variable im selben Modul → Fehler (Vorschlag).
 *   - Aufruf: Überladungsmenge suchen; Auswahl nach Arität hier, nach
 *     Typen erst in der Typpruefung.
 *   - Aufruf vor Definition erlaubt (Phase A).
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  Symboltabelle (schreibend), ast (Annotation/Ersetzung), diagnose,
 *  Pronomenaufloesung (liefert Bezugsnamen), Typpruefung (übernimmt).
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-005, F-036, F-047, F-048, F-049, F-050, F-051, F-056, F-057.
 */

#endif // NAMENSAUFLOESUNG_HPP

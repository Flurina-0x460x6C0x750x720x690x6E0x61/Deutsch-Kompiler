#ifndef TYPPRUEFUNG_HPP
#define TYPPRUEFUNG_HPP
/**
 * ============================================================================
 *  Datei:        src/semantik/Typpruefung.hpp   (INTERN)
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Statische Typinferenz und Typprüfung (REQ-SYN-01, REQ-SYN-02):
 *   - Bei Erstzuweisung erhält ein Symbol seinen festen Typ.
 *   - Spätere Zuweisungen, Rechnungen, Vergleiche, Listenoperationen,
 *     Ein-/Ausgaben und Aufrufe werden geprüft; zulässige implizite
 *     Konvertierungen werden in den AST eingefügt und ggf. mit Warnung
 *     gemeldet; unzulässige → Fehler.
 *   - Überladungsauflösung und Instanziierung generischer Funktionen.
 *   - Typen von Strukturfeldern aus der Instanziierung.
 *
 *  Rolle in der Pipeline: nach Namensaufloesung, vor Konstantenfaltung.
 *
 * ----------------------------------------------------------------------------
 *  Geplante Schnittstelle
 * ----------------------------------------------------------------------------
 *  - „pruefeTypen“: Programm(e), Symboltabelle, TypKontext,
 *    DiagnoseSammler; setzt Typ-Annotationen an allen Ausdrücken und
 *    Symbolen, fügt Konvertierungsknoten ein, registriert
 *    Funktionsinstanzen im SemantischesModell.
 *
 * ----------------------------------------------------------------------------
 *  Typregeln je Anweisung (Kurzfassung; Details in Typpruefung.cpp)
 * ----------------------------------------------------------------------------
 *  - Zuweisung (heißt/ist/hat den Wert/...): Erstzuweisung → Typ des
 *    Werts (F-037: „heißt“ und „ist“ gleich behandelt). Folgezuweisung →
 *    Konvertierung nach Typ.hpp-Matrix (F-041), Warnung bei Bytesumme
 *    (Text aus REQ-SYN-02 inkl. Zeilennummer).
 *  - Zuweisung an Struktur → Struktur-Fallback (REQ-SYN-02, F-054).
 *  - ListenZuweisung/ListenLiteral → list<gemeinsamer Typ> (REQ-SYN-01).
 *  - StrukturInstanz → Feldtypen festlegen/prüfen (F-040, F-053).
 *  - Berechnung → Ergebnistyp gemäß Rechenart (F-043); Rechnen mit
 *    Texten nach REQ-SYN-14 (FF-137), bei „ist“ Strings per Bytesumme.
 *  - Vergleich → numerisch vs. numerisch; Strings gemäß F-032.
 *  - Schleife → Laufvariable int (F-060).
 *  - ZufallsZahl → int oder double je nach Literalen (F-063).
 *  - Eingabe → Typ aus Wertnomen (F-066).
 *  - Listenoperationen → Elementtyp-Konvertierung beim Hinzufügen (F-057).
 *  - Befoerderung/Verlust → numerisch (F-068).
 *  - Aufrufe → Arität/Typen, Rückgabetyp (F-050, F-052).
 *  - Einheiten (F-045) und Wertnomen (F-046) → vorerst keine Prüfung,
 *    optional Hinweise.
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-037, F-040, F-041, F-042, F-043, F-044, F-045, F-046, F-050, F-052,
 *  F-053, F-054, F-055, F-056, F-057, F-060, F-063, F-066, F-068.
 */

#endif // TYPPRUEFUNG_HPP

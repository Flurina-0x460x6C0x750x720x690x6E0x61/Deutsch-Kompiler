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
 *   - Jedes Symbol erhält beim Kompilieren einen festen Typ, den es nie
 *     wechselt; eine Eingabe hat keinen Einfluss darauf.
 *   - Zuweisungen, Rechnungen, Vergleiche, Listenoperationen, Ein-/Ausgaben
 *     und Aufrufe werden geprüft; implizite Konvertierungen werden in den
 *     AST eingefügt und nach den Regeln der Spezifikation gemeldet;
 *     unzulässige → Fehler.
 *   - Parameter- und Rückgabetypen der Funktionen, Zuordnung der Argumente.
 *   - Typen von Strukturfeldern, Listen- und Array-Elementen.
 *
 *  Rolle in der Pipeline: nach Namensaufloesung; fragt Werte bei der
 *  Konstantenfaltung ab (siehe SemantischeAnalyse.cpp).
 *
 * ----------------------------------------------------------------------------
 *  Geplante Schnittstelle
 * ----------------------------------------------------------------------------
 *  - „pruefeTypen“: Programm(e), Symboltabelle, TypKontext,
 *    DiagnoseSammler; setzt Typ-Annotationen an allen Ausdrücken und
 *    Symbolen und fügt Konvertierungsknoten ein.
 *
 * ----------------------------------------------------------------------------
 *  Typregeln je Anweisung (Kurzfassung; Details in Typpruefung.cpp)
 * ----------------------------------------------------------------------------
 *  - Zuweisung: „ist“ weist eine Zahl zu, „heißt“ einen Text, „hat den
 *    Wert“ den Typ des Werts; „ist der Wert, der …“ den Typ des gelesenen
 *    Werts (REQ-SYN-01).
 *  - Einzelwert an Strukturvariable → FEHLER_EINZELWERT_FUER_STRUKTUR
 *    (REQ-SYN-11).
 *  - ListenZuweisung/ListenLiteral → list<gemeinsamer Typ> (REQ-SYN-01).
 *  - StrukturInstanz → Feldtypen festlegen/prüfen (REQ-SYN-01, REQ-SYN-11).
 *  - Berechnung → Ergebnistyp nach REQ-SYN-14, auch mit Texten.
 *  - Vergleich → Zahlen; Strings nach REQ-SYN-15.
 *  - Schleife → Laufvariable int oder double (REQ-SEM-02).
 *  - ZufallsZahl → int oder double je nach Literalen (REQ-SEM-03).
 *  - Eingabe → Typ aus den folgenden Zuweisungen (REQ-SYN-18).
 *  - Listen und Arrays → Umwandlung in den Elementtyp (REQ-SYN-12,
 *    REQ-SYN-13).
 *  - Befoerderung/Verlust/Erhoehung → auch Strings und einzelne Elemente
 *    (REQ-SYN-16).
 *  - Aufrufe → Zuordnung der Argumente, Rückgabetyp (REQ-SYN-07).
 *  - Wertnomen → Feld oder Umwandlung mit Warnung (REQ-SYN-10).
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-032 Vergleiche (REQ-SYN-15).
 *  F-037, F-041, F-042 Zuweisung und Umwandlung (REQ-SYN-01, REQ-SYN-02).
 *  F-040, F-053, F-054, F-055 Strukturen (REQ-SYN-11).
 *  F-043, F-044, F-052 Rechnungen und Ergebnisse (REQ-SYN-14).
 *  F-045 Einheiten (REQ-SYN-17), F-046 Wertnomen (REQ-SYN-10).
 *  F-050 Parametertypen und Überladung (REQ-SYN-01, REQ-SYN-07).
 *  F-056 Arrays (REQ-SYN-12), F-057 Listen (REQ-SYN-13).
 *  F-060 Schleifen (REQ-SEM-02), F-062 Dialog (REQ-SEM-01), F-063 Zufall
 *        (REQ-SEM-03).
 *  F-064, F-066 Aus- und Eingabe (REQ-SYN-13, REQ-SYN-18).
 *  F-068 Bewegung (REQ-SYN-16).
 */

#endif // TYPPRUEFUNG_HPP

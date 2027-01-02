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
 *  mit ihrem Symbol: implizite Deklarationen (REQ-SYN-09), Gültigkeits-
 *  bereiche (REQ-SYN-08), qualifizierte Namen (REQ-MOD-05), Genitiv
 *  (REQ-LEX-09), Auswahl der Funktion nach Arität (REQ-SYN-01) sowie die
 *  Regeln zu Aufrufen vor der Definition und zur Rekursion (REQ-SYN-07).
 *
 *  Rolle in der Pipeline: nach Pronomenaufloesung, vor Typpruefung.
 *
 * ----------------------------------------------------------------------------
 *  Geplante Schnittstelle
 * ----------------------------------------------------------------------------
 *  - „sammleDeklarationen“ (Phase A): über alle Module; legt
 *    Funktionssymbole (mit Arität), Strukturtypen und die Namen der
 *    Top-Level-Variablen an; verknüpft Einbindungen zwischen Modul-Scopes.
 *  - „loeseNamenAuf“ (Phase B): pro Modul; deklariert Variablen und
 *    Parameter; setzt Symbol-Annotationen.
 *  - Beide erhalten Symboltabelle, TypKontext (nur zum Anlegen von
 *    Strukturtypen) und DiagnoseSammler.
 *
 * ----------------------------------------------------------------------------
 *  Regeln
 * ----------------------------------------------------------------------------
 *  Deklarierende Anweisungen (REQ-SYN-09) – das Subjekt bzw. Ziel wird
 *  angelegt, falls es noch nicht bekannt ist:
 *    Deklaration, Zuweisung, Umbenennung, ListenZuweisung, StrukturInstanz,
 *    ArrayDefinition, ListeAnlegen, Berechnung, ZufallsAnweisung, Eingabe,
 *    DateiLesen, WertSuchen, ListeStelleLesen, ZufallsAuswahlAnweisung,
 *    AufrufAnweisung mit gemerktem Ergebnis, ListeUebergeben (Geber und
 *    Empfänger), ListeWeitergeben (Empfänger), ListeZeigen (Ziel als
 *    Referenz).
 *  Lesender Zugriff auf einen unbekannten Namen → Fehler; in einem
 *  Platzhalter FEHLER_NICHT_EXISTIERENDE_VARIABLE, sonst ist der Text in
 *  der Spezifikation noch nicht festgelegt.
 *
 *  Wörter ohne Anführungszeichen sind immer Bezeichner, nie Text. Auch
 *  der Arrayname steht bei jedem Zugriff da (REQ-SYN-12).
 *
 *  Funktionen (REQ-SYN-01, REQ-SYN-07):
 *   - Name als Funktion und Variable in derselben Datei → Fehler.
 *   - Auswahl nur nach Arität; zwei Funktionen mit gleichem Namen und
 *     gleicher Arität → Fehler.
 *   - Aufruf vor der Definition → Fehler. Wechselseitige Rekursion ist
 *     dadurch ausgeschlossen; direkte Rekursion nur unter der Bedingung aus
 *     REQ-SYN-07 (siehe .cpp).
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  Symboltabelle (schreibend), ast (Annotation/Ersetzung), diagnose,
 *  Pronomenaufloesung (liefert Bezugsnamen), Typpruefung (übernimmt),
 *  module (liefert, welche Datei welche Bibliothek einbindet).
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-005 qualifizierter Zugriff (REQ-MOD-05).
 *  F-036 ohne Anführungszeichen immer Bezeichner (Bsp. 3, 30, 33).
 *  F-047 Gültigkeitsbereiche, keine Verdeckung (REQ-SYN-08).
 *  F-048 implizite Deklaration (REQ-SYN-09).
 *  F-049, F-050 Namen und Überladung (REQ-SYN-01).
 *  F-051 kein Aufruf vor der Definition (REQ-SYN-07).
 *  F-056 Arrayname Pflicht (REQ-SYN-12).
 *  F-057 Geber und Empfänger werden angelegt (REQ-SYN-09, REQ-SYN-13).
 */

#endif // NAMENSAUFLOESUNG_HPP

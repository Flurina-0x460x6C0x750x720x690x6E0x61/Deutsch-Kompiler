#ifndef KONSTANTENFALTUNG_HPP
#define KONSTANTENFALTUNG_HPP
/**
 * ============================================================================
 *  Datei:        src/semantik/Konstantenfaltung.hpp   (INTERN)
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Ermittelt, was „beim Kompilieren deterministisch feststeht“, und nutzt es
 *  für:
 *   - Fehler, die schon der Kompiler meldet statt erst das Programm:
 *     Division durch 0, Überlauf, Index außerhalb, Wert nicht enthalten,
 *     Löschen oder Auswählen aus einer leeren Liste, Text weniger als null
 *     mal, Rückgabe ohne Ergebnis (REQ-SYN-01, REQ-SYN-11 bis REQ-SYN-14,
 *     REQ-SEM-03, REQ-SEM-06),
 *   - den Inhalt von Strings (Zahl-String oder Byte-Summe) und die Werte in
 *     Warnungen für die Typpruefung (REQ-SYN-01, REQ-SYN-02),
 *   - die Faltung ganzzahliger Zufallszahlen mit genau einem gültigen Wert
 *     („zwischen 5 und 7“ → 6, REQ-SEM-03),
 *   - Zweige, die nie ausgeführt werden, Endlosschleifen und die
 *     Erreichbarkeit von Zufallsanweisungen (REQ-SEM-03, REQ-SEM-07).
 *  Allgemeine Optimierung ist NICHT Ziel dieses Passes.
 *
 *  Rolle in der Pipeline: verzahnt mit der Typpruefung (Werte auf Anfrage,
 *  siehe SemantischeAnalyse.cpp), Abschlussprüfungen danach; vor der
 *  DialogAnalyse.
 *
 * ----------------------------------------------------------------------------
 *  Geplante Schnittstelle
 * ----------------------------------------------------------------------------
 *  - KonstWert: variantartiger Wert {256-Bit-Ganzzahl, binary256,
 *    UTF-8-String, Liste/Array/Struktur aus solchen Werten} oder
 *    „unbekannt“.
 *  - „konstanterWertVon(Ausdruck, Zustand)“: Abfrage der Typpruefung an der
 *    aktuellen Anweisung.
 *  - „falteKonstanten“: Programm(e), Symboltabelle, DiagnoseSammler; setzt
 *    den Annotationsslot „konstante“ und meldet die Fehler, die
 *    deterministisch feststehen.
 *  - „istErreichbar(Anweisung)“ und „brauchtWerteArrays“ für den
 *    Modellaufbau.
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  - Typpruefung: liefert Typen und Konvertierungsknoten (die Faltung muss
 *    Konvertierungen exakt wie die Laufzeit auswerten).
 *  - DialogAnalyse: braucht keine Konstantenwerte; für die eingefügte
 *    Rechnung prüft sie mit diesem Pass nur auf eine feststehende Division
 *    durch 0.
 *  - codegen: verwendet gefaltete Konstanten statt Laufzeitaufrufen
 *    (insb. Zufall mit einem einzigen Wert) und lässt Laufzeitprüfungen
 *    dort stehen, wo der Wert unbekannt ist.
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-019 Überlauf ist ein Fehler (REQ-SYN-01).
 *  F-042 Byte-Summe (REQ-SYN-02).
 *  F-043 Division durch 0: Kompiler- oder Laufzeitfehler (REQ-SYN-14).
 *  F-062 die Werte von Frager und Gefragtem müssen beim Kompilieren nicht
 *        bekannt sein; die automatische Ersetzung entfällt (REQ-SEM-01).
 *  F-063 Faltung nur bei Ganzzahlen (REQ-SEM-03).
 */

#endif // KONSTANTENFALTUNG_HPP

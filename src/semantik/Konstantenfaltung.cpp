/**
 * ============================================================================
 *  Datei:        src/semantik/Konstantenfaltung.cpp   (INTERN)
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Implementierung der Konstantenfaltung (siehe Header).
 *
 * ----------------------------------------------------------------------------
 *  Algorithmus: Konstantenpropagation über geradlinigen Code
 * ----------------------------------------------------------------------------
 *  - Zustand: Abbildung Symbol → KonstWert (oder „unbekannt“), gültig an
 *    der aktuellen Anweisung.
 *  - Besuch in Quelltextreihenfolge pro Modul bzw. Funktionsinstanz:
 *      * Zuweisung mit konstantem Wert → Symbol := Wert (nach Anwendung
 *        der Konvertierung).
 *      * Zuweisung mit unbekanntem Wert (Eingabe, Zufall ohne Faltung,
 *        Datei lesen, Funktionsaufruf) → Symbol := unbekannt.
 *      * Berechnung mit konstanten Operanden → Ergebnis falten.
 *      * Schleifen und bedingte Blöcke: Alle Symbole, die im Körper
 *        verändert werden, werden VOR dem Körper (Schleife) bzw. NACH dem
 *        Block (Bedingung) auf „unbekannt“ gesetzt. Einfach und korrekt;
 *        keine Fixpunktiteration nötig.
 *      * Referenzen/Aliasse (ListeZeigen): Listen werden ohnehin nicht
 *        gefaltet.
 *      * Funktionen: Globale Variablen, die in irgendeiner Funktion
 *        verändert werden könnten (F-047), werden nach jedem Aufruf
 *        „unbekannt“.
 *  - Der Zustand an jeder Frage/Antwort-Anweisung wird für die
 *    DialogAnalyse gespeichert (konstanterWertVon).
 *
 * ----------------------------------------------------------------------------
 *  Zufall (REQ-SEM-03, F-063)
 * ----------------------------------------------------------------------------
 *  - int: effektiv [A+1, B−1]. B − A == 2 → ZufallsZahl durch Literal A+1
 *    ersetzen (Annotation „konstante“; Codegen erzeugt keinen Aufruf).
 *    B − A < 2 meldet bereits die Typpruefung.
 *  - double: effektiv [A+0,1; B−0,1]. Faltung nur, falls nach Klärung
 *    von F-063 vorgesehen (Vorschlag: keine Faltung für double).
 *  - Wird der Zufallswert ausgegeben („sagt eine zufällige Zahl“), bleibt
 *    die Ausgabe bestehen.
 *
 * ----------------------------------------------------------------------------
 *  Arithmetik-Details
 * ----------------------------------------------------------------------------
 *  - Ganzzahlarithmetik in 64 Bit mit Überlaufprüfung; Überlauf → Wert
 *    „unbekannt“ (Laufzeitverhalten gilt) plus Warnung, oder Fehler
 *    (F-019).
 *  - double-Arithmetik in IEEE-754, identisch zur Laufzeit (keine
 *    erweiterte Genauigkeit; Rundung zum nächsten Wert, wie SSE2 im
 *    erzeugten Maschinencode).
 *  - Division durch konstante 0 → Fehler E-SEM „Division durch null“
 *    (F-043).
 *  - Bytesumme: Summe der vorzeichenlosen Bytes des UTF-8-Strings
 *    (F-042); Überlauf praktisch ausgeschlossen.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - Variablen in Bibliotheksmodulen, die beim Import initialisiert werden
 *    (F-006), sind im Hauptmodul nicht sichtbar (F-005 a) – kein
 *    modulübergreifender Zustand nötig.
 *  - Funktionsparameter sind immer unbekannt (keine Interprozedurale
 *    Faltung).
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-019, F-042, F-043, F-047, F-063.
 */

#include "Konstantenfaltung.hpp"

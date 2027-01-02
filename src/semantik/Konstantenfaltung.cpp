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
 *  Algorithmus: Konstantenpropagation (geplant)
 * ----------------------------------------------------------------------------
 *  - Zustand: Abbildung Symbol → KonstWert (oder „unbekannt“), gültig an
 *    der aktuellen Anweisung.
 *  - Besuch in Quelltextreihenfolge pro Modul bzw. Funktion:
 *      * Zuweisung mit konstantem Wert → Symbol := Wert (nach Anwendung
 *        der Konvertierung).
 *      * Zuweisung mit unbekanntem Wert (Eingabe, Zufall ohne Faltung,
 *        Datei lesen, Funktionsaufruf) → Symbol := unbekannt.
 *      * Berechnung mit konstanten Operanden → Ergebnis falten.
 *      * Listenoperationen an bekannten Listen → Inhalt und Länge
 *        nachführen (für Bereichsprüfung und Suche).
 *      * Verzweigung mit bekannter Bedingung → nur der ausgeführte Zweig
 *        zählt; sonst werden alle in den Zweigen veränderten Symbole danach
 *        „unbekannt“.
 *      * Schleifen: Alle Symbole, die im Körper oder durch die automatische
 *        Schrittweite verändert werden, sind im Körper „unbekannt“; die
 *        Bedingung vor dem ersten Durchlauf wird mit den Werten davor
 *        geprüft. Einfach und nie falsch; keine Fixpunktberechnung nötig.
 *      * Referenzen (ListeZeigen, Referenz-Parameter): Eine Änderung gilt
 *        für alle Namen derselben Liste (REQ-SYN-03).
 *      * Top-Level-Variablen, die eine aufgerufene Funktion verändern kann
 *        (REQ-SYN-08), werden nach dem Aufruf „unbekannt“.
 *  - Gemeldet wird nur, was sicher eintritt. Was nicht feststeht, prüft das
 *    erzeugte Programm (REQ-SEM-06).
 *
 * ----------------------------------------------------------------------------
 *  Zufall (REQ-SEM-03)
 * ----------------------------------------------------------------------------
 *  - int: effektiv [A+1, B−1]. B − A == 2 → ZufallsZahl durch Literal A+1
 *    ersetzen (Annotation „konstante“; Codegen erzeugt keinen Aufruf).
 *    B − A < 2 meldet bereits die Typpruefung.
 *  - double: effektiv [A + 10^-70, B − 10^-70]; nie gefaltet.
 *  - Wird der Zufallswert ausgegeben („sagt eine zufällige Zahl“), bleibt
 *    die Ausgabe bestehen.
 *  - Ob eine gefaltete Zufallszahl noch als Zufallsanweisung zählt (und das
 *    Programm die Werte-Arrays erhält), legt die Spezifikation nicht fest.
 *
 * ----------------------------------------------------------------------------
 *  Erreichbarkeit (REQ-SEM-03, REQ-SEM-07)
 * ----------------------------------------------------------------------------
 *  - Start beim Hauptprogramm; aufgerufene Funktionen zählen ab einer
 *    erreichbaren Aufrufstelle mit, auch über weitere Funktionen und
 *    Bibliotheken.
 *  - Nicht erreichbar: Zweige mit sicher falscher Bedingung; Körper einer
 *    while-Schleife, deren Bedingung vor dem ersten Durchlauf sicher falsch
 *    ist (der Körper einer do-while-Schleife ist erreichbar); Anweisungen
 *    hinter einer Schleife, die sicher nie verlassen wird; Funktionen ohne
 *    erreichbaren Aufruf. Im Zweifel gilt eine Anweisung als erreichbar.
 *  - Der Text hinter „Das Programm endet hier.“ und „Die Funktion endet
 *    hier.“ ist schon vom Parser verworfen.
 *
 * ----------------------------------------------------------------------------
 *  Arithmetik-Details
 * ----------------------------------------------------------------------------
 *  - Ganzzahlen mit 256 Bit und Vorzeichen, mit Überlaufprüfung →
 *    FEHLER_GANZZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH (REQ-SYN-01).
 *  - Gleitkommazahlen als binary256, identisch zur Laufzeit (dieselbe
 *    Software-Implementierung). Ergebnis ±Unendlich →
 *    FEHLER_KOMMAZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH; Betrag unter dem
 *    kleinsten normalisierten Wert → 0,0.
 *  - Division durch sicher 0 → FEHLER_DIVISION_DURCH_NULL (REQ-SYN-14).
 *  - Byte-Summe: Summe der vorzeichenlosen Bytes des UTF-8-Strings samt
 *    Leerraum; ein String nur aus Leerraum ergibt 0 (REQ-SYN-02).
 *  - Punkt vor Strich, sonst in der geschriebenen Reihenfolge (REQ-SYN-14).
 *
 * ----------------------------------------------------------------------------
 *  Meldungen zu Listen, Arrays und Strukturen
 * ----------------------------------------------------------------------------
 *  - Index: FEHLER_LISTENINDEX_AUSSERHALB, FEHLER_ARRAYINDEX_AUSSERHALB.
 *  - Lesen: FEHLER_WERT_NICHT_IN_LISTE, FEHLER_WERT_NICHT_IM_ARRAY,
 *    FEHLER_WERT_NICHT_IN_STRUKTUR.
 *  - Herausnehmen: FEHLER_WERT_NICHT_IN_LISTE_HERAUSNEHMEN,
 *    FEHLER_LEERE_LISTE_WERT_HERAUSNEHMEN; letztes Element:
 *    FEHLER_LEERE_LISTE_LETZTEN_WERT_HERAUSNEHMEN.
 *  - Auswählen: FEHLER_LEERE_LISTE_WERT_AUSWAEHLEN.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - Top-Level-Variablen von Bibliotheken haben zu Beginn den Standardwert
 *    ihres Typs, nicht den Wert aus dem Quelltext (REQ-SYN-08).
 *  - Funktionsparameter sind „unbekannt“ (geplant: keine Faltung über
 *    Funktionsgrenzen).
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-005, F-006, F-047 Top-Level-Variablen von Bibliotheken (REQ-SYN-08).
 *  F-019, F-042, F-043, F-063 – siehe Header.
 */

#include "Konstantenfaltung.hpp"

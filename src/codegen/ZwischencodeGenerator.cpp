/**
 * @file ZwischencodeGenerator.cpp
 * @brief Komponente: codegen – Implementierung der Abbildung AST → Zwischencode.
 *
 * Verantwortung:
 *   Durchläuft das SemantischesModell und erzeugt für jeden Knoten den
 *   passenden Zwischencode über den ZwischencodeErbauer. Hier ist
 *   festgelegt, WIE jedes Sprachkonstrukt umgesetzt wird. Schnittstelle:
 *   siehe include/deutsch/codegen/ZwischencodeGenerator.hpp.
 */

#include "deutsch/codegen/ZwischencodeGenerator.hpp"
#include "Zwischencode.hpp"
#include "Namensmangling.hpp"
#include "LaufzeitSchnittstelle.hpp"

// ---------------------------------------------------------------------------
// Algorithmen / Ablauf (Gesamtprogramm)
// ---------------------------------------------------------------------------
//
// 1. Laufzeitfunktionen: über LaufzeitSchnittstelle als externe Funktionen
//    eintragen, aber nur die tatsächlich verwendeten (wird beim Durchlauf
//    gesammelt).
// 2. Strukturtypen: Für jede StrukturDefinition einen Aufbau mit
//    Feldversätzen festlegen; Reihenfolge wie in der Definition. Die
//    Feldtypen stammen aus der Semantik (REQ-SYN-11). Dazu entsteht eine
//    Strukturbeschreibung für den Garbage Collector (Größe, Zeigerfelder).
// 3. Globale Variablen: Top-Level-Variablen aller Module, weil Funktionen
//    sie lesen und ändern dürfen (REQ-SYN-08) und Bibliotheken sie
//    exportieren (REQ-MOD-05). Sie beginnen mit dem Standardwert ihres Typs;
//    bei einer Bibliothek bleibt es dabei bis zur ersten ausgeführten
//    Zuweisung, egal in welcher Datei (REQ-SYN-08).
// 4. Funktionen: je FunktionsDefinition genau eine Funktion im
//    Zwischencode, da die Parametertypen feststehen (REQ-SYN-01). Bei
//    Bibliotheken entfällt alles nach dem Marker (REQ-MOD-06), bei allen
//    Dateien der Text hinter „Das Programm endet hier.“ (REQ-SEM-07).
// 5. Programmeinstieg (vom Startcode _start der Laufzeit aufgerufen):
//      - ruft deu_programmstart mit der Programmbeschreibung auf,
//      - führt den Top-Level-Code des Hauptprogramms aus, vor und nach dem
//        Marker (REQ-MOD-08),
//      - ruft deu_programmende auf (Exit-Code 0).
//    Top-Level-Code von Bibliotheken wird nie ausgeführt und deshalb nicht
//    erzeugt; es gibt keine Initialisierung von Modulen.
// 6. Werte-Arrays für Zufallszahlen: siehe unten.
//
// ---------------------------------------------------------------------------
// Abbildung der Typen
// ---------------------------------------------------------------------------
//
//   int      → 32 Byte, Ganzzahl mit 256 Bit und Vorzeichen (REQ-SYN-01)
//   double   → 32 Byte, IEEE 754 binary256 (REQ-SYN-01)
//   str      → Zeiger auf ein unveränderliches Textobjekt der Laufzeit; auch
//              Buchstaben sind Texte (REQ-LEX-03)
//   list<T>  → Zeiger auf Laufzeitliste; Elementart als Kennung übergeben
//   array    → Zeiger auf Laufzeitfeld (1D/2D, feste Größe, REQ-SYN-12)
//   struct   → Zeiger auf ein Objekt aus deu_objekt_neu; die Übergabe
//              kopiert tief, nur „zeigt“ teilt den Zeiger (REQ-SYN-03)
//   Einheiten erzeugen keinen Code; ihr Einfluss auf den Typ steht schon
//   im Modell (REQ-SYN-02, REQ-SYN-17).
//
// ---------------------------------------------------------------------------
// Abbildung der Anweisungen (Auswahl, je AST-Knoten)
// ---------------------------------------------------------------------------
//
//   Zuweisung, Konvertierung (REQ-SYN-02): Wert berechnen, umwandeln,
//     speichern. int → double: deu_int_zu_double; double → int:
//     deu_double_zu_int (Runden zur geraden Zahl); Zahl → str:
//     deu_text_aus_int/_double; str → Zahl: deu_text_zu_int/_double. Das
//     Argument Warnen ist 1, wenn der Wert beim Kompilieren nicht
//     feststand; sonst hat der Kompiler bereits gewarnt.
//   BinaerAusdruck, Negation, Berechnung (REQ-SYN-14): deu_int_* bzw.
//     deu_double_*; die Laufzeit meldet den Überlauf. Ein Quotient ist
//     immer double: Operanden umwandeln, deu_double_dividiere (prüft auf 0).
//     Gerundet wird erst beim Speichern in int. Rechnungen mit Texten, deren
//     Ergebnis ein Text ist: deu_text_rechne; ist das Ergebnis eine Zahl,
//     werden die Operanden vorher umgewandelt. „und sagt das Ergebnis“ →
//     zusätzlich eine Ausgabe.
//   Verkettung: deu_text_verketten.
//   Ausgabe, Frage, Antwort (REQ-SYN-04, REQ-SYN-18, REQ-SEM-01): Textstücke
//     und Platzhalterwerte einzeln mit deu_ausgabe_* ausgeben (Modus NORMAL,
//     GROSS oder KLEIN), danach genau ein deu_ausgabe_zeilenende. Text
//     außerhalb der Platzhalter bleibt unverändert. Erfragt ein Dialog eine
//     Rechnung, wird sie vor der Ausgabe der Antwort ausgeführt.
//   Eingabe (REQ-SYN-18): Aufforderung wie eine Ausgabe, dann
//     deu_eingabe_int, deu_eingabe_double oder deu_eingabe_text nach dem
//     Typ der Variable. Zahlenabfrage = 1, wenn nach einer Zahl gefragt
//     wurde, die Variable aber ein Text ist.
//   Wenn, Vergleich, LogischerAusdruck (REQ-SEM-05, REQ-SYN-15): bedingte
//     Sprünge auf Dann-, Sonst- und Fortsetzungsblock. Zahlen über
//     deu_int_vergleiche bzw. deu_double_vergleiche (int gegen double:
//     vorher nach double), Texte bei gleich/ungleich über deu_text_gleich,
//     bei länger/kürzer über deu_text_laenge, bei größer/kleiner nach
//     Umwandlung in Zahlen. Nachgestellte Bedingung: ein Block mit einer
//     Anweisung; DiesRef ist der Ausgabewert.
//   Schleife (REQ-SEM-02): Blöcke Kopf, Rumpf, Schritt, Ende.
//     - „solange“ vor dem Rumpf: erst prüfen (while); „solange“ danach: der
//       Rumpf läuft mindestens einmal (do-while, Beispiele 8 und 10).
//     - „bis X N ist“: Bedingung X <= N, Schritt + 1.
//     - mit „als“: „größer als“ Schritt - 1, „kleiner als“ Schritt + 1.
//     - ohne „bis“/„als“: kein Schritt; „kleiner“ ist immer `<`. Beispiel 10
//       ist dadurch eine gewollte Endlosschleife.
//     SchleifenSteuerung: WEITER springt zum Schritt (er wird also
//     ausgeführt), ABBRUCH zum Ende.
//   Verlust mit „dabei“ (REQ-SYN-16): ohne „immer“ nur im ersten Durchlauf
//     je Betreten der Schleife (Merker, vor der Schleife gesetzt), mit
//     „immer“ in jedem Durchlauf.
//   Programmende: deu_programmende, auch in Blöcken. Funktionsende:
//     Rücksprung mit dem Standardwert des Rückgabetyps (REQ-SEM-07).
//   FunktionsDefinition, Rueckgabe, Funktionsaufruf (REQ-SYN-07,
//     REQ-SYN-08): Parameter als lokale Slots; Argumente ohne Referenz
//     werden tief kopiert (REQ-SYN-03). „das Ergebnis“ (ImplizitesErgebnis)
//     ist ein lokaler Slot. Steht beim Kompilieren nicht fest, ob vor der
//     Rückgabe gerechnet wurde, kommt ein Merker dazu und die Prüfung mit
//     LAUFZEITFEHLER_RUECKGABE_OHNE_ERGEBNIS (REQ-SYN-14). Ein nicht
//     verwendeter Rückgabewert wird verworfen.
//   StrukturInstanz, FeldZugriff, FeldAenderung (REQ-SYN-11):
//     deu_objekt_neu, Felder setzen; nicht angegebene Felder erhalten den
//     Standardwert, das Feld Name/Namen den Namen der Variable. Die Suche
//     nach einem Wert in einer Struktur vergleicht Feld für Feld und endet
//     sonst mit LAUFZEITFEHLER_WERT_NICHT_IN_STRUKTUR.
//   ArrayDefinition, ElementZuweisung, ElementZugriff (REQ-SYN-12):
//     deu_feld_neu(Zeilen, Felder, ...), deu_feld_setze_*, deu_feld_lies_*.
//     Übergeben wird die Zählung ab 1 aus dem Quelltext; umgerechnet und
//     geprüft wird in der Laufzeit. Ein Index, der beim Kompilieren
//     feststeht, ist bereits geprüft.
//   Listen (REQ-SYN-13):
//     ListeAnlegen, ListeHinzufuegen → deu_liste_neu, deu_liste_anhaengen_*
//     ListeUebergeben → deu_objekt_tiefe_kopie
//     ListeWeitergeben (schenkt/vermacht/vererbt) → deu_objekt_tiefe_kopie,
//       dann deu_liste_leeren für die Quelle
//     ListeZeigen → derselbe Zeiger
//     ListeLetztesLoeschen → deu_liste_letztes_entfernen
//     ListeWertHerausnehmen → deu_liste_entferne_wert_*
//     ListePositionHerausnehmen → deu_liste_entferne_position
//     ListeStelleLesen → deu_liste_lies_*
//     WertSuchen → deu_liste_suche_* bzw. deu_feld_suche_*, danach Lesen
//     ElementZuweisung → deu_liste_setze_*
//     ZufallsAuswahlAnweisung → deu_liste_zufaellige_position, dann Lesen
//   ZufallsAnweisung, ZufallsZahl (REQ-SEM-03): deu_zufall_int mit den
//     effektiven Grenzen, deu_zufall_double mit den geschriebenen Grenzen.
//     Gefaltete Konstanten (Ganzzahlen, B − A == 2) kommen als Literal an.
//   DateiSchreiben, DateiLesen: deu_datei_anhaengen, deu_datei_schreiben,
//     deu_datei_lesen (REQ-SYN-06).
//   Befoerderung, Verlust, Erhoehung: Rechnung und Speichern auf den von der
//     Semantik bestimmten Variablen (REQ-SYN-16).
//
// ---------------------------------------------------------------------------
// Werte-Arrays für Zufallszahlen (REQ-SEM-03)
// ---------------------------------------------------------------------------
//
//   Nur wenn eine Zufallsanweisung (Zufallszahl oder „wählt ... aus“) vom
//   Beginn des Hauptprogramms aus erreichbar ist. Es genügt, dass das
//   Programm theoretisch dorthin gelangen kann; Zweige und Schleifenkörper,
//   die nachweislich nie ausgeführt werden, Anweisungen hinter einer
//   nachweislich endlosen Schleife und nicht erreichbar aufgerufene
//   Funktionen zählen nicht. Sonst werden die Master-Tabellen weder gelesen
//   noch geprüft.
//
//   1. Beide Master-Tabellen lesen und prüfen, zuerst Ganzzahlen, dann
//      Gleitkommazahlen. Reihenfolge je Tabelle: fehlt, nicht lesbar, leer,
//      Anzahl der Einträge, je Zeile Spalten, Buchstabe, Sonderzeichen,
//      Kommazahl statt Ganzzahl, Index, Wert, doppelter Index; zuletzt der
//      Zyklus. Makros FEHLER_MASTERTABELLE_* bzw.
//      FEHLER_MASTERTABELLEN_BEIDE_LEER, Exit-Code 1, ohne Ortsangabe im
//      Quelltext.
//   2. Je Tabelle: Startindex aus der Systemzeit, dann den Sprung-Indizes
//      folgen und die Werte der Reihe nach in das Werte-Array schreiben, bis
//      der Startindex wieder erreicht ist. Ein Hilfsarray (250 001 Einträge,
//      Startwert -1) merkt sich besuchte Indizes; bleibt einer unbesucht,
//      gibt es mehr als einen Zyklus.
//   3. Beide Werte-Arrays als Konstanten in das Zwischencode-Modul legen,
//      auch wenn nur eine Art verwendet wird. Master-Tabellen, Sprung-
//      Indizes und Hilfsarray gelangen nicht in das Programm. Die Zähler
//      führt die Laufzeit (runtime/src/Zufall.cpp).
//
// ---------------------------------------------------------------------------
// Speicherverwaltung (REQ-SYN-03)
// ---------------------------------------------------------------------------
//
//   - Die Laufzeit gibt Objekte mit einem Garbage Collector frei; der
//     generierte Code enthält keine Freigaben und keine Zähler.
//   - Jede Funktion mit lokalen Zeigern auf Objekte (auch Zwischenwerte)
//     legt sie in einem Rahmen ab: deu_rahmen_betreten am Anfang,
//     deu_rahmen_verlassen vor jedem Rücksprung.
//   - Globale Zeiger stehen in der Programmbeschreibung.
//   - Endet der Scope einer lokalen Variable, auf die Referenzen von außen
//     zeigen, erhalten diese vorher eine tiefe Kopie
//     (deu_objekt_tiefe_kopie). Die Stellen liefert die Referenzanalyse.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Leeres Hauptprogramm: kommt hier nicht an, der fehlende Endpunkt ist
//     ein Fehler (REQ-SEM-07).
//   - Hauptprogramm ohne Marker: Der gesamte Top-Level-Code wird ausgeführt
//     (REQ-MOD-08).
//   - Namen aus dem Quelltext nie als Symbolnamen ausgeben, immer über
//     Namensmangling (REQ-MOD-05).
//   - String-Literale mit Umlauten: als UTF-8-Bytefolgen (Zwischencode).
//   - Laufzeitfehler: ohne Ortsangabe; es werden keine Dateinamen oder
//     Zeilennummern in das Programm geschrieben (REQ-SEM-06).
//   - Unbekannter AST-Knoten / fehlender Typ / FehlerAusdruck: interner
//     Fehler über den DiagnoseSammler, Erzeugung wird abgebrochen.
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-001: nur x86-64 unter Linux (NFR-01).
//   - F-006, F-069: Ausführung und Endpunkt (REQ-MOD-08, REQ-SEM-07).
//   - F-019: 256 Bit, Überlauf ist ein Laufzeitfehler (REQ-SYN-01).
//   - F-030, F-032: sonst-Zweige, Vergleiche (REQ-SYN-15, REQ-SEM-05).
//   - F-040, F-053: Feldtypen und Standardwerte (REQ-SYN-11).
//   - F-042, F-043, F-044, F-052: Umwandeln und Rechnen (REQ-SYN-02,
//     REQ-SYN-14).
//   - F-045: Einheiten (REQ-SYN-17).
//   - F-047: Zugriff auf globale Variablen (REQ-SYN-08).
//   - F-050: Überladung nur nach Arität (REQ-SYN-01).
//   - F-056, F-057: Arrays und Listen (REQ-SYN-12, REQ-SYN-13).
//   - F-058, F-059: Kopie, Referenz, Garbage Collector (REQ-SYN-03).
//   - F-060: Schleifen (REQ-SEM-02).
//   - F-063: Zufallszahlen (REQ-SEM-03).
//   - F-064, F-066: Ausgabe und Eingabe (REQ-SYN-18).
//   - F-068: Beförderung und Verlust (REQ-SYN-16).
//   - F-070: Laufzeitfehler (REQ-SEM-06).

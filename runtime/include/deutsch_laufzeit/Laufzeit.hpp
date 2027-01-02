#ifndef LAUFZEIT_HPP
#define LAUFZEIT_HPP

/**
 * @file Laufzeit.hpp
 * @brief Komponente: Laufzeitbibliothek – öffentliche C-Schnittstelle.
 *
 * Verantwortung:
 *   Beschreibt alle Funktionen, die vom generierten Code eines
 *   Deutsch-Programms aufgerufen werden. Die Bibliothek wird in C++20
 *   implementiert, exportiert aber ausschließlich eine C-Schnittstelle
 *   (Deklarationen in einem extern-"C"-Bereich), damit der generierte
 *   Maschinencode sie ohne C++-Namensmangling aufrufen kann.
 *
 * Rolle in der Pipeline:
 *   Nicht Teil des Kompilers selbst, sondern Teil jedes erzeugten
 *   Programms: Die Werkzeugkette linkt die statische Bibliothek
 *   „deutsch_laufzeit“ zu jeder Binärdatei hinzu.
 *
 * WICHTIG: Jede Änderung hier muss in src/codegen/LaufzeitSchnittstelle.*
 * nachgezogen werden (Signaturtabelle des Kompilers).
 */

// ---------------------------------------------------------------------------
// Geplante Typen
// ---------------------------------------------------------------------------
//
//   - Ganzzahl: 256 Bit mit Vorzeichen; Gleitkommazahl: IEEE 754 binary256,
//     in Software gerechnet (REQ-SYN-01). Beide sind 32 Byte groß und passen
//     in kein Maschinenregister. Geplant ist die Übergabe über Zeiger; ein
//     Ergebnis dieser Typen wird in den Speicher geschrieben, auf den der
//     erste Parameter „Ziel“ zeigt.
//   - Opake Objektzeiger: Text, Liste, Feld, Objekt (Struktur). Der
//     generierte Code kennt nur Zeiger; Aufbau siehe Speicher.cpp. Einen
//     eigenen Typ für Buchstaben gibt es nicht (REQ-LEX-03).
//   - Aufzählungen (als feste Ganzzahlwerte): Ausgabemodus (NORMAL, GROSS,
//     KLEIN), Elementart (INT, DOUBLE, TEXT), Rechenart (SUMME, DIFFERENZ,
//     PRODUKT, QUOTIENT), Meldungscode für Laufzeitfehler.
//   - Position, Zeile, Feldnummer: Ganzzahl, gezählt ab 1 (REQ-SYN-12,
//     REQ-SYN-13). Sie werden als volle 256-Bit-Zahl übergeben, damit auch
//     ein sehr großer Wert als „außerhalb“ gemeldet und nicht abgeschnitten
//     wird.
//   - Anzeige: Text, der in einer Meldung für <Wert> eingesetzt wird.
//   - Warnen: 1, wenn die Laufzeit bei dieser Umwandlung die Warnung
//     ausgeben soll; 0, wenn der Kompiler sie schon ausgegeben hat, weil
//     der Wert beim Kompilieren feststand (REQ-SYN-02).
//   - Programmbeschreibung: vom Kompiler erzeugte Konstante mit den
//     globalen Variablen, die auf Objekte zeigen (Wurzeln für den Garbage
//     Collector), und den Zeigern auf die beiden Werte-Arrays der
//     Zufallszahlen; ohne erreichbare Zufallsanweisung sind diese Zeiger
//     null (REQ-SEM-03).
//
// Kein Parameter für Datei oder Zeile: Meldungen zur Laufzeit nennen weder
// eine Stelle im Quelltext noch Namen von Variablen (REQ-SEM-06).
//
// ---------------------------------------------------------------------------
// Funktionskatalog („_*“ steht für die Endungen _int, _double und _text)
// ---------------------------------------------------------------------------
//
//   1. Lebenszyklus (Programmstart.cpp)
//        deu_programmstart(Programmbeschreibung)
//        deu_programmende()                          kehrt nicht zurück
//   2. Speicher (Speicher.cpp)
//        deu_objekt_neu(Strukturbeschreibung) → Objekt
//        deu_objekt_tiefe_kopie(Objekt) → Objekt
//        deu_rahmen_betreten(Rahmen), deu_rahmen_verlassen()
//   3. Zahlen (geplante Datei Zahl.cpp, noch nicht angelegt)
//        deu_int_addiere(Ziel, a, b), deu_int_subtrahiere(Ziel, a, b),
//        deu_int_multipliziere(Ziel, a, b), deu_int_negiere(Ziel, a)
//        deu_int_vergleiche(a, b) → <0, 0, >0
//        deu_double_addiere(Ziel, a, b), deu_double_subtrahiere(Ziel, a, b),
//        deu_double_multipliziere(Ziel, a, b),
//        deu_double_dividiere(Ziel, a, b), deu_double_negiere(Ziel, a)
//        deu_double_vergleiche(a, b) → <0, 0, >0
//        deu_int_zu_double(Ziel, a), deu_double_zu_int(Ziel, a, Warnen)
//   4. Text (Zeichenkette.cpp)
//        deu_text_aus_literal(Bytes, Länge) → Text
//        deu_text_aus_int(a) → Text, deu_text_aus_double(a) → Text
//        deu_text_zu_int(Ziel, Text, Warnen)
//        deu_text_zu_double(Ziel, Text, Warnen)
//        deu_text_gross(Text) → Text, deu_text_klein(Text) → Text
//        deu_text_verketten(Text, Text) → Text
//        deu_text_rechne(Rechenart, Links, Art, Rechts, Art, Warnen) → Text
//        deu_text_gleich(Text, Text) → 0/1, deu_text_laenge(Text) → Länge
//   5. Ausgabe (Ausgabe.cpp)
//        deu_ausgabe_*(Wert, Modus), deu_ausgabe_liste(Liste, Modus)
//        deu_ausgabe_zeilenende()
//   6. Eingabe (Eingabe.cpp)
//        deu_eingabe_int(Ziel), deu_eingabe_double(Ziel)
//        deu_eingabe_text(Zahlenabfrage) → Text
//   7. Liste (Liste.cpp)
//        deu_liste_neu(Elementart) → Liste, deu_liste_laenge(Liste) → Länge
//        deu_liste_anhaengen_*(Liste, Wert)
//        deu_liste_lies_int(Ziel, Liste, Position),
//        deu_liste_lies_double(Ziel, Liste, Position),
//        deu_liste_lies_text(Liste, Position) → Text
//        deu_liste_setze_*(Liste, Position, Wert)
//        deu_liste_suche_*(Liste, Wert, Anzeige) → Index ab 1
//        deu_liste_entferne_wert_*(Liste, Wert, Anzeige)
//        deu_liste_entferne_position(Liste, Position)
//        deu_liste_letztes_entfernen(Liste), deu_liste_leeren(Liste)
//        deu_liste_zufaellige_position(Liste) → Index ab 1
//   8. Feld (Array) (Feld.cpp)
//        deu_feld_neu(Zeilen, Felder, Elementart) → Feld
//        deu_feld_lies_int(Ziel, Feld, Zeile, Feldnummer),
//        deu_feld_lies_double(Ziel, Feld, Zeile, Feldnummer),
//        deu_feld_lies_text(Feld, Zeile, Feldnummer) → Text
//        deu_feld_setze_*(Feld, Zeile, Feldnummer, Wert)
//        deu_feld_suche_*(Feld, Wert, Anzeige) → laufender Index ab 1
//   9. Datei (Datei.cpp)
//        deu_datei_anhaengen(Name, Text), deu_datei_schreiben(Name, Text)
//        deu_datei_lesen(Name) → Text
//  10. Zufall (Zufall.cpp)
//        deu_zufall_int(Ziel, min_eff, max_eff)
//        deu_zufall_double(Ziel, Untergrenze, Obergrenze)
//  11. Fehler (Fehler.cpp)
//        deu_laufzeitfehler(Meldungscode, Anzeige)   kehrt nicht zurück
//
// ---------------------------------------------------------------------------
// Regeln für den Codegenerator
// ---------------------------------------------------------------------------
//
//   - Objekte verwaltet ein Garbage Collector (REQ-SYN-03). Der generierte
//     Code gibt nichts selbst frei, muss aber jeden lokalen Zeiger auf ein
//     Objekt in seinem Rahmen auffindbar machen (Speicher.cpp).
//   - Typanpassungen erledigt der generierte Code vor dem Aufruf; die
//     Laufzeit erwartet Werte in der Elementart der Liste bzw. des Felds.
//
// Thread-Sicherheit: Die Sprache kennt keine Nebenläufigkeit; die
// Laufzeit ist bewusst nicht threadsicher.
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-019: 256-Bit-Ganzzahlen, binary256, Überlauf ist ein Fehler
//     (REQ-SYN-01).
//   - F-056: ein- und zweidimensionale Arrays, Buchstaben sind Strings
//     (REQ-SYN-12).
//   - F-057: Listenoperationen und ihre Fehler (REQ-SYN-13).
//   - F-058, F-059: tiefe Kopie, Referenz, Garbage Collector (REQ-SYN-03).
//   - F-063: Werte-Arrays statt eigenem Generator (REQ-SEM-03).
//   - F-064, F-066: Ausgabeformat und Eingabe (REQ-SYN-18).
//   - F-067: Dateioperationen (REQ-SYN-06).
//   - F-070: Laufzeitfehler ohne Ortsangabe, Exit-Codes 8, 3 und 7
//     (REQ-SEM-06).
//   - Laufzeit in C++20 ohne libc und ohne C++-Standardbibliothek, statisch
//     gelinkt (NFR-01).

#endif // LAUFZEIT_HPP

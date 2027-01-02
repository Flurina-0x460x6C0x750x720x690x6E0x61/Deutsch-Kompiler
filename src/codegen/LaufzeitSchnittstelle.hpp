#ifndef LAUFZEITSCHNITTSTELLE_HPP
#define LAUFZEITSCHNITTSTELLE_HPP

/**
 * @file LaufzeitSchnittstelle.hpp
 * @brief Komponente: codegen (intern) – Katalog der Laufzeitfunktionen.
 *
 * Verantwortung:
 *   Einzige Stelle im Kompiler, die weiß, welche Funktionen die
 *   Laufzeitbibliothek (runtime/) anbietet und mit welcher Signatur sie
 *   aufgerufen werden. Der ZwischencodeGenerator fragt hier nach der
 *   Signatur (Funktionstyp) und dem Aufrufschema einer Funktion.
 *
 * Rolle in der Pipeline:
 *   Brücke zwischen Codeerzeugung (Kompilezeit) und Laufzeitbibliothek
 *   (Ausführungszeit). MUSS mit runtime/include/deutsch_laufzeit/Laufzeit.hpp
 *   übereinstimmen – jede Änderung dort erfordert eine Änderung hier.
 */

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Aufzählung „LaufzeitFunktion“ mit einem Eintrag je deu_-Funktion
// (Gruppen siehe unten).
//
// Struktur „LaufzeitSignatur“:
//   - C-Symbolname (z. B. deu_ausgabe_int)
//   - Rückgabetyp und Liste der Parametertypen (Typen des Zwischencodes)
//   - Kennzeichen „kehrt nicht zurück“: deu_programmende und
//     deu_laufzeitfehler; danach folgt kein weiterer Code im Block.
//   - Kennzeichen „legt Objekte an“: Während des Aufrufs kann der Garbage
//     Collector laufen (REQ-SYN-03); lokale Zeiger müssen dann im Rahmen
//     stehen.
//   Dateiname oder Zeile werden nie übergeben: Meldungen zur Laufzeit nennen
//   keine Stelle im Quelltext (REQ-SEM-06).
//
// Funktion „signaturVon“: LaufzeitFunktion → LaufzeitSignatur.
//
// Katalog (wörtlich wie in Laufzeit.hpp; dort stehen auch die Bedeutung von
// Ziel, Anzeige, Warnen und die Zählung der Positionen ab 1; „_*“ steht für
// die Endungen _int, _double und _text):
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
// Zusammenspiel mit anderen Komponenten
// ---------------------------------------------------------------------------
//
//   - ZwischencodeGenerator: fordert Signaturen an und vermerkt verwendete
//     Funktionen, damit nur diese eingetragen werden.
//   - Tests (CodegenTest): prüfen, dass jede Signatur hier einen
//     Gegenpart in Laufzeit.hpp hat (geplanter Konsistenztest, ggf. per
//     Linken eines Test-Programms gegen die Laufzeit).
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-019: Zahlen mit 256 Bit, Übergabe über Zeiger (REQ-SYN-01).
//   - F-056, F-057: Arrays und Listen (REQ-SYN-12, REQ-SYN-13).
//   - F-059: keine Aufrufe zum Behalten oder Freigeben (REQ-SYN-03).
//   - F-063: Werte-Arrays für Zufallszahlen (REQ-SEM-03).
//   - F-064, F-066: Ausgabe und Eingabe (REQ-SYN-18).
//   - F-067: Dateien (REQ-SYN-06).
//   - F-070: kein Fehlerort (REQ-SEM-06).

#endif // LAUFZEITSCHNITTSTELLE_HPP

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
//   - Kennzeichen „erhaelt Fehlerort“: true, wenn als letzte zwei
//     Argumente Dateiname (Zeiger) und Zeilennummer (32 Bit) übergeben werden
//     (F-070)
//   - Kennzeichen „liefert Eigentum“: true, wenn das Ergebnis ein neues
//     referenzgezähltes Objekt mit Zähler 1 ist (der Aufrufer muss es
//     später freigeben)
//
// Funktion „signaturVon“: LaufzeitFunktion → LaufzeitSignatur.
//
// Gruppen (Signaturen in Prosa; „text“, „liste“, „feld“, „objekt“ sind
// undurchsichtige Zeiger):
//   Lebenszyklus:  deu_programmstart(), deu_programmende()
//   Speicher:      deu_objekt_neu(Größe, Art) → objekt;
//                  deu_behalte(objekt); deu_freigeben(objekt)
//   Text:          deu_text_aus_literal(Bytes, Länge) → text;
//                  deu_text_aus_int(int) → text; deu_text_aus_double(double)
//                  → text; deu_text_bytesumme(text) → int;
//                  deu_text_gross(text) → text; deu_text_klein(text) → text;
//                  deu_text_verketten(text, text) → text;
//                  deu_text_vergleiche(text, text) → int (<0, 0, >0)
//   Ausgabe:       deu_ausgabe_int/_double/_text/_zeichen/_liste(Wert, Modus);
//                  deu_ausgabe_zeilenende(). Modus: normal/GROSS/klein
//                  (REQ-SYN-04).
//   Eingabe:       deu_eingabe_int/_double/_text(Prompt-Text oder null,
//                  Fehlerort) → Wert
//   Liste:         deu_liste_neu(Elementart) → liste;
//                  deu_liste_anhaengen_int/_double/_text(liste, Wert);
//                  deu_liste_letztes_entfernen(liste, Fehlerort);
//                  deu_liste_entferne_wert_int/_double/_text(liste, Wert);
//                  deu_liste_tiefe_kopie(liste) → liste;
//                  deu_liste_laenge(liste) → int;
//                  deu_liste_element_*(liste, Index, Fehlerort) → Wert;
//                  deu_liste_zufaelliger_index(liste, Fehlerort) → int
//   Feld (Array):  deu_feld_neu(Zeilen, Spalten, Elementart) → feld;
//                  deu_feld_setze_int/_zeichen(feld, Zeile, Spalte, Wert,
//                  Fehlerort); deu_feld_lies_*(…) → Wert
//   Datei:         deu_datei_anhaengen(Name, text, Fehlerort);
//                  deu_datei_schreiben(Name, text, Fehlerort);
//                  deu_datei_lesen(Name, Fehlerort) → text
//   Zufall:        deu_zufall_int(min_eff, max_eff) → int;
//                  deu_zufall_double(min_eff, max_eff) → double
//   Fehler:        deu_fehler_division_null(Fehlerort);
//                  deu_laufzeitfehler(Meldungscode, Fehlerort)
//                  (beide kehren nicht zurück; Kennzeichen „kehrt nicht zurück“)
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
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-057 (Listenoperationen), F-056 (Arrays), F-064 (Ausgabe),
//   F-066 (Eingabe), F-067 (Dateien), F-063 (Zufall), F-070 (Fehlerort).

#endif // LAUFZEITSCHNITTSTELLE_HPP

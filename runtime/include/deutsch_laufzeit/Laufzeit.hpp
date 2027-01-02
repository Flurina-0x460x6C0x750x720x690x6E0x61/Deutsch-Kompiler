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
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Grundtypen (C-kompatibel):
//   - Ganzzahl: 64 Bit mit Vorzeichen (F-019), Gleitkomma: double,
//     Zeichen: 32-Bit-Codepoint.
//   - Opake Objektzeiger: Text, Liste, Feld, Objekt (Struktur). Der
//     generierte Code kennt nur Zeiger; Aufbau siehe Speicher.cpp.
//   - Aufzählungen (als feste Ganzzahlwerte): Ausgabemodus (NORMAL, GROSS,
//     KLEIN), Elementart (INT, DOUBLE, TEXT, ZEICHEN, OBJEKT),
//     Meldungscode für Laufzeitfehler.
//   - Fehlerort: Paar aus Dateiname (nullterminierter UTF-8-Text) und
//     Zeilennummer; wird als zwei getrennte Parameter übergeben.
//
// Funktionsgruppen (Namen mit Präfix deu_, Einzelheiten in den .cpp):
//   1. Lebenszyklus  – Programmstart.cpp: deu_programmstart,
//                      deu_programmende
//   2. Speicher      – Speicher.cpp: deu_objekt_neu, deu_behalte,
//                      deu_freigeben
//   3. Text          – Zeichenkette.cpp: Erzeugen aus Literal/Zahl,
//                      Byte-Summe, Groß-/Kleinschreibung, Verketten,
//                      Vergleichen
//   4. Ausgabe       – Ausgabe.cpp: deu_ausgabe_* mit Modus,
//                      deu_ausgabe_zeilenende
//   5. Eingabe       – Eingabe.cpp: deu_eingabe_int/_double/_text
//   6. Liste         – Liste.cpp: Erzeugen, Anhängen, letztes Element
//                      entfernen, Wert entfernen, tiefe Kopie, Länge,
//                      Elementzugriff, Zufallsindex
//   7. Feld (Array)  – Feld.cpp: Erzeugen, Setzen, Lesen
//   8. Datei         – Datei.cpp: Anhängen, Überschreiben, Lesen
//   9. Zufall        – Zufall.cpp: deu_zufall_int, deu_zufall_double
//  10. Fehler        – Fehler.cpp: deu_fehler_division_null,
//                      deu_laufzeitfehler (kehren nicht zurück)
//
// Eigentumsregeln (verbindlich für den Codegenerator):
//   - Funktionen, die ein Objekt erzeugen oder zurückgeben, liefern es mit
//     Referenzzähler 1 („Eigentum geht an den Aufrufer“).
//   - Funktionen, die Objekte als Parameter erhalten, „leihen“ sie nur;
//     wer ein Objekt speichert (z. B. Liste speichert Text), ruft selbst
//     deu_behalte auf.
//
// Thread-Sicherheit: Die Sprache kennt keine Nebenläufigkeit; die
// Laufzeit ist bewusst nicht threadsicher (keine atomaren Zähler).
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-019, F-056, F-057, F-058, F-059, F-063, F-064, F-066, F-067, F-070,
//   Festgelegt (NFR-01): Laufzeit in C++20 ohne libc und ohne C++-
//   Standardbibliothek, mit jedem C++20-Compiler baubar, statisch gelinkt.

#endif // LAUFZEIT_HPP

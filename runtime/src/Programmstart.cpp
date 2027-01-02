/**
 * @file Programmstart.cpp
 * @brief Komponente: Laufzeitbibliothek – Initialisierung und Abbau.
 *
 * Verantwortung:
 *   Startcode _start sowie deu_programmstart und deu_programmende, die vom
 *   generierten Programmeinstieg als erstes bzw. letztes aufgerufen werden
 *   (siehe ZwischencodeGenerator.cpp).
 *
 * Rolle in der Pipeline:
 *   Klammert die Ausführung jedes Deutsch-Programms:
 *     _start → Programmeinstieg → deu_programmstart
 *            → Top-Level-Code des Hauptprogramms bis „Das Programm endet
 *              hier.“ → deu_programmende → Exit-Code 0.
 *   Top-Level-Code von Bibliotheken wird nie ausgeführt (REQ-MOD-08); eine
 *   Initialisierung von Modulen gibt es daher nicht.
 */

#include "deutsch_laufzeit/Laufzeit.hpp"

// ---------------------------------------------------------------------------
// Algorithmen / Ablauf – _start
// ---------------------------------------------------------------------------
//
//   Einsprungpunkt der ELF-Datei (kein crt1.o, keine libc, NFR-01): richtet
//   den Stapel aus und ruft den Programmeinstieg auf, dessen Symbolnamen
//   codegen/Namensmangling festlegt. Kommandozeilenargumente werden nicht
//   weitergegeben; erzeugte Programme erhalten keine (REQ-SEM-06).
//
// ---------------------------------------------------------------------------
// Algorithmen / Ablauf – deu_programmstart(Programmbeschreibung)
// ---------------------------------------------------------------------------
//
//   1. Ausgabepuffer einrichten (Ausgabe.cpp).
//   2. Garbage Collector einrichten und die globalen Variablen aus der
//      Programmbeschreibung als Wurzeln anmelden (Speicher.cpp).
//   3. Zeiger auf die beiden Werte-Arrays merken (Zufall.cpp). Mehr ist für
//      den Zufall nicht zu tun: Den ersten Index leitet Zufall.cpp beim
//      ersten gelesenen Wert aus der Systemzeit ab (REQ-SEM-03).
//
// ---------------------------------------------------------------------------
// Algorithmen / Ablauf – deu_programmende()
// ---------------------------------------------------------------------------
//
//   1. Ausgabepuffer leeren.
//   2. Prozess mit Exit-Code 0 beenden (REQ-SEM-06, REQ-SEM-07). Die
//      Funktion kehrt nicht zurück; sie wird auch von „Das Programm endet
//      hier.“ im Block einer Verzweigung oder Schleife aufgerufen.
//   Objekte werden nicht einzeln freigegeben (Prozessende).
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Laufzeitfehler (Fehler.cpp) beenden das Programm, ohne
//     deu_programmende zu durchlaufen; Fehler.cpp leert den Ausgabepuffer
//     deshalb selbst.
//   - Andere Plattformen als x86-64 unter Linux werden vorerst nicht
//     unterstützt (NFR-01).
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-006: Nur Top-Level-Code des Hauptprogramms wird ausgeführt
//     (REQ-MOD-06, REQ-MOD-08).
//   - F-064: UTF-8 und „\n“ (REQ-SYN-18).
//   - F-069: fester Endpunkt, Exit-Code 0, keine Programmargumente
//     (REQ-SEM-06, REQ-SEM-07).
//   - F-070: Laufzeitfehler (REQ-SEM-06).

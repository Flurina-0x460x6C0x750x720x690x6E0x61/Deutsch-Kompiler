/**
 * @file ElfLinker.cpp
 * @brief Komponente: codegen (intern) – Linken zu einer ausführbaren
 *        ELF-Datei.
 *
 * Verantwortung: siehe ElfLinker.hpp.
 */

#include "ElfLinker.hpp"
#include "X86Codegenerator.hpp"

// ---------------------------------------------------------------------------
// Algorithmen / Ablauf
// ---------------------------------------------------------------------------
//
// 1. Eingaben sammeln: Objektmodul(e) des Programms aus dem Speicher;
//    Laufzeitbibliothek einlesen (ar-Kopf prüfen, Mitglieder durchgehen,
//    je Mitglied ELF-Kopf, Abschnittstabelle, Symboltabelle und
//    Verschiebungstabellen lesen).
// 2. Symbole auflösen: Tabelle Name → Definition. Ausgangspunkt sind das
//    Programm und _start; aus dem Archiv werden nur die Mitglieder
//    übernommen, die ein noch undefiniertes Symbol definieren (wiederholt,
//    bis sich nichts mehr ändert). So enthält das erzeugte Programm nur
//    die Teile der Laufzeit, die es braucht.
// 3. Abschnitte zusammenlegen: gleichartige Abschnitte aller übernommenen
//    Module hintereinander, mit Ausrichtung. Ergebnis sind drei ladbare
//    Segmente: Code (lesen + ausführen), Konstanten (nur lesen), Daten
//    (lesen + schreiben, .bss am Ende ohne Dateiinhalt).
// 4. Adressen vergeben: feste Ladeadresse, Segmente auf Seitengrenzen
//    (4096 Bytes); daraus die Adresse jedes Symbols.
// 5. Verschiebungen anwenden: je Eintrag den Wert nach der Regel seiner
//    Art berechnen und an der Stelle eintragen; bei 32-Bit-Arten prüfen,
//    dass der Wert passt.
// 6. ELF-Datei schreiben: ELF-Kopf, Programmkopftabelle, Segmente. Eine
//    Abschnittstabelle und eine Symboltabelle sind für die Ausführung
//    nicht nötig und werden nicht geschrieben; so gelangen auch keine
//    Symbolnamen in das Programm (REQ-MOD-05). Die Datei erhält
//    Ausführungsrechte.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Undefiniertes Symbol: Da Programm und Laufzeit vom Kompiler selbst
//     stammen, ist das ein interner Fehler (Kompiler und Laufzeit passen
//     nicht zusammen, oder die Laufzeit benötigt ein Symbol einer fremden
//     Bibliothek); Meldung mit dem Symbolnamen.
//   - Doppelt definiertes globales Symbol: interner Fehler.
//   - Unbekannte Verschiebungsart oder nicht unterstütztes Merkmal in der
//     Laufzeitbibliothek: Fehler mit Namen des Mitglieds und der Art.
//   - Beschädigtes oder fehlendes Archiv: eigener Fehler (häufig bei
//     falscher Installation).
//   - Wert passt nicht in eine 32-Bit-Verschiebung: interner Fehler.
//   - Alle Längen und Versätze aus dem Archiv werden vor dem Zugriff
//     geprüft (kein Lesen außerhalb der Datei).
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-007: eine Binärdatei, Objektmodule nur im Speicher (REQ-MOD-09).

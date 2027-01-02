/**
 * @file X86Codegenerator.cpp
 * @brief Komponente: codegen (intern) – Zwischencode → Maschinencode für
 *        x86-64.
 *
 * Verantwortung: siehe X86Codegenerator.hpp.
 */

#include "X86Codegenerator.hpp"
#include "Zwischencode.hpp"

// ---------------------------------------------------------------------------
// Algorithmen / Ablauf (je Funktion)
// ---------------------------------------------------------------------------
//
// 1. Stapelrahmen planen: Jeder lokale Slot und jedes virtuelle Register,
//    das kein Maschinenregister erhält, bekommt einen Platz relativ zu rbp.
//    Der Rahmen wird auf 16 Bytes ausgerichtet (System V AMD64).
// 2. Registerzuteilung: erste Fassung bewusst einfach – jedes virtuelle
//    Register lebt im Stapelrahmen, Befehle laden ihre Operanden in feste
//    Arbeitsregister (rax, rcx, rdx) und speichern das Ergebnis zurück. Das
//    ist langsam, aber leicht zu prüfen. Eine Zuteilung mit linearem
//    Durchlauf (linear scan) ist eine spätere Verbesserung, die nur diese
//    Datei betrifft.
// 3. Befehlsauswahl: Jeder Befehl des Zwischencodes wird auf eine feste
//    Folge von x86-64-Befehlen abgebildet:
//      - Maschinenzahlen (Ergebnisse von Vergleichen, Längen, Merker):
//        add/sub/imul, Vergleiche über cmp + setcc bzw. cmp + jcc.
//      - Laden/Speichern: mov mit rbp-relativer bzw. rip-relativer
//        Adressierung (globale Variablen, Konstanten). Zahlen der Sprache
//        (32 Byte) werden mit vier mov zu je 8 Byte kopiert.
//      - Aufruf: Argumente nach System V AMD64 (rdi, rsi, rdx, rcx, r8, r9,
//        Rest auf dem Stapel), call mit Verschiebung auf das Symbol,
//        Rückgabewert aus rax. Zahlen der Sprache werden als Zeiger auf
//        ihren Speicherplatz übergeben (lea).
//      - Sprünge: jmp/jcc mit 32-Bit-Versatz; Ziele innerhalb der Funktion
//        werden nach dem Kodieren aller Blöcke eingetragen (zweiter
//        Durchlauf), nicht über Verschiebungen.
//    Mit den Zahlen der Sprache (256-Bit-Ganzzahl und binary256,
//    REQ-SYN-01) wird hier nicht gerechnet: Rechnen, Vergleichen und
//    Umwandeln sind Aufrufe der Laufzeitbibliothek (deu_int_*,
//    deu_double_*). SSE-Befehle für Gleitkommazahlen werden nicht erzeugt.
// 4. Prolog/Epilog: push rbp; mov rbp, rsp; sub rsp, <Rahmengröße> bzw.
//    leave; ret.
// 5. Objektmodul füllen: Code nach .text, String- und Gleitkomma-
//    konstanten sowie die Werte-Arrays der Zufallszahlen (REQ-SEM-03)
//    nach .rodata, globale Variablen nach .data/.bss; Symbole
//    und Verschiebungen eintragen.
//
// ---------------------------------------------------------------------------
// Optimierung
// ---------------------------------------------------------------------------
//
//   Es gibt keine fremde Optimierungsbibliothek. Die erste Fassung
//   optimiert nicht; Konstantenfaltung geschieht bereits in der Semantik.
//   Spätere, eigene Schritte (Guckloch-Optimierung, bessere
//   Registerzuteilung) sind möglich, ändern aber nichts an den
//   Schnittstellen.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Direktwerte, die nicht in 32 Bit passen: mov mit 64-Bit-Direktwert.
//   - Division gibt es hier nicht; sie ist immer ein Laufzeitaufruf, der
//     auch auf 0 prüft (REQ-SYN-14).
//   - Mehr als sechs Argumente: Rest auf den Stapel, Ausrichtung vor dem
//     call beachten.
//   - Sehr große Funktionen: Sprungweiten immer 32 Bit, keine Kurzformen
//     in der ersten Fassung.
//   - Befehl des Zwischencodes ohne Abbildung: interner Kompilerfehler.
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-001: nur x86-64 unter Linux (NFR-01).
//   - F-019: Zahlen mit 256 Bit, in Software gerechnet (REQ-SYN-01).

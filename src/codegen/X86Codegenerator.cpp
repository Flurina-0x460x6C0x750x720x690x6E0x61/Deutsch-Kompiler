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
//    Arbeitsregister (rax, rcx, rdx bzw. xmm0, xmm1) und speichern das
//    Ergebnis zurück. Das ist langsam, aber leicht zu prüfen. Eine
//    Zuteilung mit linearem Durchlauf (linear scan) ist eine spätere
//    Verbesserung, die nur diese Datei betrifft.
// 3. Befehlsauswahl: Jeder Befehl des Zwischencodes wird auf eine feste
//    Folge von x86-64-Befehlen abgebildet:
//      - Ganzzahlrechnung: add/sub/imul/idiv, Vergleiche über cmp + setcc
//        bzw. cmp + jcc.
//      - Gleitkommarechnung: SSE2 (addsd/subsd/mulsd/divsd, ucomisd),
//        Umwandlungen cvtsi2sd/cvttsd2si.
//      - Laden/Speichern: mov mit rbp-relativer bzw. rip-relativer
//        Adressierung (globale Variablen, Konstanten).
//      - Aufruf: Argumente nach System V AMD64 (rdi, rsi, rdx, rcx, r8, r9,
//        xmm0–xmm7, Rest auf dem Stapel), call mit Verschiebung auf das
//        Symbol, Rückgabewert aus rax bzw. xmm0.
//      - Sprünge: jmp/jcc mit 32-Bit-Versatz; Ziele innerhalb der Funktion
//        werden nach dem Kodieren aller Blöcke eingetragen (zweiter
//        Durchlauf), nicht über Verschiebungen.
//    Werte, die breiter sind als ein Maschinenregister (der Zahlenbereich
//    der Sprache geht über 64 Bit hinaus, REQ-SYN-01, F-019), werden nicht
//    hier gerechnet, sondern über deu_-Funktionen der Laufzeitbibliothek.
// 4. Prolog/Epilog: push rbp; mov rbp, rsp; sub rsp, <Rahmengröße> bzw.
//    leave; ret.
// 5. Objektmodul füllen: Code nach .text, String- und Gleitkomma-
//    konstanten nach .rodata, globale Variablen nach .data/.bss; Symbole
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
//   - Division: idiv benötigt rdx:rax; die Prüfung auf Division durch 0
//     steht bereits als Laufzeitaufruf im Zwischencode.
//   - Mehr als sechs Ganzzahl- bzw. acht Gleitkommaargumente: Rest auf den
//     Stapel, Ausrichtung vor dem call beachten.
//   - Sehr große Funktionen: Sprungweiten immer 32 Bit, keine Kurzformen
//     in der ersten Fassung.
//   - Befehl des Zwischencodes ohne Abbildung: interner Kompilerfehler.
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-001, F-019.

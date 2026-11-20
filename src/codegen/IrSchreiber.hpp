#pragma once

/**
 * @file IrSchreiber.hpp
 * @brief Komponente: codegen (intern) – textuelle Ausgabe von LLVM-IR.
 *
 * Verantwortung:
 *   Kapselt alle Details der LLVM-IR-Textsyntax, damit der
 *   LlvmIrGenerator nur noch „semantische“ Operationen aufruft
 *   (z. B. „addiere zwei i64-Werte“, „springe bedingt“, „rufe Funktion auf“).
 *   Ein Wechsel auf die LLVM-C++-API (F-071, Variante b) soll sich auf das
 *   Ersetzen dieser Klasse beschränken.
 *
 * Rolle in der Pipeline:
 *   Hilfsschicht unterhalb des LlvmIrGenerator; nicht Teil der öffentlichen
 *   Schnittstelle (liegt deshalb unter src/, nicht unter include/).
 */

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Klasse IrSchreiber
//   - Hält Puffer für drei Abschnitte: Modulkopf/Deklarationen, globale
//     Konstanten (String-Literale, Dateinamen für Fehlermeldungen) und
//     Funktionsrümpfe. Am Ende werden sie in dieser Reihenfolge
//     zusammengefügt.
//   - Verwaltet die SSA-Nummerierung je Funktion (fortlaufende temporäre
//     Namen) und eindeutige Namen für Basisblöcke (Präfixe wie „wenn_dann“,
//     „schleife_kopf“, „schleife_rumpf“, „schleife_ende“ + Zähler).
//   - Operationen (sinngemäß): Funktion beginnen/beenden, Block beginnen,
//     arithmetische und Vergleichsbefehle, Lade-/Speicherbefehle, Aufrufe,
//     Sprünge, Rückgabe, Konvertierungen (sitofp, fptosi), Zugriff auf
//     Strukturfelder (getelementptr).
//   - „Wert“-Handle: kleine Struktur aus IR-Typtext und Operandentext
//     (Register oder Konstante). Der Generator reicht nur Handles weiter.
//   - String-Konstanten-Pool: gleicher Inhalt → gleiche globale Konstante
//     (Deduplizierung).
//
// ---------------------------------------------------------------------------
// Zusammenspiel mit anderen Komponenten
// ---------------------------------------------------------------------------
//
//   - Wird ausschließlich vom LlvmIrGenerator benutzt.
//   - Symbolnamen erhält er bereits fertig vom Namensmangling; der
//     IrSchreiber prüft nur noch, ob sie in Anführungszeichen gesetzt
//     werden müssen.
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-071 (Wechsel auf LLVM-API würde diese Klasse ersetzen).

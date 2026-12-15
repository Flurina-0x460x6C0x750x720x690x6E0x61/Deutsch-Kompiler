#ifndef IRSCHREIBER_HPP
#define IRSCHREIBER_HPP

/**
 * @file IrSchreiber.hpp
 * @brief Komponente: codegen (intern) – Aufbau von LLVM-IR über die
 *        LLVM-C++-API.
 *
 * Verantwortung:
 *   Kapselt alle Details der LLVM-C++-API (LLVMContext, Module,
 *   IRBuilder), damit der LlvmIrGenerator nur noch „semantische“
 *   Operationen aufruft (z. B. „addiere zwei i64-Werte“, „springe
 *   bedingt“, „rufe Funktion auf“). Das IR entsteht im Speicher und wird
 *   nicht als Text an ein externes Werkzeug übergeben (NFR-01, FF-044).
 *   Der Name „Schreiber“ stammt aus der früheren Planung mit textuellem IR;
 *   eine Textform entsteht nur noch auf Wunsch (Entwickleroption
 *   --llvm-ir, über die Druckfunktion von LLVM).
 *   Unterschiede zwischen den unterstützten LLVM-Versionen (NFR-01) werden
 *   ausschließlich hier ausgeglichen.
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
//   - Besitzt LLVMContext, Module und IRBuilder; liefert das fertige
//     Module an die Werkzeugkette weiter.
//   - Vergibt lesbare Namen für Basisblöcke (Präfixe wie „wenn_dann“,
//     „schleife_kopf“, „schleife_rumpf“, „schleife_ende“ + Zähler); die
//     SSA-Nummerierung übernimmt LLVM.
//   - Operationen (sinngemäß): Funktion beginnen/beenden, Block beginnen,
//     arithmetische und Vergleichsbefehle, Lade-/Speicherbefehle, Aufrufe,
//     Sprünge, Rückgabe, Konvertierungen (sitofp, fptosi), Zugriff auf
//     Strukturfelder (getelementptr).
//   - „Wert“-Handle: dünne Hülle um llvm::Value* (mit Typ). Der Generator
//     reicht nur Handles weiter und sieht keine LLVM-Header.
//   - String-Konstanten-Pool: gleicher Inhalt → gleiche globale Konstante
//     (Deduplizierung).
//
// ---------------------------------------------------------------------------
// Zusammenspiel mit anderen Komponenten
// ---------------------------------------------------------------------------
//
//   - Wird ausschließlich vom LlvmIrGenerator benutzt.
//   - Symbolnamen erhält er bereits fertig vom Namensmangling.
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   Keine (LLVM-C++-API festgelegt durch NFR-01/FF-044).

#endif // IRSCHREIBER_HPP

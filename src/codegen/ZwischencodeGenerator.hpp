#ifndef ZWISCHENCODEGENERATOR_HPP
#define ZWISCHENCODEGENERATOR_HPP
/**
 * @file ZwischencodeGenerator.hpp
 * @brief Übersetzt das semantische Modell in Zwischencode.
 */
#include "Zwischencode.hpp"
#include "deutsch/semantik/Modell.hpp"

namespace deutsch::codegen {

/**
 * @brief Übersetzt das Hauptprogramm und alle davon erreichbaren Funktionen.
 *
 * Namen werden nicht übernommen (REQ-MOD-05). Nie aufgerufene Funktionen
 * fehlen im Ergebnis.
 * @param modell Fehlerfreies Modell.
 * @return Zwischencode; Funktion 0 ist das Hauptprogramm.
 * @throws std::runtime_error wenn das Modell dem Vertrag in Modell.hpp widerspricht.
 */
ZcModul erzeugeZwischencode(const semantik::Modell& modell);

} // namespace deutsch::codegen
#endif // ZWISCHENCODEGENERATOR_HPP

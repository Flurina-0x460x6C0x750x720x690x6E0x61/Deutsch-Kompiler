#ifndef X86CODEGENERATOR_HPP
#define X86CODEGENERATOR_HPP
/**
 * @file X86Codegenerator.hpp
 * @brief Eigener Codegenerator für x86-64 (NFR-01).
 */
#include "Objektmodul.hpp"
#include "Zwischencode.hpp"
#include "deutsch/codegen/Mastertabellen.hpp"

namespace deutsch::codegen {

/**
 * @brief Erzeugt Maschinencode nach der System-V-ABI.
 *
 * Das Ergebnis definiert nur die beiden globalen Symbole deu_hauptprogramm und
 * deu_programmbeschreibung; alle anderen Symbole sind namenlos.
 * @param modul Geprüfter Zwischencode.
 * @param werte Werte-Arrays; leere Arrays ergeben Nullzeiger in der Programmbeschreibung.
 * @return Objektmodul.
 */
Objektmodul erzeugeMaschinencode(const ZcModul& modul, const WerteArrays& werte);

} // namespace deutsch::codegen
#endif // X86CODEGENERATOR_HPP

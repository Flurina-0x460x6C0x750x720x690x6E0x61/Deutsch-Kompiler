#ifndef QUELLPOSITION_HPP
#define QUELLPOSITION_HPP
/**
 * @file Quellposition.hpp
 * @brief Stellen im Quelltext (NFR-02).
 */
#include <compare>
#include <cstdint>

namespace deutsch::quelle {

/** @brief Nummer einer Quelldatei innerhalb der Quellverwaltung. */
using DateiId = std::uint32_t;

/**
 * @brief Stelle im Quelltext.
 *
 * Zeile und Spalte zählen ab 1; Spalten zählen Unicode-Codepoints, ein
 * Tabulator ist eine Spalte (NFR-02).
 */
struct Quellposition {
    DateiId datei = 0;          ///< Datei der Stelle.
    std::uint32_t zeile = 1;    ///< Zeile ab 1.
    std::uint32_t spalte = 1;   ///< Spalte ab 1 in Codepoints.
    /** @brief Vergleicht nach Datei, Zeile und Spalte. */
    auto operator<=>(const Quellposition&) const = default;
};

} // namespace deutsch::quelle
#endif // QUELLPOSITION_HPP

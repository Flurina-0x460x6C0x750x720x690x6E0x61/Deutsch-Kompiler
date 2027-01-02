#ifndef OBJEKTMODUL_HPP
#define OBJEKTMODUL_HPP
/**
 * @file Objektmodul.hpp
 * @brief Maschinencode mit Abschnitten, Symbolen und Relokationen; Eingabe des Linkers.
 */
#include <cstdint>
#include <string>
#include <vector>

namespace deutsch::codegen {

/** @brief Segment, in das ein Abschnitt gehört. */
enum class Segmentart { LESEN, AUSFUEHREN, SCHREIBEN, NULLDATEN };

/** @brief Relokation; die Werte sind die Typen R_X86_64_* der ELF-Spezifikation für x86-64. */
enum class Relokationsart : std::uint32_t { ABSOLUT64 = 1, PC32 = 2, PLT32 = 4, ABSOLUT32 = 10, ABSOLUT32S = 11, PC64 = 24 };

/** @brief Stelle, an der der Linker eine Adresse einsetzt. */
struct Relokation {
    std::uint64_t versatz = 0;       ///< Byteversatz im Abschnitt.
    std::uint32_t symbol = 0;        ///< Index in Objektmodul::symbole.
    std::uint32_t art = 0;           ///< Wert aus Relokationsart; andere Werte lehnt der Linker ab.
    std::int64_t summand = 0;        ///< Summand.
};

/** @brief Zusammenhängender Speicherbereich. */
struct Abschnitt {
    Segmentart segment = Segmentart::LESEN;     ///< Segment.
    std::uint64_t ausrichtung = 1;              ///< Zweierpotenz.
    std::string inhalt;                         ///< Bytes; leer bei NULLDATEN.
    std::uint64_t groesse = 0;                  ///< Größe im Speicher; außer bei NULLDATEN gleich der Länge des Inhalts.
    std::vector<Relokation> relokationen;       ///< Relokationen.
};

/** @brief Bezug eines Symbols. */
enum class Symbolort { UNDEFINIERT, ABSCHNITT, ABSOLUT, GEMEINSAM };

/** @brief Name für eine Adresse. Namen gibt es nur bis zum Linken, nie im erzeugten Programm (REQ-MOD-05). */
struct Symbol {
    std::string name;                               ///< Name; leer bei rein internen Symbolen.
    Symbolort ort = Symbolort::UNDEFINIERT;         ///< Bezug.
    std::uint32_t abschnitt = 0;                    ///< ABSCHNITT: Index in Objektmodul::abschnitte.
    std::uint64_t wert = 0;                         ///< Versatz im Abschnitt, absoluter Wert bzw. bei GEMEINSAM die Ausrichtung.
    std::uint64_t groesse = 0;                      ///< GEMEINSAM: Größe.
    bool istGlobal = false;                         ///< Für andere Module sichtbar.
    bool istSchwach = false;                        ///< Schwaches Symbol: weicht einer starken Definition, undefiniert ist es 0.
};

/** @brief Ein Objektmodul. */
struct Objektmodul {
    std::vector<Abschnitt> abschnitte;   ///< Abschnitte.
    std::vector<Symbol> symbole;         ///< Symbole.
};

} // namespace deutsch::codegen
#endif // OBJEKTMODUL_HPP

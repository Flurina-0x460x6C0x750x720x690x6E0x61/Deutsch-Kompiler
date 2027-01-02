#ifndef MASTERTABELLEN_HPP
#define MASTERTABELLEN_HPP
/**
 * @file Mastertabellen.hpp
 * @brief Liest die Master-Tabellen und erzeugt die Werte-Arrays (REQ-SEM-03).
 */
#include <cstdint>
#include <string>
#include <vector>

#include "deutsch/diagnose/DiagnoseSammler.hpp"
#include "deutsch_laufzeit/Zahl.hpp"

namespace deutsch::codegen {

/** @brief Anzahl der Einträge jeder Master-Tabelle. */
inline constexpr std::size_t MASTERTABELLE_EINTRAEGE = 250001;

/** @brief Fertige Werte-Arrays; bei einem Fehler beide leer. */
struct WerteArrays {
    std::vector<deu::Ganzzahl> ganzzahlen;   ///< Werte der Ganzzahl-Tabelle in Zyklusreihenfolge ab dem Startindex.
    std::vector<deu::Kommazahl> brueche;     ///< Werte der Gleitkomma-Tabelle in Zyklusreihenfolge ab dem Startindex.
};

/**
 * @brief Prüft beide Master-Tabellen und erzeugt die Werte-Arrays.
 *
 * Geprüft und gemeldet wird in der Reihenfolge aus REQ-SEM-03, zuerst die
 * Ganzzahl-Tabelle.
 * @param ordner Ordner mit Mastertabelle_Ganzzahl.txt und Mastertabelle_Gleitkommazahl.txt.
 * @param startwert Zeitabhängiger Wert; Startindex ist startwert mod 250001.
 * @param sammler Erhält die Fehler.
 * @return Je 250001 Werte oder leere Arrays, wenn ein Fehler gemeldet wurde.
 */
WerteArrays erzeugeWerteArrays(const std::string& ordner, std::uint64_t startwert, diagnose::DiagnoseSammler& sammler);

} // namespace deutsch::codegen
#endif // MASTERTABELLEN_HPP

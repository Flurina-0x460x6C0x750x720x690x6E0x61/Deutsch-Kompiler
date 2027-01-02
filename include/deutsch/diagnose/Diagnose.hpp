#ifndef DIAGNOSE_HPP
#define DIAGNOSE_HPP
/**
 * @file Diagnose.hpp
 * @brief Datenmodell einer Meldung des Kompilers (NFR-03, NFR-04).
 */
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "deutsch/diagnose/Fehlercodes.hpp"
#include "deutsch/diagnose/Fehlermeldungen.hpp"
#include "deutsch/quelle/Quellposition.hpp"

namespace deutsch::diagnose {

/** @brief Schwere einer Meldung (NFR-03). */
enum class Schwere { FEHLER, WARNUNG, HINWEIS };

/**
 * @brief Werte für die Platzhalter einer Vorlage.
 *
 * Der Name steht ohne spitze Klammern und genau so, wie er in der Vorlage
 * steht, z. B. {"Name", "Anna"} für <Name>.
 */
using Argumente = std::vector<std::pair<std::string_view, std::string>>;

/** @brief Eine fertige Meldung. */
struct Diagnose {
    Schwere schwere = Schwere::FEHLER;                 ///< Schwere laut Präfix der Vorlage.
    std::string_view vorlage;                          ///< Makro aus Fehlermeldungen.hpp; kennzeichnet die Meldung.
    int fehlercode = 0;                                ///< Interner Fehlercode (NFR-04), 0 bei Warnungen und Hinweisen.
    std::optional<quelle::Quellposition> stelle;       ///< Stelle im Quelltext, falls vorhanden.
    std::string text;                                  ///< Vollständiger Text einschließlich Präfix und Stelle.
};

/**
 * @brief Ersetzt Platzhalter einer Vorlage.
 *
 * Jedes Vorkommen von <Name> wird durch den zugehörigen Wert ersetzt.
 * Eingesetzte Werte werden nicht erneut ausgewertet. Platzhalter ohne
 * Argument bleiben unverändert stehen.
 * @param vorlage Text mit Platzhaltern.
 * @param argumente Namen und Werte.
 * @return Text mit eingesetzten Werten.
 */
std::string setzeEin(std::string_view vorlage, const Argumente& argumente);

/**
 * @brief Bestimmt die Schwere am Präfix einer Vorlage.
 * @param vorlage Makro aus Fehlermeldungen.hpp.
 * @return FEHLER bei "[FEHLER]:", WARNUNG bei "[WARNUNG]:", HINWEIS bei "[HINWEIS]:", sonst FEHLER (auch "[LAUFZEITFEHLER]:").
 */
Schwere schwereVon(std::string_view vorlage);

/**
 * @brief Liefert den internen Fehlercode einer Fehlervorlage (NFR-04).
 * @param vorlage Makro aus Fehlermeldungen.hpp.
 * @return Code in der Familie der Meldung; 0 bei Warnungen und Hinweisen;
 *         FEHLERCODE_ALLGEMEINER_KOMPILIERFEHLER bei einer unbekannten Fehlervorlage
 *         und bei den Meldungen zu den Master-Tabellen (REQ-SEM-03).
 */
int fehlercodeVon(std::string_view vorlage);

/**
 * @brief Bildet einen internen Fehlercode auf den Exit-Code seiner Familie ab (NFR-04).
 * @param fehlercode Interner Code (0, 1 oder 100–799).
 * @return Exit-Code 0 bis 8; 1 bei einem Code außerhalb aller Familien.
 */
int exitCodeVon(int fehlercode);

} // namespace deutsch::diagnose
#endif // DIAGNOSE_HPP

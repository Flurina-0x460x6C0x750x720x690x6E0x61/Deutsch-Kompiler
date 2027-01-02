/**
 * @file Diagnose.cpp
 * @brief Einsetzen von Werten in Meldungsvorlagen.
 */
#include "deutsch/diagnose/Diagnose.hpp"

namespace deutsch::diagnose {

/**
 * @brief Ersetzt Platzhalter einer Vorlage.
 * @param vorlage Text mit Platzhaltern.
 * @param argumente Namen (ohne spitze Klammern) und Werte.
 * @return Text mit eingesetzten Werten; Platzhalter ohne Argument bleiben stehen.
 */
std::string setzeEin(std::string_view vorlage, const Argumente& argumente) {
    std::string ergebnis;
    std::size_t i = 0;
    while (i < vorlage.size()) {
        bool ersetzt = false;
        if (vorlage[i] == '<') {
            const std::string_view rest = vorlage.substr(i + 1);
            for (const auto& [name, wert] : argumente) {
                if (rest.size() > name.size() && rest.starts_with(name) && rest[name.size()] == '>') {
                    ergebnis += wert;
                    i += name.size() + 2;
                    ersetzt = true;
                    break;
                }
            }
        }
        if (!ersetzt) {
            ergebnis += vorlage[i];
            ++i;
        }
    }
    return ergebnis;
}

/**
 * @brief Bestimmt die Schwere am Präfix einer Vorlage.
 * @param vorlage Makro aus Fehlermeldungen.hpp.
 * @return WARNUNG oder HINWEIS beim jeweiligen Präfix, sonst FEHLER (auch bei Laufzeitfehlern).
 */
Schwere schwereVon(std::string_view vorlage) {
    if (vorlage.starts_with("[WARNUNG]:")) {
        return Schwere::WARNUNG;
    }
    if (vorlage.starts_with("[HINWEIS]:")) {
        return Schwere::HINWEIS;
    }
    return Schwere::FEHLER;
}

} // namespace deutsch::diagnose

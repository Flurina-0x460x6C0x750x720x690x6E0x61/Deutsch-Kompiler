#ifndef KOMMANDOZEILE_HPP
#define KOMMANDOZEILE_HPP
/**
 * @file Kommandozeile.hpp
 * @brief Auswertung der Kommandozeile (REQ-CLI-01 bis REQ-CLI-05).
 */
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace deutsch::treiber {

/** @brief Was der Kompiler tun soll. */
enum class Aktion { KOMPILIEREN, HILFE, VERSION };

/** @brief Ausgewertete Kommandozeile. */
struct Aufrufkonfiguration {
    Aktion aktion = Aktion::KOMPILIEREN;   ///< Aktion.
    std::vector<std::string> dateien;      ///< Quelldateien in der übergebenen Reihenfolge; die erste ist das Hauptprogramm.
    std::string zielordner = ".";          ///< Ordner für das erzeugte Programm.
    std::string programmname;              ///< Name des erzeugten Programms; ohne --Name der Dateiname des Hauptprogramms ohne Endung.
};

/**
 * @brief Wertet die Argumente aus.
 *
 * --Hilfe/-h und --Version/-v gelten an jeder Stelle, das erste davon gewinnt.
 * Falsch sind: keine Quelldatei, unbekannte oder doppelte Optionen, Optionen
 * ohne Wert und ein Programmname, der leer, "." oder ".." ist oder "/" enthält.
 * @param argumente Argumente ohne den Programmnamen.
 * @return Konfiguration oder nullopt bei falschen oder fehlenden Argumenten.
 */
std::optional<Aufrufkonfiguration> werteAus(const std::vector<std::string>& argumente);

/** @brief Liefert den Hilfetext aus REQ-CLI-03. @return Text mit Zeilenumbruch am Ende. */
std::string_view hilfetext();

} // namespace deutsch::treiber
#endif // KOMMANDOZEILE_HPP

#ifndef TREIBER_HPP
#define TREIBER_HPP
/**
 * @file Treiber.hpp
 * @brief Ablauf eines vollständigen Kompilerlaufs.
 */
#include <iosfwd>
#include <string>
#include <vector>

namespace deutsch::treiber {

/**
 * @brief Führt den Kompiler aus.
 *
 * Prüft und parst alle Dateien, sammelt alle Meldungen und gibt sie am Ende
 * gemeinsam aus. Nur ohne Fehler entsteht ein Programm. Fehlende Zielordner
 * werden angelegt; eine übergebene Quelldatei wird nie überschrieben.
 * @param argumente Argumente ohne den Programmnamen.
 * @param standardausgabe Ziel für Hinweise, Version und verlangten Hilfetext.
 * @param fehlerausgabe Ziel für Fehler, Warnungen und den Hilfetext bei falschen Argumenten.
 * @param tabellenordner Ordner der Master-Tabellen.
 * @return Exit-Code nach NFR-04.
 */
int fuehreAus(const std::vector<std::string>& argumente, std::ostream& standardausgabe, std::ostream& fehlerausgabe,
              const std::string& tabellenordner);

/**
 * @brief Sucht den Ordner der Master-Tabellen.
 * @return Ordner "../share/deutsch" neben der Programmdatei des Kompilers, wenn er existiert, sonst der Ordner
 *         der Programmdatei, wenn dort eine Tabelle liegt, sonst der Quellordner des Projekts beim Bauen.
 */
std::string findeTabellenordner();

} // namespace deutsch::treiber
#endif // TREIBER_HPP

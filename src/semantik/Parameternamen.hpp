#ifndef PARAMETERNAMEN_HPP
#define PARAMETERNAMEN_HPP
/**
 * @file Parameternamen.hpp
 * @brief Automatische Namen für unbenannte Parameter (REQ-SYN-07).
 */
#include <cstddef>
#include <string>
#include <string_view>

namespace deutsch::semantik {

/** @brief Prüft, ob ein Name in Blacklist.txt steht (ohne Beachtung der Groß- und Kleinschreibung, auch bei Umlauten). @param name Name. @return true bei einem gesperrten Namen. */
bool istGesperrterName(std::string_view name);

/**
 * @brief Liefert den automatisch vergebenen Namen eines Parameters.
 *
 * Folge: A bis Z, Ä, Ö, Ü, ẞ, dann Aa, Ab … nach REQ-SYN-07. Namen aus
 * Blacklist.txt und reservierte Wörter werden übersprungen.
 * @param nummer Nummer des unbenannten Parameters ab 0.
 * @return Name.
 */
std::string automatischerName(std::size_t nummer);

} // namespace deutsch::semantik
#endif // PARAMETERNAMEN_HPP

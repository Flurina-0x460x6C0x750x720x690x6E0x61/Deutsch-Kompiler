#ifndef ABHAENGIGKEITSGRAPH_HPP
#define ABHAENGIGKEITSGRAPH_HPP
/**
 * @file Abhaengigkeitsgraph.hpp
 * @brief Reihenfolge der Dateien nach ihren Einbindungen (REQ-FILE-03, REQ-MOD-10).
 */
#include <cstddef>
#include <vector>

namespace deutsch::module {

/**
 * @brief Sortiert Knoten so, dass Abhängigkeiten zuerst kommen.
 * @param kanten kanten[i] enthält die Knoten, von denen Knoten i abhängt; Zyklen und Selbstkanten sind erlaubt.
 * @return Alle Knoten genau einmal; Knoten eines Zyklus stehen zusammen in aufsteigender Reihenfolge ihrer Nummern,
 *         ebenso voneinander unabhängige Knoten, soweit die Abhängigkeiten es zulassen.
 */
std::vector<std::size_t> sortiereTopologisch(const std::vector<std::vector<std::size_t>>& kanten);

} // namespace deutsch::module
#endif // ABHAENGIGKEITSGRAPH_HPP

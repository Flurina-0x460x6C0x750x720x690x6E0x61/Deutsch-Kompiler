#ifndef VERBFORMEN_HPP
#define VERBFORMEN_HPP
/**
 * @file Verbformen.hpp
 * @brief Pluralformen der Verben aus Synonyme.md (REQ-LEX-09).
 */
#include <string_view>

namespace deutsch::parser {

/**
 * @brief Liefert die 3. Person Plural eines Verbs.
 * @param singular Verb in der 3. Person Singular, wie es in Synonyme.md steht.
 * @return Pluralform ("sagt" → "sagen"); leer bei einem unbekannten Verb.
 */
std::string_view pluralform(std::string_view singular);

} // namespace deutsch::parser
#endif // VERBFORMEN_HPP

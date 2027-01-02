#ifndef DIALOGANALYSE_HPP
#define DIALOGANALYSE_HPP
/**
 * @file DialogAnalyse.hpp
 * @brief Erkennt die erfragte Rechnung in einer Frage (REQ-SEM-01, Synonyme.md Abschnitt 9).
 */
#include <optional>

#include "deutsch/ast/Ast.hpp"

namespace deutsch::semantik {

/**
 * @brief Bestimmt die in einer Frage verlangte Rechenoperation.
 *
 * Eine Rechnung in einem Platzhalter gibt die Operation an. Sonst zählen die
 * Fragewörter der festen Textteile. Produkt und Quotient haben Vorrang vor
 * Summe und Differenz; bei gleichrangigen Operationen gilt die zuerst genannte
 * (REQ-SEM-01, Synonyme.md, Abschnitt 9).
 * @param frage Fragetext.
 * @return Operation ("A op B" mit A = Frager, B = Gefragter) oder nullopt, wenn keine hervorgeht.
 */
std::optional<ast::Rechenart> erfragteOperation(const ast::TextAusdruck& frage);

} // namespace deutsch::semantik
#endif // DIALOGANALYSE_HPP

#ifndef ASTAUSGABE_HPP
#define ASTAUSGABE_HPP
/**
 * @file AstAusgabe.hpp
 * @brief Textdarstellung des AST für Tests.
 */
#include <string>

#include "deutsch/ast/Ast.hpp"

namespace deutsch::ast {

/**
 * @brief Stellt ein Programm als eingerückten Text dar.
 *
 * Je Anweisung eine Zeile, Kinder mit zwei Leerzeichen eingerückt; stabil für
 * Vergleiche in Tests. Enthält alle Daten der Knoten, aber keine Stellen.
 * @param programm Programm.
 * @return Text mit Zeilenumbruch am Ende jeder Zeile; leer ohne Anweisungen.
 */
std::string alsText(const Programm& programm);

/** @brief Stellt einen Ausdruck in einer Zeile dar, z. B. "(Emma + 2)". @param ausdruck Ausdruck. @return Text. */
std::string alsText(const Ausdruck& ausdruck);

/** @brief Stellt eine Bedingung in einer Zeile dar. @param bedingung Bedingung. @return Text. */
std::string alsText(const Bedingung& bedingung);

} // namespace deutsch::ast
#endif // ASTAUSGABE_HPP

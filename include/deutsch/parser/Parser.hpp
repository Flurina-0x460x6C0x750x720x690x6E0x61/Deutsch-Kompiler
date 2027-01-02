#ifndef PARSER_HPP
#define PARSER_HPP
/**
 * @file Parser.hpp
 * @brief Syntaxanalyse (Spezifikation 3.2, 3.3, Synonyme.md).
 */
#include "deutsch/ast/Ast.hpp"
#include "deutsch/diagnose/DiagnoseSammler.hpp"
#include "deutsch/quelle/Quelldatei.hpp"

namespace deutsch::parser {

/**
 * @brief Parst eine Quelldatei vollständig.
 *
 * Sammelt alle lexikalischen und syntaktischen Meldungen und setzt nach einem
 * Fehler beim nächsten Satz fort. Text hinter "Das Programm endet hier." bzw.
 * "Die Funktion endet hier." wird ignoriert und führt zu keiner Meldung
 * (REQ-SEM-07). Den fehlenden Endpunkt und leere Dateien meldet der Parser
 * nicht, weil er die Rolle der Datei nicht kennt.
 * @param datei Quelldatei.
 * @param sammler Erhält die Meldungen.
 * @return Programm; nicht parsbare Sätze stehen als FEHLER-Knoten darin.
 */
ast::Programm parseDatei(const quelle::Quelldatei& datei, diagnose::DiagnoseSammler& sammler);

} // namespace deutsch::parser
#endif // PARSER_HPP

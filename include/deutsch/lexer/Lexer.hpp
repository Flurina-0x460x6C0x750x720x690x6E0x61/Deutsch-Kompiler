#ifndef LEXER_HPP
#define LEXER_HPP
/**
 * @file Lexer.hpp
 * @brief Lexikalische Analyse (REQ-LEX-01 bis REQ-LEX-07, REQ-FILE-05).
 */
#include <string_view>

#include "deutsch/diagnose/DiagnoseSammler.hpp"
#include "deutsch/lexer/Token.hpp"

namespace deutsch::lexer {

/**
 * @brief Zerlegt einen Text in Token.
 *
 * Anmerkungen (REQ-LEX-07) erzeugen kein Token. Gemeldet werden: verbotene
 * Zeichen, überzählige Leerzeichen, Tabulatoren, nicht geschlossene
 * Anführungszeichen und Zahlen mit mehreren Kommas. Zitate werden nicht
 * ausgewertet; ihren Inhalt deutet der Parser (Abschnitt 3.3). Ein mit "\"
 * geschütztes Anführungszeichen beendet ein Zitat nicht.
 * @param text Ganzer Dateiinhalt oder Inhalt eines Blocks.
 * @param anfang Stelle des ersten Zeichens im Quelltext.
 * @param sammler Dient nur zum Erzeugen der Meldungstexte; es wird nichts aufgenommen.
 * @return Token und vorgemerkte Meldungen.
 */
Lexergebnis lexe(std::string_view text, quelle::Quellposition anfang, const diagnose::DiagnoseSammler& sammler);

} // namespace deutsch::lexer
#endif // LEXER_HPP

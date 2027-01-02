#ifndef SATZ_HPP
#define SATZ_HPP
/**
 * @file Satz.hpp
 * @brief Sicht auf die Token eines Satzes und einfache Wortprüfungen.
 */
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "deutsch/lexer/Token.hpp"

namespace deutsch::parser {

using lexer::Token;
using lexer::TokenArt;

/** @brief Halboffener Bereich von Tokenindizes. */
struct Bereich {
    std::size_t anfang = 0;   ///< Erstes Token.
    std::size_t ende = 0;     ///< Hinter dem letzten Token.
    /** @brief Liefert die Anzahl der Token. @return Anzahl. */
    std::size_t laenge() const { return ende - anfang; }
};

/** @brief Token eines Blocks zusammen mit dem Satzanfang, auf den sich die Großschreibung bezieht. */
struct Satz {
    const std::vector<Token>* token = nullptr;   ///< Alle Token des Blocks.
    std::size_t satzanfang = 0;                  ///< Index des ersten Worts im Satz.
    bool nachsichtig = false;                    ///< Zweiter Versuch: nimmt verbotene und kleingeschriebene Namen an, damit
                                                 ///< die genaue Meldung statt eines allgemeinen Syntaxfehlers erscheint.
    bool inFunktion = false;                     ///< In einem Funktionskörper: Dort gilt zusätzlich EBNF function_arith.
    /** @brief Liefert ein Token. @param i Index. @return Token. */
    const Token& operator[](std::size_t i) const { return (*token)[i]; }
};

/** @brief Prüft, ob ein Token ein bestimmtes Wort ist; am Satzanfang zählt der große Anfangsbuchstabe nicht (REQ-LEX-01a). @param s Satz. @param i Index. @param wort Wort wie in der Phrase. @return true bei Gleichheit. */
bool istWort(const Satz& s, std::size_t i, std::string_view wort);
/** @brief Liefert ein Wort in der Schreibweise der Phrasen. @param s Satz. @param i Index. @return Text, am Satzanfang mit kleinem Anfangsbuchstaben. */
std::string phrasenwort(const Satz& s, std::size_t i);
/** @brief Prüft auf einen Artikel. @param s Satz. @param i Index. @return true bei einem Artikel. */
bool istArtikel(const Satz& s, std::size_t i);
/** @brief Prüft auf ein Pronomen, auch in den Beugungsformen "ihre", "seine", "ihn" … (REQ-LEX-02). @param s Satz. @param i Index. @return true bei einem Pronomen. */
bool istPronomen(const Satz& s, std::size_t i);
/** @brief Prüft auf ein besitzanzeigendes Pronomen ("ihren", "sein" …). @param s Satz. @param i Index. @return true, wenn es eines ist. */
bool istBesitzpronomen(const Satz& s, std::size_t i);
/** @brief Prüft auf ein Pronomen, das allein Subjekt sein kann ("er", "sie", "es"). @param s Satz. @param i Index. @return true, wenn es eines ist. */
bool istPersonalpronomen(const Satz& s, std::size_t i);
/** @brief Prüft auf einen Bezeichner (REQ-LEX-01) ohne Beachtung reservierter Wörter. @param text Text. @return true bei einem gültigen Aufbau. */
bool hatBezeichnerform(std::string_view text);
/** @brief Prüft, ob an der Stelle ein Name stehen kann, auch ein qualifizierter (REQ-MOD-05). @param s Satz. @param i Index. @return true bei einem Namen. */
bool istName(const Satz& s, std::size_t i);
/** @brief Prüft, ob an der Stelle ein Feldname stehen kann; Wertnomen sind erlaubt (REQ-LEX-01). @param s Satz. @param i Index. @return true bei einem Feldnamen. */
bool istFeldname(const Satz& s, std::size_t i);
/** @brief Prüft auf ein Zahl-Literal oder Zahlwort. @param s Satz. @param i Index. @return true bei einer Zahl. */
bool istZahl(const Satz& s, std::size_t i);
/** @brief Prüft, ob ein Subjekt im Plural steht ("X und Y", "die zwei", "beide"). @param s Satz. @param b Bereich des Subjekts. @return true im Plural. */
bool istPlural(const Satz& s, Bereich b);

} // namespace deutsch::parser
#endif // SATZ_HPP

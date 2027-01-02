#ifndef TOKEN_HPP
#define TOKEN_HPP
/**
 * @file Token.hpp
 * @brief Token zwischen Lexer und Parser.
 */
#include <cstddef>
#include <string>
#include <vector>

#include "deutsch/diagnose/Diagnose.hpp"
#include "deutsch/quelle/Quellposition.hpp"

namespace deutsch::lexer {

/** @brief Art eines Tokens. */
enum class TokenArt {
    WORT_GROSS,     ///< Wort nach REQ-LEX-01 (Großbuchstabe, dann Kleinbuchstaben, Ziffern, "_").
    WORT_KLEIN,     ///< Wort mit kleinem Anfangsbuchstaben, auch Ordinalzahlen wie "13ten".
    ZAHL,           ///< Zahl-Literal (REQ-LEX-03), auch mit direkt davorstehendem Minus.
    ZITAT,          ///< Inhalt zwischen zwei zusammengehörenden Anführungszeichen, roh.
    DATEINAME,      ///< FILE_TOKEN: Folge mit innerem Punkt oder Pfad (REQ-LEX-05); auch qualifizierte Namen.
    PUNKT,          ///< Statement-Terminator (REQ-LEX-04).
    KOMMA, DOPPELPUNKT, PLUS, MINUS, STERN, SCHRAEGSTRICH,
    KLAMMER_AUF, KLAMMER_ZU, SPITZ_AUF, SPITZ_ZU, ECKIG_AUF, ECKIG_ZU,
    EINHEIT,        ///< Währungssymbol bzw. -kürzel oder Einheit direkt an einer Zahl ("5km", "5000€").
    DATEIENDE,      ///< Ende des gelexten Texts.
    FEHLER          ///< Nicht verwertbares Zeichen oder nicht geschlossenes Zitat; ist schon gemeldet.
};

/** @brief Die sechs Arten von Anführungszeichen (Abschnitt 3.3). */
enum class Zitatart { DOPPELT, EINFACH, AKUT, GRAVIS, DEUTSCH, GUILLEMET };

/** @brief Ein Token. */
struct Token {
    TokenArt art = TokenArt::DATEIENDE;      ///< Art.
    std::string text;                        ///< Quelltext des Tokens; bei ZITAT der rohe Inhalt ohne Anführungszeichen,
                                             ///< bei ZAHL das Literal ohne überzählige Kommas, bei DATEINAME mit "\ " als Leerzeichen.
    std::string original;                    ///< Quelltext genau wie geschrieben (bei ZITAT mit Anführungszeichen).
    quelle::Quellposition anfang;            ///< Stelle des ersten Zeichens.
    quelle::Quellposition inhaltsanfang;     ///< Nur ZITAT: Stelle hinter dem öffnenden Anführungszeichen.
    Zitatart zitatart = Zitatart::DOPPELT;   ///< Nur ZITAT.
    bool istKommazahl = false;               ///< Nur ZAHL: Typ double nach REQ-LEX-03.
    bool leerraumDavor = false;              ///< Vor dem Token steht Leerraum oder es ist das erste.
    bool zeileDavor = false;                 ///< Vor dem Token steht mindestens ein Zeilenumbruch.
};

/** @brief Ergebnis eines Lexerlaufs. */
struct Lexergebnis {
    std::vector<Token> token;                    ///< Alle Token, zuletzt DATEIENDE.
    std::vector<diagnose::Diagnose> meldungen;   ///< Vorgemerkte Meldungen mit Stelle, nach Stelle sortiert; der Parser
                                                 ///< übernimmt nur die aus nicht ignoriertem Text (REQ-SEM-07).
};

} // namespace deutsch::lexer
#endif // TOKEN_HPP

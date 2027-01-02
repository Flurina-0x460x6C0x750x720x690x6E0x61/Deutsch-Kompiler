/**
 * @file Parameternamen.cpp
 * @brief Automatische Namen für unbenannte Parameter (REQ-SYN-07).
 */
#include "Parameternamen.hpp"

#include <algorithm>
#include <array>
#include <unordered_set>
#include <vector>

#include "deutsch/lexer/Wortschatz.hpp"
#include "deutsch/quelle/Utf8.hpp"

namespace deutsch::semantik {

/** @brief Liefert den eingebetteten Inhalt von Blacklist.txt (erzeugt von cmake/Einbetten.cmake). @return UTF-8-Text, ein Name je Zeile. */
std::string_view eingebetteteBlacklist();

namespace {

constexpr std::size_t BUCHSTABEN = 30;
constexpr std::array<std::string_view, BUCHSTABEN> GROSS = {
    "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M", "N", "O",
    "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z", "Ä", "Ö", "Ü", "ẞ"};
constexpr std::array<std::string_view, BUCHSTABEN> KLEIN = {
    "a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "o",
    "p", "q", "r", "s", "t", "u", "v", "w", "x", "y", "z", "ä", "ö", "ü", "ß"};

/** @brief Schreibt alle deutschen Buchstaben klein. @param text UTF-8-Text. @return Text in Kleinbuchstaben; andere Zeichen unverändert. */
std::string kleingeschrieben(std::string_view text) {
    std::string ergebnis;
    for (std::size_t i = 0; i < text.size();) {
        const quelle::Zeichen zeichen = quelle::dekodiere(text, i);
        ergebnis += quelle::mitKleinemAnfang(text.substr(i, zeichen.laenge));
        i += zeichen.laenge;
    }
    return ergebnis;
}

/** @brief Liefert alle gesperrten Namen in Kleinbuchstaben. @return Menge; leere Zeilen und Leerraum am Rand sind entfernt. */
const std::unordered_set<std::string>& gesperrteNamen() {
    static const std::unordered_set<std::string> namen = [] {
        std::unordered_set<std::string> menge;
        std::string_view rest = eingebetteteBlacklist();
        while (!rest.empty()) {
            const std::size_t ende = std::min(rest.find('\n'), rest.size());
            std::string_view zeile = rest.substr(0, ende);
            rest.remove_prefix(std::min(ende + 1, rest.size()));
            constexpr std::string_view LEERRAUM = " \t\r";
            const std::size_t anfang = zeile.find_first_not_of(LEERRAUM);
            if (anfang != std::string_view::npos) {
                zeile = zeile.substr(anfang, zeile.find_last_not_of(LEERRAUM) - anfang + 1);
                menge.insert(kleingeschrieben(zeile));
            }
        }
        return menge;
    }();
    return namen;
}

/** @brief Bildet den Namen an einer Stelle der lückenlosen Folge A … ẞ, Aa … ẞß, Aaa … @param stelle Stelle ab 0. @return Name. */
std::string nameAnStelle(std::size_t stelle) {
    std::size_t laenge = 1;
    std::size_t anzahl = BUCHSTABEN;
    while (stelle >= anzahl) {
        stelle -= anzahl;
        anzahl *= BUCHSTABEN;
        ++laenge;
    }
    std::string name;
    for (std::size_t i = 1; i < laenge; ++i) {
        name.insert(0, KLEIN[stelle % BUCHSTABEN]);
        stelle /= BUCHSTABEN;
    }
    name.insert(0, GROSS[stelle]);
    return name;
}

} // namespace

/** @brief Prüft, ob ein Name in Blacklist.txt steht. @param name Name; Groß- und Kleinschreibung egal. @return true bei einem gesperrten Namen. */
bool istGesperrterName(std::string_view name) {
    return gesperrteNamen().contains(kleingeschrieben(name));
}

/** @brief Liefert den automatisch vergebenen Namen eines Parameters. @param nummer Nummer des unbenannten Parameters ab 0. @return Name ohne gesperrte und reservierte Wörter. */
std::string automatischerName(std::size_t nummer) {
    // Schon ermittelte Namen bleiben erhalten, damit viele Parameter nicht jedes Mal von vorne gezählt werden.
    static std::vector<std::string> namen;
    static std::size_t naechsteStelle = 0;
    while (namen.size() <= nummer) {
        std::string name = nameAnStelle(naechsteStelle);
        ++naechsteStelle;
        if (!istGesperrterName(name) && !lexer::reservierteWortart(name)) {
            namen.push_back(std::move(name));
        }
    }
    return namen[nummer];
}

} // namespace deutsch::semantik

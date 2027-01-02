/**
 * @file Satz.cpp
 * @brief Einfache Wortprüfungen auf Token.
 */
#include "Satz.hpp"

#include <algorithm>
#include <array>

#include "deutsch/lexer/Wortschatz.hpp"
#include "deutsch/quelle/Utf8.hpp"

namespace deutsch::parser {
namespace {

/** @brief Prüft, ob ein Token ein Wort in der am Ort erlaubten Schreibweise ist. @param s Satz. @param i Index. @return true bei kleinem Wort oder am Satzanfang auch großem. */
bool istKleinesWort(const Satz& s, std::size_t i) {
    return s[i].art == TokenArt::WORT_KLEIN || (i == s.satzanfang && s[i].art == TokenArt::WORT_GROSS);
}

} // namespace

bool istWort(const Satz& s, std::size_t i, std::string_view wort) {
    const Token& t = s[i];
    if (t.art != TokenArt::WORT_KLEIN && t.art != TokenArt::WORT_GROSS) {
        return false;
    }
    return t.text == wort || (i == s.satzanfang && quelle::mitKleinemAnfang(t.text) == wort);
}

std::string phrasenwort(const Satz& s, std::size_t i) {
    return i == s.satzanfang ? quelle::mitKleinemAnfang(s[i].text) : std::string(s[i].text);
}

bool istArtikel(const Satz& s, std::size_t i) { return istKleinesWort(s, i) && lexer::istArtikel(phrasenwort(s, i)); }

bool istPronomen(const Satz& s, std::size_t i) {
    return istPersonalpronomen(s, i) || istBesitzpronomen(s, i) ||
           (istKleinesWort(s, i) && lexer::istPronomen(phrasenwort(s, i))) || istWort(s, i, "ihn") || istWort(s, i, "ihm");
}

bool istBesitzpronomen(const Satz& s, std::size_t i) {
    // Annahme: REQ-LEX-02 nennt die Pronomen nur beispielhaft; "ihre", "seine" usw. gehören dazu ("Anna sagt ihre Größe").
    static constexpr std::array<std::string_view, 12> FORMEN = {"ihr",  "ihre",  "ihren",  "ihrem",  "ihres",  "ihrer",
                                                                "sein", "seine", "seinen", "seinem", "seines", "seiner"};
    return istKleinesWort(s, i) && std::find(FORMEN.begin(), FORMEN.end(), phrasenwort(s, i)) != FORMEN.end();
}

bool istPersonalpronomen(const Satz& s, std::size_t i) {
    return istWort(s, i, "er") || istWort(s, i, "sie") || istWort(s, i, "es");
}

bool hatBezeichnerform(std::string_view text) {
    std::size_t stelle = 0;
    while (stelle < text.size()) {
        const quelle::Zeichen z = quelle::dekodiere(text, stelle);
        const bool erlaubt = stelle == 0 ? quelle::istGrossbuchstabe(z.wert)
                                         : quelle::istKleinbuchstabe(z.wert) || z.wert == U'_' ||
                                               (z.wert >= U'0' && z.wert <= U'9');
        if (!erlaubt) {
            return false;
        }
        stelle += z.laenge;
    }
    return !text.empty();
}

bool istName(const Satz& s, std::size_t i) {
    const Token& t = s[i];
    if (t.art == TokenArt::DATEINAME) {
        std::string_view rest = t.text;
        while (true) {
            const std::size_t punkt = rest.find('.');
            if (!hatBezeichnerform(rest.substr(0, punkt))) {
                return false;
            }
            if (punkt == std::string_view::npos) {
                return true;
            }
            rest.remove_prefix(punkt + 1);
        }
    }
    if (t.art == TokenArt::WORT_GROSS) {
        return s.nachsichtig || !lexer::reservierteWortart(t.text);
    }
    return s.nachsichtig && i == s.satzanfang && t.art == TokenArt::WORT_KLEIN && !istArtikel(s, i) && !istPronomen(s, i);
}

bool istFeldname(const Satz& s, std::size_t i) {
    const Token& t = s[i];
    if (t.art != TokenArt::WORT_GROSS) {
        return false;
    }
    const auto wortart = lexer::reservierteWortart(t.text);
    return s.nachsichtig || !wortart || *wortart == lexer::Wortart::WERTNOMEN;
}

bool istZahl(const Satz& s, std::size_t i) {
    return s[i].art == TokenArt::ZAHL ||
           ((s[i].art == TokenArt::WORT_KLEIN || i == s.satzanfang) && lexer::zahlwortwert(phrasenwort(s, i)).has_value());
}

bool istPlural(const Satz& s, Bereich b) {
    if (istWort(s, b.anfang, "beide")) {
        return true;
    }
    for (std::size_t i = b.anfang; i < b.ende; ++i) {
        // Am Anfang wäre "Und" ein (verbotener) Name, kein Bindewort.
        if ((i > b.anfang && istWort(s, i, "und")) || (i == b.anfang + 1 && istWort(s, i, "zwei"))) {
            return true;
        }
    }
    return false;
}

} // namespace deutsch::parser

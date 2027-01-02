/**
 * @file Phrasenabgleich.cpp
 * @brief Übersetzen und Abgleichen der Muster mit begrenztem Backtracking.
 */
#include "Phrasenabgleich.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "Verbformen.hpp"
#include "deutsch/lexer/Wortschatz.hpp"

namespace deutsch::parser {
namespace {

using Enden = std::vector<std::size_t>;
/** @brief Wird mit dem Ende eines Teilabgleichs aufgerufen; true beendet die Suche. */
using Fortsetzung = std::function<bool(std::size_t)>;

/** @brief Schreibweise der Teilarten in Mustern. */
struct Teilname {
    std::string_view name;   ///< Kürzel im Muster.
    Teilart art;             ///< Art.
};
constexpr Teilname TEILNAMEN[] = {{"S", Teilart::SUBJEKT},       {"Q", Teilart::AENDERUNGSZIEL}, {"T", Teilart::ZUWEISUNGSZIEL}, {"N", Teilart::NAME},
                                  {"B", Teilart::BEZEICHNER},    {"M", Teilart::MODULNAME},      {"FN", Teilart::FELDNAME},
                                  {"W", Teilart::WERT},          {"OP", Teilart::OPERAND},       {"C", Teilart::RECHNUNG},
                                  {"L", Teilart::ZAHL},          {"P", Teilart::POSITION},       {"O", Teilart::ORDINALZAHL},
                                  {"E", Teilart::EINHEIT},       {"K", Teilart::WERTNOMEN},      {"I", Teilart::AUSGABEINHALT},
                                  {"Z", Teilart::ZEICHENKETTE},  {"ZN", Teilart::TEXT_ODER_NAME}, {"D", Teilart::DATEI},
                                  {"ART", Teilart::ARTIKEL},     {"R", Teilart::ARGUMENTE},      {"LL", Teilart::WERTELISTE},
                                  {"LU", Teilart::SUMMANDEN},    {"RF", Teilart::FELDANGABE},    {"EL", Teilart::ELEMENT},
                                  {"X", Teilart::LISTENNAME},    {"ER", Teilart::ERGEBNIS},      {"DR", Teilart::DIES_ERGEBNIS},
                                  {"V", Teilart::VERGLEICHSWORT}, {"REST", Teilart::REST}};

/** @brief Übersetzt einen Satzteil "{W:a}". @param text Text zwischen den Klammern. @return Musterteil. */
Musterteil uebersetzeFang(std::string_view text) {
    Musterteil teil;
    teil.art = Musterteil::Art::FANG;
    const std::size_t doppelpunkt = text.find(':');
    const std::string_view name = text.substr(0, doppelpunkt);
    const auto* treffer = std::find_if(std::begin(TEILNAMEN), std::end(TEILNAMEN), [&](const Teilname& t) { return t.name == name; });
    if (treffer == std::end(TEILNAMEN)) {
        throw std::logic_error("unbekannter Satzteil im Muster: " + std::string(text));
    }
    teil.teilart = treffer->art;
    teil.buchstabe = doppelpunkt == std::string_view::npos ? static_cast<char>(name.front() - 'A' + 'a') : text[doppelpunkt + 1];
    return teil;
}

/** @brief Übersetzt einen Teil ohne Klammern. @param text Teil. @return Musterteil. */
Musterteil uebersetzeTeil(std::string_view text) {
    Musterteil teil;
    static constexpr std::pair<std::string_view, TokenArt> ZEICHEN[] = {{",", TokenArt::KOMMA},
                                                                        {":", TokenArt::DOPPELPUNKT},
                                                                        {"*", TokenArt::STERN},
                                                                        {"(", TokenArt::KLAMMER_AUF},
                                                                        {")", TokenArt::KLAMMER_ZU}};
    for (const auto& [zeichen, art] : ZEICHEN) {
        if (text == zeichen) {
            teil.art = Musterteil::Art::ZEICHEN;
            teil.zeichen = art;
            return teil;
        }
    }
    if (text.front() == '{') {
        return uebersetzeFang(text.substr(1, text.size() - 2));
    }
    teil.finit = text.front() == '!' || text.front() == '~';
    teil.numerus = text.front() == '!';
    if (teil.finit) {
        text.remove_prefix(1);
    }
    while (true) {
        const std::size_t strich = text.find('|');
        const std::string_view wort = text.substr(0, strich);
        teil.woerter.emplace_back(wort);
        if (teil.numerus) {
            const std::string_view plural = pluralform(wort);
            if (plural.empty()) {
                throw std::logic_error("Verb ohne Pluralform: " + std::string(wort));
            }
            teil.plural.emplace_back(plural);
        }
        if (strich == std::string_view::npos) {
            return teil;
        }
        text.remove_prefix(strich + 1);
    }
}

/**
 * @brief Übersetzt eine Folge von Teilen bis zu einer schließenden Klammer.
 * @param teile Alle Teile. @param i Nächster Teil; wird weitergezählt.
 * @return Varianten, die mit wahlfreien Teilen zuerst.
 */
std::vector<Muster> uebersetzeFolge(const std::vector<std::string_view>& teile, std::size_t& i) {
    std::vector<Muster> varianten(1);
    for (; i < teile.size() && teile[i] != "]"; ++i) {
        if (teile[i] != "[") {
            const Musterteil teil = uebersetzeTeil(teile[i]);
            for (Muster& v : varianten) {
                v.push_back(teil);
            }
            continue;
        }
        ++i;
        const std::vector<Muster> wahlfrei = uebersetzeFolge(teile, i);
        std::vector<Muster> neu;
        for (const Muster& v : varianten) {
            for (const Muster& w : wahlfrei) {
                neu.push_back(v);
                neu.back().insert(neu.back().end(), w.begin(), w.end());
            }
            neu.push_back(v);
        }
        varianten = std::move(neu);
    }
    return varianten;
}

/** @brief Führt einen Abgleich durch. */
class Abgleich {
public:
    /** @brief Bereitet den Abgleich vor. @param s Satz. @param grenze Hinter dem letzten Token. @param muster Muster. @param treffer Ergebnis. @param weitester Hinterstes erreichtes Token oder nullptr. @param mitPronomen Pronomen dürfen übersprungen werden. */
    Abgleich(const Satz& s, std::size_t grenze, const Muster& muster, Treffer& treffer, std::size_t* weitester, bool mitPronomen)
        : s_(s), grenze_(grenze), muster_(muster), treffer_(treffer), weitester_(weitester), mitPronomen_(mitPronomen) {}

    /** @brief Gleicht ab einem Musterteil ab. @param teil Index des Musterteils. @param pos Nächstes Token. @param fertig Wird am Ende des Musters aufgerufen. @return true bei einem angenommenen Treffer. */
    bool ab(std::size_t teil, std::size_t pos, const Fortsetzung& fertig) {
        if (weitester_ != nullptr && pos > *weitester_) {
            *weitester_ = pos;
        }
        if (teil == muster_.size()) {
            if (fertig(pos)) {
                return true;
            }
        } else if (pos < grenze_ && teilPasst(muster_[teil], teil, pos, fertig)) {
            return true;
        }
        return mitPronomen_ && pos < grenze_ && istPronomen(s_, pos) && ab(teil, pos + 1, fertig);
    }

private:
    /** @brief Gleicht einen Musterteil und danach den Rest ab. @param m Musterteil. @param teil Sein Index. @param pos Token. @param fertig Fortsetzung. @return true bei einem Treffer. */
    bool teilPasst(const Musterteil& m, std::size_t teil, std::size_t pos, const Fortsetzung& fertig) {
        switch (m.art) {
        case Musterteil::Art::ZEICHEN:
            return s_[pos].art == m.zeichen && ab(teil + 1, pos + 1, fertig);
        case Musterteil::Art::WORT: {
            const auto gleich = [&](const std::string& w) { return istWort(s_, pos, w); };
            const int vorher = treffer_.numerus;
            // Alle geprüften Verben eines Satzes stehen im selben Numerus ("addiert … und merkt sich …").
            if (!(m.numerus && vorher == 2) && std::any_of(m.woerter.begin(), m.woerter.end(), gleich)) {
                treffer_.numerus = m.numerus ? 1 : vorher;
                if (ab(teil + 1, pos + 1, fertig)) {
                    return true;
                }
            }
            if (vorher != 1 && std::any_of(m.plural.begin(), m.plural.end(), gleich)) {
                treffer_.numerus = 2;
                if (ab(teil + 1, pos + 1, fertig)) {
                    return true;
                }
            }
            treffer_.numerus = vorher;
            return false;
        }
        case Musterteil::Art::FANG: {
            Bereich& ziel = treffer_.fang[static_cast<std::size_t>(m.buchstabe - 'a')];
            const Bereich vorher = ziel;
            for (const std::size_t ende : enden(s_, m.teilart, pos, grenze_)) {
                ziel = {pos, ende};
                if (ab(teil + 1, ende, fertig)) {
                    return true;
                }
            }
            ziel = vorher;
            return false;
        }
        }
        return false;
    }

    const Satz& s_;
    std::size_t grenze_;
    const Muster& muster_;
    Treffer& treffer_;
    std::size_t* weitester_;
    bool mitPronomen_;
};

/** @brief Hängt Enden an. @param ziel Ziel. @param quelle Weitere Enden. */
void ergaenze(Enden& ziel, const Enden& quelle) { ziel.insert(ziel.end(), quelle.begin(), quelle.end()); }

/** @brief Sucht Enden zusammengesetzter Satzteile über ihre Untermuster. @param s Satz. @param art Art. @param i Anfang. @param g Grenze. @param aus Erhält die Enden. */
void endenAusUntermuster(const Satz& s, Teilart art, std::size_t i, std::size_t g, Enden& aus) {
    for (const Muster& m : untermuster(art)) {
        Treffer t;
        Abgleich(s, g, m, t, nullptr, false).ab(0, i, [&](std::size_t ende) {
            aus.push_back(ende);
            return false;
        });
    }
}

/** @brief Sucht Enden eines Subjekts ohne Elemente. @param s Satz. @param i Anfang. @param g Grenze. @param aus Erhält die Enden. */
void endenSubjekt(const Satz& s, std::size_t i, std::size_t g, Enden& aus) {
    // "Er ist 5." ist ein verbotener Name (REQ-LEX-01); ein Pronomen ist erst hinter dem Satzanfang ein Subjekt.
    if (i != s.satzanfang && istPersonalpronomen(s, i)) {
        aus.push_back(i + 1);
    }
    if (istWort(s, i, "beide")) {
        aus.push_back(i + 1);
    }
    if (i + 1 < g && istWort(s, i, "die") && istWort(s, i + 1, "zwei")) {
        aus.push_back(i + 2);
    }
    const auto name = [&](std::size_t p) -> std::size_t {
        // Der Artikel zuerst: Im nachsichtigen Durchlauf gilt er auch selbst als (verbotener) Name.
        if (p + 1 < g && istArtikel(s, p) && istName(s, p + 1)) {
            return p + 2;
        }
        return p < g && istName(s, p) ? p + 1 : 0;
    };
    std::size_t ende = name(i);
    if (ende != 0) {
        aus.push_back(ende);
    }
    // Plural-Subjekte gelten zunächst für zwei Variablen; mehr sind schon vorgesehen (REQ-LEX-09).
    while (ende != 0 && ende < g) {
        const bool letzter = istWort(s, ende, "und");
        if (!letzter && s[ende].art != TokenArt::KOMMA) {
            break;
        }
        ende = name(ende + 1);
        if (letzter) {
            if (ende != 0) {
                aus.push_back(ende);
            }
            break;
        }
    }
}

/** @brief Sucht Enden eines Werts. @param s Satz. @param i Anfang. @param g Grenze. @param aus Erhält die Enden. */
void endenWert(const Satz& s, std::size_t i, std::size_t g, Enden& aus) {
    const Token& t = s[i];
    if (t.art == TokenArt::ZITAT || istZahl(s, i) || istName(s, i)) {
        aus.push_back(i + 1);
    }
    if (t.art == TokenArt::SPITZ_AUF || t.art == TokenArt::ECKIG_AUF) {
        const std::size_t zu = platzhalterende(s, i, g);
        if (zu < g && ((zu == i + 2 && istName(s, i + 1)) || zerlegeRechnung(s, {i + 1, zu}).size() > 1)) {
            aus.push_back(zu + 1);
        }
    }
    if (i + 1 < g && istBesitzpronomen(s, i) && istFeldname(s, i + 1)) {
        aus.push_back(i + 2);
    }
    if (i + 3 < g && istWort(s, i, "das") && istWort(s, i + 1, "Negative") && istWort(s, i + 2, "von")) {
        endenWert(s, i + 3, g, aus);
    }
    // Feldzugriff: "Pauls Alter", "Alter von Max", "das Alter von Max".
    const std::size_t f = istArtikel(s, i) ? i + 1 : i;
    if (f + 1 < g && istName(s, f) && s[f].text.ends_with('s') && istFeldname(s, f + 1)) {
        aus.push_back(f + 2);
    }
    if (f + 2 < g && istFeldname(s, f) && istWort(s, f + 1, "von") && istName(s, f + 2)) {
        aus.push_back(f + 3);
    }
}

/** @brief Sucht das Ende von "diese [zwei] Zahlen" bzw. "diese [zwei] Texte" (EBNF parameter_ref, text_ref). @param s Satz. @param i Anfang. @param g Grenze. @return Ende oder 0, wenn die Form dort nicht steht. */
std::size_t endeDiese(const Satz& s, std::size_t i, std::size_t g) {
    if (i >= g || !istWort(s, i, "diese")) {
        return 0;
    }
    const std::size_t nomen = i + 1 < g && istZahl(s, i + 1) ? i + 2 : i + 1;
    return nomen < g && (istWort(s, nomen, "Zahlen") || istWort(s, nomen, "Texte")) ? nomen + 1 : 0;
}

/**
 * @brief Sucht Enden einer Aufzählung (EBNF argument_list, list_literal).
 * @param s Satz. @param i Anfang. @param g Grenze. @param mitFuer Glieder dürfen "für F.P" tragen. @param einzeln Ein einzelnes Glied genügt.
 * @param aus Erhält die Enden.
 */
void endenAufzaehlung(const Satz& s, std::size_t i, std::size_t g, bool mitFuer, bool einzeln, Enden& aus) {
    for (std::size_t ende : enden(s, Teilart::WERT, i, g)) {
        if (mitFuer && ende + 1 < g && istWort(s, ende, "für") && istName(s, ende + 1)) {
            ende += 2;
        }
        if (einzeln) {
            aus.push_back(ende);
        }
        if (ende + 1 >= g) {
            continue;
        }
        if (s[ende].art == TokenArt::KOMMA) {
            endenAufzaehlung(s, ende + 1, g, mitFuer, false, aus);
        } else if (istWort(s, ende, "und")) {
            for (std::size_t letztes : enden(s, Teilart::WERT, ende + 1, g)) {
                if (mitFuer && letztes + 1 < g && istWort(s, letztes, "für") && istName(s, letztes + 1)) {
                    letztes += 2;
                }
                aus.push_back(letztes);
            }
        }
    }
}

/**
 * @brief Sucht Enden der Werte vor "zusammen" (EBNF function_arith).
 *
 * Jedes Glied darf auch "diese zwei Zahlen" sein. In Funktionskörpern ist das Trennzeichen wahlfrei ("zählt A B zusammen"),
 * außerhalb nicht. Jede Stelle wird nur einmal untersucht, damit lange Reihen ohne Trennzeichen schnell bleiben.
 * @param s Satz. @param i Anfang. @param g Grenze. @param aus Erhält die Enden.
 */
void endenSummanden(const Satz& s, std::size_t i, std::size_t g, Enden& aus) {
    std::vector<bool> beginnt(g + 1 - i, false);   // Stellen ab i, an denen ein Glied anfangen kann.
    beginnt[0] = true;
    for (std::size_t p = i; p < g; ++p) {
        if (!beginnt[p - i]) {
            continue;
        }
        Enden glied = enden(s, Teilart::WERT, p, g);
        if (const std::size_t ende = endeDiese(s, p, g); ende != 0) {
            glied.push_back(ende);
        }
        for (const std::size_t ende : glied) {
            aus.push_back(ende);
            if (ende < g && (s[ende].art == TokenArt::KOMMA || istWort(s, ende, "und"))) {
                beginnt[ende + 1 - i] = true;
            } else if (s.inFunktion) {
                beginnt[ende - i] = true;
            }
        }
    }
}

/** @brief Prüft zwei aufeinanderfolgende Wörter gegen eine Liste. @param s Satz. @param i Erstes Wort. @param g Grenze. @param paare Wortpaare. @return true bei einem Treffer. */
template <std::size_t N>
bool istWortpaar(const Satz& s, std::size_t i, std::size_t g, const std::pair<std::string_view, std::string_view> (&paare)[N]) {
    return i + 1 < g && std::any_of(std::begin(paare), std::end(paare), [&](const auto& p) {
               return istWort(s, i, p.first) && istWort(s, i + 1, p.second);
           });
}

/** @brief Prüft auf ein Vergleichswort (Synonyme.md, Abschnitt 6). @param s Satz. @param i Index. @return true bei einem Vergleichswort. */
bool istVergleichswort(const Satz& s, std::size_t i) {
    static constexpr std::string_view WOERTER[] = {"größer",  "älter",  "schwerer", "höher",     "länger", "weiter",   "stärker",
                                                   "kleiner", "jünger", "leichter", "niedriger", "kürzer", "geringer", "schwächer"};
    return std::any_of(std::begin(WOERTER), std::end(WOERTER), [&](std::string_view w) { return istWort(s, i, w); });
}

/** @brief Prüft auf eine Zahl mit direkt davorstehendem Minus. @param s Satz. @param i Index. @return true bei "-2". */
bool istNegativeZahl(const Satz& s, std::size_t i) { return s[i].art == TokenArt::ZAHL && s[i].text.starts_with('-'); }

/** @brief Sucht Enden einer Rechnung ohne Klammern in einem Durchgang. @param s Satz. @param i Anfang. @param g Grenze. @param aus Erhält die Enden. */
void endenRechnung(const Satz& s, std::size_t i, std::size_t g, Enden& aus) {
    bool erster = true;
    while (i < g) {
        std::size_t weiter = 0;   // Ende des Operanden, hinter dem die Rechnung weitergeht.
        for (const std::size_t e : enden(s, Teilart::WERT, i, g)) {
            if (!erster) {
                aus.push_back(e);
            }
            if (weiter == 0 && e < g && (istRechenzeichen(s, e) || istNegativeZahl(s, e))) {
                weiter = e;
            }
        }
        if (weiter == 0) {
            return;
        }
        while (weiter < g && istNegativeZahl(s, weiter)) {
            aus.push_back(++weiter);
        }
        if (weiter >= g || !istRechenzeichen(s, weiter)) {
            return;
        }
        i = weiter + 1;
        erster = false;
    }
}

/**
 * @brief Zerlegt eine Aufzählung ab einer Stelle.
 *
 * Auslegung: Ohne Trennzeichen könnte "Pauls Alter" auch zwei Werte meinen. Der längste Wert hat Vorrang (EBNF: längste
 * Ableitung), deshalb bleiben "Pauls Alter", "Hans Alter" und "Alter von Max" ein Feldzugriff; für zwei Werte steht dort ein
 * Komma oder "und".
 * @param s Satz. @param i Anfang. @param g Ende der Aufzählung. @param ohneTrennung Zwischen zwei Gliedern darf das Trennzeichen fehlen.
 * @param erfolglos Stellen, ab denen der Rest nachweislich nicht zerlegbar ist. @param aus Erhält die Glieder.
 * @return true, wenn der Rest vollständig zerlegt ist.
 */
bool gliedere(const Satz& s, std::size_t i, std::size_t g, bool ohneTrennung, std::vector<bool>& erfolglos, std::vector<Aufzaehlungsglied>& aus) {
    if (i >= g || erfolglos[i]) {
        return false;
    }
    const std::size_t diese = endeDiese(s, i, g);
    for (const std::size_t wertende : diese != 0 ? Enden{diese} : enden(s, Teilart::WERT, i, g)) {
        Aufzaehlungsglied glied{{i, wertende}, 0, diese != 0};
        std::size_t ende = wertende;
        if (ende + 1 < g && istWort(s, ende, "für")) {
            glied.fuer = ende + 1;
            ende += 2;
        }
        aus.push_back(glied);
        if (ende == g) {
            return true;
        }
        const bool trennung = s[ende].art == TokenArt::KOMMA || istWort(s, ende, "und");
        if ((trennung || ohneTrennung) && gliedere(s, trennung ? ende + 1 : ende, g, ohneTrennung, erfolglos, aus)) {
            return true;
        }
        aus.pop_back();
    }
    erfolglos[i] = true;
    return false;
}

/** @brief Übersetzt mehrere Muster. @param texte Muster. @return Alle Varianten. */
std::vector<Muster> uebersetzeAlle(std::initializer_list<std::string_view> texte) {
    std::vector<Muster> alle;
    for (const std::string_view t : texte) {
        for (Muster& m : uebersetze(t)) {
            alle.push_back(std::move(m));
        }
    }
    return alle;
}

} // namespace

/** @brief Übersetzt ein Muster. @param text Muster in der oben beschriebenen Schreibweise. @return Alle Varianten der wahlfreien Teile, die längsten zuerst. */
std::vector<Muster> uebersetze(std::string_view text) {
    std::vector<std::string_view> teile;
    while (!text.empty()) {
        const std::size_t leer = text.find(' ');
        if (leer != 0) {
            teile.push_back(text.substr(0, leer));
        }
        text.remove_prefix(leer == std::string_view::npos ? text.size() : leer + 1);
    }
    std::size_t i = 0;
    return uebersetzeFolge(teile, i);
}

/** @brief Stellt das finite Verb vor das Subjekt (Inversion, z. B. "sagt Anna ihren Wert"). @param muster Muster, das mit dem Subjekt beginnt. @return Umgestelltes Muster oder ein leeres, wenn an zweiter Stelle kein finites Verb steht. */
Muster umgestellt(const Muster& muster) {
    if (muster.size() < 2 || muster[0].art != Musterteil::Art::FANG || !muster[1].finit) {
        return {};
    }
    Muster neu = muster;
    std::swap(neu[0], neu[1]);
    return neu;
}

/**
 * @brief Gleicht einen Bereich vollständig mit einem Muster ab.
 * @param s Satz. @param bereich Bereich, der genau passen muss. @param muster Muster. @param treffer Erhält die Satzteile.
 * @param mitPronomen Pronomen, die das Muster nicht nennt, werden übersprungen (REQ-LEX-02).
 * @param weitester Wird auf das hinterste erreichte Token erhöht (für Fehlermeldungen); darf nullptr sein.
 * @return true bei einem Treffer.
 */
bool passt(const Satz& s, Bereich bereich, const Muster& muster, Treffer& treffer, std::size_t* weitester, bool mitPronomen) {
    if (bereich.laenge() == 0) {
        return false;
    }
    return Abgleich(s, bereich.ende, muster, treffer, weitester, mitPronomen).ab(0, bereich.anfang, [&](std::size_t ende) {
        if (ende != bereich.ende) {
            return false;
        }
        // Der Numerus bezieht sich immer auf den Satzteil "s"; Muster ohne ihn haben ein einzelnes Subjekt.
        const bool plural = treffer.hat('s') && istPlural(s, treffer['s']);
        return treffer.numerus == 0 || (treffer.numerus == 2) == plural;
    });
}

/** @brief Sucht die schließende Klammer eines Platzhalters. @param s Satz. @param auf Index der öffnenden. @param grenze Ende der Suche. @return Index der schließenden oder grenze. */
std::size_t platzhalterende(const Satz& s, std::size_t auf, std::size_t grenze) {
    const TokenArt zu = s[auf].art == TokenArt::SPITZ_AUF ? TokenArt::SPITZ_ZU : TokenArt::ECKIG_ZU;
    std::size_t i = auf + 1;
    while (i < grenze && s[i].art != zu) {
        ++i;
    }
    return i;
}

/** @brief Prüft auf ein Rechenzeichen oder Rechenwort (EBNF calc_op). @param s Satz. @param i Index. @return true bei einer Operation. */
bool istRechenzeichen(const Satz& s, std::size_t i) {
    const TokenArt a = s[i].art;
    return a == TokenArt::PLUS || a == TokenArt::MINUS || a == TokenArt::STERN || a == TokenArt::SCHRAEGSTRICH ||
           istWort(s, i, "plus") || istWort(s, i, "minus") || istWort(s, i, "mal") || istWort(s, i, "durch");
}

/** @brief Zerlegt eine Aufzählung (R, LL oder LU) in ihre Werte. @param s Satz. @param bereich Bereich eines Treffers. @param summanden true bei LU: In Funktionskörpern darf das Trennzeichen fehlen. @return Glieder in geschriebener Reihenfolge; leer, wenn der Bereich keine Aufzählung ist. */
std::vector<Aufzaehlungsglied> zerlegeAufzaehlung(const Satz& s, Bereich bereich, bool summanden) {
    std::vector<Aufzaehlungsglied> glieder;
    std::vector<bool> erfolglos(bereich.ende, false);
    gliedere(s, bereich.anfang, bereich.ende, summanden && s.inFunktion, erfolglos, glieder);
    return glieder;
}

/** @brief Zerlegt eine Rechnung in Glieder. @param s Satz. @param bereich Bereich. @return Glieder in geschriebener Reihenfolge; leer, wenn der Bereich keine Folge von Werten und Rechenzeichen ist. */
std::vector<Rechenglied> zerlegeRechnung(const Satz& s, Bereich bereich) {
    std::vector<Rechenglied> glieder;
    std::size_t pos = bereich.anfang;
    std::size_t zeichen = pos;
    while (pos < bereich.ende) {
        std::size_t ende = 0;
        for (const std::size_t e : enden(s, Teilart::WERT, pos, bereich.ende)) {
            // Der längste Wert, hinter dem die Rechnung weitergeht oder endet.
            if (e == bereich.ende || istRechenzeichen(s, e) || istNegativeZahl(s, e)) {
                ende = e;
                break;
            }
        }
        if (ende == 0) {
            return {};
        }
        glieder.push_back({zeichen, {pos, ende}, false});
        // Nach einem Operanden ist "-" vor einer Zahl ein Rechenzeichen ("Emma -2", "Emma-2").
        while (ende < bereich.ende && istNegativeZahl(s, ende)) {
            glieder.push_back({ende, {ende, ende + 1}, true});
            ++ende;
        }
        if (ende == bereich.ende) {
            return glieder;
        }
        if (!istRechenzeichen(s, ende)) {
            return {};
        }
        zeichen = ende;
        pos = ende + 1;
    }
    return {};
}

/** @brief Muster eines zusammengesetzten Satzteils (RF oder EL). @param art FELDANGABE oder ELEMENT. @return Muster. */
const std::vector<Muster>& untermuster(Teilart art) {
    static const std::vector<Muster> FELDANGABE =
        uebersetzeAlle({"{O:f} Feld in|von der {O:z} Zeile", "Feld {L:f} in|von der {O:z} Zeile", "Feld {L:f} in|von der Zeile {L:z}",
                        "{O:f} Feld", "Feld {L:f}"});
    static const std::vector<Muster> ELEMENT =
        uebersetzeAlle({"die|der Position|Stelle {P:p} von der Liste {B:l}", "die|der Position {P:p} [ in der Zeile {P:z} ] des Arrays {B:a}",
                        "das|dem Feld {FN:n} der Struktur {B:t}", "das|dem {RF:r} vom {B:a}", "das|dem {RF:r} von dem|der {B:a}"});
    return art == Teilart::FELDANGABE ? FELDANGABE : ELEMENT;
}

/**
 * @brief Bestimmt, wo ein Satzteil enden kann.
 * @param s Satz. @param art Art. @param anfang Erstes Token. @param grenze Hinter dem letzten erlaubten Token.
 * @return Mögliche Enden, die längsten zuerst.
 */
std::vector<std::size_t> enden(const Satz& s, Teilart art, std::size_t i, std::size_t g) {
    Enden aus;
    if (i >= g) {
        return aus;
    }
    const auto wenn = [&](bool b, std::size_t n = 1) {
        if (b) {
            aus.push_back(i + n);
        }
    };
    const bool artikel = istArtikel(s, i);
    switch (art) {
    case Teilart::SUBJEKT:
        endenSubjekt(s, i, g, aus);
        break;
    case Teilart::AENDERUNGSZIEL: {
        endenSubjekt(s, i, g, aus);
        endenAusUntermuster(s, Teilart::ELEMENT, i, g, aus);
        const std::size_t f = artikel ? i + 1 : i;
        if (f < g && s[f].art == TokenArt::WORT_GROSS) {
            Enden felder;
            endenWert(s, i, g, felder);
            std::erase_if(felder, [&](std::size_t e) { return e - f < 2; });
            ergaenze(aus, felder);
        }
        break;
    }
    case Teilart::ZUWEISUNGSZIEL:
        endenSubjekt(s, i, g, aus);
        endenAusUntermuster(s, Teilart::ELEMENT, i, g, aus);
        break;
    case Teilart::NAME:
        wenn(istName(s, i));
        wenn(i + 1 < g && artikel && istName(s, i + 1), 2);
        break;
    case Teilart::BEZEICHNER:
        wenn(istName(s, i));
        break;
    case Teilart::MODULNAME:
        wenn(s[i].art == TokenArt::WORT_GROSS);
        break;
    case Teilart::FELDNAME:
        wenn(istFeldname(s, i));
        break;
    case Teilart::OPERAND:
        wenn(istWort(s, i, "dies") || istPersonalpronomen(s, i));
        if (artikel && i + 1 < g) {
            wenn(istWort(s, i + 1, "dies"), 2);
            endenWert(s, i + 1, g, aus);
        }
        endenWert(s, i, g, aus);
        break;
    case Teilart::WERT:
        endenWert(s, i, g, aus);
        break;
    case Teilart::RECHNUNG:
        endenRechnung(s, i, g, aus);
        break;
    case Teilart::ZAHL:
        wenn(istZahl(s, i));
        break;
    case Teilart::POSITION:
        wenn(istZahl(s, i) || istName(s, i));
        break;
    case Teilart::ORDINALZAHL:
        wenn(lexer::ordinalwert(phrasenwort(s, i)).has_value());
        break;
    case Teilart::EINHEIT:
        wenn(s[i].art == TokenArt::EINHEIT || lexer::istEinheit(s[i].text));
        break;
    case Teilart::WERTNOMEN:
        wenn(lexer::wertnomenKategorie(s[i].text).has_value());
        break;
    case Teilart::AUSGABEINHALT:
        // Annahme: Zahlen ("Anna sagt 5.", REQ-SEM-07), Feldzugriffe und "das Ergebnis" (REQ-SYN-14) sind
        // Ausgabeinhalte, obwohl die EBNF nur Wertnomen und Texte nennt.
        wenn(istZahl(s, i) || lexer::wertnomenKategorie(s[i].text).has_value());
        ergaenze(aus, enden(s, Teilart::ERGEBNIS, i, g));
        if (istBesitzpronomen(s, i) || artikel || s[i].art == TokenArt::WORT_GROSS) {
            Enden felder;
            endenWert(s, i, g, felder);
            std::erase_if(felder, [&](std::size_t e) { return e - i < 2 || istWort(s, i + 1, "Negative"); });
            ergaenze(aus, felder);
        }
        break;
    case Teilart::ZEICHENKETTE:
        wenn(s[i].art == TokenArt::ZITAT && (i == 0 || s[i - 1].art != TokenArt::DOPPELPUNKT || s[i].leerraumDavor));
        break;
    case Teilart::TEXT_ODER_NAME:
        aus = enden(s, Teilart::ZEICHENKETTE, i, g);
        wenn(istName(s, i));
        break;
    case Teilart::DATEI:
        wenn(s[i].art == TokenArt::DATEINAME);
        break;
    case Teilart::ARTIKEL:
        wenn(artikel);
        break;
    case Teilart::ARGUMENTE:
        endenAufzaehlung(s, i, g, true, true, aus);
        break;
    case Teilart::WERTELISTE:
        endenAufzaehlung(s, i, g, false, false, aus);
        break;
    case Teilart::SUMMANDEN:
        endenSummanden(s, i, g, aus);
        break;
    case Teilart::FELDANGABE:
    case Teilart::ELEMENT:
        endenAusUntermuster(s, art, i, g, aus);
        break;
    case Teilart::LISTENNAME:
        wenn(istPronomen(s, i) || istName(s, i));
        break;
    case Teilart::ERGEBNIS: {
        static constexpr std::pair<std::string_view, std::string_view> PAARE[] = {
            {"das", "Ergebnis"}, {"das", "Produkt"}, {"die", "Summe"}, {"die", "Differenz"}, {"den", "Quotienten"}};
        wenn(istWortpaar(s, i, g, PAARE), 2);
        break;
    }
    case Teilart::DIES_ERGEBNIS: {
        static constexpr std::pair<std::string_view, std::string_view> PAARE[] = {
            {"diese", "Summe"}, {"dieses", "Produkt"}, {"diese", "Differenz"}, {"diesen", "Quotienten"}};
        wenn(istWortpaar(s, i, g, PAARE), 2);
        break;
    }
    case Teilart::VERGLEICHSWORT:
        wenn(istVergleichswort(s, i));
        break;
    case Teilart::REST:
        aus.push_back(g);
        break;
    }
    std::sort(aus.begin(), aus.end(), std::greater<>());
    aus.erase(std::unique(aus.begin(), aus.end()), aus.end());
    return aus;
}

} // namespace deutsch::parser

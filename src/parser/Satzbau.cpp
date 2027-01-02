/**
 * @file Satzbau.cpp
 * @brief Sätze, Blöcke, Kontrollstrukturen und Fehlererholung.
 */
#include "Satzbau.hpp"

#include <algorithm>
#include <iterator>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "deutsch/lexer/Lexer.hpp"

namespace deutsch::parser {
namespace {

using ast::Anweisungen;
using ast::AnweisungsArt;

/** @brief Regel mit übersetztem Muster. */
struct Uebersetzt {
    const Regel* regel;   ///< Regel.
    Muster muster;        ///< Muster mit dem Subjekt am Anfang.
    Muster invers;        ///< Muster mit dem Verb am Anfang; leer, wenn es das nicht gibt.
};

/** @brief Alle Regeln in Prüfreihenfolge mit einem Verzeichnis nach Verben. */
struct Regelwerk {
    std::vector<Uebersetzt> alle;                                         ///< Regeln.
    std::unordered_map<std::string, std::vector<std::size_t>> nachWort;   ///< Regeln zu jedem Verb (ohne Verb: zum ersten Wort).
    std::unordered_set<std::string> verben;                               ///< Alle finiten Verben, auch im Plural.
};

/** @brief Nimmt eine Regel in das Verzeichnis auf. @param werk Regelwerk. @param nummer Index der Regel. */
void verzeichne(Regelwerk& werk, std::size_t nummer) {
    const Muster& m = werk.alle[nummer].muster;
    auto teil = std::find_if(m.begin(), m.end(), [](const Musterteil& t) { return t.finit; });
    if (teil == m.end()) {
        teil = std::find_if(m.begin(), m.end(), [](const Musterteil& t) { return t.art == Musterteil::Art::WORT; });
    }
    if (teil->finit) {
        werk.verben.insert(teil->woerter.begin(), teil->woerter.end());
        werk.verben.insert(teil->plural.begin(), teil->plural.end());
    }
    for (const auto* woerter : {&teil->woerter, &teil->plural}) {
        for (const std::string& w : *woerter) {
            werk.nachWort[w].push_back(nummer);
        }
    }
}

/** @brief Liefert alle Regeln. @return Regelwerk. */
const Regelwerk& regelwerk() {
    static const Regelwerk WERK = [] {
        Regelwerk werk;
        std::vector<Uebersetzt>& alle = werk.alle;
        for (const auto regeln : {regelnFunktionen(), regelnBewegung(), regelnListen(), regelnBerechnungen(), regelnDialog(), regelnZuweisungen()}) {
            for (const Regel& r : regeln) {
                for (Muster& m : uebersetze(r.muster)) {
                    Muster invers = umgestellt(m);
                    alle.push_back({&r, std::move(m), std::move(invers)});
                    verzeichne(werk, alle.size() - 1);
                }
            }
        }
        return werk;
    }();
    return WERK;
}

/** @brief Prüft auf ein Wort, das eine Bedingung einleitet. @param s Satz. @param i Index. @return true bei "wenn", "falls", "sofern", "insofern". */
bool istWenn(const Satz& s, std::size_t i) {
    return istWort(s, i, "wenn") || istWort(s, i, "falls") || istWort(s, i, "sofern") || istWort(s, i, "insofern");
}

/** @brief Überspringt "wenn" und ein "nun" dahinter. @param s Satz. @param i Index von "wenn". @param g Grenze. @return Anfang der Bedingung. */
std::size_t nachWenn(const Satz& s, std::size_t i, std::size_t g) { return i + 1 < g && istWort(s, i + 1, "nun") ? i + 2 : i + 1; }

/** @brief Prüft, ob eine Anweisung den Rest des Blocks überflüssig macht (REQ-SEM-07). @param a Anweisung. @return true bei Programm- oder Funktionsende. */
bool beendet(const ast::Anweisung& a) { return a.art == AnweisungsArt::PROGRAMMENDE || a.art == AnweisungsArt::FUNKTIONSENDE; }

} // namespace

/** @brief Merkt eine Meldung vor. @param vorlage Makro aus Fehlermeldungen.hpp. @param wo Stelle. @param argumente Platzhalter. */
void Satzbau::melde(std::string_view vorlage, quelle::Quellposition wo, const diagnose::Argumente& argumente) {
    meldungen_.push_back(sammler_.erzeuge(vorlage, wo, argumente));
}

/** @brief Merkt einen Syntaxfehler vor. @param wo Stelle. @param grund Satz, der den Grund nennt. */
void Satzbau::meldeSyntax(quelle::Quellposition wo, const std::string& grund) { melde(FEHLER_SYNTAX, wo, {{"Grund", grund}}); }

/** @brief Sucht ein Wort in der laufenden Anweisung. @param wort Wort. @return true, wenn es vorkommt. */
bool Satzbau::enthaelt(std::string_view wort) const {
    for (std::size_t i = anweisung_.anfang; i < anweisung_.ende; ++i) {
        if (istWort(satz_, i, wort)) {
            return true;
        }
    }
    return false;
}

/** @brief Liefert die Stelle eines Worts in der laufenden Anweisung. @param wort Wort. @return Stelle oder der Anfang der Anweisung. */
quelle::Quellposition Satzbau::stelleVon(std::string_view wort) const {
    for (std::size_t i = anweisung_.anfang; i < anweisung_.ende; ++i) {
        if (istWort(satz_, i, wort)) {
            return stelle(i);
        }
    }
    return anweisungsanfang();
}

/** @brief Parst einen ganzen Block. @param text Inhalt. @param anfang Stelle des ersten Zeichens. @return Anweisungen. */
Blockergebnis Satzbau::parse(std::string_view text, quelle::Quellposition anfang) {
    lexer::Lexergebnis gelext = lexer::lexe(text, anfang, sammler_);
    Blockergebnis ergebnis;
    satz_.token = &gelext.token;
    satz_.inFunktion = kontext_.inFunktion;
    std::size_t i = 0;
    bool fertig = false;
    while (!fertig && gelext.token[i].art != TokenArt::DATEIENDE) {
        std::size_t ende = i;
        while (gelext.token[ende].art != TokenArt::PUNKT && gelext.token[ende].art != TokenArt::DATEIENDE) {
            ++ende;
        }
        ++satznummer_;
        Anweisungen neue;
        parseSatz({i, ende}, neue);
        for (ast::AnweisungPtr& a : neue) {
            a->satz = satznummer_;
            fertig = fertig || beendet(*a);
            ergebnis.hatEndpunkt = ergebnis.hatEndpunkt || a->art == AnweisungsArt::PROGRAMMENDE;
            ergebnis.anweisungen.push_back(std::move(a));
            if (fertig) {
                break;
            }
        }
        const bool mitPunkt = gelext.token[ende].art == TokenArt::PUNKT;
        if (fertig && ignoriertAb_ == 0) {
            ignoriertAb_ = mitPunkt ? ende + 1 : ende;
        }
        i = mitPunkt ? ende + 1 : ende;
    }
    for (diagnose::Diagnose& d : gelext.meldungen) {
        // Ein Leerraumfehler vor dem ersten ignorierten Token zählt schon zum ignorierten Text.
        if (ignoriertAb_ == 0 || !d.stelle || *d.stelle <= gelext.token[ignoriertAb_ - 1].anfang) {
            meldungen_.push_back(std::move(d));
        }
    }
    satz_ = {};
    return ergebnis;
}

/** @brief Parst ein Zitat als Block. @param i Index des Zitats. @param kontext Umgebung. @return Anweisungen. */
ast::Anweisungen Satzbau::block(std::size_t i, Kontext kontext) {
    Satzbau innen(sammler_, kontext);
    Blockergebnis ergebnis = innen.parse(satz_[i].text, satz_[i].inhaltsanfang);
    meldungen_.insert(meldungen_.end(), std::make_move_iterator(innen.meldungen_.begin()), std::make_move_iterator(innen.meldungen_.end()));
    return std::move(ergebnis.anweisungen);
}

/** @brief Parst einen Satz und merkt Meldungen vor. @param b Bereich ohne Punkt. @param aus Erhält die Anweisungen. */
void Satzbau::parseSatz(Bereich b, Anweisungen& aus) {
    satz_.satzanfang = b.anfang;
    const auto fehlerknoten = [&] {
        aus.clear();
        aus.push_back(std::make_unique<ast::EinfacheAnweisung>(AnweisungsArt::FEHLER, stelle(b.anfang)));
    };
    if (b.laenge() == 0) {
        meldeSyntax(stelle(b.anfang), "Vor dem Punkt steht keine Anweisung.");
        fehlerknoten();
        return;
    }
    const std::size_t vorher = meldungen_.size();
    bool schonGemeldet = false;
    for (std::size_t i = b.anfang; i < b.ende; ++i) {
        schonGemeldet = schonGemeldet || satz_[i].art == TokenArt::FEHLER;
    }
    if (schonGemeldet) {
        // Der Lexer hat den Grund gemeldet; jede weitere Meldung wäre ein Folgefehler.
        fehlerknoten();
        return;
    }
    if (satz_[b.ende].art == TokenArt::DATEIENDE) {
        melde(FEHLER_ABSCHLIESSENDER_PUNKT_FEHLT, stelle(b.ende));
    }
    if (pruefeKlammern(b)) {
        fehlerknoten();
        return;
    }
    // "WennAnna" zerlegt der Lexer in zwei Wörter; ohne Leerzeichen ist das kein gültiger Text (REQ-LEX-02a).
    const auto istWortartig = [&](std::size_t i) { return satz_[i].art == TokenArt::WORT_GROSS || satz_[i].art == TokenArt::WORT_KLEIN; };
    const auto endetWieWort = [&](std::size_t i) {
        const TokenArt a = satz_[i].art;
        return istWortartig(i) || a == TokenArt::ZAHL || a == TokenArt::EINHEIT || a == TokenArt::ZITAT || a == TokenArt::DATEINAME;
    };
    for (std::size_t i = b.anfang + 1; i < b.ende; ++i) {
        if (!satz_[i].leerraumDavor && endetWieWort(i - 1) && (istWortartig(i) || satz_[i].art == TokenArt::ZITAT)) {
            meldeSyntax(stelle(i), "Vor '" + satz_[i].original + "' fehlt ein Leerzeichen.");
        }
    }
    const std::size_t letzte = satz_[b.ende].art == TokenArt::PUNKT ? b.ende : b.ende - 1;
    for (std::size_t i = b.anfang + 1; i <= letzte; ++i) {
        if (satz_[i].zeileDavor) {
            melde(FEHLER_ZEILENUMBRUCH_IM_SATZ, stelle(b.anfang));
            rette(b, aus);
            return;
        }
    }
    if (!parseInhalt(b, aus)) {
        fehlerknoten();
        return;
    }
    // Nur die Meldung zum selben Wort ersetzt die Warnung, nicht die aus einem Block des Satzes.
    const auto kleinGemeldet = [&](const diagnose::Diagnose& d) {
        return d.vorlage == FEHLER_VARIABLENNAME_KLEIN_GESCHRIEBEN && d.stelle && *d.stelle == stelle(b.anfang);
    };
    if (satz_[b.anfang].art == TokenArt::WORT_KLEIN &&
        std::none_of(meldungen_.begin() + static_cast<std::ptrdiff_t>(vorher), meldungen_.end(), kleinGemeldet)) {
        melde(WARNUNG_SATZANFANG_KLEIN, stelle(b.anfang), {{"Wort", satz_[b.anfang].text}});
    }
}

/** @brief Parst einen Satz mit Zeilenumbruch darin möglichst weit, ohne Folgemeldungen. @param b Bereich. @param aus Erhält die Anweisungen. */
void Satzbau::rette(Bereich b, Anweisungen& aus) {
    // Oft fehlt nur der Punkt am Zeilenende. Damit spätere Sätze keine Folgefehler auslösen, wird erst der
    // ganze Satz und dann jede Zeile einzeln gelesen; was nicht passt, wird ein FEHLER-Knoten ohne Meldung.
    const std::size_t marke = meldungen_.size();
    const auto still = [&](Bereich teil) {
        Anweisungen neue;
        satz_.satzanfang = teil.anfang;
        const bool gut = parseInhalt(teil, neue) && meldungen_.size() == marke;
        meldungen_.resize(marke);
        if (gut) {
            std::move(neue.begin(), neue.end(), std::back_inserter(aus));
        }
        return gut;
    };
    if (still(b)) {
        return;
    }
    for (std::size_t i = b.anfang; i < b.ende;) {
        std::size_t ende = i + 1;
        while (ende < b.ende && !satz_[ende].zeileDavor) {
            ++ende;
        }
        if (!still({i, ende})) {
            aus.push_back(std::make_unique<ast::EinfacheAnweisung>(AnweisungsArt::FEHLER, stelle(i)));
        }
        i = ende;
    }
}

/** @brief Meldet eine nicht geschlossene Klammer. @param b Bereich. @return true, wenn eine gefunden wurde. */
bool Satzbau::pruefeKlammern(Bereich b) {
    static constexpr std::pair<TokenArt, TokenArt> PAARE[] = {{TokenArt::SPITZ_AUF, TokenArt::SPITZ_ZU},
                                                              {TokenArt::ECKIG_AUF, TokenArt::ECKIG_ZU},
                                                              {TokenArt::KLAMMER_AUF, TokenArt::KLAMMER_ZU}};
    bool gefunden = false;
    for (const auto& [auf, zu] : PAARE) {
        std::vector<std::size_t> offen;
        for (std::size_t i = b.anfang; i < b.ende; ++i) {
            if (satz_[i].art == auf) {
                offen.push_back(i);
            } else if (satz_[i].art == zu && !offen.empty()) {
                offen.pop_back();
            }
        }
        for (const std::size_t i : offen) {
            melde(FEHLER_KLAMMER_NICHT_GESCHLOSSEN, stelle(i), {{"Zeichen", satz_[i].text}});
            gefunden = true;
        }
    }
    return gefunden;
}

/**
 * @brief Führt einen Versuch erst streng und dann nachsichtig durch; scheitert beides, entsteht ein Syntaxfehler.
 * @param b Bereich für die Meldung. @param versuch Liefert true bei Erfolg.
 * @return true bei Erfolg.
 */
bool Satzbau::versuche(Bereich b, const std::function<bool()>& versuch) {
    const std::size_t marke = meldungen_.size();
    weitester_ = b.anfang;
    satz_.nachsichtig = false;
    if (versuch()) {
        return true;
    }
    meldungen_.resize(marke);
    const std::size_t erreicht = weitester_;
    satz_.nachsichtig = true;
    const bool gut = versuch();
    satz_.nachsichtig = false;
    if (gut && meldungen_.size() > marke) {
        return true;
    }
    meldungen_.resize(marke);
    weitester_ = erreicht;
    meldeUnpassend(b);
    return false;
}

/** @brief Merkt den Syntaxfehler zum hintersten erreichten Token vor. @param b Bereich. */
void Satzbau::meldeUnpassend(Bereich b) {
    for (std::size_t i = b.anfang + 1; i < b.ende; ++i) {
        if (satz_[i].art == TokenArt::ZITAT && satz_[i - 1].art == TokenArt::DOPPELPUNKT && !satz_[i].leerraumDavor) {
            meldeSyntax(stelle(i), "Nach dem Doppelpunkt fehlt ein Leerzeichen.");
            return;
        }
    }
    if (weitester_ >= b.ende) {
        meldeSyntax(stelle(b.laenge() == 0 ? b.anfang : b.ende - 1),
                    "Der Satz ist unvollständig oder Einzahl und Mehrzahl passen nicht zusammen.");
        return;
    }
    const Token& t = satz_[weitester_];
    if (t.art == TokenArt::ZITAT) {
        meldeSyntax(t.anfang, "Der Text in Anführungszeichen passt an dieser Stelle nicht. Vor einem ausgegebenen Text steht ein Doppelpunkt.");
    } else {
        meldeSyntax(t.anfang, "'" + t.original + "' passt an dieser Stelle zu keiner bekannten Phrase.");
    }
}

/** @brief Parst einen Satz ohne Prüfung der Zeilen. @param b Bereich. @param aus Erhält die Anweisungen. @return true, wenn der Satz gültig aufgebaut ist. */
bool Satzbau::parseInhalt(Bereich b, Anweisungen& aus) {
    // "Wenn ist 5.": Steht das Verb direkt dahinter, ist das Wort der Name vor dem Verb (REQ-LEX-01a) und als Name verboten.
    const bool alsName = satz_[b.anfang].art == TokenArt::WORT_GROSS && b.laenge() > 1 && regelwerk().verben.contains(satz_[b.anfang + 1].text);
    if (!alsName && istWenn(satz_, b.anfang)) {
        return parseWenn(b, aus);
    }
    for (std::size_t i = alsName ? b.anfang + 1 : b.anfang; i < b.ende; ++i) {
        if (istWort(satz_, i, "solange")) {
            return parseSchleife(b, i, aus);
        }
    }
    return versuche(b, [&] {
        aus.clear();
        return parseFolge(b, aus);
    });
}

/** @brief Sucht ein Komma, das eine Bedingung beendet. @param b Bereich ab der Bedingung. @return Index oder b.ende. */
std::size_t Satzbau::bedingungsende(Bereich b) const {
    int tiefe = 0;
    for (std::size_t i = b.anfang; i < b.ende; ++i) {
        tiefe += satz_[i].art == TokenArt::KLAMMER_AUF ? 1 : satz_[i].art == TokenArt::KLAMMER_ZU ? -1 : 0;
        if (tiefe == 0 && satz_[i].art == TokenArt::KOMMA && i + 1 < b.ende && !istWort(satz_, i + 1, "und") && !istWort(satz_, i + 1, "oder")) {
            return i;
        }
    }
    return b.ende;
}

/** @brief Parst eine Bedingung und meldet Fehler. @param b Bereich. @return Bedingung oder nullptr nach einer Meldung. */
ast::BedingungPtr Satzbau::verlangeBedingung(Bereich b) {
    ast::BedingungPtr ergebnis;

/**
 * @brief Führt einen Versuch erst streng und dann nachsichtig durch; scheitert beides, entsteht ein Syntaxfehler.
 * @param b Bereich für die Meldung. @param versuch Liefert true bei Erfolg.
 * @return true bei Erfolg.
 */
    versuche(b, [&] {
        ergebnis = bedingung(b);
        return ergebnis != nullptr;
    });
    return ergebnis;
}

/** @brief Parst "Wenn …". @param b Bereich. @param aus Erhält die Anweisung. @return true bei gültigem Aufbau. */
bool Satzbau::parseWenn(Bereich b, Anweisungen& aus) {
    auto wenn = std::make_unique<ast::Wenn>(stelle(b.anfang));
    const Bereich nachWort{nachWenn(satz_, b.anfang, b.ende), b.ende};
    const std::size_t komma = bedingungsende(nachWort);
    ast::Zweig zweig;
    zweig.bedingung = verlangeBedingung({nachWort.anfang, komma});
    bool gut = zweig.bedingung != nullptr;
    if (komma == b.ende) {
        if (gut) {
            meldeSyntax(stelle(b.ende - 1), "Nach der Bedingung fehlen ein Komma und eine Aktion.");
        }
        return false;
    }
    std::size_t i = komma + 1;
    if (i < b.ende && istWort(satz_, i, "dann")) {
        ++i;
    }
    bool erster = true;
    while (true) {
        std::size_t ende = i;
        while (ende < b.ende && !(satz_[ende].art == TokenArt::KOMMA && ende + 1 < b.ende && istWort(satz_, ende + 1, "sonst"))) {
            ++ende;
        }
        std::size_t aktionsende = ende;
        if (!erster) {
            // "…, sonst A, falls B": Enthält B das Wort "dies", gehört die Bedingung zur Ausgabe A (REQ-SEM-04).
            for (std::size_t k = i; k + 1 < ende; ++k) {
                if (satz_[k].art == TokenArt::KOMMA && istWenn(satz_, k + 1)) {
                    aktionsende = k;
                }
            }
            for (std::size_t k = aktionsende; k < ende; ++k) {
                if (istWort(satz_, k, "dies")) {
                    aktionsende = ende;
                }
            }
            if (aktionsende != ende) {
                zweig.bedingung = verlangeBedingung({nachWenn(satz_, aktionsende + 1, ende), ende});
                gut = zweig.bedingung != nullptr && gut;
            } else if (ende != b.ende) {
                meldeSyntax(stelle(ende + 1), "Nach einem 'sonst' ohne Bedingung ist kein weiteres 'sonst' möglich.");
                return false;
            }
        }
        gut = parseAktion({i, aktionsende}, kontext_.inSchleife, zweig.koerper) && gut;
        wenn->zweige.push_back(std::move(zweig));
        zweig = {};
        erster = false;
        if (ende == b.ende) {
            break;
        }
        i = ende + 2;
    }
    if (gut) {
        aus.push_back(std::move(wenn));
    }
    return gut;
}

/** @brief Parst "Solange …, Körper" oder "Körper, solange …". @param b Bereich. @param solange Index von "solange". @param aus Erhält die Anweisung. @return true bei gültigem Aufbau. */
bool Satzbau::parseSchleife(Bereich b, std::size_t solange, Anweisungen& aus) {
    auto schleife = std::make_unique<ast::Schleife>(stelle(b.anfang));
    schleife->kopfgeprueft = solange == b.anfang;
    Bereich kopf{solange + 1, b.ende};
    if (kopf.laenge() > 0 && satz_[kopf.anfang].art == TokenArt::KOMMA) {
        ++kopf.anfang;
    }
    Bereich koerper{b.anfang, solange};
    if (schleife->kopfgeprueft) {
        const std::size_t komma = bedingungsende(kopf);
        koerper = {std::min(komma + 1, b.ende), b.ende};
        kopf.ende = komma;
    } else if (satz_[solange - 1].art == TokenArt::KOMMA) {
        --koerper.ende;
    }
    bool gut = false;
    if (kopf.laenge() > 0 && istWort(satz_, kopf.anfang, "bis")) {
        schleife->bis = true;
        static const Muster BIS = uebersetze("bis {N:n} {P:g} ist").front();
        gut = versuche(kopf, [&] {
            Treffer t;
            if (!passt(satz_, kopf, BIS, t, &weitester_)) {
                return false;
            }
            schleife->laufvariable = name(t['n']);
            schleife->grenze = wert(t['g']);
            return true;
        });
    } else {
        schleife->bedingung = verlangeBedingung(kopf);
        gut = schleife->bedingung != nullptr;
    }
    if (koerper.laenge() == 0) {
        if (gut) {
            meldeSyntax(stelle(b.ende - 1), "Der Schleife fehlt die Anweisung, die wiederholt wird.");
        }
        return false;
    }
    gut = parseAktion(koerper, true, schleife->koerper) && gut;
    if (gut) {
        aus.push_back(std::move(schleife));
    }
    return gut;
}

/** @brief Parst einen Block oder eine einzelne Aktion. @param b Bereich. @param inSchleife Die Aktion ist ein Schleifenkörper. @param aus Erhält die Anweisungen. @return true bei gültigem Aufbau. */
bool Satzbau::parseAktion(Bereich b, bool inSchleife, Anweisungen& aus) {
    const Kontext aussen = kontext_;
    const Kontext innen{false, aussen.inFunktion, inSchleife};
    if (b.laenge() == 1 && satz_[b.anfang].art == TokenArt::ZITAT) {
        aus = block(b.anfang, innen);
        return true;
    }
    if (b.laenge() == 0) {
        meldeSyntax(stelle(b.anfang), "Hier fehlt eine Aktion.");
        return false;
    }
    kontext_ = innen;
    const bool gut = versuche(b, [&] {
        aus.clear();
        if (parseEinfach(b, true, aus)) {
            return true;
        }
        // Zwei gültige Sätze mit "und" sind hier der häufigste Fehler; dafür gibt es einen genaueren Grund.
        for (std::size_t und = b.anfang + 1; !satz_.nachsichtig && und + 1 < b.ende; ++und) {
            aus.clear();
            if (istWort(satz_, und, "und") && parseEinfach({b.anfang, und}, true, aus) && parseFolge({und + 1, b.ende}, aus)) {
                meldeSyntax(stelle(b.anfang), "Mehrere Anweisungen müssen hier in einem Block in Anführungszeichen stehen.");
                return true;
            }
        }
        return false;
    });
    for (ast::AnweisungPtr& a : aus) {
        a->satz = satznummer_;
    }
    kontext_ = aussen;
    return gut;
}

/** @brief Parst mit "und" verbundene Anweisungen. @param b Bereich. @param aus Erhält die Anweisungen. @return true bei einem Treffer. */
bool Satzbau::parseFolge(Bereich b, Anweisungen& aus) {
    if (parseEinfach(b, false, aus)) {
        return true;
    }
    const std::size_t marke = meldungen_.size();
    const std::size_t anzahl = aus.size();
    // "und" gehört zuerst zur laufenden Phrase, deshalb beginnt die Suche beim letzten (REQ-LEX-09).
    for (std::size_t und = b.ende; und-- > b.anfang + 1;) {
        if (!istWort(satz_, und, "und")) {
            continue;
        }
        const std::size_t ende = satz_[und - 1].art == TokenArt::KOMMA ? und - 1 : und;
        if (parseEinfach({b.anfang, ende}, false, aus) && parseFolge({und + 1, b.ende}, aus)) {
            return true;
        }
        aus.resize(anzahl);
        meldungen_.resize(marke);
    }
    return false;
}

/** @brief Parst genau eine Anweisung über die Regeln. @param b Bereich. @param alsAktion Einzelne Aktion: Inversion ist erlaubt, dafür nicht jede Anweisung. @param aus Erhält die Anweisungen. @return true bei einem Treffer. */
bool Satzbau::parseEinfach(Bereich b, bool alsAktion, Anweisungen& aus) {
    if (b.laenge() == 0) {
        return false;
    }
    const std::size_t marke = meldungen_.size();
    const std::size_t anzahl = aus.size();
    // Nur Regeln, deren Verb im Satz vorkommt, können passen.
    std::vector<std::size_t> kandidaten;
    for (std::size_t i = b.anfang; i < b.ende; ++i) {
        if (const auto treffer = regelwerk().nachWort.find(phrasenwort(satz_, i)); treffer != regelwerk().nachWort.end()) {
            kandidaten.insert(kandidaten.end(), treffer->second.begin(), treffer->second.end());
        }
    }
    std::sort(kandidaten.begin(), kandidaten.end());
    kandidaten.erase(std::unique(kandidaten.begin(), kandidaten.end()), kandidaten.end());
    // Ist das Verb unbekannt, zeigt die Meldung auf das Wort hinter dem Subjekt.
    if (const auto subjekt = enden(satz_, Teilart::SUBJEKT, b.anfang, b.ende); !subjekt.empty()) {
        erreicht(subjekt.front());
    }
    const auto pruefe = [&](const Uebersetzt& u, const Muster& m, bool mitPronomen) {
        Treffer t;
        if (!passt(satz_, b, m, t, &weitester_, mitPronomen)) {
            return false;
        }
        anweisung_ = b;
        if (u.regel->bau(*this, t, u.regel->wert, aus)) {
            if (alsAktion && !u.regel->alsAktion) {
                meldeSyntax(stelle(b.anfang), "Diese Anweisung muss hier in einem Block in Anführungszeichen stehen.");
            }
            return true;
        }
        aus.resize(anzahl);
        meldungen_.resize(marke);
        return false;
    };
    // Eine Phrase, die jedes Wort nennt, geht einer vor, die ein Pronomen überspringt: "Emma nennt sich 15." ist die
    // Zuweisung "nennt sich" und nicht die Ausgabe "nennt" (REQ-LEX-08).
    bool pronomen = false;
    for (std::size_t i = b.anfang; i < b.ende; ++i) {
        pronomen = pronomen || istPronomen(satz_, i);
    }
    for (const bool mitPronomen : {false, true}) {
        if (mitPronomen && !pronomen) {
            break;
        }
        for (const std::size_t nummer : kandidaten) {
            const Uebersetzt& u = regelwerk().alle[nummer];
            if (pruefe(u, u.muster, mitPronomen) || (alsAktion && !u.invers.empty() && pruefe(u, u.invers, mitPronomen))) {
                return true;
            }
        }
    }
    return false;
}

} // namespace deutsch::parser

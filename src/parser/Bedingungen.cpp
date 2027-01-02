/**
 * @file Bedingungen.cpp
 * @brief Bedingungen (EBNF condition): Klammern vor "und" vor "oder", sonst von links nach rechts.
 */
#include <array>

#include "Satzbau.hpp"

namespace deutsch::parser {
namespace {

using ast::BedingungPtr;
using ast::Vergleichsart;

/** @brief Form eines Vergleichs mit fester Operation. */
struct Vergleichsform {
    std::string_view muster;   ///< Muster mit den Operanden l und r.
    Vergleichsart art;         ///< Operation.
};
// "ist" darf bei "A B ist" nicht vor den genaueren Formen stehen, deshalb steht diese zuletzt.
constexpr Vergleichsform FORMEN[] = {{"{OP:l} gleich groß ist wie {OP:r}", Vergleichsart::GLEICH},
                                     {"{OP:l} den gleichen Wert wie {OP:r} hat", Vergleichsart::GLEICH},
                                     {"{OP:l} und {OP:r} gleich groß sind", Vergleichsart::GLEICH},
                                     {"{OP:l} gleich {OP:r} ist", Vergleichsart::GLEICH},
                                     {"{OP:l} ungleich {OP:r} ist", Vergleichsart::UNGLEICH},
                                     {"{OP:l} {V:v} [ gleich ] [ als ] [ {OP:r} ] ist", Vergleichsart::GROESSER},
                                     {"{OP:l} {OP:r} ist", Vergleichsart::GLEICH}};

/** @brief Übersetztes Muster samt Operation. */
struct Form {
    Muster muster;       ///< Muster.
    Vergleichsart art;   ///< Operation.
};

/** @brief Liefert alle übersetzten Vergleichsformen. @return Formen. */
const std::vector<Form>& formen() {
    static const std::vector<Form> ALLE = [] {
        std::vector<Form> alle;
        for (const Vergleichsform& f : FORMEN) {
            for (Muster& m : uebersetze(f.muster)) {
                alle.push_back({std::move(m), f.art});
            }
        }
        return alle;
    }();
    return ALLE;
}

/** @brief Prüft, ob ein Vergleichswort "größer" bedeutet. @param s Satz. @param i Index. @return true bei "größer" und Synonymen. */
bool istGroesser(const Satz& s, std::size_t i) {
    static constexpr std::array<std::string_view, 7> WOERTER = {"größer", "älter", "schwerer", "höher", "länger", "weiter", "stärker"};
    for (const std::string_view w : WOERTER) {
        if (istWort(s, i, w)) {
            return true;
        }
    }
    return false;
}

/** @brief Verbindet zwei Bedingungen. @param art UND oder ODER. @param a Linke Seite oder nullptr. @param b Rechte Seite. @return Verbundene Bedingung; b, wenn a fehlt. */
BedingungPtr verbinde(ast::BedingungsArt art, BedingungPtr a, BedingungPtr b) {
    if (!a) {
        return b;
    }
    auto neu = std::make_unique<ast::Bedingung>();
    neu->art = art;
    neu->stelle = a->stelle;
    neu->a = std::move(a);
    neu->b = std::move(b);
    return neu;
}

/** @brief Sucht ein Bindewort außerhalb von Klammern. @param s Satz. @param b Bereich. @param wort "und" oder "oder". @return Index oder b.ende. */
std::size_t bindewort(const Satz& s, Bereich b, std::string_view wort) {
    int tiefe = 0;
    for (std::size_t i = b.anfang; i < b.ende; ++i) {
        tiefe += s[i].art == TokenArt::KLAMMER_AUF ? 1 : s[i].art == TokenArt::KLAMMER_ZU ? -1 : 0;
        if (tiefe == 0 && istWort(s, i, wort)) {
            return i;
        }
    }
    return b.ende;
}

/** @brief Lässt ein Komma vor einem Bindewort weg. @param s Satz. @param b Bereich vor dem Bindewort. @return Bereich ohne Komma am Ende. */
Bereich ohneKomma(const Satz& s, Bereich b) {
    if (b.laenge() > 0 && s[b.ende - 1].art == TokenArt::KOMMA) {
        --b.ende;
    }
    return b;
}

} // namespace

/** @brief Parst einen Vergleich oder eine Klammer. @param b Bereich. @return Bedingung oder nullptr. */
ast::BedingungPtr Satzbau::vergleich(Bereich b) {
    if (b.laenge() < 2) {
        return nullptr;
    }
    if (satz_[b.anfang].art == TokenArt::KLAMMER_AUF) {
        return satz_[b.ende - 1].art == TokenArt::KLAMMER_ZU ? bedingung({b.anfang + 1, b.ende - 1}) : nullptr;
    }
    for (const Form& f : formen()) {
        Treffer t;
        if (!passt(satz_, b, f.muster, t, &weitester_)) {
            continue;
        }
        auto v = std::make_unique<ast::Bedingung>();
        v->stelle = stelle(b.anfang);
        v->vergleich = f.art;
        v->links = wert(t['l']);
        if (t.hat('r')) {
            v->rechts = wert(t['r']);
        }
        if (t.hat('v')) {
            const std::size_t wortstelle = t['v'].anfang;
            const std::size_t ende = t.hat('r') ? t['r'].anfang : b.ende;
            bool gleich = false;
            for (std::size_t i = wortstelle + 1; i < ende; ++i) {
                gleich = gleich || istWort(satz_, i, "gleich");
                v->mitAls = v->mitAls || istWort(satz_, i, "als");
            }
            v->vergleich = istGroesser(satz_, wortstelle) ? (gleich ? Vergleichsart::GROESSER_GLEICH : Vergleichsart::GROESSER)
                                                          : (gleich ? Vergleichsart::KLEINER_GLEICH : Vergleichsart::KLEINER);
            v->nachLaenge = istWort(satz_, wortstelle, "länger") || istWort(satz_, wortstelle, "kürzer");
        }
        return v;
    }
    return nullptr;
}

/** @brief Parst eine Bedingung aus mit "und" verbundenen Teilen. @param b Bereich. @return Bedingung oder nullptr. */
ast::BedingungPtr Satzbau::undBedingung(Bereich b) {
    // "A und B gleich groß sind" enthält selbst ein "und": Ein Teil endet beim ersten "und", bis zu dem er ein Vergleich ist.
    BedingungPtr ergebnis;
    std::size_t suche = b.anfang;
    while (true) {
        const std::size_t und = bindewort(satz_, {suche, b.ende}, "und");
        BedingungPtr teil = vergleich(ohneKomma(satz_, {b.anfang, und}));
        if (teil) {
            ergebnis = verbinde(ast::BedingungsArt::UND, std::move(ergebnis), std::move(teil));
            b.anfang = und + 1;
        }
        if (und == b.ende) {
            return b.anfang == und + 1 ? std::move(ergebnis) : nullptr;
        }
        suche = und + 1;
    }
}

/** @brief Baut eine Bedingung. @param b Bereich. @return Bedingung oder nullptr, wenn der Bereich keine ist. */
ast::BedingungPtr Satzbau::bedingung(Bereich b) {
    BedingungPtr ergebnis;
    while (true) {
        const std::size_t oder = bindewort(satz_, b, "oder");
        BedingungPtr teil = undBedingung(oder == b.ende ? b : ohneKomma(satz_, {b.anfang, oder}));
        if (!teil) {
            return nullptr;
        }
        ergebnis = verbinde(ast::BedingungsArt::ODER, std::move(ergebnis), std::move(teil));
        if (oder == b.ende) {
            return ergebnis;
        }
        b.anfang = oder + 1;
    }
}

} // namespace deutsch::parser

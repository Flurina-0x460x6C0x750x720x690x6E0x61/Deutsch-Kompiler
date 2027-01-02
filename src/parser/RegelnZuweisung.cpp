/**
 * @file RegelnZuweisung.cpp
 * @brief Zuweisungen, Deklarationen, Strukturen und Arrays (EBNF Abschnitt 2, Synonyme.md Abschnitte 1 und 11).
 */
#include "Satzbau.hpp"

namespace deutsch::parser {
namespace {

using ast::Rechenart;
using ast::Verbgruppe;

/** @brief Meldet einen Platzhalter ohne Rechnung, z. B. "Paul ist <Emma>." (REQ-SYN-01). @param b Satzbau. @param w Wert. @param ziel Ziel der Zuweisung für die Meldung. */
void pruefePlatzhalter(Satzbau& b, const ast::Ausdruck& w, const std::string& ziel) {
    if (w.art == ast::AusdrucksArt::NAME && ast::als<ast::NameAusdruck>(w).alsPlatzhalter) {
        b.melde(FEHLER_ZUWEISUNG_OHNE_WERT, w.stelle, {{"Variablenname", ziel}});
    }
}

/** @brief Liefert den Text des Ziels für Meldungen. @param b Satzbau. @param ziel Bereich des Ziels. @return Text wie geschrieben. */
std::string zieltext(const Satzbau& b, Bereich ziel) {
    std::string text;
    for (std::size_t i = ziel.anfang; i < ziel.ende; ++i) {
        text += (text.empty() ? "" : " ") + b.satz()[i].text;
    }
    return text;
}

/**
 * @brief Baut eine Zuweisung an eine Variable oder ein Element.
 * @param b Satzbau. @param t Treffer: s Ziel, w Wert oder c Rechnung ohne Klammern oder m Zahl nach "minus", e Einheit.
 * @param gruppe Verbgruppe. @param aus Ziel.
 * @return true.
 */
bool zuweisung(Satzbau& b, const Treffer& t, int gruppe, ast::Anweisungen& aus) {
    auto& z = neu<ast::Zuweisung>(b, aus);
    z.verb = static_cast<Verbgruppe>(gruppe);
    const std::string ziel = zieltext(b, t['s']);
    if (t.hat('m')) {
        z.wert = b.zahl(t['m'].anfang, true);
    } else if (t.hat('w')) {
        z.wert = b.wert(t['w']);
        pruefePlatzhalter(b, *z.wert, ziel);
    } else {
        // Ohne Klammern: erst zuweisen, dann mit dem Ziel weiterrechnen bzw. anhängen (REQ-SYN-01).
        const std::vector<Rechenglied> glieder = zerlegeRechnung(b.satz(), t['c']);
        z.wert = b.wert(glieder.front().operand);
        pruefePlatzhalter(b, *z.wert, ziel);
        bool punktAmZiel = true;   // "Emma * 2 + 3": Faktoren direkt hinter dem ersten Wert gehören zum Ziel.
        for (std::size_t i = 1; i < glieder.size(); ++i) {
            const Rechenart op = b.rechenart(glieder[i]);
            if (z.verb == Verbgruppe::HEISST && op != Rechenart::SUMME) {
                b.meldeSyntax(b.stelle(glieder[i].zeichen), "An einen Text kann nur mit '+' oder 'plus' etwas angehängt werden. Eine Rechnung "
                                                            "steht in Klammern, z. B. '<Emma - 2>'.");
            }
            ast::AusdruckPtr o = b.operand(glieder[i]);
            pruefePlatzhalter(b, *o, ziel);
            const bool punkt = op == Rechenart::PRODUKT || op == Rechenart::QUOTIENT;
            if (punkt && !punktAmZiel) {
                auto r = std::make_unique<ast::RechnungAusdruck>(z.folgen.back().operand->stelle, op);
                r->links = std::move(z.folgen.back().operand);
                r->rechts = std::move(o);
                z.folgen.back().operand = std::move(r);
                continue;
            }
            punktAmZiel = punktAmZiel && punkt;
            z.folgen.push_back({op, std::move(o)});
        }
    }
    z.einheit = b.wort(t['e']);
    z.nomen = b.wort(t['k']);
    z.ziel = b.subjekt(t['s']);
    return true;
}

/** @brief Meldet eine Zuweisung, der der Wert fehlt ("Anna ist."). @param b Satzbau. @param t Treffer: s Ziel. @param aus Erhält einen FEHLER-Knoten. @return true. */
bool ohneWert(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    b.melde(FEHLER_ZUWEISUNG_OHNE_WERT, b.anweisungsanfang(), {{"Variablenname", zieltext(b, t['s'])}});
    aus.push_back(std::make_unique<ast::EinfacheAnweisung>(ast::AnweisungsArt::FEHLER, b.anweisungsanfang()));
    return true;
}

/** @brief Baut "hat seinen Namen in … geändert". @param b Satzbau. @param t Treffer: s Strukturvariable, f Feld, w Wert. @param aus Ziel. @return true. */
bool feldGeaendert(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    auto& z = neu<ast::Zuweisung>(b, aus);
    z.verb = Verbgruppe::HAT_DEN_WERT;
    z.istFeldaenderung = true;
    z.ziel = b.subjekt(t['s']);
    z.nomen = b.feldname(t['f'], zieltext(b, t['s'])).text;
    z.wert = b.wert(t['w']);
    pruefePlatzhalter(b, *z.wert, z.nomen);
    return true;
}

/** @brief Baut "Im ersten Feld … wird … hineingeschrieben". @param b Satzbau. @param t Treffer: f Feld, z Zeile, a Array, w Wert. @param aus Ziel. @return true. */
bool hineingeschrieben(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    auto& z = neu<ast::Zuweisung>(b, aus);
    z.verb = Verbgruppe::HAT_DEN_WERT;
    auto e = std::make_unique<ast::ElementAusdruck>(b.anweisungsanfang(), ast::ElementArt::ARRAY);
    e->behaelter = b.name(t['a']);
    e->position = b.position(t['f']);
    e->zeile = b.position(t['z']);
    z.ziel.art = ast::SubjektArt::ELEMENT;
    z.ziel.stelle = e->stelle;
    z.ziel.element = std::move(e);
    z.wert = b.wert(t['w']);
    pruefePlatzhalter(b, *z.wert, b.wort(t['a']));
    return true;
}

/** @brief Baut "Anna ist ein Text." @param b Satzbau. @param t Treffer: s Variable. @param typ Deklarationstyp. @param aus Ziel. @return true. */
bool deklaration(Satzbau& b, const Treffer& t, int typ, ast::Anweisungen& aus) {
    auto& d = neu<ast::Deklaration>(b, aus);
    d.ziel = b.subjekt(t['s']);
    d.typ = static_cast<ast::Deklarationstyp>(typ);
    return true;
}

/** @brief Baut "A, B und C sind Obst." @param b Satzbau. @param t Treffer: l Werte, n Liste. @param aus Ziel. @return true. */
bool listenbildung(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    auto& l = neu<ast::Listenbildung>(b, aus);
    for (const Aufzaehlungsglied& g : zerlegeAufzaehlung(b.satz(), t['l'])) {
        l.elemente.push_back(b.wert(g.wert));
    }
    l.ziel = b.name(t['n']);
    return true;
}

/**
 * @brief Baut "Eine Person besteht aus einen Namen, hat ein Alter und einen Wohnort."
 * @param b Satzbau. @param t Treffer: n Struktur, r Feldliste. @param aus Ziel.
 * @return false, wenn die Feldliste nicht passt.
 */
bool strukturDefinition(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    const Satz& s = b.satz();
    auto& d = neu<ast::StrukturDefinition>(b, aus);
    d.name = b.name(t['n'], Rolle::STRUKTUR);
    std::size_t i = t['r'].anfang;
    const std::size_t ende = t['r'].ende;
    while (true) {
        if (i < ende && istWort(s, i, "hat") && !d.felder.empty()) {
            ++i;
        }
        if (i < ende && istArtikel(s, i)) {
            ++i;
        }
        b.erreicht(i);
        if (i >= ende || !istFeldname(s, i)) {
            return false;
        }
        d.felder.push_back(b.feldname({i, i + 1}, d.name.text));
        ++i;
        if (i == ende) {
            return true;
        }
        b.erreicht(i);
        if (s[i].art == TokenArt::KOMMA) {
            ++i;
        } else if (istWort(s, i, "und")) {
            ++i;
        } else {
            return false;
        }
    }
}

/** @brief Form einer Feldinitialisierung. */
struct Initform {
    Muster muster;     ///< Muster mit f Feld, w Wert, e Einheit.
    Verbgruppe verb;   ///< Verbgruppe.
};

/** @brief Liefert die Formen der Feldinitialisierung (EBNF field_init). @return Formen. */
const std::vector<Initform>& initformen() {
    static const std::vector<Initform> ALLE = [] {
        std::vector<Initform> alle;
        static constexpr std::pair<std::string_view, Verbgruppe> TEXTE[] = {
            {"besitzt|besitzen {ART:a} {FN:f} {W:w} [ {E:e} ]", Verbgruppe::HAT_DEN_WERT},
            {"hat|haben {ART:a} {FN:f} von {W:w} [ {E:e} ]", Verbgruppe::HAT_DEN_WERT},
            {"{FN:f} ist {W:w} [ {E:e} ]", Verbgruppe::IST}};
        for (const auto& [text, verb] : TEXTE) {
            for (Muster& m : uebersetze(text)) {
                alle.push_back({std::move(m), verb});
            }
        }
        return alle;
    }();
    return ALLE;
}

/** @brief Baut Feldinitialisierungen ab einer Stelle. @param b Satzbau. @param i Anfang. @param ende Ende. @param struktur Strukturname. @param plural Die Verben stehen wegen eines Plural-Subjekts im Plural. @param felder Ziel. @return true, wenn der ganze Rest passt. */
bool feldinits(Satzbau& b, std::size_t i, std::size_t ende, const std::string& struktur, bool plural, std::vector<ast::FeldInit>& felder) {
    const Satz& s = b.satz();
    for (std::size_t k = i + 1; k <= ende; ++k) {
        if (k != ende && s[k].art != TokenArt::KOMMA && !istWort(s, k, "und")) {
            continue;
        }
        for (const Initform& form : initformen()) {
            Treffer t;
            std::size_t weit = i;
            const bool gut = passt(s, {i, k}, form.muster, t, &weit);
            b.erreicht(weit);
            // Die Form mit "ist" verlangt ein Pronomen davor ("sein Alter ist 25").
            if (!gut || (form.verb == Verbgruppe::IST && !istPronomen(s, i))) {
                continue;
            }
            // Bei "ist" ist das Feld das Subjekt, sonst die Strukturvariable ("besitzen", "haben").
            if (form.verb != Verbgruppe::IST && (istWort(s, i, "besitzen") || istWort(s, i, "haben")) != plural) {
                continue;
            }
            ast::FeldInit init;
            init.feld = b.feldname(t['f'], struktur);
            init.wert = b.wert(t['w']);
            pruefePlatzhalter(b, *init.wert, init.feld.text);
            init.einheit = b.wort(t['e']);
            init.verb = form.verb;
            felder.push_back(std::move(init));
            if (k == ende) {
                return true;
            }
            const std::size_t weiter = s[k].art == TokenArt::KOMMA && k + 1 < ende && istWort(s, k + 1, "und") ? k + 2 : k + 1;
            if (weiter < ende && feldinits(b, weiter, ende, struktur, plural, felder)) {
                return true;
            }
            felder.pop_back();
        }
    }
    return false;
}

/** @brief Baut "Paul ist eine Person, …". @param b Satzbau. @param t Treffer: s Variable, t Struktur, r Felder. @param aus Ziel. @return false, wenn die Felder nicht passen. */
bool strukturInstanz(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    auto& i = neu<ast::StrukturInstanz>(b, aus);
    b.nameOderSubjekt(t['s'], i.variable, i.subjekt);
    i.struktur = b.name(t['t'], Rolle::STRUKTUR);
    return !t.hat('r') || feldinits(b, t['r'].anfang, t['r'].ende, i.struktur.text, istPlural(b.satz(), t['s']), i.felder);
}

/** @brief Baut "Ein Spielbrett besteht aus 3 * 3 Feldern". @param b Satzbau. @param t Treffer: n Name, x erste Zahl, y zweite Zahl. @param art Elementart. @param aus Ziel. @return true. */
bool arrayDefinition(Satzbau& b, const Treffer& t, int art, ast::Anweisungen& aus) {
    auto& a = neu<ast::ArrayDefinition>(b, aus);
    a.name = b.name(t['n']);
    a.elementart = static_cast<ast::ArrayElementart>(art);
    if (t.hat('y')) {
        a.zeilen = b.zahl(t['x'].anfang);
        a.felder = b.zahl(t['y'].anfang);
    } else {
        a.felder = b.zahl(t['x'].anfang);
    }
    return true;
}

/** @brief Baut "X ist der Wert, der … steht." @param b Satzbau. @param t Treffer: s Ziel; f Feld, p Position, z Zeile, n Strukturfeld; a Behälter. @param art ElementArt. @param aus Ziel. @return true. */
bool wertLesen(Satzbau& b, const Treffer& t, int art, ast::Anweisungen& aus) {
    auto& w = neu<ast::WertLesen>(b, aus);
    w.ziel = b.subjekt(t['s']);
    const Bereich wo = t.hat('f') ? t['f'] : t.hat('p') ? t['p'] : t['n'];
    w.quelle = std::make_unique<ast::ElementAusdruck>(b.stelle(wo.anfang), static_cast<ast::ElementArt>(art));
    w.quelle->behaelter = b.name(t['a']);
    if (t.hat('n')) {
        w.quelle->feld = b.feldname(t['n'], w.quelle->behaelter.text);
    } else {
        w.quelle->position = b.position(wo);
        w.quelle->zeile = b.position(t['z']);
    }
    return true;
}

constexpr int IST = static_cast<int>(Verbgruppe::IST);
constexpr int HEISST = static_cast<int>(Verbgruppe::HEISST);
constexpr int WERT = static_cast<int>(Verbgruppe::HAT_DEN_WERT);
constexpr int MENGE = static_cast<int>(Verbgruppe::HAT_MENGE);
constexpr int TEXT = static_cast<int>(ast::ArrayElementart::TEXT);
constexpr int KOMMAZAHL = static_cast<int>(ast::ArrayElementart::KOMMAZAHL);
constexpr int GANZZAHL = static_cast<int>(ast::ArrayElementart::GANZZAHL);
constexpr int ARRAY = static_cast<int>(ast::ElementArt::ARRAY);

// Die Reihenfolge ist wichtig: Spezifische Phrasen stehen vor den allgemeinen (REQ-LEX-08).
// Elemente ("Die Position 2 von der Liste …") brauchen einen Block, weil die EBNF unter
// single_loop_action nur assignment nennt; deshalb gibt es dafür eigene Regeln mit EL.
constexpr Regel REGELN[] = {
    {"{S:s} !ist ein|eine Text", deklaration, static_cast<int>(ast::Deklarationstyp::TEXT), false},
    {"{S:s} !ist ein|eine Zahl", deklaration, static_cast<int>(ast::Deklarationstyp::ZAHL), false},
    {"{S:s} !ist ein|eine Gleitkommazahl", deklaration, static_cast<int>(ast::Deklarationstyp::GLEITKOMMAZAHL), false},

    {"{S:s} !ist der Wert , der im {O:f} Feld [ in der {O:z} Zeile ] vom {B:a} steht", wertLesen, ARRAY, false},
    {"{S:s} !ist der Wert , der im {O:f} Feld [ in der {O:z} Zeile ] von dem|der {B:a} steht", wertLesen, ARRAY, false},
    {"{S:s} !ist der Wert , der an der Position {P:p} von der Liste {B:a} steht", wertLesen, static_cast<int>(ast::ElementArt::LISTE), false},
    {"{S:s} !ist der Wert , der an der Position {P:p} [ in der Zeile {P:z} ] des Arrays {B:a} steht", wertLesen, ARRAY, false},
    {"{S:s} !ist der Wert , der im Feld {FN:n} der Struktur {B:a} steht", wertLesen, static_cast<int>(ast::ElementArt::STRUKTUR), false},

    {"im {O:f} Feld [ in der {O:z} Zeile ] vom {B:a} wird {W:w} hineingeschrieben", hineingeschrieben, 0, false},
    {"im {O:f} Feld [ in der {O:z} Zeile ] von dem|der {B:a} wird {W:w} hineingeschrieben", hineingeschrieben, 0, false},

    {"ein|eine {B:n} besteht aus {L:x} [ * {L:y} ] Feldern", arrayDefinition, 0, false},
    {"ein|eine {B:n} besteht aus {L:x} [ * {L:y} ] Feldern , wo Buchstaben|Zeichenketten|Text hineingeschrieben werden können", arrayDefinition, TEXT, false},
    {"ein|eine {B:n} besteht aus {L:x} [ * {L:y} ] Feldern , wo Zahlen hineingeschrieben werden können", arrayDefinition, KOMMAZAHL, false},
    {"ein|eine {B:n} besteht aus {L:x} [ * {L:y} ] Feldern , wo Ganzzahlen hineingeschrieben werden können", arrayDefinition, GANZZAHL, false},

    {"{LL:l} sind {B:n}", listenbildung},

    {"{S:s} !hat in {ZN:w} umbenannt", zuweisung, HEISST},
    {"{S:s} !hat {FN:f} in {W:w} geändert|umgeändert|abgeändert|verwandelt|umgewandelt|korrigiert", feldGeaendert, 0, false},
    {"{S:s} !hat {L:w} [ {E:e} ] {K:k}", zuweisung, MENGE},

    // Zuweisung eines Texts
    {"{S:s} !heißt {W:w} [ {E:e} ] [ alt ]", zuweisung, HEISST},
    {"{S:s} !heißt {C:c}", zuweisung, HEISST},
    {"{S:s} !ist benannt {W:w} [ {E:e} ] [ alt ]", zuweisung, HEISST},
    {"{S:s} !ist benannt {C:c}", zuweisung, HEISST},
    {"{S:s} !ist bezeichnet als {W:w} [ {E:e} ] [ alt ]", zuweisung, HEISST},
    {"{S:s} !ist bezeichnet als {C:c}", zuweisung, HEISST},
    {"{S:s} !wird genannt|betitelt {W:w} [ {E:e} ] [ alt ]", zuweisung, HEISST},
    {"{S:s} !wird genannt|betitelt {C:c}", zuweisung, HEISST},
    {"{S:s} !wird {W:w} [ {E:e} ] [ alt ] genannt|betitelt", zuweisung, HEISST},
    {"{S:s} !wird {C:c} genannt|betitelt", zuweisung, HEISST},
    {"{S:s} !wird bezeichnet als {W:w} [ {E:e} ] [ alt ]", zuweisung, HEISST},
    {"{S:s} !wird bezeichnet als {C:c}", zuweisung, HEISST},
    {"{S:s} !wird als {W:w} [ {E:e} ] [ alt ] bezeichnet", zuweisung, HEISST},
    {"{S:s} !wird als {C:c} bezeichnet", zuweisung, HEISST},
    {"{S:s} !trägt|hat den Namen {W:w} [ {E:e} ] [ alt ]", zuweisung, HEISST},
    {"{S:s} !trägt|hat den Namen {C:c}", zuweisung, HEISST},
    {"{S:s} !trägt die Bezeichnung {W:w} [ {E:e} ] [ alt ]", zuweisung, HEISST},
    {"{S:s} !trägt die Bezeichnung {C:c}", zuweisung, HEISST},
    {"{S:s} !nennt sich {W:w} [ {E:e} ] [ alt ]", zuweisung, HEISST},
    {"{S:s} !nennt sich {C:c}", zuweisung, HEISST},
    {"{S:s} !hat|enthält|beinhaltet den Text {W:w} [ {E:e} ] [ alt ]", zuweisung, HEISST},
    {"{S:s} !hat|enthält|beinhaltet den Text {C:c}", zuweisung, HEISST},
    {"{S:s} !besteht aus dem Text {W:w} [ {E:e} ] [ alt ]", zuweisung, HEISST},
    {"{S:s} !besteht aus dem Text {C:c}", zuweisung, HEISST},

    // Typ aus dem Wert
    {"{S:s} !hat|besitzt|erhält|bekommt|führt den Wert [ von ] {W:w} [ {E:e} ]", zuweisung, WERT},
    {"{S:s} !hat|besitzt|erhält|bekommt|führt den Wert [ von ] {C:c}", zuweisung, WERT},
    {"{S:s} !wird nun der Wert {W:w} [ {E:e} ] übergeben|gegeben|zugewiesen|zugeteilt|überreicht|überlassen", zuweisung, WERT},
    {"{S:s} !wird nun der Wert {C:c} übergeben|gegeben|zugewiesen|zugeteilt|überreicht|überlassen", zuweisung, WERT},
    // Bei einem Plural-Subjekt gilt neben "werden" auch "wird", weil grammatisch "der Wert" das Subjekt ist.
    {"{S:s} ~wird nun der Wert {W:w} [ {E:e} ] übergeben|gegeben|zugewiesen|zugeteilt|überreicht|überlassen", zuweisung, WERT},
    {"{S:s} ~wird nun der Wert {C:c} übergeben|gegeben|zugewiesen|zugeteilt|überreicht|überlassen", zuweisung, WERT},

    // Strukturen; "besteht aus dem Text" mit Wert und Arrays stehen weiter oben
    {"ein|eine {B:n} besteht aus {REST:r}", strukturDefinition, 0, false},
    {"{S:s} !ist ein|eine {B:t}", strukturInstanz, 0, false},
    {"{S:s} !ist {ART:a} {B:t} , {REST:r}", strukturInstanz, 0, false},

    // Zuweisung einer Zahl
    {"{S:s} !ist|lautet|entspricht|beträgt|misst {W:w} [ {E:e} ] [ alt ]", zuweisung, IST},
    {"{S:s} !ist|lautet|entspricht|beträgt|misst {C:c}", zuweisung, IST},
    {"{S:s} !ist|lautet|entspricht|beträgt|misst minus {L:m} [ {E:e} ] [ alt ]", zuweisung, IST},
    {"{S:s} !beläuft sich auf {W:w} [ {E:e} ] [ alt ]", zuweisung, IST},
    {"{S:s} !beläuft sich auf {C:c}", zuweisung, IST},
    {"{S:s} !beläuft sich auf minus {L:m} [ {E:e} ]", zuweisung, IST},

    // Elemente: dieselben Verben
    {"{EL:s} heißt {W:w}", zuweisung, HEISST, false},
    {"{EL:s} ist benannt {W:w}", zuweisung, HEISST, false},
    {"{EL:s} ist|wird bezeichnet als {W:w}", zuweisung, HEISST, false},
    {"{EL:s} wird genannt|betitelt {W:w}", zuweisung, HEISST, false},
    {"{EL:s} wird {W:w} genannt|betitelt", zuweisung, HEISST, false},
    {"{EL:s} wird als {W:w} bezeichnet", zuweisung, HEISST, false},
    {"{EL:s} trägt|hat den Namen {W:w}", zuweisung, HEISST, false},
    {"{EL:s} trägt die Bezeichnung {W:w}", zuweisung, HEISST, false},
    {"{EL:s} nennt sich {W:w}", zuweisung, HEISST, false},
    {"{EL:s} hat|enthält|beinhaltet den Text {W:w}", zuweisung, HEISST, false},
    {"{EL:s} besteht aus dem Text {W:w}", zuweisung, HEISST, false},
    {"{EL:s} hat|besitzt|erhält|bekommt|führt den Wert [ von ] {W:w} [ {E:e} ]", zuweisung, WERT, false},
    {"{EL:s} wird nun der Wert {W:w} [ {E:e} ] übergeben|gegeben|zugewiesen|zugeteilt|überreicht|überlassen", zuweisung, WERT, false},
    {"{EL:s} ist|lautet|entspricht|beträgt|misst {W:w} [ {E:e} ]", zuweisung, IST, false},
    {"{EL:s} ist|lautet|entspricht|beträgt|misst minus {L:m} [ {E:e} ]", zuweisung, IST, false},
    {"{EL:s} beläuft sich auf {W:w} [ {E:e} ]", zuweisung, IST, false},

    // Zuletzt: Verb ohne Wert
    {"{T:s} !ist|lautet|entspricht|beträgt|misst|heißt", ohneWert},
    {"{T:s} !beläuft sich auf", ohneWert},
    {"{T:s} !hat|besitzt|erhält|bekommt|führt den Wert [ von ]", ohneWert},
};

} // namespace

/** @brief Regeln für Zuweisungen, Deklarationen, Strukturen und Arrays. @return Regeln. */
std::span<const Regel> regelnZuweisungen() { return REGELN; }

} // namespace deutsch::parser

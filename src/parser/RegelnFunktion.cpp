/**
 * @file RegelnFunktion.cpp
 * @brief Funktionen, Bibliotheken, Einstiegspunkt und Endpunkte (EBNF Abschnitt 6, Synonyme.md Abschnitt 4).
 */
#include <charconv>
#include <optional>

#include "Satzbau.hpp"
#include "deutsch/lexer/Wortschatz.hpp"

namespace deutsch::parser {
namespace {

using ast::AnweisungsArt;
using ast::Parameterart;

/// Grund bei einem Plural-Subjekt in Definition, Parameterdeklaration und Rückgabe.
constexpr const char* FUNKTIONSNAME = "Eine Funktion hat nur einen Namen; deshalb muss hier genau ein Name das Subjekt sein.";

/** @brief Meldet eine Anweisung, die nur auf oberster Ebene stehen darf. @param b Satzbau. */
void verlangeObersteEbene(Satzbau& b) {
    if (!b.kontext().oberste) {
        b.melde(FEHLER_ANWEISUNG_NUR_AUF_OBERSTER_EBENE, b.anweisungsanfang());
    }
}

/** @brief Meldet eine Anweisung, die nur in Funktionen stehen darf. @param b Satzbau. */
void verlangeFunktion(Satzbau& b) {
    if (!b.kontext().inFunktion) {
        b.melde(FEHLER_ANWEISUNG_NUR_IN_FUNKTION, b.anweisungsanfang());
    }
}

/** @brief Hängt einen Knoten ohne Daten an. @param b Satzbau. @param art Art. @param aus Ziel. */
void einfach(Satzbau& b, AnweisungsArt art, ast::Anweisungen& aus) {
    aus.push_back(std::make_unique<ast::EinfacheAnweisung>(art, b.anweisungsanfang()));
}

/** @brief Baut "Das Modul X wird eingebunden." @param b Satzbau. @param t Treffer: m Bibliothek. @param aus Ziel. @return true. */
bool modul(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    verlangeObersteEbene(b);
    neu<ast::ModulImport>(b, aus).modul = {b.wort(t['m']), b.stelle(t['m'].anfang)};
    return true;
}

/** @brief Baut den Einstiegspunkt (REQ-MOD-06). @param b Satzbau. @param aus Ziel. @return true. */
bool einstieg(Satzbau& b, const Treffer& /*t*/, int /*wert*/, ast::Anweisungen& aus) {
    verlangeObersteEbene(b);
    einfach(b, AnweisungsArt::EINSTIEGSPUNKT, aus);
    return true;
}

/** @brief Baut das Programm- oder Funktionsende (REQ-SEM-07). @param b Satzbau. @param t Treffer: r ignorierter Rest des Satzes. @param funktion 1 beim Funktionsende. @param aus Ziel. @return true. */
bool ende(Satzbau& b, const Treffer& t, int funktion, ast::Anweisungen& aus) {
    const bool inFunktion = b.kontext().inFunktion;
    if (inFunktion != (funktion != 0)) {
        b.melde(inFunktion ? FEHLER_PROGRAMMENDE_IN_FUNKTION : FEHLER_FUNKTIONSENDE_AUSSERHALB_FUNKTION, b.anweisungsanfang());
        einfach(b, AnweisungsArt::FEHLER, aus);
        return true;
    }
    if (t.hat('r')) {
        b.ignoriereAb(t['r'].anfang);
    }
    einfach(b, funktion != 0 ? AnweisungsArt::FUNKTIONSENDE : AnweisungsArt::PROGRAMMENDE, aus);
    return true;
}

/** @brief Baut eine Funktionsdefinition. @param b Satzbau. @param t Treffer: s Name, z Körper. @param aus Ziel. @return false bei einem Pronomen. */
bool definition(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    if (b.lehnePluralAb(t['s'], FUNKTIONSNAME, aus)) {
        return true;
    }
    // Am Satzanfang ist ein Pronomen ein verbotener Name (REQ-LEX-01), den name() genau meldet.
    if (t['s'].anfang != b.satz().satzanfang && istPersonalpronomen(b.satz(), t['s'].anfang)) {
        return false;
    }
    verlangeObersteEbene(b);
    const std::size_t koerper = t['z'].anfang;
    if (b.satz()[koerper].zitatart != lexer::Zitatart::EINFACH) {
        b.meldeSyntax(b.stelle(koerper), "Die Schritte einer Funktion müssen in einfachen Anführungszeichen (') stehen.");
    }
    auto& f = neu<ast::Funktionsdefinition>(b, aus);
    f.name = b.name(t['s'], Rolle::FUNKTION);
    f.koerper = b.block(koerper, {false, true, false});
    return true;
}

/** @brief Liefert die Parameterart eines Nomens. @param wort Nomen in Einzahl oder Mehrzahl. @return Art oder nullopt. */
std::optional<Parameterart> parameterart(std::string_view wort) {
    if (wort == "Zahl" || wort == "Zahlen") {
        return Parameterart::ZAHL;
    }
    if (wort == "Gleitkommazahl" || wort == "Gleitkommazahlen") {
        return Parameterart::GLEITKOMMAZAHL;
    }
    if (wort == "Text" || wort == "Texte") {
        return Parameterart::TEXT;
    }
    return wort == "Variable" || wort == "Variablen" || wort == "Parameter" ? std::optional(Parameterart::VARIABLE) : std::nullopt;
}

/** @brief Liest eine Anzahl. @param text Ziffern. @return Anzahl von 1 bis 1000 oder nullopt. */
std::optional<std::size_t> anzahl(const std::string& text) {
    std::size_t n = 0;
    const auto [rest, fehler] = std::from_chars(text.data(), text.data() + text.size(), n);
    // Annahme: Mehr als 1000 Parameter sind ein Tippfehler; die Grenze schützt vor riesigen Listen.
    return fehler == std::errc{} && rest == text.data() + text.size() && n >= 1 && n <= 1000 ? std::optional(n) : std::nullopt;
}

/**
 * @brief Liest den Teil nach "wobei" (EBNF param_spec).
 * @param b Satzbau. @param i Anfang. @param ende Ende. @param p Parameterdeklaration.
 * @return false, wenn der Teil nicht passt.
 */
bool parameterangaben(Satzbau& b, std::size_t i, std::size_t ende, ast::ParameterDeklaration& p) {
    const Satz& s = b.satz();
    ast::Parameter* aktuell = nullptr;
    bool trennung = true;       // Davor stand ein Komma oder "und" (oder der Anfang).
    bool verbOffen = false;     // "heißt" steht schon vor dem Namen.
    bool angabe = false;        // Der laufende Parameter hat schon eine vollständige Angabe.
    while (i < ende) {
        b.erreicht(i);
        const bool neuerParameter = i + 1 < ende && istArtikel(s, i) && lexer::ordinalwert(s[i + 1].text).has_value();
        if (s[i].art == TokenArt::KOMMA || istWort(s, i, "und")) {
            if (trennung && !(s[i - 1].art == TokenArt::KOMMA && istWort(s, i, "und"))) {
                return false;
            }
            trennung = true;
            ++i;
        } else if (neuerParameter || istWort(s, i, "diese") || istWort(s, i, "dieser") || istWort(s, i, "dieses")) {
            if (!trennung || verbOffen) {
                return false;
            }
            std::size_t nummer = 1;
            if (neuerParameter) {
                const auto n = anzahl(*lexer::ordinalwert(s[i + 1].text));
                if (!n || *n > p.parameter.size()) {
                    b.meldeSyntax(b.stelle(i + 1), "So viele Parameter gibt es hier nicht.");
                    return true;
                }
                nummer = *n;
                ++i;
            } else if (p.parameter.size() != 1) {
                return false;
            }
            aktuell = &p.parameter[nummer - 1];
            angabe = false;
            ++i;
            if (i < ende && parameterart(s[i].text)) {
                ++i;
            }
            trennung = false;
        } else if (aktuell == nullptr) {
            return false;
        } else if (s[i].art == TokenArt::ZITAT) {
            if (!aktuell->name.text.empty()) {
                return false;
            }
            aktuell->name = b.parametername(i);
            angabe = true;
            verbOffen = false;
            trennung = false;
            ++i;
        } else if (istWort(s, i, "heißt") || istWort(s, i, "heißen")) {
            // "heißt" darf vor dem Namen, dahinter, an beiden Stellen oder gar nicht stehen (EBNF param_attr);
            // "heißen" schließt die Angaben ab und gilt für alle Namen davor.
            const bool nachName = s[i - 1].art == TokenArt::ZITAT;
            const bool abschluss = !trennung && (nachName || (angabe && istWort(s, i, "heißen")));
            if (verbOffen || (!abschluss && (i + 1 >= ende || s[i + 1].art != TokenArt::ZITAT))) {
                return false;
            }
            verbOffen = !abschluss;
            angabe = false;
            trennung = false;
            ++i;
        } else {
            // "eine Zahl ist" oder "ist eine Zahl"
            const bool verbDavor = istWort(s, i, "ist");
            i += verbDavor ? 1 : 0;
            if (i + 1 >= ende || !(istWort(s, i, "eine") || istWort(s, i, "ein"))) {
                return false;
            }
            const std::size_t typ = i + 1;
            i += 2;
            if (!verbDavor) {
                if (i >= ende || !istWort(s, i, "ist")) {
                    return false;
                }
                ++i;
            }
            if (istWort(s, typ, "Referenz")) {
                aktuell->istReferenz = true;
            } else if (const auto art = parameterart(s[typ].text); art && *art != Parameterart::VARIABLE) {
                aktuell->art = *art;
            } else if (istName(s, typ)) {
                aktuell->art = Parameterart::STRUKTUR;
                aktuell->struktur = b.name(typ, Rolle::STRUKTUR);
            } else {
                return false;
            }
            angabe = true;
            trennung = false;
        }
    }
    return !trennung && !verbOffen;
}

/** @brief Baut "X nimmt zwei Zahlen, wobei …". @param b Satzbau. @param t Treffer: s Name, r alles nach dem Verb. @param aus Ziel. @return false, wenn es keine Parameterphrase ist. */
bool parameter(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    const Satz& s = b.satz();
    std::size_t i = t['r'].anfang;
    const std::size_t ende = t['r'].ende;
    if (t['r'].laenge() < 2) {
        return false;
    }
    const bool artikel = istWort(s, i, "eine") || istWort(s, i, "einen") || istWort(s, i, "ein");
    const auto wieViele = artikel ? std::optional<std::size_t>(1) : istZahl(s, i) ? anzahl(b.zahl(i)->text) : std::nullopt;
    const auto art = parameterart(s[i + 1].text);
    if (!wieViele || !art) {
        return false;
    }
    if (b.lehnePluralAb(t['s'], FUNKTIONSNAME, aus)) {
        return true;
    }
    auto& p = neu<ast::ParameterDeklaration>(b, aus);
    p.parameter.resize(*wieViele);
    for (ast::Parameter& einer : p.parameter) {
        einer.art = *art;
        einer.name.stelle = b.stelle(i + 1);
    }
    i += 2;
    if (i < ende && istWort(s, i, "entgegen")) {
        ++i;
    }
    b.erreicht(i);
    if (i < ende) {
        if (s[i].art != TokenArt::KOMMA || i + 2 >= ende) {
            return false;
        }
        ++i;
        b.erreicht(i);
        if (istWort(s, i, "wobei")) {
            if (!parameterangaben(b, i + 1, ende, p)) {
                return false;
            }
        } else if ((istWort(s, i, "welcher") || istWort(s, i, "welche") || istWort(s, i, "welches")) && i + 3 == ende &&
                   s[i + 1].art == TokenArt::ZITAT && istWort(s, i + 2, "heißt") && p.parameter.size() == 1) {
            p.parameter.front().name = b.parametername(i + 1);
        } else {
            return false;
        }
    }
    verlangeFunktion(b);
    return true;
}

/** @brief Baut "X gibt … zurück." @param b Satzbau. @param t Treffer: s Name, e Ergebnis oder w Wert. @param aus Ziel. @return true. */
bool rueckgabe(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    if (b.lehnePluralAb(t['s'], FUNKTIONSNAME, aus)) {
        return true;
    }
    verlangeFunktion(b);
    auto& r = neu<ast::Rueckgabe>(b, aus);
    if (t.hat('w')) {
        r.wert = b.wert(t['w']);
        return true;
    }
    auto e = std::make_unique<ast::ErgebnisAusdruck>(b.stelle(t['e'].anfang));
    const std::string wort = b.wort(t['e']);
    if (wort != "Ergebnis") {
        e->op = wort == "Summe"       ? ast::Rechenart::SUMME
                : wort == "Differenz" ? ast::Rechenart::DIFFERENZ
                : wort == "Produkt"   ? ast::Rechenart::PRODUKT
                                      : ast::Rechenart::QUOTIENT;
    }
    r.wert = std::move(e);
    return true;
}

/** @brief Baut einen Aufruf. @param b Satzbau. @param t Treffer: f Funktion, r Argumente oder w ein Argument, s Ziel bzw. Übergebender, k Wertnomen, z zurückgebende Funktion. @param uebergabe 1 bei "Emma übergibt Flurina <Argument>". @param aus Ziel. @return true. */
bool aufruf(Satzbau& b, const Treffer& t, int uebergabe, ast::Anweisungen& aus) {
    auto& a = neu<ast::Aufruf>(b, aus);
    a.funktion = b.name(t['f'], Rolle::FUNKTION);
    a.istUebergabe = uebergabe != 0;
    if (t.hat('r')) {
        for (const Aufzaehlungsglied& g : zerlegeAufzaehlung(b.satz(), t['r'])) {
            ast::Argument argument;
            argument.wert = b.wert(g.wert);
            if (g.fuer != 0) {
                argument.fuer = b.name(g.fuer);
            }
            a.argumente.push_back(std::move(argument));
        }
    }
    if (t.hat('w')) {
        a.argumente.push_back({b.wert(t['w']), {}});
    }
    if (a.istUebergabe) {
        b.nameOderSubjekt(t['s'], a.uebergebender, a.uebergebende);
    } else if (t.hat('s')) {
        a.ziel = b.subjekt(t['s']);
        if (t.hat('z')) {
            b.nameOderSubjekt(t['s'], a.uebergebender, a.uebergebende);
        }
    }
    a.nomen = b.wort(t['k']);
    if (t.hat('z')) {
        a.zurueckgebende = b.name(t['z'], Rolle::FUNKTION);
    }
    return true;
}

constexpr Regel REGELN[] = {
    {"das Modul {M:m} wird eingebunden|aufgerufen|eingefügt|geladen|importiert|verwendet|hinzugezogen", modul, 0, false},
    {"dieses Programm wird nur dann ausgeführt , wenn es aufgerufen wird", einstieg, 0, false},

    {"das Programm endet hier [ und {REST:r} ]", ende, 0, false},
    {"das Programm ist hier zu Ende [ und {REST:r} ]", ende, 0, false},
    {"das Programm hört hier auf [ und {REST:r} ]", ende, 0, false},
    {"das Programm wird hier beendet [ und {REST:r} ]", ende, 0, false},
    {"das Programm stoppt hier [ und {REST:r} ]", ende, 0, false},
    {"das Programm endet an dieser Stelle [ und {REST:r} ]", ende, 0, false},
    {"die Funktion endet hier [ und {REST:r} ]", ende, 1, false},
    {"die Funktion ist hier zu Ende [ und {REST:r} ]", ende, 1, false},
    {"die Funktion hört hier auf [ und {REST:r} ]", ende, 1, false},
    {"die Funktion wird hier beendet [ und {REST:r} ]", ende, 1, false},
    {"die Funktion stoppt hier [ und {REST:r} ]", ende, 1, false},
    {"die Funktion endet an dieser Stelle [ und {REST:r} ]", ende, 1, false},

    {"{S:s} !merkt sich : {Z:z}", definition, 0, false},
    {"{S:s} !merkt sich folgende Schritte : {Z:z}", definition, 0, false},
    {"{S:s} !lernt|speichert|kennt folgende Schritte : {Z:z}", definition, 0, false},
    {"{S:s} !behält folgende Schritte im Kopf : {Z:z}", definition, 0, false},

    {"{S:s} !nimmt|übernimmt {REST:r}", parameter, 0, false},

    {"{S:s} !gibt|liefert|reicht|meldet {ER:e} zurück", rueckgabe, 0, false},
    {"{S:s} !gibt|liefert|reicht|meldet {W:w} zurück", rueckgabe, 0, false},

    {"{N:f} ~wird|werden [ die Zahl|Zahlen|Texte ] {R:r} gegeben|übergeben|gereicht|überreicht|geliefert|zugespielt|mitgegeben", aufruf},
    {"{S:s} !übergibt {N:f} [ die Zahl|Zahlen|Texte ] {R:r} und !merkt sich {ART:a} {K:k} , welches|welche|welchen|welcher {B:z} zurückgibt", aufruf},
    {"{S:s} !übergibt {N:f} {W:w}", aufruf, 1},
    {"{N:f} ~wird ausgeführt|gestartet|angestoßen|durchgeführt", aufruf},
    {"{N:f} ~läuft ab", aufruf},
    {"{N:f} ~startet", aufruf},
    // Bei einem Plural-Subjekt gelten beide Formen, weil grammatisch die Funktion das Subjekt ist.
    {"{N:f} ~wird von|für {S:s} ausgeführt und !merkt sich das Ergebnis", aufruf},
    {"{N:f} ~wird von|für {S:s} ausgeführt und merkt sich das Ergebnis", aufruf},
    {"{N:f} ~wird von|für {S:s} ausgeführt und !erinnert sich an das Ergebnis", aufruf},
    {"{N:f} ~wird von|für {S:s} ausgeführt und erinnert sich an das Ergebnis", aufruf},
    {"{S:s} !führt {N:f} aus und !speichert das Ergebnis ab", aufruf},
    {"{S:s} !lässt {N:f} laufen und !merkt sich das Ergebnis", aufruf},
    {"{S:s} !startet {N:f} und !merkt sich das Ergebnis", aufruf},
    {"{N:f} ~liefert an {S:s}", aufruf},
};

} // namespace

/** @brief Regeln für Import, Einstiegspunkt, Programm- und Funktionsende sowie Funktionen. @return Regeln. */
std::span<const Regel> regelnFunktionen() { return REGELN; }

} // namespace deutsch::parser

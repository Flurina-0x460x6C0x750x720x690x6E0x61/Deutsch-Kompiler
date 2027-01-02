/**
 * @file RegelnBerechnung.cpp
 * @brief Berechnungen und Zufallszahlen (EBNF Abschnitt 3, Synonyme.md Abschnitt 3).
 */
#include <algorithm>

#include "Satzbau.hpp"

namespace deutsch::parser {
namespace {

using ast::Rechenart;

/** @brief Baut die Zusätze ", und sagt das Ergebnis" und ", und dividiert A durch diese Summe". @param b Satzbau. @param t Treffer: s Subjekt, d Dividend, r genannte Operation. @param aus Ziel. */
void zusaetze(Satzbau& b, const Treffer& t, ast::Anweisungen& aus) {
    // "und merkt sich das Ergebnis" braucht keinen Knoten: Das Subjekt erhält das Ergebnis immer (REQ-SYN-14).
    const Satz& s = b.satz();
    for (std::size_t i = t['s'].ende; i + 2 < s.token->size() && s[i].art != TokenArt::PUNKT; ++i) {
        if ((istWort(s, i, "sagt") || istWort(s, i, "sagen")) && istWort(s, i + 2, "Ergebnis")) {
            auto& e = neu<ast::ErgebnisSagen>(b, aus);
            e.stelle = b.stelle(i);
            e.ziel = b.subjekt(t['s']);
            break;
        }
        if (t.hat('d') && i >= t['d'].anfang) {
            break;
        }
    }
    if (t.hat('d')) {
        auto& d = neu<ast::DurchErgebnis>(b, aus);
        d.stelle = b.stelle(t['d'].anfang - 1);
        d.ziel = b.subjekt(t['s']);
        d.dividend = b.wert(t['d']);
        const std::string wort = b.wort(t['r']);
        d.op = wort == "Summe"       ? Rechenart::SUMME
               : wort == "Differenz" ? Rechenart::DIFFERENZ
               : wort == "Produkt"   ? Rechenart::PRODUKT
                                     : Rechenart::QUOTIENT;
    }
}

/** @brief Baut eine Rechnung mit zwei Werten. @param b Satzbau. @param t Treffer: s Subjekt, a und b Werte. @param op Operation. @param aus Ziel. @return true. */
bool berechnung(Satzbau& b, const Treffer& t, int op, ast::Anweisungen& aus) {
    auto& r = neu<ast::Berechnung>(b, aus);
    r.ziel = b.subjekt(t['s']);
    r.op = static_cast<Rechenart>(op);
    r.operanden.push_back(b.wert(t['a']));
    r.operanden.push_back(b.wert(t['b']));
    zusaetze(b, t, aus);
    return true;
}

/**
 * @brief Baut die Mischform "zählt A und diese zwei Zahlen zusammen" (EBNF function_arith).
 * @param b Satzbau. @param t Treffer: s Subjekt. @param werte Glieder, darunter mindestens ein "diese … Zahlen". @param aus Ziel.
 */
void mischform(Satzbau& b, const Treffer& t, const std::vector<Aufzaehlungsglied>& werte, ast::Anweisungen& aus) {
    if (!b.kontext().inFunktion) {
        b.melde(FEHLER_ANWEISUNG_NUR_IN_FUNKTION, b.anweisungsanfang());
    }
    auto& r = neu<ast::WerteRechnung>(b, aus);
    r.ziel = b.subjekt(t['s']);
    r.op = Rechenart::SUMME;
    bool gefunden = false;
    for (const Aufzaehlungsglied& g : werte) {
        if (!g.istDiese) {
            (gefunden ? r.danach : r.davor).push_back(b.wert(g.wert));
            continue;
        }
        if (b.wort(g.wert) == "Texte") {
            b.meldeSyntax(b.stelle(g.wert.anfang), "'diese … Texte' kann nicht mit weiteren Werten zusammengezählt werden.");
        } else if (gefunden) {
            b.meldeSyntax(b.stelle(g.wert.anfang), "'diese … Zahlen' darf in einem Satz nur einmal stehen, weil damit schon alle Werte gemeint sind.");
        }
        gefunden = true;
        if (g.wert.laenge() == 3) {
            r.anzahl = b.zahl(g.wert.anfang + 1)->text;
        }
    }
    zusaetze(b, t, aus);
}

/** @brief Baut "zählt A, B und C zusammen", auch mit "diese … Zahlen" darunter. @param b Satzbau. @param t Treffer: s Subjekt, l Werte. @param aus Ziel. @return false bei nur einem Wert außerhalb einer Funktion. */
bool zusammen(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    const std::vector<Aufzaehlungsglied> werte = zerlegeAufzaehlung(b.satz(), t['l'], true);
    // In Funktionskörpern genügt ein Wert (EBNF function_arith); die Summe ist dann dieser Wert.
    if (werte.empty() || (werte.size() < 2 && !b.kontext().inFunktion)) {
        return false;
    }
    if (std::any_of(werte.begin(), werte.end(), [](const Aufzaehlungsglied& g) { return g.istDiese; })) {
        mischform(b, t, werte, aus);
        return true;
    }
    auto& r = neu<ast::Berechnung>(b, aus);
    r.ziel = b.subjekt(t['s']);
    r.op = Rechenart::SUMME;
    for (const Aufzaehlungsglied& g : werte) {
        r.operanden.push_back(b.wert(g.wert));
    }
    zusaetze(b, t, aus);
    return true;
}

/** @brief Baut "zählt A dazu" und "zieht A ab". @param b Satzbau. @param t Treffer: s Ziel, a Wert. @param op Operation. @param aus Ziel. @return true. */
bool eigenerWert(Satzbau& b, const Treffer& t, int op, ast::Anweisungen& aus) {
    auto& r = neu<ast::Berechnung>(b, aus);
    r.ziel = b.subjekt(t['s']);
    r.op = static_cast<Rechenart>(op);
    r.eigenerWert = true;
    r.operanden.push_back(b.wert(t['a']));
    return true;
}

/** @brief Baut "addiert diese zwei Zahlen". @param b Satzbau. @param t Treffer: s Subjekt, n Anzahl. @param op Operation. @param aus Ziel. @return true. */
bool werteRechnung(Satzbau& b, const Treffer& t, int op, ast::Anweisungen& aus) {
    if (!b.kontext().inFunktion) {
        b.melde(FEHLER_ANWEISUNG_NUR_IN_FUNKTION, b.anweisungsanfang());
    }
    auto& r = neu<ast::WerteRechnung>(b, aus);
    r.ziel = b.subjekt(t['s']);
    r.op = static_cast<Rechenart>(op);
    r.alsTexte = b.enthaelt("Texte");
    if (t.hat('n')) {
        r.anzahl = b.zahl(t['n'].anfang)->text;
    }
    zusaetze(b, t, aus);
    return true;
}

/** @brief Baut "sagt eine zufällige Zahl zwischen A und B". @param b Satzbau. @param t Treffer: s Subjekt, a und b Grenzen. @param aus Ziel. @return true. */
bool zufall(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    auto& z = neu<ast::Zufallszahl>(b, aus);
    z.ziel = b.subjekt(t['s']);
    z.von = b.zahl(t['a'].anfang);
    z.bis = b.zahl(t['b'].anfang);
    return true;
}

constexpr int SUMME = static_cast<int>(Rechenart::SUMME);
constexpr int DIFFERENZ = static_cast<int>(Rechenart::DIFFERENZ);
constexpr int PRODUKT = static_cast<int>(Rechenart::PRODUKT);
constexpr int QUOTIENT = static_cast<int>(Rechenart::QUOTIENT);

// Zusätze, die hinter jeder Berechnung stehen dürfen.
#define ZUSATZ " [ und !merkt sich das Ergebnis ] [ , und !sagt das Ergebnis ] [ , und !dividiert|teilt {W:d} durch {DR:r} ]"

constexpr Regel REGELN[] = {
    {"{S:s} !sagt eine zufällige Zahl zwischen {L:a} und {L:b}", zufall},

    {"{S:s} !addiert|summiert diese [ {L:n} ] Zahlen|Texte" ZUSATZ, werteRechnung, SUMME},
    {"{S:s} !multipliziert diese [ {L:n} ] Zahlen|Texte" ZUSATZ, werteRechnung, PRODUKT},
    {"{S:s} !zählt|rechnet diese [ {L:n} ] Zahlen|Texte zusammen" ZUSATZ, werteRechnung, SUMME},

    {"{S:s} !berechnet|ermittelt|bildet die Summe von {W:a} und {W:b}" ZUSATZ, berechnung, SUMME},
    {"{S:s} !berechnet|ermittelt|bildet die Differenz von {W:a} und {W:b}" ZUSATZ, berechnung, DIFFERENZ},
    {"{S:s} !berechnet|ermittelt|bildet das Produkt von {W:a} und {W:b}" ZUSATZ, berechnung, PRODUKT},
    {"{S:s} !berechnet|ermittelt|bildet den Quotienten von {W:a} und {W:b}" ZUSATZ, berechnung, QUOTIENT},
    {"{S:s} !berechnet die Summe von {W:a} und {W:b} aus" ZUSATZ, berechnung, SUMME},
    {"{S:s} !berechnet die Differenz von {W:a} und {W:b} aus" ZUSATZ, berechnung, DIFFERENZ},
    {"{S:s} !berechnet das Produkt von {W:a} und {W:b} aus" ZUSATZ, berechnung, PRODUKT},
    {"{S:s} !berechnet den Quotienten von {W:a} und {W:b} aus" ZUSATZ, berechnung, QUOTIENT},

    {"{S:s} !addiert|summiert {W:a} und {W:b}" ZUSATZ, berechnung, SUMME},
    {"{S:s} !subtrahiert {W:a} und {W:b}" ZUSATZ, berechnung, DIFFERENZ},
    {"{S:s} !multipliziert {W:a} und {W:b}" ZUSATZ, berechnung, PRODUKT},
    {"{S:s} !dividiert|teilt {W:a} durch {W:b}" ZUSATZ, berechnung, QUOTIENT},
    {"{S:s} !rechnet {W:a} minus {W:b}" ZUSATZ, berechnung, DIFFERENZ},
    {"{S:s} !rechnet {W:a} mal {W:b}" ZUSATZ, berechnung, PRODUKT},
    {"{S:s} !rechnet {W:a} geteilt durch {W:b}" ZUSATZ, berechnung, QUOTIENT},
    {"{S:s} !zählt|rechnet {LU:l} zusammen" ZUSATZ, zusammen},

    {"{Q:s} !zählt {W:a} dazu", eigenerWert, SUMME},
    {"{Q:s} !zieht {W:a} ab", eigenerWert, DIFFERENZ},
};
#undef ZUSATZ

} // namespace

/** @brief Regeln für Berechnungen und Zufallszahlen. @return Regeln. */
std::span<const Regel> regelnBerechnungen() { return REGELN; }

} // namespace deutsch::parser

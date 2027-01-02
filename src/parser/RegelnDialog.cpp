/**
 * @file RegelnDialog.cpp
 * @brief Ausgabe, Eingabe und Dialog (EBNF Abschnitt 4, Synonyme.md Abschnitt 2).
 */
#include "Satzbau.hpp"
#include "deutsch/lexer/Wortschatz.hpp"

namespace deutsch::parser {
namespace {

using ast::Ausgabemodus;

/** @brief Baut den Inhalt einer Ausgabe. @param b Satzbau. @param bereich Bereich eines Treffers der Art I. @return Ausdruck. */
ast::AusdruckPtr inhalt(Satzbau& b, Bereich bereich) {
    const Satz& s = b.satz();
    const auto stelle = b.stelle(bereich.anfang);
    for (const std::size_t ende : enden(s, Teilart::ERGEBNIS, bereich.anfang, bereich.ende)) {
        if (ende == bereich.ende) {
            auto e = std::make_unique<ast::ErgebnisAusdruck>(stelle);
            const std::string wort = b.wort(bereich);
            if (wort != "Ergebnis") {
                e->op = wort == "Summe"       ? ast::Rechenart::SUMME
                        : wort == "Differenz" ? ast::Rechenart::DIFFERENZ
                        : wort == "Produkt"   ? ast::Rechenart::PRODUKT
                                              : ast::Rechenart::QUOTIENT;
            }
            return e;
        }
    }
    if (bereich.laenge() == 1 && !istZahl(s, bereich.anfang)) {
        auto n = std::make_unique<ast::NomenAusdruck>(stelle);
        n->nomen = b.wort(bereich);
        return n;
    }
    return b.wert(bereich);
}

/** @brief Baut eine Ausgabe. @param b Satzbau. @param t Treffer: s Subjekt, z Text oder i Inhalt, b Bedingung. @param modus Schreibweise. @param aus Ziel. @return false, wenn die nachgestellte Bedingung keine ist. */
bool ausgabe(Satzbau& b, const Treffer& t, int modus, ast::Anweisungen& aus) {
    auto& a = neu<ast::Ausgabe>(b, aus);
    a.subjekt = b.subjekt(t['s']);
    a.modus = static_cast<Ausgabemodus>(modus);
    a.inhalt = t.hat('z') ? b.text(t['z'].anfang) : inhalt(b, t['i']);
    if (t.hat('b')) {
        a.bedingung = b.bedingung(t['b']);
        return a.bedingung != nullptr;
    }
    return true;
}

/** @brief Baut "Das Regal gibt das erste Feld aus". @param b Satzbau. @param t Treffer: s Array, r Feldangabe, b Bedingung. @param aus Ziel. @return false, wenn die nachgestellte Bedingung keine ist. */
bool feldausgabe(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    auto& a = neu<ast::Ausgabe>(b, aus);
    a.subjekt = b.subjekt(t['s']);
    // Bei einem Pronomen oder Plural-Subjekt bleibt der Name des Arrays leer: Gemeint ist das Feld jedes Subjekts.
    a.inhalt = b.arrayfeld(t['r'], a.subjekt.art == ast::SubjektArt::NAME ? a.subjekt.namen.front() : ast::Name{});
    if (t.hat('b')) {
        a.bedingung = b.bedingung(t['b']);
        return a.bedingung != nullptr;
    }
    return true;
}

/** @brief Baut eine Eingabe. @param b Satzbau. @param t Treffer: s Ziel, k Wertnomen, z Aufforderung. @param aus Ziel. @return true. */
bool eingabe(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    auto& e = neu<ast::Eingabe>(b, aus);
    e.ziel = b.subjekt(t['s']);
    e.nomen = b.wort(t['k']);
    e.zahlenabfrage = lexer::wertnomenKategorie(e.nomen) == lexer::WertnomenKategorie::NUR_ZAHLEN;
    if (t.hat('z')) {
        e.aufforderung = b.text(t['z'].anfang);
    }
    return true;
}

/** @brief Baut eine Frage im Dialog. @param b Satzbau. @param t Treffer: s Frager, g Gefragter, z Text. @param aus Ziel. @return true. */
bool frage(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    auto& f = neu<ast::Frage>(b, aus);
    f.frager = b.subjekt(t['s']);
    f.gefragter = b.subjekt(t['g']);
    f.text = b.text(t['z'].anfang);
    return true;
}

/** @brief Baut eine Antwort. @param b Satzbau. @param t Treffer: s Antwortender, r Rechner, z Text. @param plural 1, wenn die Verben zum Rechner im Plural stehen. @param aus Ziel. @return false, wenn ihr Numerus nicht zum Rechner passt. */
bool antwort(Satzbau& b, const Treffer& t, int plural, ast::Anweisungen& aus) {
    // Der Musterabgleich prüft den Numerus nur beim Antwortenden ("s").
    if (t.hat('r') && istPlural(b.satz(), t['r']) != (plural != 0)) {
        return false;
    }
    auto& a = neu<ast::Antwort>(b, aus);
    a.antwortender = b.subjekt(t['s']);
    a.text = b.text(t['z'].anfang);
    if (t.hat('r')) {
        a.rechnetAus = true;
        a.merktErgebnis = b.enthaelt("Ergebnis");
        a.rechner = b.subjekt(t['r']);
    }
    return true;
}

constexpr int NORMAL = static_cast<int>(Ausgabemodus::NORMAL);
constexpr int GROSS = static_cast<int>(Ausgabemodus::GROSS);
constexpr int KLEIN = static_cast<int>(Ausgabemodus::KLEIN);

#define WENN " [ , wenn|falls|sofern|insofern {REST:b} ]"
#define ANTWORTET " , und {S:s} !antwortet|entgegnet|erwidert|kontert|versetzt : {Z:z}"

constexpr Regel REGELN[] = {
    {"{S:s} !sagt|erzählt|nennt|meldet|verkündet|äußert {I:i}" WENN, ausgabe, NORMAL},
    {"{S:s} !sagt|erzählt|nennt|meldet|verkündet|äußert : {Z:z}" WENN, ausgabe, NORMAL},
    {"{S:s} !gibt das {RF:r} aus" WENN, feldausgabe},
    {"{S:s} !gibt {I:i} aus" WENN, ausgabe, NORMAL},
    {"{S:s} !gibt aus : {Z:z}" WENN, ausgabe, NORMAL},
    {"{S:s} !ruft|schreit|brüllt|grölt|kreischt|johlt|poltert|donnert {I:i}" WENN, ausgabe, GROSS},
    {"{S:s} !ruft|schreit|brüllt|grölt|kreischt|johlt|poltert|donnert : {Z:z}" WENN, ausgabe, GROSS},
    {"{S:s} !flüstert|tuschelt|wispert|murmelt|raunt|haucht|nuschelt {I:i}" WENN, ausgabe, KLEIN},
    {"{S:s} !flüstert|tuschelt|wispert|murmelt|raunt|haucht|nuschelt : {Z:z}" WENN, ausgabe, KLEIN},
    {"{S:s} !spricht leise {I:i}" WENN, ausgabe, KLEIN},
    {"{S:s} !spricht leise : {Z:z}" WENN, ausgabe, KLEIN},
    // Synonyme.md führt "tuscheln" und "leise sprechen" auch als Grundformen auf; sie gelten deshalb bei jedem Subjekt.
    {"{S:s} ~tuscheln {I:i}" WENN, ausgabe, KLEIN},
    {"{S:s} ~tuscheln : {Z:z}" WENN, ausgabe, KLEIN},
    {"{S:s} leise sprechen {I:i}" WENN, ausgabe, KLEIN},
    {"{S:s} leise sprechen : {Z:z}" WENN, ausgabe, KLEIN},

    {"{S:s} !fragt nach {ART:a} {K:k} [ : {Z:z} ]", eingabe},
    {"{S:s} !bittet um {ART:a} {K:k} [ : {Z:z} ]", eingabe},
    {"{S:s} !verlangt|erfragt|fordert|erbittet {ART:a} {K:k} [ : {Z:z} ]", eingabe},

    {"{S:s} !fragt|befragt {S:g} : {Z:z}", frage},
    {"{S:s} !erkundigt sich bei {S:g} : {Z:z}", frage},
    {"{S:s} !will von {S:g} wissen : {Z:z}", frage},
    {"{S:s} !bittet {S:g} um Auskunft : {Z:z}", frage},

    {"{S:s} !antwortet|entgegnet|erwidert|kontert|versetzt : {Z:z}", antwort},
    {"{S:r} ~rechnet es aus|nach [ und merkt sich das Ergebnis ]" ANTWORTET, antwort, 0},
    {"{S:r} ~rechnen es aus|nach [ und merken sich das Ergebnis ]" ANTWORTET, antwort, 1},
    {"{S:r} ~berechnet|ermittelt|errechnet es [ und merkt sich das Ergebnis ]" ANTWORTET, antwort, 0},
    {"{S:r} ~berechnen|ermitteln|errechnen es [ und merken sich das Ergebnis ]" ANTWORTET, antwort, 1},
};
#undef WENN
#undef ANTWORTET

} // namespace

/** @brief Regeln für Ausgabe, Eingabe und Dialog. @return Regeln. */
std::span<const Regel> regelnDialog() { return REGELN; }

} // namespace deutsch::parser

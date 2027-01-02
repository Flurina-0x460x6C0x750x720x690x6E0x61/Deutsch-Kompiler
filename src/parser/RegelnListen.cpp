/**
 * @file RegelnListen.cpp
 * @brief Listenoperationen (EBNF Abschnitt 7, Synonyme.md Abschnitt 5).
 */
#include "Satzbau.hpp"

namespace deutsch::parser {
namespace {

/** @brief Baut "X ist eine Liste." @param b Satzbau. @param t Treffer: s Liste. @param aus Ziel. @return true. */
bool anlegen(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    neu<ast::ListeAnlegen>(b, aus).ziel = b.subjekt(t['s']);
    return true;
}

/** @brief Baut "A übergibt B eine Liste, auf dieser stehen die Zahlen …". @param b Satzbau. @param t Treffer: s Geber, b Empfänger, l Werte. @param aus Ziel. @return true. */
bool uebergeben(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    auto& l = neu<ast::ListeUebergeben>(b, aus);
    b.nameOderSubjekt(t['s'], l.geber, l.subjekt);
    l.empfaenger = b.name(t['b']);
    for (const Aufzaehlungsglied& g : zerlegeAufzaehlung(b.satz(), t['l'])) {
        l.elemente.push_back(b.wert(g.wert));
    }
    return true;
}

/** @brief Baut "A schenkt B ihre Liste." @param b Satzbau. @param t Treffer: s Geber, b Empfänger. @param leeren 1, wenn die Quelle geleert wird (REQ-SYN-03). @param aus Ziel. @return true. */
bool weitergeben(Satzbau& b, const Treffer& t, int leeren, ast::Anweisungen& aus) {
    auto& l = neu<ast::ListeWeitergeben>(b, aus);
    b.nameOderSubjekt(t['s'], l.geber, l.subjekt);
    l.empfaenger = b.name(t['b']);
    l.quelleLeeren = leeren != 0;
    return true;
}

/** @brief Baut "A zeigt B diese Liste." @param b Satzbau. @param t Treffer: s Quelle, b Ziel. @param aus Ziel. @return true. */
bool zeigen(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    if (b.lehnePluralAb(t['s'], "Ein Name kann nur auf eine einzige Liste verweisen; deshalb muss hier genau eine Variable das Subjekt sein.", aus)) {
        return true;
    }
    auto& l = neu<ast::ListeZeigen>(b, aus);
    b.nameOderSubjekt(t['s'], l.quelle, l.subjekt);
    l.ziel = b.name(t['b']);
    return true;
}

/** @brief Baut "A löscht den letzten Wert der Liste." @param b Satzbau. @param t Treffer: s Liste, k Wertnomen. @param aus Ziel. @return true. */
bool letztesLoeschen(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    auto& l = neu<ast::ListeLetztesLoeschen>(b, aus);
    l.liste = b.subjekt(t['s']);
    l.nomen = b.wort(t['k']);
    return true;
}

/** @brief Baut "A fügt der Liste 8 hinzu." @param b Satzbau. @param t Treffer: s Liste, w Wert. @param aus Ziel. @return true. */
bool hinzufuegen(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    auto& l = neu<ast::ListeHinzufuegen>(b, aus);
    l.liste = b.subjekt(t['s']);
    l.wert = b.wert(t['w']);
    return true;
}

/** @brief Baut "A nimmt aus sich die Zahl 55 heraus." @param b Satzbau. @param t Treffer: s Subjekt, x Liste oder Pronomen, k Wertnomen, w Wert oder p Position. @param aus Ziel. @return true. */
bool herausnehmen(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    auto& l = neu<ast::ListeHerausnehmen>(b, aus);
    l.subjekt = b.subjekt(t['s']);
    if (!istPronomen(b.satz(), t['x'].anfang)) {
        l.liste = b.name(t['x']);
    }
    l.nomen = b.wort(t['k']);
    if (t.hat('p')) {
        l.position = b.position(t['p']);
    } else {
        l.wert = b.wert(t['w']);
    }
    return true;
}

/** @brief Baut "A liest aus F die Zahl 55." @param b Satzbau. @param t Treffer: s Ziel, x Quelle, k Wertnomen, w Wert. @param mitArtikel 1, wenn "dem", "der" oder "im" vor der Quelle steht. @param aus Ziel. @return true. */
bool suchen(Satzbau& b, const Treffer& t, int mitArtikel, ast::Anweisungen& aus) {
    auto& l = neu<ast::WertSuchen>(b, aus);
    l.ziel = b.subjekt(t['s']);
    l.quelle = b.name(t['x']);
    l.mitArtikel = mitArtikel != 0;
    l.nomen = b.wort(t['k']);
    l.wert = b.wert(t['w']);
    return true;
}

/** @brief Baut "A liest aus F die Stelle 2." @param b Satzbau. @param t Treffer: s Ziel, x Liste, p Position. @param aus Ziel. @return true. */
bool stelleLesen(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    auto& w = neu<ast::WertLesen>(b, aus);
    w.ziel = b.subjekt(t['s']);
    w.quelle = std::make_unique<ast::ElementAusdruck>(b.stelle(t['p'].anfang), ast::ElementArt::LISTE);
    w.quelle->behaelter = b.name(t['x']);
    w.quelle->position = b.position(t['p']);
    return true;
}

/** @brief Baut "Der Verkäufer wählt ein Obst aus." @param b Satzbau. @param t Treffer: s Ziel, l Liste. @param aus Ziel. @return true. */
bool auswahl(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    auto& a = neu<ast::Auswahl>(b, aus);
    a.ziel = b.subjekt(t['s']);
    a.liste = b.name(t['l']);
    return true;
}

constexpr Regel REGELN[] = {
    {"{S:s} !ist eine Liste", anlegen},

    {"{S:s} !übergibt|kopiert|schenkt|überreicht|vermacht|überlässt|vererbt {N:b} eine Liste , auf dieser stehen die Zahlen {LL:l}", uebergeben},
    {"{S:s} !übergibt|kopiert|schenkt|überreicht|vermacht|überlässt|vererbt {N:b} eine Liste , auf der die Zahlen {LL:l} stehen", uebergeben},
    {"{S:s} !reicht weiter {N:b} eine Liste , auf dieser stehen die Zahlen {LL:l}", uebergeben},
    {"{S:s} !reicht weiter {N:b} eine Liste , auf der die Zahlen {LL:l} stehen", uebergeben},
    {"{S:s} !reicht {N:b} eine Liste weiter , auf dieser stehen die Zahlen {LL:l}", uebergeben},
    {"{S:s} !reicht {N:b} eine Liste weiter , auf der die Zahlen {LL:l} stehen", uebergeben},
    {"{S:s} !übergibt|kopiert|überreicht|überlässt {N:b} ihre|seine Liste", weitergeben, 0},
    {"{S:s} !schenkt|vermacht|vererbt {N:b} ihre|seine Liste", weitergeben, 1},
    {"{S:s} !reicht weiter {N:b} ihre|seine Liste", weitergeben, 0},
    {"{S:s} !reicht {N:b} ihre|seine Liste weiter", weitergeben, 0},

    {"{S:s} !zeigt|präsentiert {N:b} diese Liste", zeigen},
    {"{S:s} !verweist|zeigt auf {N:b} diese Liste", zeigen},
    {"{S:s} !verweist|zeigt {N:b} auf diese Liste", zeigen},
    {"{S:s} !teilt mit {N:b} diese Liste", zeigen},
    {"{S:s} !teilt diese Liste mit {N:b}", zeigen},
    {"{S:s} !teilt {N:b} diese Liste mit", zeigen},
    {"{S:s} !führt vor {N:b} diese Liste", zeigen},
    {"{S:s} !führt {N:b} diese Liste vor", zeigen},

    {"{S:s} !löscht|entfernt|streicht|tilgt|verwirft {ART:a} letzte|letzten|letztes|letzter {K:k} der Liste", letztesLoeschen},

    {"{S:s} !fügt der Liste {W:w} hinzu", hinzufuegen},
    {"{S:s} !ergänzt die Liste um {W:w}", hinzufuegen},
    {"{S:s} !hängt an die Liste {W:w} an", hinzufuegen},
    {"{S:s} !schreibt|setzt {W:w} auf die Liste", hinzufuegen},
    {"{S:s} !nimmt {W:w} in die Liste auf", hinzufuegen},

    {"{S:s} !nimmt|holt|zieht aus {X:x} {ART:a} {K:k} {W:w} heraus", herausnehmen},
    {"{S:s} !nimmt|holt|zieht aus {X:x} an Position {P:p} heraus", herausnehmen},
    {"{S:s} !entfernt|streicht aus {X:x} {ART:a} {K:k} {W:w}", herausnehmen},
    {"{S:s} !entfernt|streicht aus {X:x} an Position {P:p}", herausnehmen},

    {"{S:s} !liest|ermittelt aus {B:x} die Stelle|Position {P:p}", stelleLesen},
    {"{S:s} !liest aus {B:x} Stelle|Position {P:p}", stelleLesen},
    {"{S:s} !liest|ermittelt an Stelle|Position {P:p} aus {B:x}", stelleLesen},
    {"{S:s} !liest den Wert an Stelle|Position {P:p} aus {B:x}", stelleLesen},

    {"{S:s} !liest|ermittelt aus {B:x} {ART:a} {K:k} {W:w}", suchen, 0},
    {"{S:s} !liest|ermittelt aus dem|der {B:x} {ART:a} {K:k} {W:w}", suchen, 1},
    {"{S:s} !liest {ART:a} {K:k} {W:w} aus {B:x}", suchen, 0},
    {"{S:s} !liest {ART:a} {K:k} {W:w} aus dem|der {B:x}", suchen, 1},
    {"{S:s} !findet in {B:x} {ART:a} {K:k} {W:w}", suchen, 0},
    {"{S:s} !findet in dem|der {B:x} {ART:a} {K:k} {W:w}", suchen, 1},
    {"{S:s} !findet im {B:x} {ART:a} {K:k} {W:w}", suchen, 1},

    {"{S:s} !wählt|sucht|lost {ART:a} {B:l} aus", auswahl},
    {"{S:s} !greift|pickt {ART:a} {B:l} heraus", auswahl},
    {"{S:s} !erwählt {ART:a} {B:l}", auswahl},
};

} // namespace

/** @brief Regeln für Listen. @return Regeln. */
std::span<const Regel> regelnListen() { return REGELN; }

} // namespace deutsch::parser

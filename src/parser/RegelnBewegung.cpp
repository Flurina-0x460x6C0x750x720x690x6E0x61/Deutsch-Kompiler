/**
 * @file RegelnBewegung.cpp
 * @brief Bewegung, Schleifensteuerung und Dateien (EBNF Abschnitte 5, 8 und 9, Synonyme.md Abschnitte 3, 6 und 7).
 */
#include "Satzbau.hpp"

namespace deutsch::parser {
namespace {

/** @brief Baut "A befördert B um 2 km und verliert dabei immer 2 km Reichweite." @param b Satzbau. @param t Treffer: s und z Elemente oder Variablen, b Betrag, e Einheit, v Verlust, f Einheit und k Wertnomen des Verlusts. @param aus Ziel. @return true. */
bool befoerderung(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    auto& a = neu<ast::Befoerderung>(b, aus);
    a.akteur = b.subjekt(t['s']);
    a.ziel = b.subjekt(t['z']);
    a.betrag = b.wert(t['b']);
    a.einheit = b.wort(t['e']);
    if (t.hat('v')) {
        a.verlust = b.wert(t['v']);
        a.verlustEinheit = b.wort(t['f']);
        a.verlustNomen = b.wort(t['k']);
        a.immer = b.enthaelt("immer");
        if (a.immer) {
            a.immerStelle = b.stelleVon("immer");
            if (!b.kontext().inSchleife) {
                b.melde(FEHLER_IMMER_AUSSERHALB_SCHLEIFE, a.immerStelle);
            }
        }
    }
    return true;
}

/** @brief Baut "X wird um 5 erhöht." und "X verliert 2 km Reichweite." @param b Satzbau. @param t Treffer: s Ziel, b Betrag, e Einheit, k Wertnomen. @param erhoehen 1 zum Erhöhen. @param aus Ziel. @return true. */
bool aenderung(Satzbau& b, const Treffer& t, int erhoehen, ast::Anweisungen& aus) {
    auto& a = neu<ast::Aenderung>(b, aus);
    a.ziel = b.subjekt(t['s']);
    a.erhoehen = erhoehen != 0;
    a.betrag = b.wert(t['b']);
    a.einheit = b.wort(t['e']);
    a.nomen = b.wort(t['k']);
    return true;
}

/** @brief Baut continue bzw. break. @param b Satzbau. @param abbruch 1 für break. @param aus Ziel. @return true. */
bool steuerung(Satzbau& b, const Treffer& /*t*/, int abbruch, ast::Anweisungen& aus) {
    if (!b.kontext().inSchleife) {
        b.melde(FEHLER_SCHLEIFENSTEUERUNG_AUSSERHALB, b.anweisungsanfang());
    }
    neu<ast::Schleifensteuerung>(b, aus).abbruch = abbruch != 0;
    return true;
}

/** @brief Baut das Schreiben in eine Datei. @param b Satzbau. @param t Treffer: d Datei, w Inhalt. @param anhaengen 1 zum Anhängen. @param aus Ziel. @return true. */
bool schreiben(Satzbau& b, const Treffer& t, int anhaengen, ast::Anweisungen& aus) {
    auto& d = neu<ast::DateiSchreiben>(b, aus);
    d.datei = {b.wort(t['d']), b.stelle(t['d'].anfang)};
    d.anhaengen = anhaengen != 0;
    d.inhalt = b.wert(t['w']);
    return true;
}

/** @brief Baut das Lesen einer Datei. @param b Satzbau. @param t Treffer: s Ziel, d Datei. @param aus Ziel. @return true. */
bool lesen(Satzbau& b, const Treffer& t, int /*wert*/, ast::Anweisungen& aus) {
    auto& d = neu<ast::DateiLesen>(b, aus);
    d.ziel = b.subjekt(t['s']);
    d.datei = {b.wort(t['d']), b.stelle(t['d'].anfang)};
    return true;
}

#define BEFOERDERT "{Q:s} !befördert|bringt|transportiert|fährt|trägt {Q:z} um {L:b} {E:e}"

constexpr Regel REGELN[] = {
    {"wird dieser Schleifendurchgang übersprungen|abgebrochen|ausgelassen|beendet|verworfen|übergangen", steuerung, 0},
    {"wird diese Schleife abgebrochen|übersprungen|beendet|verlassen|gestoppt|aufgegeben|unterbrochen", steuerung, 1},

    {BEFOERDERT " [ und !verliert|verbraucht|opfert dabei [ immer ] {L:v} {E:f} [ {K:k} ] ]", befoerderung},
    {BEFOERDERT " und !büßt dabei [ immer ] {L:v} {E:f} [ {K:k} ] ein", befoerderung},
    {BEFOERDERT " und !gibt dabei [ immer ] {L:v} {E:f} [ {K:k} ] ab", befoerderung},
    {"{Q:s} !wird um {W:b} [ {E:e} ] erhöht", aenderung, 1},
    {"{Q:s} !verliert|verbraucht|opfert {L:b} {E:e} [ {K:k} ]", aenderung, 0},
    {"{Q:s} !verliert|verbraucht|opfert den Wert {P:b}", aenderung, 0},
    {"{Q:s} !büßt {L:b} {E:e} [ {K:k} ] ein", aenderung, 0},
    {"{Q:s} !büßt den Wert {P:b} ein", aenderung, 0},
    {"{Q:s} !gibt {L:b} {E:e} [ {K:k} ] ab", aenderung, 0},
    {"{Q:s} !gibt den Wert {P:b} ab", aenderung, 0},

    {"{D:d} notiert sich : {ZN:w}", schreiben, 1, false},
    {"{D:d} schreibt sich auf : {ZN:w}", schreiben, 1, false},
    {"{D:d} vermerkt|ergänzt|protokolliert : {ZN:w}", schreiben, 1, false},
    {"{D:d} hält fest : {ZN:w}", schreiben, 1, false},
    {"{D:d} trägt ein : {ZN:w}", schreiben, 1, false},
    {"{D:d} wird mit : {ZN:w} überschrieben|ersetzt|überspielt", schreiben, 0, false},
    {"{D:d} wird mit : {ZN:w} neu beschrieben|befüllt", schreiben, 0, false},

    {"{S:s} !liest|öffnet {D:d} und !merkt sich was drinnen steht", lesen, 0, false},
    {"{S:s} !liest {D:d} aus", lesen, 0, false},
    {"{S:s} !schaut in {D:d} nach", lesen, 0, false},
    {"{S:s} !holt sich den Inhalt von {D:d}", lesen, 0, false},
    {"{S:s} !studiert {D:d}", lesen, 0, false},
};
#undef BEFOERDERT

} // namespace

/** @brief Regeln für Bewegung, Schleifensteuerung und Dateien. @return Regeln. */
std::span<const Regel> regelnBewegung() { return REGELN; }

} // namespace deutsch::parser

/**
 * @file Ausdruecke.cpp
 * @brief Namen, Werte, Strings, Rechnungen und Subjekte.
 */
#include <optional>

#include "Satzbau.hpp"
#include "deutsch/lexer/Lexer.hpp"
#include "deutsch/lexer/Wortschatz.hpp"
#include "deutsch/quelle/Utf8.hpp"

namespace deutsch::parser {
namespace {

using ast::AusdruckPtr;
using ast::Rechenart;
using quelle::Quellposition;

/** @brief Liefert die Bezeichnung einer Wortart für Meldungen. @param art Wortart. @return Bezeichnung. */
std::string bezeichnung(lexer::Wortart art) {
    switch (art) {
    case lexer::Wortart::SCHLUESSELNOMEN: return "Schlüsselnomen";
    case lexer::Wortart::WERTNOMEN: return "Wertnomen";
    case lexer::Wortart::PRONOMEN: return "Pronomen";
    case lexer::Wortart::ARTIKEL: return "Artikel";
    case lexer::Wortart::SCHLUESSELWORT: break;
    }
    return "Schlüsselwort";
}

/** @brief Liefert die Bezeichnung einer Rolle für Meldungen. @param rolle Rolle. @return Bezeichnung. */
std::string bezeichnung(Rolle rolle) {
    return rolle == Rolle::VARIABLE ? "Variable" : rolle == Rolle::FUNKTION ? "Funktion" : "Struktur";
}

/** @brief Verbindet zwei Ausdrücke. @param op Operation. @param links Linker Operand. @param rechts Rechter Operand. @return Rechnung. */
AusdruckPtr verbinde(Rechenart op, AusdruckPtr links, AusdruckPtr rechts) {
    auto r = std::make_unique<ast::RechnungAusdruck>(links->stelle, op);
    r->links = std::move(links);
    r->rechts = std::move(rechts);
    return r;
}

/** @brief Liefert das Zeichen, für das eine Escape-Sequenz steht (REQ-LEX-03). @param z Zeichen nach "\". @return Zeichen oder nullopt, wenn die Sequenz unbekannt ist. */
std::optional<char32_t> escapeZeichen(char32_t z) {
    if (z == U'n') {
        return U'\n';
    }
    return std::u32string_view(U"\"'\\ „“»«`´<>[]").find(z) != std::u32string_view::npos ? std::optional(z) : std::nullopt;
}

} // namespace

/** @brief Baut einen Namen und meldet verbotene oder kleingeschriebene. @param i Index des Namens. @param rolle Verwendung. @return Name. */
ast::Name Satzbau::name(std::size_t i, Rolle rolle) {
    const Token& t = satz_[i];
    ast::Name n{t.text, t.anfang};
    // Bei qualifizierten Namen ist nur der letzte Teil ein Name dieses Programms; Bibliotheknamen dürfen reserviert sein.
    const std::size_t punkt = t.text.rfind('.');
    const std::string letzter = punkt == std::string::npos ? t.text : t.text.substr(punkt + 1);
    if (t.art == TokenArt::WORT_KLEIN) {
        melde(FEHLER_VARIABLENNAME_KLEIN_GESCHRIEBEN, t.anfang);
    } else if (const auto wortart = lexer::reservierteWortart(letzter)) {
        if (*wortart == lexer::Wortart::ARTIKEL) {
            melde(FEHLER_VERBOTENER_ARTIKEL_ALS_NAME, t.anfang, {{"Name", letzter}, {"Variable/Funktion/Struktur", bezeichnung(rolle)}});
        } else {
            melde(FEHLER_VERBOTENES_WORT_ALS_NAME, t.anfang,
                  {{"Schlüsselnomen/Wertnomen/Pronomen/Schlüsselwort", bezeichnung(*wortart)},
                   {"Name", letzter},
                   {"Variable/Funktion/Struktur", bezeichnung(rolle)}});
        }
    }
    return n;
}

/** @brief Baut einen Feldnamen und meldet verbotene. @param b Bereich. @param struktur Strukturname für die Meldung. @return Name. */
ast::Name Satzbau::feldname(Bereich b, const std::string& struktur) {
    const Token& t = satz_[b.ende - 1];
    const auto wortart = lexer::reservierteWortart(t.text);
    if (wortart == lexer::Wortart::ARTIKEL) {
        melde(FEHLER_VERBOTENER_ARTIKEL_ALS_FELD, t.anfang, {{"Name", t.text}, {"Strukturname", struktur}});
    } else if (wortart && wortart != lexer::Wortart::WERTNOMEN) {
        melde(FEHLER_VERBOTENES_WORT_ALS_FELD, t.anfang,
              {{"Schlüsselnomen/Pronomen/Schlüsselwort", bezeichnung(*wortart)}, {"Name", t.text}, {"Strukturname", struktur}});
    }
    return {t.text, t.anfang};
}

/** @brief Baut einen Parameternamen aus einem Zitat. @param i Index des Zitats. @return Name; leer nach einer Meldung. */
ast::Name Satzbau::parametername(std::size_t i) {
    const Token& t = satz_[i];
    if (!hatBezeichnerform(t.text)) {
        meldeSyntax(t.inhaltsanfang, "'" + t.text + "' ist kein gültiger Name für einen Parameter.");
        return {"", t.inhaltsanfang};
    }
    if (const auto wortart = lexer::reservierteWortart(t.text)) {
        if (*wortart == lexer::Wortart::ARTIKEL) {
            melde(FEHLER_VERBOTENER_ARTIKEL_ALS_NAME, t.inhaltsanfang, {{"Name", t.text}, {"Variable/Funktion/Struktur", "Variable"}});
        } else {
            melde(FEHLER_VERBOTENES_WORT_ALS_NAME, t.inhaltsanfang,
                  {{"Schlüsselnomen/Wertnomen/Pronomen/Schlüsselwort", bezeichnung(*wortart)},
                   {"Name", t.text},
                   {"Variable/Funktion/Struktur", "Variable"}});
        }
    }
    return {t.text, t.inhaltsanfang};
}

/** @brief Baut eine Zahl. @param i Index. @param negativ Kehrt das Vorzeichen um ("minus 3"). @return Ausdruck. */
std::unique_ptr<ast::ZahlAusdruck> Satzbau::zahl(std::size_t i, bool negativ) {
    const Token& t = satz_[i];
    auto z = std::make_unique<ast::ZahlAusdruck>(t.anfang);
    const auto zahlwort = t.art == TokenArt::ZAHL ? std::nullopt : lexer::zahlwortwert(phrasenwort(satz_, i));
    z->text = zahlwort ? std::to_string(*zahlwort) : t.text;
    z->original = t.original;
    z->istKommazahl = t.istKommazahl;
    if (negativ) {
        z->text = z->text.starts_with('-') ? z->text.substr(1) : "-" + z->text;
        z->original = "minus " + z->original;
    }
    return z;
}

/** @brief Liefert die Operation eines Rechenzeichens. @param glied Glied der Rechnung. @return Operation. */
ast::Rechenart Satzbau::rechenart(const Rechenglied& glied) const {
    const TokenArt a = satz_[glied.zeichen].art;
    if (glied.minusInZahl || a == TokenArt::MINUS || istWort(satz_, glied.zeichen, "minus")) {
        return Rechenart::DIFFERENZ;
    }
    if (a == TokenArt::STERN || istWort(satz_, glied.zeichen, "mal")) {
        return Rechenart::PRODUKT;
    }
    return a == TokenArt::SCHRAEGSTRICH || istWort(satz_, glied.zeichen, "durch") ? Rechenart::QUOTIENT : Rechenart::SUMME;
}

/** @brief Baut den Operanden eines Rechenglieds. @param glied Glied. @return Ausdruck. */
ast::AusdruckPtr Satzbau::operand(const Rechenglied& glied) {
    if (!glied.minusInZahl) {
        return wert(glied.operand);
    }
    auto z = zahl(glied.operand.anfang);
    z->text.erase(0, 1);
    z->original.erase(0, 1);
    return z;
}

/** @brief Baut eine Rechnung; Punkt vor Strich, sonst von links nach rechts (REQ-SYN-14). @param b Bereich. @return Ausdruck. */
ast::AusdruckPtr Satzbau::rechnung(Bereich b) {
    AusdruckPtr summe;                     // Schon fertige Summanden.
    Rechenart strich = Rechenart::SUMME;   // Verbindet summe und produkt.
    AusdruckPtr produkt;                   // Laufender Summand.
    for (const Rechenglied& glied : zerlegeRechnung(satz_, b)) {
        AusdruckPtr o = operand(glied);
        if (!produkt) {
            produkt = std::move(o);
            continue;
        }
        const Rechenart op = rechenart(glied);
        if (op == Rechenart::PRODUKT || op == Rechenart::QUOTIENT) {
            produkt = verbinde(op, std::move(produkt), std::move(o));
            continue;
        }
        summe = summe ? verbinde(strich, std::move(summe), std::move(produkt)) : std::move(produkt);
        strich = op;
        produkt = std::move(o);
    }
    if (!produkt) {
        return std::make_unique<ast::FehlerAusdruck>(stelle(b.anfang));
    }
    return summe ? verbinde(strich, std::move(summe), std::move(produkt)) : std::move(produkt);
}

/** @brief Baut einen Wert (EBNF value, operand). @param b Bereich eines Treffers. @return Ausdruck. */
ast::AusdruckPtr Satzbau::wert(Bereich b) {
    const Token& t = satz_[b.anfang];
    if (istWort(satz_, b.anfang, "dies")) {
        return std::make_unique<ast::DiesAusdruck>(t.anfang);
    }
    if (b.laenge() == 1) {
        if (t.art == TokenArt::ZITAT) {
            return text(b.anfang);
        }
        if (istZahl(satz_, b.anfang)) {
            return zahl(b.anfang);
        }
        if (istPersonalpronomen(satz_, b.anfang)) {
            auto p = std::make_unique<ast::PronomenAusdruck>(t.anfang);
            p->wort = phrasenwort(satz_, b.anfang);
            return p;
        }
        auto n = std::make_unique<ast::NameAusdruck>(t.anfang);
        n->name = name(b.anfang);
        return n;
    }
    if (t.art == TokenArt::SPITZ_AUF || t.art == TokenArt::ECKIG_AUF) {
        if (b.laenge() > 3) {
            AusdruckPtr r = rechnung({b.anfang + 1, b.ende - 1});
            r->stelle = t.anfang;
            return r;
        }
        auto n = std::make_unique<ast::NameAusdruck>(t.anfang);
        n->name = name(b.anfang + 1);
        n->alsPlatzhalter = true;
        return n;
    }
    if (istWort(satz_, b.anfang + 1, "Negative")) {
        auto n = std::make_unique<ast::NegationAusdruck>(t.anfang);
        n->operand = wert({b.anfang + 3, b.ende});
        return n;
    }
    if (istBesitzpronomen(satz_, b.anfang)) {
        auto n = std::make_unique<ast::NomenAusdruck>(t.anfang);
        n->nomen = feldname(b, "").text;
        n->mitPronomen = true;
        return n;
    }
    for (std::size_t i = b.anfang; i < b.ende; ++i) {
        if (istWort(satz_, i, "von")) {
            auto f = std::make_unique<ast::FeldAusdruck>(t.anfang);
            f->feld = feldname({i - 1, i}, satz_[i + 1].text);
            f->besitzer = name(i + 1);
            return f;
        }
    }
    if (istArtikel(satz_, b.anfang)) {
        // "der Bus", "das Auto": Der Artikel hat keine Bedeutung (operand ::= [ article ] value).
        AusdruckPtr ohne = wert({b.anfang + 1, b.ende});
        ohne->stelle = t.anfang;
        return ohne;
    }
    auto f = std::make_unique<ast::FeldAusdruck>(t.anfang);
    f->besitzer = name(b.anfang);
    f->feld = feldname(b, satz_[b.anfang].text);
    f->istGenitiv = true;
    return f;
}

/** @brief Baut einen String mit Escape-Sequenzen und Platzhaltern. @param i Index des Zitats. @return Ausdruck. */
std::unique_ptr<ast::TextAusdruck> Satzbau::text(std::size_t i) {
    // Kopie, weil das Auswerten eines Platzhalters satz_ vorübergehend austauscht.
    const Token t = satz_[i];
    auto ergebnis = std::make_unique<ast::TextAusdruck>(t.anfang);
    std::string fest;
    Quellposition hier = t.inhaltsanfang;
    std::size_t k = 0;
    /** Liest ein Zeichen und führt die Stelle mit. */
    const auto naechstes = [&]() {
        const quelle::Zeichen z = quelle::dekodiere(t.text, k);
        k += z.laenge;
        if (z.wert == U'\n') {
            ++hier.zeile;
            hier.spalte = 1;
        } else {
            ++hier.spalte;
        }
        return z;
    };
    while (k < t.text.size()) {
        const std::size_t anfang = k;
        const Quellposition stelleZeichen = hier;
        const quelle::Zeichen z = naechstes();
        if (z.wert == U'\\') {
            const quelle::Zeichen folge = naechstes();
            if (const auto zeichen = escapeZeichen(folge.wert); zeichen && folge.laenge > 0) {
                fest += quelle::kodiere(*zeichen);
            } else {
                melde(FEHLER_UNBEKANNTE_ESCAPE_SEQUENZ, stelleZeichen, {{"Zeichen", t.text.substr(anfang + 1, folge.laenge)}});
            }
            continue;
        }
        if (z.wert != U'<' && z.wert != U'[') {
            fest.append(t.text, anfang, z.laenge);
            continue;
        }
        const char zu = z.wert == U'<' ? '>' : ']';
        const std::size_t ende = t.text.find(zu, k);
        if (ende == std::string::npos) {
            melde(FEHLER_KLAMMER_NICHT_GESCHLOSSEN, stelleZeichen, {{"Zeichen", t.text.substr(anfang, 1)}});
            fest.append(t.text, anfang);
            break;
        }
        if (!fest.empty()) {
            ergebnis->teile.push_back({std::move(fest), nullptr});
            fest.clear();
        }
        // Platzhalter: Der Inhalt wird wie außerhalb von Strings gelext, Zahlwörter gelten dort aber nicht (REQ-LEX-03).
        const std::string inhalt = t.text.substr(k, ende - k);
        const lexer::Lexergebnis gelext = lexer::lexe(inhalt, hier, sammler_);
        const Satz aussen = satz_;
        satz_ = {&gelext.token, gelext.token.size(), true};
        const Bereich b{0, gelext.token.size() - 1};
        bool gueltig = b.laenge() > 0;
        for (std::size_t j = 0; j < b.ende; ++j) {
            const TokenArt a = gelext.token[j].art;
            gueltig = gueltig && (a == TokenArt::ZAHL || istName(satz_, j) || istRechenzeichen(satz_, j));
        }
        AusdruckPtr ausdruck;
        if (gueltig && b.laenge() == 1 && istName(satz_, 0)) {
            ausdruck = wert(b);
        } else if (gueltig && zerlegeRechnung(satz_, b).size() > 1) {
            ausdruck = rechnung(b);
        } else {
            meldeSyntax(stelleZeichen, "Der Platzhalter '" + t.text.substr(anfang, ende + 1 - anfang) +
                                           "' enthält weder einen Namen noch eine Rechnung.");
            ausdruck = std::make_unique<ast::FehlerAusdruck>(stelleZeichen);
        }
        satz_ = aussen;
        ergebnis->teile.push_back({"", std::move(ausdruck)});
        while (k <= ende) {
            naechstes();
        }
    }
    if (!fest.empty()) {
        ergebnis->teile.push_back({std::move(fest), nullptr});
    }
    return ergebnis;
}

/** @brief Wandelt eine Ordinalzahl oder Position um. @param b Bereich. @return ZAHL oder NAME; nullptr bei leerem Bereich. */
ast::AusdruckPtr Satzbau::position(Bereich b) {
    if (b.laenge() == 0) {
        return nullptr;
    }
    if (const auto ordnung = lexer::ordinalwert(phrasenwort(satz_, b.anfang)); ordnung && satz_[b.anfang].art != TokenArt::ZAHL) {
        auto z = std::make_unique<ast::ZahlAusdruck>(stelle(b.anfang));
        z->text = *ordnung;
        z->original = satz_[b.anfang].original;
        return z;
    }
    return wert(b);
}

/** @brief Baut den Zugriff auf ein Array-Feld. @param b Bereich einer Feldangabe (RF). @param array Array. @return ELEMENT. */
std::unique_ptr<ast::ElementAusdruck> Satzbau::arrayfeld(Bereich b, ast::Name array) {
    auto e = std::make_unique<ast::ElementAusdruck>(stelle(b.anfang), ast::ElementArt::ARRAY);
    e->behaelter = std::move(array);
    for (const Muster& m : untermuster(Teilart::FELDANGABE)) {
        Treffer t;
        if (passt(satz_, b, m, t)) {
            e->position = position(t['f']);
            e->zeile = position(t['z']);
            break;
        }
    }
    return e;
}

/** @brief Baut einen Elementzugriff oder Feldzugriff. @param b Bereich. @return ELEMENT oder FELD. */
ast::AusdruckPtr Satzbau::element(Bereich b) {
    for (const Muster& m : untermuster(Teilart::ELEMENT)) {
        Treffer t;
        if (!passt(satz_, b, m, t)) {
            continue;
        }
        std::unique_ptr<ast::ElementAusdruck> e;
        if (t.hat('r')) {
            e = arrayfeld(t['r'], name(t['a']));
        } else if (t.hat('n')) {
            e = std::make_unique<ast::ElementAusdruck>(stelle(b.anfang), ast::ElementArt::STRUKTUR);
            e->behaelter = name(t['t']);
            e->feld = feldname(t['n'], e->behaelter.text);
        } else {
            e = std::make_unique<ast::ElementAusdruck>(stelle(b.anfang), t.hat('l') ? ast::ElementArt::LISTE : ast::ElementArt::ARRAY);
            e->behaelter = name(t.hat('l') ? t['l'] : t['a']);
            e->position = position(t['p']);
            e->zeile = position(t['z']);
        }
        e->stelle = stelle(b.anfang);
        return e;
    }
    return wert(b);
}

/** @brief Baut ein Subjekt. @param b Bereich. @return Subjekt. */
ast::Subjekt Satzbau::subjekt(Bereich b) {
    ast::Subjekt s;
    s.stelle = stelle(b.anfang);
    const auto passtArt = [&](Teilart art) {
        for (const std::size_t ende : enden(satz_, art, b.anfang, b.ende)) {
            if (ende == b.ende) {
                return true;
            }
        }
        return false;
    };
    if (!passtArt(Teilart::SUBJEKT)) {
        s.art = ast::SubjektArt::ELEMENT;
        s.element = element(b);
    } else if (istWort(satz_, b.anfang, "beide")) {
        s.art = ast::SubjektArt::BEIDE;
    } else if (b.laenge() == 2 && istWort(satz_, b.anfang + 1, "zwei")) {
        s.art = ast::SubjektArt::DIE_ZWEI;
    } else if (b.laenge() == 1 && b.anfang != satz_.satzanfang && istPersonalpronomen(satz_, b.anfang)) {
        s.art = ast::SubjektArt::PRONOMEN;
    } else {
        for (std::size_t i = b.anfang; i < b.ende; ++i) {
            if (i + 1 == b.ende || istWort(satz_, i + 1, "und") || satz_[i + 1].art == TokenArt::KOMMA) {
                s.namen.push_back(name(i));
                ++i;
            }
        }
        s.art = s.namen.size() > 1 ? ast::SubjektArt::MEHRERE : ast::SubjektArt::NAME;
    }
    return s;
}

/**
 * @brief Baut ein Subjekt, für das der AST einen einzelnen Namen und jede andere Form getrennt führt (REQ-LEX-09).
 * @param b Bereich eines Subjekts. @param einzeln Erhält den Namen; bleibt sonst leer.
 * @param andere Erhält ein Pronomen oder ein Plural-Subjekt ("X und Y", "die zwei", "beide"); bleibt bei einem Namen leer.
 */
void Satzbau::nameOderSubjekt(Bereich b, ast::Name& einzeln, std::optional<ast::Subjekt>& andere) {
    ast::Subjekt s = subjekt(b);
    if (s.art == ast::SubjektArt::NAME) {
        einzeln = std::move(s.namen.front());
    } else {
        andere = std::move(s);
    }
}

/**
 * @brief Meldet ein Plural-Subjekt bei einer Anweisung, die nur ein einzelnes Subjekt haben kann, und legt dann einen FEHLER-Knoten an.
 * @param b Bereich des Subjekts. @param grund Satz, der den Grund nennt. @param aus Erhält den Knoten.
 * @return true, wenn das Subjekt im Plural steht.
 */
bool Satzbau::lehnePluralAb(Bereich b, const std::string& grund, ast::Anweisungen& aus) {
    if (!istPlural(satz_, b)) {
        return false;
    }
    meldeSyntax(stelle(b.anfang), grund);
    aus.push_back(std::make_unique<ast::EinfacheAnweisung>(ast::AnweisungsArt::FEHLER, anweisungsanfang()));
    return true;
}

} // namespace deutsch::parser

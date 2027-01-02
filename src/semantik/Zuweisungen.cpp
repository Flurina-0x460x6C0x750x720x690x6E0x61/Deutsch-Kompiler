/**
 * @file Zuweisungen.cpp
 * @brief Ziele, Zuweisungen, Rechenanweisungen sowie Ein- und Ausgabe.
 */
#include <algorithm>
#include <iterator>

#include "Analyse.hpp"
#include "DialogAnalyse.hpp"
#include "deutsch/lexer/Wortschatz.hpp"

namespace deutsch::semantik {
namespace {

/** @brief Prüft, ob ein Ausdruck mehrfach ausgewertet werden darf. @param a Ausdruck. @return true bei Konstanten und Variablen. */
bool istEinfach(const MAusdruck& a) {
    return a.art == MAusdruckArt::KONSTANTE || a.art == MAusdruckArt::VARIABLE;
}

/** @brief Prüft, ob ein Ausdruck einen Funktionsaufruf enthält. @param a Ausdruck. @return true bei einem Aufruf. */
bool enthaeltAufruf(const MAusdruck& a) {
    return a.art == MAusdruckArt::AUFRUF ||
           std::any_of(a.kinder.begin(), a.kinder.end(), [](const MAusdruckPtr& k) { return enthaeltAufruf(*k); });
}

/** @brief Übersetzt die Schreibweise einer Ausgabe. @param modus Modus im AST. @return Modus der Laufzeit. */
DeuModus modusVon(ast::Ausgabemodus modus) {
    switch (modus) {
    case ast::Ausgabemodus::GROSS: return DeuModus::GROSS;
    case ast::Ausgabemodus::KLEIN: return DeuModus::KLEIN;
    case ast::Ausgabemodus::NORMAL: break;
    }
    return DeuModus::NORMAL;
}

/** @brief Gibt an, ob ein Subjekt mehrere Variablen meint. @param s Subjekt. @return true bei "A und B", "die zwei" und "beide". */
bool istPlural(const ast::Subjekt& s) {
    return s.art == ast::SubjektArt::MEHRERE || s.art == ast::SubjektArt::DIE_ZWEI || s.art == ast::SubjektArt::BEIDE;
}

} // namespace

/** @brief Hängt eine neue Anweisung an den aktuellen Block an. @param art Art. @return Anweisung zum Ausfüllen. */
MAnweisung& Analyse::emittiere(MAnweisungArt art) {
    ausgabe_->push_back(std::make_unique<MAnweisung>());
    ausgabe_->back()->art = art;
    return *ausgabe_->back();
}

/** @brief Hängt eine Anweisung mit Ziel und Wert an; fehlt in der Ermittlung ein Teil, entfällt sie. @param art Art. @param ziel Ziel. @param wert Wert. */
void Analyse::haengeAn(MAnweisungArt art, MAusdruckPtr ziel, MAusdruckPtr wert) {
    if (ziel && wert) {
        MAnweisung& a = emittiere(art);
        a.ziel = std::move(ziel);
        a.wert = std::move(wert);
    }
}

/** @brief Liefert den Typ eines Ziels. @param ziel Ziel. @param offen Wird true, wenn er noch nicht feststeht. @return Typ. */
Typ Analyse::zieltyp(const Ziel& ziel, bool& offen) const {
    offen = true;
    if (ziel.art == Ziel::Art::NUR_ERGEBNIS || ziel.art == Ziel::Art::FEHLER) {
        return {};
    }
    const VarInfo& v = vars_[ziel.variable];
    if (ziel.art == Ziel::Art::FELD) {
        const StrukturInfo* info = infoZu(v.typ.struktur);
        offen = info->wahl[ziel.feld].offen;
        return einzelwert(v.typ.struktur->felder[ziel.feld].art);
    }
    offen = v.wahl.offen;
    return ziel.art == Ziel::Art::VARIABLE ? v.typ : einzelwert(v.typ.element);
}

/** @brief Liefert die Art eines Ziels für einen Einzelwert. @param ziel Ziel. @return Art oder nullopt, wenn sie offen oder das Ziel zusammengesetzt ist. */
std::optional<Wertart> Analyse::zielart(const Ziel& ziel) const {
    bool offen = false;
    const Typ typ = zieltyp(ziel, offen);
    return offen || typ.art != TypArt::EINZELWERT ? std::nullopt : std::optional<Wertart>(typ.element);
}

/** @brief Beschreibt ein Ziel in der Rundungswarnung (REQ-SYN-02). @param ziel Ziel. @return Variablenname oder z. B. "Position 2 der Liste Flurina". */
std::string Analyse::zielname(const Ziel& ziel) {
    if (ziel.art == Ziel::Art::NUR_ERGEBNIS || ziel.art == Ziel::Art::FEHLER) {
        return ziel.name;
    }
    const std::string& name = vars_[ziel.variable].name;
    if (ziel.art == Ziel::Art::VARIABLE) {
        return name;
    }
    if (ziel.art == Ziel::Art::FELD) {
        return "Feld " + vars_[ziel.variable].typ.struktur->felder[ziel.feld].name + " von " + name;
    }
    const bool liste = ziel.art == Ziel::Art::LISTENELEMENT;
    ++stumm_;
    const Wert p = position(ziel);
    const Wert z = ziel.zeile != nullptr ? zeile(ziel) : Wert{};
    --stumm_;
    if (!p.konst || (ziel.zeile != nullptr && !z.konst)) {
        return (liste ? "Liste " : "Array ") + name;
    }
    std::string text = "Position " + semantik::alsText(*p.konst);
    if (z.konst) {
        text += " in der Zeile " + semantik::alsText(*z.konst);
    }
    return text + (liste ? " der Liste " : " des Arrays ") + name;
}

/** @brief Erzeugt den Modellausdruck eines Ziels. @param ziel Ziel. @return Knoten oder nullptr, solange er in der Ermittlung nicht feststeht. */
MAusdruckPtr Analyse::modellZiel(const Ziel& ziel) {
    bool offen = false;
    const Typ typ = zieltyp(ziel, offen);
    switch (ziel.art) {
    case Ziel::Art::VARIABLE: return modellVariable(ziel.variable);
    case Ziel::Art::FELD: {
        MAusdruckPtr k = knoten(MAusdruckArt::FELD, typ, modellVariable(ziel.variable));
        k->index = ziel.feld;
        return k;
    }
    case Ziel::Art::LISTENELEMENT:
    case Ziel::Art::ARRAYELEMENT: {
        Wert p = position(ziel);
        Wert z = ziel.zeile != nullptr ? zeile(ziel) : Wert{};
        if (!p.modell || (ziel.zeile != nullptr && !z.modell)) {
            return nullptr;
        }
        return knoten(ziel.art == Ziel::Art::LISTENELEMENT ? MAusdruckArt::LISTENELEMENT : MAusdruckArt::ARRAYELEMENT, typ,
                      modellVariable(ziel.variable), std::move(p.modell), std::move(z.modell));
    }
    case Ziel::Art::NUR_ERGEBNIS:
    case Ziel::Art::FEHLER: break;
    }
    return nullptr;
}

/** @brief Wählt bei einer Strukturvariable das Feld mit dem Namen des Nomens (REQ-SYN-10). @param ziel Ziel. @param nomen Nomen oder leer. @param stelle Stelle. @return Feld oder das Ziel selbst; FEHLER nach einer Meldung. */
Ziel Analyse::mitNomen(Ziel ziel, const std::string& nomen, Quellposition stelle) {
    if (nomen.empty() || ziel.art == Ziel::Art::FEHLER) {
        return ziel;
    }
    if (ziel.art == Ziel::Art::VARIABLE && vars_[ziel.variable].typ.art == TypArt::STRUKTUR) {
        if (const std::optional<std::uint32_t> nummer = feldnummer(vars_[ziel.variable].typ, nomen)) {
            ziel.art = Ziel::Art::FELD;
            ziel.feld = *nummer;
            ziel.stelle = stelle;
            return ziel;
        }
    } else if (lexer::wertnomenKategorie(nomen) || nomen == "Liste") {
        return ziel;
    }
    melde(FEHLER_UNBEKANNTER_BEZEICHNER, stelle, {{"Name", nomen}});
    ziel.art = Ziel::Art::FEHLER;
    return ziel;
}

/** @brief Legt die offene Art eines Ziels nach einem Wert fest (REQ-SYN-01). @param ziel Variable, Feld oder Element. @param wert Wert. @return true, wenn die Art eines Felds oder Elements danach feststeht. */
bool Analyse::legeArtFest(const Ziel& ziel, const Wert& wert) {
    VarInfo& v = vars_[ziel.variable];
    if (ziel.art == Ziel::Art::VARIABLE) {
        uebernimmTyp(ziel.variable, wert);
        return !v.wahl.offen;
    }
    if (ziel.art != Ziel::Art::FELD) {
        return bestimmeArt(v.wahl, v.typ, wert);
    }
    StrukturInfo* info = infoZu(v.typ.struktur);
    if (info->modul != modul_ || !info->wahl[ziel.feld].offen) {   // Nur die definierende Datei legt Feldtypen fest.
        return false;
    }
    Typ typ;
    if (!bestimmeArt(info->wahl[ziel.feld], typ, wert)) {
        return false;
    }
    info->typ->felder[ziel.feld].art = typ.element;
    return true;
}

/**
 * @brief Sichert die Position eines Elements, das gelesen und geschrieben wird, damit sie nur einmal ausgewertet wird.
 * @param ziel Ziel. @return Ziel, dessen umzuwandelnde Positionen in Hilfsvariablen stehen; andere Ziele unverändert.
 */
Ziel Analyse::mitFesterPosition(Ziel ziel) {
    if (ziel.art != Ziel::Art::LISTENELEMENT && ziel.art != Ziel::Art::ARRAYELEMENT) {
        return ziel;
    }
    const auto sichere = [this](Wert w, const char* name) -> std::optional<VarId> {
        if (!w.modell || istEinfach(*w.modell)) {
            return std::nullopt;
        }
        const VarId v = hilfsvariable(kontextknoten(), name, w.typ);
        haengeAn(MAnweisungArt::ZUWEISEN, modellVariable(v), std::move(w.modell));
        return v;
    };
    if (!ziel.festePosition) {
        ziel.festePosition = sichere(position(ziel), "#Position");
    }
    if (ziel.zeile != nullptr && !ziel.festeZeile) {
        ziel.festeZeile = sichere(zeile(ziel), "#Zeile");
    }
    return ziel;
}

/**
 * @brief Weist einem Ziel einen Wert zu, legt dabei offene Typen fest und wandelt um (REQ-SYN-01, REQ-SYN-02).
 * @param ziel Ziel. @param wert Wert. @param anhaengen Einzelwerte an Listen anhängen statt ablehnen (Plural-Subjekte, "übergibt").
 */
void Analyse::weiseZu(const Ziel& ziel, Wert wert, bool anhaengen) {
    if (ziel.art == Ziel::Art::FEHLER) {
        return;
    }
    if (ziel.art == Ziel::Art::NUR_ERGEBNIS) {
        // Die Funktion ist keine Variable; ihr Ergebnis steht schon in den Ergebnisvariablen.
        if (wert.modell && enthaeltAufruf(*wert.modell)) {
            emittiere(MAnweisungArt::AUSWERTEN).wert = std::move(wert.modell);
        }
        return;
    }
    if (ziel.art == Ziel::Art::VARIABLE && anhaengen && vars_[ziel.variable].typ.art == TypArt::LISTE &&
        wert.typ.art != TypArt::LISTE) {
        fuegeHinzu(ziel, std::move(wert));
        return;
    }
    legeArtFest(ziel, wert);
    bool offen = false;
    const Typ typ = zieltyp(ziel, offen);
    if (offen || wert.typ.art == TypArt::UNBEKANNT || wert.typ.art == TypArt::FEHLER) {
        if (ziel.neu && !offen && typ.art != TypArt::EINZELWERT) {
            emittiere(MAnweisungArt::ANLEGEN).variable = ziel.variable;
        }
        macheUnbekannt(ziel);
        return;
    }
    if (typ.art == TypArt::EINZELWERT) {
        wert = wandle(std::move(wert), typ.element, zielname(ziel));
        if (wert.typ.art == TypArt::EINZELWERT) {
            speichere(ziel, std::move(wert));
        } else {
            macheUnbekannt(ziel);
        }
        return;
    }
    if (typ.art == TypArt::STRUKTUR && wert.typ.art != TypArt::STRUKTUR) {
        melde(FEHLER_EINZELWERT_FUER_STRUKTUR, ziel.stelle, {{"Struktur", typ.struktur->name}});
        return;
    }
    if (typ.art == TypArt::LISTE && wert.typ.art == TypArt::LISTE && typ.element != wert.typ.element) {
        wert = wandleListe(std::move(wert), typ.element, ziel.name);
        if (wert.typ.art == TypArt::FEHLER) {
            macheUnbekannt(ziel);
            return;
        }
    }
    if (typ != wert.typ) {
        melde(FEHLER_TYP_NICHT_ERLAUBT, wert.stelle, {{"Typ", typname(wert.typ)}, {"Erwartet", typname(typ)}});
        return;
    }
    speichere(ziel, std::move(wert));
}

/** @brief Speichert einen Wert gleichen Typs und merkt ihn sich. @param ziel Ziel. @param wert Passender Wert. */
void Analyse::speichere(const Ziel& ziel, Wert wert) {
    if (ziel.art == Ziel::Art::VARIABLE) {
        const TypArt art = vars_[ziel.variable].typ.art;
        if (ziel.neu && art != TypArt::EINZELWERT) {
            emittiere(MAnweisungArt::ANLEGEN).variable = ziel.variable;
        }
        haengeAn(MAnweisungArt::ZUWEISEN, modellVariable(ziel.variable), std::move(wert.modell));
        if (art == TypArt::LISTE) {
            merkeListenaenderung(ziel.variable, wert.inhalt, ziel.stelle);
            return;
        }
        merkeSchreiben(ziel.variable, ziel.stelle);
        setzeInhalt(ziel.variable, wert.inhalt);
        zustandVon(ziel.variable).wert = konstanten_ ? wert.konst : std::nullopt;
        return;
    }
    if (!pruefePosition(ziel)) {
        return;
    }
    haengeAn(MAnweisungArt::ZUWEISEN, modellZiel(ziel), std::move(wert.modell));
    zustandVon(ziel.variable).ungelesen = false;   // Ein Element zu schreiben überschreibt nicht den ganzen Parameter.
    const InhaltPtr alt = inhaltVon(ziel.variable);
    const std::optional<std::size_t> platz = festePosition(ziel);
    std::shared_ptr<Inhalt> neu;
    if (alt) {
        // Bei unbekannter Position bleibt nur die Anzahl der Elemente bekannt.
        neu = platz ? std::make_shared<Inhalt>(*alt) : std::make_shared<Inhalt>(alt->size());
        if (platz && *platz < neu->size()) {
            (*neu)[*platz] = wert.konst;
        }
    }
    if (ziel.art == Ziel::Art::LISTENELEMENT) {
        merkeListenaenderung(ziel.variable, neu, ziel.stelle);
    } else {
        merkeSchreiben(ziel.variable, ziel.stelle);
        setzeInhalt(ziel.variable, neu);
    }
}

/** @brief Vermerkt, dass ein Ziel einen unbekannten Wert erhalten hat. @param ziel Ziel. */
void Analyse::macheUnbekannt(const Ziel& ziel) {
    if (ziel.art == Ziel::Art::NUR_ERGEBNIS || ziel.art == Ziel::Art::FEHLER) {
        return;
    }
    if (vars_[ziel.variable].typ.art == TypArt::LISTE) {
        merkeListenaenderung(ziel.variable, nullptr, ziel.stelle);
        return;
    }
    merkeSchreiben(ziel.variable, ziel.stelle);
    VarZustand& z = zustandVon(ziel.variable);
    z.wert.reset();
    z.inhalt = nullptr;
    z.belegt = Sicher::IMMER;
}

/** @brief Weist allen Zielen eines Subjekts denselben, nur einmal ausgewerteten Wert zu (REQ-LEX-09). @param ziele Ziele. @param wert Wert. */
void Analyse::weiseAllenZu(const std::vector<Ziel>& ziele, Wert wert) {
    const bool mehrere = ziele.size() > 1;
    if (mehrere && wert.modell && !istEinfach(*wert.modell) && !wert.elementOffen) {
        const VarId v = hilfsvariable(kontextknoten(), "#Wert " + typname(wert.typ), wert.typ);
        if (wert.typ.art != TypArt::EINZELWERT) {
            emittiere(MAnweisungArt::ANLEGEN).variable = v;
        }
        haengeAn(MAnweisungArt::ZUWEISEN, modellVariable(v), std::move(wert.modell));
        wert.modell = modellVariable(v);
    }
    for (const Ziel& ziel : ziele) {
        weiseZu(ziel, kopiere(wert), mehrere);
    }
}

/**
 * @brief Merkt das Ergebnis einer Rechnung für "das Ergebnis", "die Summe" … (REQ-SYN-14).
 *
 * Gemerkt wird der berechnete Wert vor der Umwandlung in den Typ des Subjekts.
 * @param op Operation. @param wert Ergebnis; liest danach die Ergebnisvariable, damit nur einmal gerechnet wird.
 */
void Analyse::merkeErgebnis(deu::Rechenart op, Wert& wert) {
    for (const std::size_t platz : {std::size_t{0}, ergebnisplatz(op)}) {
        Ergebniszustand& e = k_.zustand.ergebnisse[platz];
        e = Ergebniszustand{};
        e.gerechnet = Sicher::IMMER;
        if (wert.typ.art != TypArt::EINZELWERT) {
            continue;
        }
        const auto art = static_cast<std::size_t>(wert.typ.element);
        e.arten[art] = true;
        e.wert = wert.konst;
        const Ergebnisbedarf b = bedarf()[platz];
        const std::string name = "#Ergebnis" + std::to_string(platz);
        const auto sichere = [&](const std::string& zusatz, Wertart ziel, bool ersetzen) {
            const VarId v = hilfsvariable(kontextknoten(), name + zusatz, einzelwert(ziel));
            haengeAn(MAnweisungArt::ZUWEISEN, modellVariable(v), std::move(wandle(kopiere(wert), ziel, {}, true).modell));
            if (ersetzen && wert.modell && !wert.konst) {
                wert.modell = modellVariable(v);
            }
        };
        if (b.art[art] || ((b.misch || b.merker) && wert.modell && !istEinfach(*wert.modell))) {
            sichere(std::to_string(art), wert.typ.element, true);
        }
        if (b.misch) {
            sichere("m", *b.misch, false);
        }
        if (b.merker) {
            const VarId merker = hilfsvariable(kontextknoten(), name + "?", einzelwert(Wertart::GANZZAHL));
            k_.merker.insert(merker);
            setzeMerker(merker, 1);
        }
    }
}

/**
 * @brief Erhöht oder vermindert ein Ziel (REQ-SYN-16).
 * @param geschrieben Ziel. @param erhoehen true: erhöhen. @param betrag Betrag. @param stelle Stelle.
 * @param merken Das Ergebnis zählt als letzte Rechnung; false bei der automatischen Schrittweite.
 */
void Analyse::aendere(const Ziel& geschrieben, bool erhoehen, Wert betrag, Quellposition stelle, bool merken) {
    if (geschrieben.art == Ziel::Art::FEHLER) {
        return;
    }
    const Ziel ziel = mitFesterPosition(geschrieben);
    const deu::Rechenart op = erhoehen ? deu::Rechenart::SUMME : deu::Rechenart::DIFFERENZ;
    if (!istEinzelwert(betrag, "eine Zahl oder ein Text")) {
        macheUnbekannt(ziel);
        return;
    }
    if (ziel.art == Ziel::Art::NUR_ERGEBNIS) {
        Wert r = rechne(op, lies(ziel), alsZahl(std::move(betrag)), std::nullopt, stelle);
        merkeErgebnis(op, r);
        return;
    }
    if (ziel.art == Ziel::Art::VARIABLE) {
        const Typ& typ = vars_[ziel.variable].typ;
        const std::string& name = vars_[ziel.variable].name;
        if (typ.art == TypArt::LISTE) {
            melde(erhoehen ? std::string_view(FEHLER_GANZE_LISTE_ERHOEHT) : std::string_view(FEHLER_GANZE_LISTE_VERMINDERT), stelle);
            return;
        }
        if (typ.art == TypArt::ARRAY) {
            melde(erhoehen ? std::string_view(FEHLER_GANZES_ARRAY_ERHOEHT) : std::string_view(FEHLER_GANZES_ARRAY_VERMINDERT), stelle);
            return;
        }
        if (typ.art == TypArt::STRUKTUR) {
            melde(erhoehen ? std::string_view(FEHLER_GANZE_STRUKTUR_ERHOEHT) : std::string_view(FEHLER_GANZE_STRUKTUR_VERMINDERT),
                  stelle, {{"Name der Variable, die die Struktur ist", name}, {"Strukturname", typ.struktur->name}});
            return;
        }
    }
    if (!zielart(ziel)) {
        // Auch das Erhöhen legt den Typ fest: nach dem Betrag (REQ-SYN-07, Beispiel mit vier Parametern).
        ++stumm_;
        const Wert zahl = alsZahl(kopiere(betrag));
        --stumm_;
        legeArtFest(ziel, zahl);
    }
    const std::optional<Wertart> art = zielart(ziel);
    Wert alt = lies(ziel);
    if (!art || alt.typ.art != TypArt::EINZELWERT) {
        macheUnbekannt(ziel);
        return;
    }
    betrag = *art == Wertart::TEXT ? alsZahl(std::move(betrag)) : wandle(std::move(betrag), *art, zielname(ziel));
    alt.stelle = stelle;
    Wert neu = rechne(op, std::move(alt), std::move(betrag), art, stelle);
    if (merken) {
        merkeErgebnis(op, neu);
    }
    weiseZu(ziel, std::move(neu));
}

/** @brief Gibt einen Wert aus. @param wert Einzelwert oder Liste. @param modus Schreibweise. */
void Analyse::gibAus(Wert wert, DeuModus modus) {
    if (wert.typ.art != TypArt::EINZELWERT) {
        wert = alsText(std::move(wert));
    }
    if (wert.modell) {
        MAnweisung& a = emittiere(MAnweisungArt::AUSGEBEN);
        a.modus = modus;
        a.wert = std::move(wert.modell);
    }
}

/** @brief Wandelt einen Wert nach den Regeln eines Zuweisungsverbs um (REQ-SYN-01). @param wert Wert. @param verb Verbgruppe. @param art Art des Ziels, falls sie feststeht. @return Wert; danach folgt noch die Umwandlung in den Zieltyp. */
Wert Analyse::nachVerb(Wert wert, ast::Verbgruppe verb, std::optional<Wertart> art) {
    if (wert.typ.art != TypArt::EINZELWERT) {
        return wert;
    }
    if (verb == ast::Verbgruppe::HEISST && istZahl(wert.typ)) {
        melde(WARNUNG_ZAHL_BEI_HEISST_IN_TEXT, wert.stelle, {{"Wert", anzeige(wert)}});
        return alsText(std::move(wert));
    }
    if (verb != ast::Verbgruppe::IST || !istText(wert.typ) || (art && *art != Wertart::TEXT)) {
        return wert;   // Zahlvariablen wandeln den Text beim Speichern direkt in ihren Typ um.
    }
    if (art && !wert.konst) {
        wert = zahlAlsTextart(std::move(wert));
        wert.modell->warnen = DEU_WARNE_LINKS;
        return wert;
    }
    return alsZahl(std::move(wert));
}

/** @brief Hängt bei "heißt Emma + 2" alle Operanden als Text aneinander (REQ-SYN-01). @param erster Erster Wert. @param folgen Weitere Operanden. @param stelle Stelle. @return Text. */
Wert Analyse::verkette(Wert erster, const std::vector<ast::Zuweisung::Folge>& folgen, Quellposition stelle) {
    if (!istEinzelwert(erster, "eine Zahl oder ein Text")) {
        return erster;
    }
    const bool warZahl = istZahl(erster.typ);
    const std::string vorgabe = semantik::alsText(standardwert(erster.typ.element));
    Wert w = alsText(std::move(erster));
    for (const ast::Zuweisung::Folge& f : folgen) {
        Wert x = werteAus(*f.operand);
        if (!istEinzelwert(x, "eine Zahl oder ein Text")) {
            return x;
        }
        x = alsText(std::move(x));
        if (w.konst && x.konst && w.konst->text.size() + x.konst->text.size() <= MAX_TEXTLAENGE) {
            w = ausKonst(konstAus(w.konst->text + x.konst->text), stelle);
            continue;
        }
        Wert neu = unbekannterWert(stelle);
        neu.typ = einzelwert(Wertart::TEXT);
        if (w.modell && x.modell) {
            neu.modell = knoten(MAusdruckArt::VERKETTUNG, neu.typ, std::move(w.modell), std::move(x.modell));
        }
        w = std::move(neu);
    }
    if (warZahl) {
        melde(WARNUNG_ZAHL_BEI_HEISST_IN_TEXT, stelle, {{"Wert", w.konst ? w.konst->text : vorgabe}});
    }
    return w;
}

/** @brief Übersetzt "Anna ist ein Text." (REQ-SYN-01). @param a Anweisung. */
void Analyse::deklaration(const ast::Deklaration& a) {
    const char* zielwort = a.typ == ast::Deklarationstyp::TEXT ? "str" : a.typ == ast::Deklarationstyp::ZAHL ? "int" : "double";
    for (const ast::Name& name : namenVon(a.ziel)) {
        if (const std::optional<VarId> v = sucheVariable(name.text)) {
            erwaehne(*v);
            const VarInfo& info = vars_[*v];
            if (!istObersteEbene() && info.istGlobal) {
                melde(FEHLER_TOP_LEVEL_VARIABLE_ERNEUT_DEFINIERT, name.stelle);
                continue;
            }
            const bool passt = info.wahl.offen || (a.typ == ast::Deklarationstyp::ZAHL ? istZahl(info.typ) : typname(info.typ) == zielwort);
            if (!passt) {
                melde(FEHLER_TYPWECHSEL_BESTEHENDER_VARIABLE, name.stelle,
                      {{"Typ der Variable", typname(info.typ)},
                       {"Typ, in den die Variable konvertiert werden sollte", zielwort}});
            }
            continue;   // Annahme: Dieselbe Deklaration noch einmal ändert den Wert nicht.
        }
        const VarId v = legeAn(name);
        VarInfo& info = vars_[v];
        if (a.typ == ast::Deklarationstyp::ZAHL) {
            info.wahl.nurZahl = true;
            info.wahl.vorgabeZahl = true;
            info.wahl.vorgabeFest = true;
        } else if (info.wahl.offen) {
            info.typ = einzelwert(a.typ == ast::Deklarationstyp::TEXT ? Wertart::TEXT : Wertart::KOMMAZAHL);
            info.wahl.offen = false;
            geaendert_ = true;
        }
        emittiere(MAnweisungArt::ANLEGEN).variable = v;
        for (Wirkung* w : senken_) {
            w->geschrieben.insert(v);
        }
    }
    setzeSubjekt(a.ziel);
}

/** @brief Übersetzt eine Zuweisung an Variable, Element oder Feld (REQ-SYN-01). @param a Anweisung. */
void Analyse::zuweisung(const ast::Zuweisung& a) {
    if (a.wert->art == ast::AusdrucksArt::NAME && ast::als<ast::NameAusdruck>(*a.wert).alsPlatzhalter) {
        const std::string name = a.ziel.namen.empty() ? std::string() : a.ziel.namen.front().text;
        melde(FEHLER_ZUWEISUNG_OHNE_WERT, a.wert->stelle, {{"Variablenname", name}});
        loeseSubjektAuf(a.ziel, true);
        return;
    }
    const bool heisst = a.verb == ast::Verbgruppe::HEISST;
    std::optional<Wertart> art = bekannteArt(a.ziel);
    std::vector<Ziel> ziele;
    if (!a.nomen.empty()) {
        ziele = loeseSubjektAuf(a.ziel, !a.istFeldaenderung);
        for (Ziel& z : ziele) {
            z = mitNomen(std::move(z), a.nomen, a.stelle);
        }
        art = ziele.empty() ? std::nullopt : zielart(ziele.front());
    }
    Wert wert = mitEinheit(*a.wert, a.einheit, heisst ? Wertart::TEXT : art);
    if (a.wert->art == ast::AusdrucksArt::RECHNUNG) {
        merkeErgebnis(rechenart(ast::als<ast::RechnungAusdruck>(*a.wert).op), wert);
    }
    wert = heisst && !a.folgen.empty() ? verkette(std::move(wert), a.folgen, a.wert->stelle) : nachVerb(std::move(wert), a.verb, art);
    if (a.nomen.empty()) {
        ziele = loeseSubjektAuf(a.ziel, true);
    }
    if (!heisst && !a.folgen.empty()) {   // Die Ziele werden mehrmals gelesen und geschrieben.
        std::transform(ziele.begin(), ziele.end(), ziele.begin(), [this](const Ziel& z) { return mitFesterPosition(z); });
    }
    weiseAllenZu(ziele, std::move(wert));
    if (heisst) {
        return;
    }
    // Ohne Klammern wird erst zugewiesen und dann mit dem Ziel weitergerechnet.
    for (Ziel ziel : ziele) {
        ziel.neu = false;
        for (const ast::Zuweisung::Folge& f : a.folgen) {
            const deu::Rechenart op = rechenart(f.op);
            Wert operand = werteAus(*f.operand);
            Wert r = rechne(op, lies(ziel), std::move(operand), zielart(ziel), a.wert->stelle);
            merkeErgebnis(op, r);
            weiseZu(ziel, std::move(r));
        }
    }
}

/** @brief Übersetzt eine Rechnung, deren Ergebnis das Subjekt erhält (REQ-SYN-14). @param a Anweisung. */
void Analyse::berechnung(const ast::Berechnung& a) {
    const deu::Rechenart op = rechenart(a.op);
    if (a.eigenerWert) {
        Wert betrag = werteAus(*a.operanden.front(), bekannteArt(a.ziel));
        for (const Ziel& ziel : loeseSubjektAuf(a.ziel, false)) {
            aendere(ziel, op == deu::Rechenart::SUMME, kopiere(betrag), a.stelle);
        }
        return;
    }
    const std::optional<Wertart> art = bekannteArt(a.ziel);
    std::vector<Wert> werte;
    for (const ast::AusdruckPtr& operand : a.operanden) {
        werte.push_back(werteAus(*operand));
    }
    Wert r = rechneReihe(op, std::move(werte), art, a.stelle);
    merkeErgebnis(op, r);
    weiseAllenZu(loeseSubjektAuf(a.ziel, true), std::move(r));
}

/** @brief Liest alle Werte für "diese … Zahlen" (REQ-SYN-14): Parameter, Variablen der Funktion, sichtbare Top-Level-Variablen. @param stelle Stelle. @return Werte in dieser Reihenfolge. */
std::vector<Wert> Analyse::funktionswerte(Quellposition stelle) {
    std::vector<Wert> werte;
    for (std::size_t b = 1; b < k_.bereiche.size(); ++b) {   // Der Funktionsbereich beginnt mit den Parametern.
        for (const VarId v : std::vector<VarId>(k_.bereiche[b].reihenfolge)) {
            werte.push_back(liesVariable(v, stelle));
        }
    }
    for (const VarId v : std::vector<VarId>(k_.bereiche.front().reihenfolge)) {
        werte.push_back(liesVariable(v, stelle));
    }
    return werte;
}

/** @brief Übersetzt "addiert diese zwei Zahlen" und "multipliziert diese Texte" (REQ-SYN-14). @param a Anweisung. */
void Analyse::werteRechnung(const ast::WerteRechnung& a) {
    if (k_.funktion == nullptr) {   // Vom Parser gemeldet.
        return;
    }
    const deu::Rechenart op = rechenart(a.op);
    const std::optional<Wertart> art = bekannteArt(a.ziel);
    std::vector<Wert> werte = funktionswerte(a.stelle);   // Nur auf sie bezieht sich die Anzahl.
    const std::string anzahl = a.anzahl.value_or(werte.empty() ? "1" : std::to_string(werte.size()));
    if (anzahl != std::to_string(werte.size())) {
        melde(FEHLER_ANZAHL_WERTE_FALSCH, a.stelle,
              {{"Anzahl erwartet", anzahl}, {"Anzahl vorhanden", std::to_string(werte.size())}});
        // Der Fehler ist gemeldet; "das Ergebnis" danach ist nur unbekannt, nicht nie berechnet.
        Wert r = fehlerwert(a.stelle);
        merkeErgebnis(op, r);
        weiseAllenZu(loeseSubjektAuf(a.ziel, true), std::move(r));
        return;
    }
    std::vector<Wert> davor;
    for (const ast::AusdruckPtr& operand : a.davor) {
        davor.push_back(werteAus(*operand));
    }
    werte.insert(werte.begin(), std::make_move_iterator(davor.begin()), std::make_move_iterator(davor.end()));
    for (const ast::AusdruckPtr& operand : a.danach) {
        werte.push_back(werteAus(*operand));
    }
    bool fehler = false;
    for (Wert& w : werte) {
        fehler = (!istEinzelwert(w, "eine Zahl oder ein Text") && w.typ.art == TypArt::FEHLER) || fehler;
        if (w.typ.art != TypArt::EINZELWERT) {
            continue;
        }
        if (!a.alsTexte) {
            w = alsZahl(std::move(w));
        } else if (istZahl(w.typ) && op == deu::Rechenart::PRODUKT) {
            meldeJeWert(FEHLER_MULTIPLIZIERT_DIESE_TEXTE_ZAHL, a.stelle, {{"Wert", anzeige(w)}});
            fehler = true;
        } else if (istZahl(w.typ)) {
            meldeJeWert(WARNUNG_ZAHL_BEI_DIESE_TEXTE_IN_TEXT, a.stelle, {{"Wert", anzeige(w)}});
            w = alsText(std::move(w));
        }
    }
    const std::optional<Wertart> ziel = a.alsTexte && !art ? Wertart::TEXT : art;
    Wert r = fehler ? fehlerwert(a.stelle) : rechneReihe(op, std::move(werte), ziel, a.stelle);
    if (a.alsTexte && istZahl(r.typ) && (!art || *art == Wertart::TEXT)) {
        melde(WARNUNG_ZAHL_BEI_DIESE_TEXTE_IN_TEXT, a.stelle, {{"Wert", anzeige(r)}});
        r = alsText(std::move(r));
    }
    merkeErgebnis(op, r);
    weiseAllenZu(loeseSubjektAuf(a.ziel, true), std::move(r));
}

/** @brief Übersetzt ", und dividiert A durch diese Summe" (REQ-SYN-14). @param a Anweisung. */
void Analyse::durchErgebnis(const ast::DurchErgebnis& a) {
    Wert dividend = werteAus(*a.dividend);
    Wert divisor = liesErgebnis(a.op ? ergebnisplatz(rechenart(*a.op)) : 0, a.stelle, false);
    Wert r = rechne(deu::Rechenart::QUOTIENT, std::move(dividend), std::move(divisor), bekannteArt(a.ziel), a.stelle);
    merkeErgebnis(deu::Rechenart::QUOTIENT, r);
    weiseAllenZu(loeseSubjektAuf(a.ziel, true), std::move(r));
}

/** @brief Übersetzt "sagt eine zufällige Zahl zwischen A und B" (REQ-SEM-03). @param a Anweisung. */
void Analyse::zufallszahl(const ast::Zufallszahl& a) {
    merkeZufall();
    const bool ganz = !a.von->istKommazahl && !a.bis->istKommazahl;
    const std::optional<Wertart> erwartet = ganz ? std::nullopt : std::optional<Wertart>(Wertart::KOMMAZAHL);
    const Wert von = werteZahlAus(*a.von, erwartet);
    const Wert bis = werteZahlAus(*a.bis, erwartet);
    Wert w = fehlerwert(a.stelle);
    const diagnose::Argumente grenzen{{"Untergrenze", a.von->original}, {"Obergrenze", a.bis->original}};
    if (von.konst && bis.konst && ganz) {
        const Konst eins = konstAus(std::int64_t{1});
        const Konstantenrechnung klein = rechneKonst(deu::Rechenart::SUMME, *von.konst, eins, deu::Zielart::NATUERLICH);
        const Konstantenrechnung gross = rechneKonst(deu::Rechenart::DIFFERENZ, *bis.konst, eins, deu::Zielart::NATUERLICH);
        const int ordnung = klein.wert && gross.wert ? vergleicheZahlen(*klein.wert, *gross.wert) : 1;
        if (ordnung > 0) {
            melde(FEHLER_ZUFALL_KEINE_GANZZAHL_IM_BEREICH, a.stelle, grenzen);
        } else if (ordnung == 0) {
            w = ausKonst(*klein.wert, a.stelle);
        } else {
            w = unbekannterWert(a.stelle);
            w.typ = einzelwert(Wertart::GANZZAHL);
            w.modell = knoten(MAusdruckArt::ZUFALL_GANZZAHL, w.typ, std::move(ausKonst(*klein.wert, a.stelle).modell),
                              std::move(ausKonst(*gross.wert, a.stelle).modell));
        }
    } else if (von.konst && bis.konst) {
        if (!istBreitGenug(a.von->text, a.bis->text)) {
            melde(FEHLER_ZUFALL_BEREICH_ZU_SCHMAL, a.stelle, grenzen);
        } else {
            w = unbekannterWert(a.stelle);
            w.typ = einzelwert(Wertart::KOMMAZAHL);
            w.modell = knoten(MAusdruckArt::ZUFALL_KOMMAZAHL, w.typ, std::move(ausKonst(konstAus(a.von->text), a.stelle).modell),
                              std::move(ausKonst(konstAus(a.bis->text), a.stelle).modell));
        }
    }
    std::vector<Ziel> ziele = loeseSubjektAuf(a.ziel, true);
    if (!ziele.empty()) {   // Der gespeicherte Wert wird gleich wieder gelesen.
        ziele.front() = mitFesterPosition(ziele.front());
    }
    const bool gueltig = w.typ.art != TypArt::FEHLER;
    weiseAllenZu(ziele, std::move(w));
    if (gueltig && !ziele.empty() && ziele.front().art != Ziel::Art::NUR_ERGEBNIS) {
        gibAus(lies(ziele.front()), DeuModus::NORMAL);
    }
}

/** @brief Übersetzt eine Ausgabe samt nachgestellter Bedingung (REQ-SYN-18, REQ-SEM-04). @param a Anweisung. */
void Analyse::ausgabe(const ast::Ausgabe& a) {
    setzeSubjekt(a.subjekt);
    const ast::Ausdruck* const altesDies = std::exchange(dies_, a.inhalt.get());
    const auto werte = [&]() -> Wert {
        const auto einzeln = [&](std::size_t nummer) {
            const std::size_t alt = std::exchange(subjektnummer_, nummer);
            Wert x = a.inhalt->art == ast::AusdrucksArt::NOMEN
                         ? werteNomenAus(ast::als<ast::NomenAusdruck>(*a.inhalt), nummer, true)
                         : werteAus(*a.inhalt);
            subjektnummer_ = alt;
            return x;
        };
        const bool jeSubjekt = a.inhalt->art == ast::AusdrucksArt::NOMEN ||
                               (a.inhalt->art == ast::AusdrucksArt::ELEMENT &&
                                ast::als<ast::ElementAusdruck>(*a.inhalt).behaelter.text.empty());
        if (!jeSubjekt || !istPlural(a.subjekt) || k_.subjekt.size() < 2) {
            return einzeln(0);
        }
        // Mehrere Werte stehen wie eine Liste in einer Zeile (REQ-LEX-09).
        Wert w = ausKonst(konstAus(std::string()), a.stelle);
        const std::size_t n = k_.subjekt.size();
        for (std::size_t i = 0; i < n; ++i) {
            Wert x = alsText(einzeln(i));
            if (x.typ.art == TypArt::FEHLER || w.typ.art == TypArt::FEHLER) {
                w = fehlerwert(a.stelle);
                continue;
            }
            const std::string trenner = i == 0 ? "" : i + 1 == n ? " und " : ", ";
            if (w.konst && x.konst) {
                w = ausKonst(konstAus(w.konst->text + trenner + x.konst->text), a.stelle);
                continue;
            }
            Wert neu = unbekannterWert(a.stelle);
            neu.typ = einzelwert(Wertart::TEXT);
            if (w.modell && x.modell) {
                neu.modell = knoten(MAusdruckArt::VERKETTUNG, neu.typ, std::move(w.modell),
                                    std::move(ausKonst(konstAus(trenner), a.stelle).modell), std::move(x.modell));
            }
            w = std::move(neu);
        }
        return w;
    };
    const DeuModus modus = modusVon(a.modus);
    if (!a.bedingung) {
        gibAus(werte(), modus);
        dies_ = altesDies;
        return;
    }
    const std::vector<Bezug> subjekt = k_.subjekt;
    Wert bedingung = pruefeBedingung(*a.bedingung);
    k_.subjekt = subjekt;
    MBlock dann;
    MBlock* const aussen = std::exchange(ausgabe_, &dann);
    k_.verzweigung += bedingung.wahr ? 0U : 1U;
    gibAus(werte(), modus);
    k_.verzweigung -= bedingung.wahr ? 0U : 1U;
    ausgabe_ = aussen;
    dies_ = altesDies;
    if (bedingung.wahr) {
        if (*bedingung.wahr) {
            uebernimm(dann);
        }
    } else if (bedingung.modell) {
        MAnweisung& wenn = emittiere(MAnweisungArt::WENN);
        wenn.wert = std::move(bedingung.modell);
        wenn.koerper = std::move(dann);
    }
}

/** @brief Übersetzt "X fragt nach einer Zahl: …" (REQ-SYN-18). @param a Anweisung. */
void Analyse::eingabe(const ast::Eingabe& a) {
    setzeSubjekt(a.ziel);
    if (a.aufforderung) {
        gibAus(werteTextAus(*a.aufforderung), DeuModus::NORMAL);
    }
    std::vector<Ziel> ziele = loeseSubjektAuf(a.ziel, true);
    for (std::size_t i = 0; i < ziele.size(); ++i) {
        Ziel& ziel = ziele[i];
        if (ziel.art == Ziel::Art::VARIABLE && vars_[ziel.variable].typ.art == TypArt::STRUKTUR) {
            const Typ& typ = vars_[ziel.variable].typ;
            if (!feldnummer(typ, a.nomen)) {   // Die Eingabe ist ein Einzelwert (REQ-SYN-11).
                melde(FEHLER_EINZELWERT_FUER_STRUKTUR, ziel.stelle, {{"Struktur", typ.struktur->name}});
                continue;
            }
            ziel = mitNomen(std::move(ziel), a.nomen, a.stelle);
        }
        if (ziel.art == Ziel::Art::FEHLER || ziel.art == Ziel::Art::NUR_ERGEBNIS) {
            continue;
        }
        if (i > 0) {   // Gelesen wird nur einmal, alle Subjekte erhalten den Wert (REQ-LEX-09).
            weiseZu(ziel, lies(ziele.front()), true);
            continue;
        }
        if (ziele.size() > 1) {
            ziel = mitFesterPosition(ziel);
        }
        VarInfo& v = vars_[ziel.variable];
        StrukturInfo* const struktur = ziel.art == Ziel::Art::FELD ? infoZu(v.typ.struktur) : nullptr;
        Artwahl& wahl = struktur != nullptr ? struktur->wahl[ziel.feld] : v.wahl;
        if (wahl.offen && !wahl.vorgabeFest && (struktur == nullptr || struktur->modul == modul_)) {
            wahl.vorgabeZahl = a.zahlenabfrage;   // Die erste Eingabe bestimmt den Typ, falls es keine Zuweisung tut.
            wahl.vorgabeFest = true;
        }
        if (ziel.art == Ziel::Art::VARIABLE) {
            if (!v.wahl.offen && v.typ.art != TypArt::EINZELWERT) {
                melde(FEHLER_TYP_NICHT_ERLAUBT, ziel.stelle, {{"Typ", typname(v.typ)}, {"Erwartet", "eine Zahl oder ein Text"}});
                continue;
            }
        }
        if (!pruefePosition(ziel)) {
            continue;
        }
        if (MAusdruckPtr modell = zielart(ziel) ? modellZiel(ziel) : nullptr) {
            MAnweisung& e = emittiere(MAnweisungArt::EINGEBEN);
            e.ziel = std::move(modell);
            e.zahlenabfrage = a.zahlenabfrage;
        }
        macheUnbekannt(ziel);
    }
}

/** @brief Übersetzt "A fragt B: …" und merkt die Frage (REQ-SEM-01). @param a Anweisung. */
void Analyse::frage(const ast::Frage& a) {
    setzeSubjekt(a.frager);
    gibAus(werteTextAus(*a.text), DeuModus::NORMAL);
    Dialogfrage f;
    f.knoten = &a;
    const std::vector<Bezug> subjekt = k_.subjekt;
    ++stumm_;   // Eine fehlende Variable ist erst ein Fehler, wenn mit ihr gerechnet wird.
    f.gefragter = loeseSubjektAuf(a.gefragter, false);
    k_.subjekt = subjekt;
    f.frager = loeseSubjektAuf(a.frager, false);
    --stumm_;
    k_.subjekt = subjekt;
    k_.fragen.push_back(std::move(f));
}

/** @brief Sucht die Frage, auf die jemand antwortet (REQ-SEM-01). @param gefragter Antwortende. @return Letzte Frage an eine dieser Variablen, sonst die letzte Frage; nullptr, wenn es keine gibt. */
const Dialogfrage* Analyse::frageAn(const ast::Subjekt& gefragter) {
    const std::vector<Bezug> subjekt = k_.subjekt;
    ++stumm_;
    const std::vector<Ziel> gesucht = loeseSubjektAuf(gefragter, false);
    --stumm_;
    k_.subjekt = subjekt;
    const auto gleich = [](const Ziel& x, const Ziel& y) {
        const bool variablen = x.art == Ziel::Art::VARIABLE && y.art == Ziel::Art::VARIABLE;
        return variablen ? x.variable == y.variable : !x.name.empty() && x.name == y.name;
    };
    for (auto f = k_.fragen.rbegin(); f != k_.fragen.rend(); ++f) {
        if (std::find_first_of(f->gefragter.begin(), f->gefragter.end(), gesucht.begin(), gesucht.end(), gleich) != f->gefragter.end()) {
            return &*f;
        }
    }
    return k_.fragen.empty() ? nullptr : &k_.fragen.back();
}

/** @brief Übersetzt "B antwortet: …", auch mit "B rechnet es aus" (REQ-SEM-01). @param a Anweisung. */
void Analyse::antwort(const ast::Antwort& a) {
    if (a.rechnetAus) {
        const Dialogfrage* f = frageAn(a.rechner);
        const std::optional<ast::Rechenart> op = f != nullptr ? erfragteOperation(*f->knoten->text) : std::nullopt;
        if (f == nullptr) {
            const std::string name = a.rechner.namen.empty() ? "Er" : a.rechner.namen.front().text;
            melde(FEHLER_OHNE_FRAGE, a.stelle, {{"Name", name}});
        } else if (!op) {
            melde(FEHLER_FRAGE_OHNE_RECHNUNG, f->knoten->text->stelle);
        } else {
            const auto liesEins = [&](const std::vector<Ziel>& bekannt, const ast::Subjekt& s) {
                // Was bei der Frage noch fehlte, kann inzwischen definiert sein; sonst folgt hier die Meldung.
                const bool fehlt = bekannt.empty() || bekannt.front().art == Ziel::Art::FEHLER;
                const std::vector<Ziel> z = fehlt ? loeseSubjektAuf(s, false) : bekannt;
                return z.empty() ? fehlerwert(s.stelle) : lies(z.front());
            };
            const std::vector<Bezug> subjekt = k_.subjekt;
            Wert links = liesEins(f->frager, f->knoten->frager);
            Wert rechts = liesEins(f->gefragter, f->knoten->gefragter);
            k_.subjekt = subjekt;
            const std::optional<Wertart> art = a.merktErgebnis ? bekannteArt(a.rechner) : std::nullopt;
            Wert r = rechne(rechenart(*op), std::move(links), std::move(rechts), art, a.stelle);
            merkeErgebnis(rechenart(*op), r);
            if (a.merktErgebnis) {
                weiseAllenZu(loeseSubjektAuf(a.rechner, true), std::move(r));
            } else if (r.modell && !istEinfach(*r.modell)) {   // Die Division wird trotzdem geprüft.
                emittiere(MAnweisungArt::AUSWERTEN).wert = std::move(r.modell);
            }
        }
    }
    setzeSubjekt(a.antwortender);
    gibAus(werteTextAus(*a.text), DeuModus::NORMAL);
}

/** @brief Übersetzt "A befördert B um … und verliert dabei …" (REQ-SYN-16). @param a Anweisung. */
void Analyse::befoerderung(const ast::Befoerderung& a) {
    setzeSubjekt(a.akteur);
    const std::vector<Bezug> akteur = k_.subjekt;
    const Wert betrag = mitEinheit(*a.betrag, a.einheit, bekannteArt(a.ziel));
    for (const Ziel& ziel : loeseSubjektAuf(a.ziel, false)) {
        aendere(ziel, true, kopiere(betrag), a.stelle);
    }
    k_.subjekt = akteur;
    if (!a.verlust) {
        return;
    }
    const Wert verlust = mitEinheit(*a.verlust, a.verlustEinheit, bekannteArt(a.akteur));
    const auto vermindere = [&] {
        for (const Ziel& z : loeseSubjektAuf(a.akteur, false)) {
            aendere(mitNomen(z, a.verlustNomen, a.verlust->stelle), false, kopiere(verlust), a.verlust->stelle);
        }
    };
    if (a.immer || k_.schleifen.empty()) {
        vermindere();
        return;
    }
    // Ohne "immer" zählt nur der erste Durchlauf der innersten Schleife.
    Schleifenkontext& schleife = *k_.schleifen.back();
    schleife.ersterDurchlauf = hilfsvariable(schleife.knoten, "#Durchlauf", einzelwert(Wertart::GANZZAHL));
    const Zustand vorher = k_.zustand;
    MBlock dann;
    MBlock* const aussen = std::exchange(ausgabe_, &dann);
    vermindere();
    ausgabe_ = aussen;
    k_.zustand = vereinige(vorher, k_.zustand);
    MAnweisung& wenn = emittiere(MAnweisungArt::WENN);
    wenn.wert = std::move(merkerwert(*schleife.ersterDurchlauf, 0).modell);
    wenn.koerper = std::move(dann);
}

/** @brief Übersetzt "X wird um 5 erhöht" und "X verliert den Wert 2" (REQ-SYN-16). @param a Anweisung. */
void Analyse::aenderung(const ast::Aenderung& a) {
    const Wert betrag = mitEinheit(*a.betrag, a.einheit, bekannteArt(a.ziel));
    for (const Ziel& z : loeseSubjektAuf(a.ziel, false)) {
        aendere(mitNomen(z, a.nomen, a.stelle), a.erhoehen, kopiere(betrag), a.stelle);
    }
}

/** @brief Prüft einen Dateinamen auf Verwechslung mit einem qualifizierten Namen (REQ-MOD-05). @param datei Dateiname. @return true, wenn er eindeutig ist. */
bool Analyse::pruefeDateiname(const ast::Name& datei) {
    std::string_view pfad = datei.text;
    while (pfad.starts_with("./")) {
        pfad.remove_prefix(2);
    }
    for (const module::Einbindung& e : graph_.module[modul_].einbindungen) {
        if (pfad.size() <= e.name.size() + 1 || !pfad.starts_with(e.name) || pfad[e.name.size()] != '.') {
            continue;
        }
        const std::string_view name = pfad.substr(e.name.size() + 1);
        const ModulInfo& m = module_[e.ziel];
        const diagnose::Argumente argumente{{"Dateiname", datei.text},       {"Bibliothekname", e.name},
                                            {"Funktionsname", std::string(name)}, {"Strukturname", std::string(name)},
                                            {"Variablenname", std::string(name)}};
        const auto f = m.funktionen.find(name);
        const auto s = m.strukturen.find(name);
        const auto v = m.globale.find(name);
        if (f != m.funktionen.end() && f->second.front()->exportiert) {
            melde(FEHLER_DATEINAME_GLEICH_FUNKTION, datei.stelle, argumente);
            return false;
        }
        if (s != m.strukturen.end() && s->second->exportiert) {
            melde(FEHLER_DATEINAME_GLEICH_STRUKTUR, datei.stelle, argumente);
            return false;
        }
        if (v != m.globale.end() && m.exporte.contains(v->second)) {
            melde(FEHLER_NAMENSKONFLIKT_DATEINAME_VARIABLE, datei.stelle, argumente);
            return false;
        }
    }
    return true;
}

/** @brief Übersetzt das Schreiben in eine Datei (REQ-SYN-06). @param a Anweisung. */
void Analyse::dateiSchreiben(const ast::DateiSchreiben& a) {
    Wert inhalt = alsText(werteAus(*a.inhalt));
    if (pruefeDateiname(a.datei) && inhalt.modell) {
        MAnweisung& s = emittiere(MAnweisungArt::DATEI_SCHREIBEN);
        s.wert = std::move(inhalt.modell);
        s.anzeige = std::move(ausKonst(konstAus(a.datei.text), a.datei.stelle).modell);
        s.anhaengen = a.anhaengen;
    }
}

/** @brief Übersetzt das Lesen einer Datei (REQ-SYN-06). @param a Anweisung. */
void Analyse::dateiLesen(const ast::DateiLesen& a) {
    Wert w = unbekannterWert(a.stelle);
    w.typ = einzelwert(Wertart::TEXT);
    w.modell = knoten(MAusdruckArt::DATEIINHALT, w.typ, std::move(ausKonst(konstAus(a.datei.text), a.datei.stelle).modell));
    if (!pruefeDateiname(a.datei)) {
        w = fehlerwert(a.stelle);
    }
    weiseAllenZu(loeseSubjektAuf(a.ziel, true), std::move(w));
}

} // namespace deutsch::semantik

/**
 * @file Ausdruecke.cpp
 * @brief Werte, Umwandlungen, Rechnungen und Bedingungen.
 *
 * Steht ein Wert beim Kompilieren fest, entsteht eine Konstante, und alle
 * Warnungen erscheinen sofort. Sonst entsteht ein Modellknoten, dessen Maske
 * "warnen" nur die Warnungen enthält, die erst zur Laufzeit feststehen.
 */
#include <algorithm>

#include "Analyse.hpp"
#include "DialogAnalyse.hpp"
#include "deutsch/lexer/Wortschatz.hpp"

namespace deutsch::semantik {
namespace {

/** @brief Zählt die Zeichen eines Texts. @param text UTF-8-Text. @return Anzahl der Codepoints. */
std::int64_t zeichenzahl(const std::string& text) {
    return std::count_if(text.begin(), text.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xC0U) != 0x80U; });
}

/** @brief Wertet einen Vergleich aus. @param art Vergleich. @param ordnung Negativ, 0 oder positiv. @return Ergebnis. */
bool trifftZu(ast::Vergleichsart art, int ordnung) {
    switch (art) {
    case ast::Vergleichsart::GROESSER: return ordnung > 0;
    case ast::Vergleichsart::KLEINER: return ordnung < 0;
    case ast::Vergleichsart::GROESSER_GLEICH: return ordnung >= 0;
    case ast::Vergleichsart::KLEINER_GLEICH: return ordnung <= 0;
    case ast::Vergleichsart::GLEICH: return ordnung == 0;
    case ast::Vergleichsart::UNGLEICH: break;
    }
    return ordnung != 0;
}

/** @brief Übersetzt die Vergleichsart. @param art Art im AST. @return Art im Modell. */
Vergleich vergleichsart(ast::Vergleichsart art) {
    switch (art) {
    case ast::Vergleichsart::GROESSER: return Vergleich::GROESSER;
    case ast::Vergleichsart::KLEINER: return Vergleich::KLEINER;
    case ast::Vergleichsart::GROESSER_GLEICH: return Vergleich::GROESSER_GLEICH;
    case ast::Vergleichsart::KLEINER_GLEICH: return Vergleich::KLEINER_GLEICH;
    case ast::Vergleichsart::GLEICH: return Vergleich::GLEICH;
    case ast::Vergleichsart::UNGLEICH: break;
    }
    return Vergleich::UNGLEICH;
}

/** @brief Liefert den Typ einer Bedingung. @return WAHRHEIT. */
Typ wahrheitstyp() {
    Typ t;
    t.art = TypArt::WAHRHEIT;
    return t;
}

/** @brief Prüft auf einen Einzelwert der Art str. @param w Wert. @return true bei einem Text. */
bool text(const Wert& w) {
    return istText(w.typ);
}

} // namespace

/** @brief Erzeugt einen Modellknoten. @param art Art. @param typ Typ. @param a Erster Operand. @param b Zweiter. @param c Dritter; nullptr entfällt. @return Knoten. */
MAusdruckPtr Analyse::knoten(MAusdruckArt art, Typ typ, MAusdruckPtr a, MAusdruckPtr b, MAusdruckPtr c) {
    auto k = std::make_unique<MAusdruck>();
    k->art = art;
    k->typ = typ;
    for (MAusdruckPtr* kind : {&a, &b, &c}) {
        if (*kind) {
            k->kinder.push_back(std::move(*kind));
        }
    }
    return k;
}

/** @brief Kopiert einen Modellausdruck. @param ausdruck Ausdruck. @return Kopie. */
MAusdruckPtr Analyse::klone(const MAusdruck& ausdruck) {
    auto k = std::make_unique<MAusdruck>();
    k->art = ausdruck.art;
    k->typ = ausdruck.typ;
    k->ganz = ausdruck.ganz;
    k->komma = ausdruck.komma;
    k->text = ausdruck.text;
    k->variable = ausdruck.variable;
    k->funktion = ausdruck.funktion;
    k->index = ausdruck.index;
    k->op = ausdruck.op;
    k->vergleich = ausdruck.vergleich;
    k->warnen = ausdruck.warnen;
    for (const MAusdruckPtr& kind : ausdruck.kinder) {
        k->kinder.push_back(klone(*kind));
    }
    return k;
}

/** @brief Kopiert einen Wert samt Modellausdruck. @param wert Wert. @return Kopie. */
Wert Analyse::kopiere(const Wert& wert) const {
    Wert k;
    k.typ = wert.typ;
    k.elementOffen = wert.elementOffen;
    k.konst = wert.konst;
    k.inhalt = wert.inhalt;
    k.wahr = wert.wahr;
    k.stelle = wert.stelle;
    k.variable = wert.variable;
    k.modell = wert.modell ? klone(*wert.modell) : nullptr;
    return k;
}

/** @brief Erzeugt den Knoten einer Variable. @param variable Variable. @return Knoten. */
MAusdruckPtr Analyse::modellVariable(VarId variable) const {
    MAusdruckPtr k = knoten(MAusdruckArt::VARIABLE, vars_[variable].typ);
    k->variable = variable;
    return k;
}

/** @brief Erzeugt einen Wert aus einer Konstante. @param wert Konstante. @param stelle Stelle. @return Wert. */
Wert Analyse::ausKonst(Konst wert, Quellposition stelle) {
    Wert w;
    w.typ = einzelwert(wert.art);
    w.stelle = stelle;
    w.modell = knoten(MAusdruckArt::KONSTANTE, w.typ);
    w.modell->ganz = wert.ganz;
    w.modell->komma = wert.komma;
    w.modell->text = wert.text;
    w.konst = std::move(wert);
    return w;
}

/** @brief Erzeugt den Wert nach einem gemeldeten Fehler. @param stelle Stelle. @return Wert vom Typ FEHLER. */
Wert Analyse::fehlerwert(Quellposition stelle) {
    Wert w;
    w.typ.art = TypArt::FEHLER;
    w.stelle = stelle;
    return w;
}

/** @brief Erzeugt einen Wert, dessen Typ noch nicht feststeht. @param stelle Stelle. @return Wert vom Typ UNBEKANNT. */
Wert Analyse::unbekannterWert(Quellposition stelle) {
    Wert w;
    w.stelle = stelle;
    return w;
}

/** @brief Erzeugt eine feststehende Bedingung. @param wert Ergebnis. @param stelle Stelle. @return Wert vom Typ WAHRHEIT. */
Wert Analyse::wahrheit(bool wert, Quellposition stelle) {
    Wert w;
    w.typ = wahrheitstyp();
    w.stelle = stelle;
    w.wahr = wert;
    w.modell = knoten(MAusdruckArt::WAHR, w.typ);
    if (!wert) {
        w.modell = knoten(MAusdruckArt::NICHT, w.typ, std::move(w.modell));
    }
    return w;
}

/** @brief Stellt einen Wert in einer Warnung dar. @param wert Einzelwert. @return Wert, sonst der Standardwert seiner Art (REQ-SYN-01); ein leerer Text als "". */
std::string Analyse::anzeige(const Wert& wert) const {
    const std::string t = semantik::alsText(wert.konst ? *wert.konst : standardwert(wert.typ.element));
    return t.empty() ? "\"\"" : t;
}

/** @brief Prüft auf einen Einzelwert. @param wert Wert; wird sonst zum Fehlerwert. @param erwartet Beschreibung für die Meldung. @return true bei einem Einzelwert mit bekanntem Typ. */
bool Analyse::istEinzelwert(Wert& wert, const char* erwartet) {
    if (wert.typ.art == TypArt::EINZELWERT) {
        return true;
    }
    if (wert.typ.art != TypArt::UNBEKANNT && wert.typ.art != TypArt::FEHLER) {
        melde(FEHLER_TYP_NICHT_ERLAUBT, wert.stelle, {{"Typ", typname(wert.typ)}, {"Erwartet", erwartet}});
        wert = fehlerwert(wert.stelle);
    }
    return false;
}

/** @brief Wertet einen Ausdruck aus. @param ausdruck Ausdruck. @param erwartet Art des Speicherziels, falls bekannt. @return Wert. */
Wert Analyse::werteAus(const ast::Ausdruck& ausdruck, std::optional<Wertart> erwartet) {
    switch (ausdruck.art) {
    case ast::AusdrucksArt::ZAHL: return werteZahlAus(ast::als<ast::ZahlAusdruck>(ausdruck), erwartet);
    case ast::AusdrucksArt::TEXT: return werteTextAus(ast::als<ast::TextAusdruck>(ausdruck));
    case ast::AusdrucksArt::NAME: return werteNameAus(ast::als<ast::NameAusdruck>(ausdruck));
    case ast::AusdrucksArt::FELD: return werteFeldAus(ast::als<ast::FeldAusdruck>(ausdruck));
    case ast::AusdrucksArt::NOMEN: return werteNomenAus(ast::als<ast::NomenAusdruck>(ausdruck), subjektnummer_, false);
    case ast::AusdrucksArt::ERGEBNIS: return werteErgebnisAus(ast::als<ast::ErgebnisAusdruck>(ausdruck), false);
    case ast::AusdrucksArt::PRONOMEN: {
        const std::optional<Ziel> z = bezugsziel(subjektnummer_, ast::als<ast::PronomenAusdruck>(ausdruck).wort, ausdruck.stelle);
        if (!z) {
            return fehlerwert(ausdruck.stelle);
        }
        Ziel hier = *z;
        hier.stelle = ausdruck.stelle;
        return lies(hier);
    }
    case ast::AusdrucksArt::DIES: {
        if (dies_ == nullptr || dies_->art == ast::AusdrucksArt::DIES) {
            melde(FEHLER_KEIN_SUBJEKT, ausdruck.stelle, {{"Wort", "dies"}});
            return fehlerwert(ausdruck.stelle);
        }
        Wert w = werteAus(*dies_);
        w.stelle = ausdruck.stelle;
        return w;
    }
    case ast::AusdrucksArt::ELEMENT: {
        const Ziel z = zielElement(ausdruck);
        return z.art == Ziel::Art::FEHLER ? (endgueltig_ ? fehlerwert(ausdruck.stelle) : unbekannterWert(ausdruck.stelle))
                                          : lies(z);
    }
    case ast::AusdrucksArt::RECHNUNG: {
        const auto& r = ast::als<ast::RechnungAusdruck>(ausdruck);
        Wert links = werteAus(*r.links);
        Wert rechts = werteAus(*r.rechts);
        return rechne(rechenart(r.op), std::move(links), std::move(rechts), erwartet, ausdruck.stelle);
    }
    case ast::AusdrucksArt::NEGATION: {
        Wert w = werteAus(*ast::als<ast::NegationAusdruck>(ausdruck).operand);
        if (!istEinzelwert(w, "eine Zahl oder ein Text")) {
            return w;
        }
        w = alsZahl(std::move(w));
        if (w.typ.art != TypArt::EINZELWERT) {
            return w;
        }
        if (w.konst) {   // 0 - x liefert bei -2^128 auch den richtigen Fehler.
            return rechne(deu::Rechenart::DIFFERENZ, ausKonst(standardwert(w.typ.element), ausdruck.stelle), std::move(w),
                          std::nullopt, ausdruck.stelle);
        }
        Wert e = unbekannterWert(ausdruck.stelle);
        e.typ = w.typ;
        e.modell = knoten(MAusdruckArt::NEGATION, w.typ, std::move(w.modell));
        return e;
    }
    case ast::AusdrucksArt::FEHLER: break;
    }
    return fehlerwert(ausdruck.stelle);
}

/** @brief Wertet ein Zahl-Literal aus (REQ-SYN-01). @param ausdruck Literal. @param erwartet Bei KOMMAZAHL gilt deren Wertebereich auch für Ganzzahlen. @return Konstante. */
Wert Analyse::werteZahlAus(const ast::ZahlAusdruck& ausdruck, std::optional<Wertart> erwartet) {
    const Konst literal = konstAus(ausdruck.text);
    Konstantenumwandlung u = zahlAusText(literal);
    if (u.fehler != deu::Rechenfehler::KEINER && !ausdruck.istKommazahl && erwartet == Wertart::KOMMAZAHL) {
        u = wandleKonst(literal, Wertart::KOMMAZAHL);
    }
    if (u.fehler != deu::Rechenfehler::KEINER) {
        const bool komma = ausdruck.istKommazahl || erwartet == Wertart::KOMMAZAHL;
        melde(komma ? std::string_view(FEHLER_GLEITKOMMAZAHL_AUSSERHALB_WERTEBEREICH)
                    : std::string_view(FEHLER_GANZZAHL_AUSSERHALB_WERTEBEREICH),
              ausdruck.stelle, {{"Literal", ausdruck.original}});
        return fehlerwert(ausdruck.stelle);
    }
    return ausKonst(u.wert, ausdruck.stelle);
}

/** @brief Wertet ein String-Literal mit Platzhaltern aus (REQ-SEM-01). @param ausdruck Literal. @return Text. */
Wert Analyse::werteTextAus(const ast::TextAusdruck& ausdruck) {
    std::vector<MAusdruckPtr> teile;
    std::string fest;
    bool bekannt = true;
    bool fehler = false;
    const auto schliesseAb = [&] {
        if (!fest.empty()) {
            teile.push_back(std::move(ausKonst(konstAus(fest), ausdruck.stelle).modell));
            fest.clear();
        }
    };
    for (const ast::Textteil& teil : ausdruck.teile) {
        if (!teil.ausdruck) {
            fest += teil.text;
            continue;
        }
        Wert w = alsText(werteAus(*teil.ausdruck));
        fehler = fehler || w.typ.art == TypArt::FEHLER;
        if (w.konst && fest.size() + w.konst->text.size() <= MAX_TEXTLAENGE) {
            fest += w.konst->text;
            continue;
        }
        bekannt = false;
        if (w.modell) {
            schliesseAb();
            teile.push_back(std::move(w.modell));
        }
    }
    if (fehler) {
        return fehlerwert(ausdruck.stelle);
    }
    if (bekannt) {
        return ausKonst(konstAus(fest), ausdruck.stelle);
    }
    schliesseAb();
    Wert w = unbekannterWert(ausdruck.stelle);
    w.typ = einzelwert(Wertart::TEXT);
    w.modell = knoten(MAusdruckArt::VERKETTUNG, w.typ);
    w.modell->kinder = std::move(teile);
    return w;
}

/** @brief Wertet einen Namen aus. @param ausdruck Name; im Funktionskörper steht der Funktionsname für das letzte Ergebnis. @return Wert. */
Wert Analyse::werteNameAus(const ast::NameAusdruck& ausdruck) {
    if (istFunktionsname(ausdruck.name)) {
        return liesErgebnis(0, ausdruck.stelle, false);
    }
    const std::optional<VarId> v = verlangeVariable(ausdruck.name);
    if (!v) {
        // In der Ermittlung kann die Variable noch aus einem später verarbeiteten Modul kommen.
        return endgueltig_ ? fehlerwert(ausdruck.stelle) : unbekannterWert(ausdruck.stelle);
    }
    return liesVariable(*v, ausdruck.stelle);
}

/** @brief Wertet "Pauls Alter" bzw. "Alter von Paul" aus (REQ-SYN-11). @param ausdruck Feldzugriff. @return Feld oder, bei einem Wertnomen, der Wert der Variable. */
Wert Analyse::werteFeldAus(const ast::FeldAusdruck& ausdruck) {
    const Ziel z = zielElement(ausdruck);
    if (z.art == Ziel::Art::FEHLER) {
        return endgueltig_ ? fehlerwert(ausdruck.stelle) : unbekannterWert(ausdruck.stelle);
    }
    Wert w = lies(z);
    return z.art == Ziel::Art::FELD ? std::move(w) : wendeWertnomenAn(std::move(w), ausdruck.feld.text, ausdruck.stelle, false);
}

/**
 * @brief Wertet ein Nomen des Subjekts aus ("ihren Wert", "sein Alter", "ihr Tank"; REQ-LEX-02, REQ-SYN-10).
 * @param ausdruck Nomen. @param nummer Nummer des Subjekts bei Plural. @param fuerAusgabe Der Wert wird nur ausgegeben.
 * @return Feld, umgewandelter Wert der Variable oder Wert der gleichnamigen Variable.
 */
Wert Analyse::werteNomenAus(const ast::NomenAusdruck& ausdruck, std::size_t nummer, bool fuerAusgabe) {
    std::optional<Ziel> z = bezugsziel(nummer, ausdruck.nomen, ausdruck.stelle);
    if (!z) {
        return endgueltig_ ? fehlerwert(ausdruck.stelle) : unbekannterWert(ausdruck.stelle);
    }
    z->stelle = ausdruck.stelle;
    const bool variable = z->art == Ziel::Art::VARIABLE;
    const bool struktur = variable && vars_[z->variable].typ.art == TypArt::STRUKTUR;
    const bool feld = struktur && feldnummer(vars_[z->variable].typ, ausdruck.nomen).has_value();
    if (!feld && !lexer::wertnomenKategorie(ausdruck.nomen)) {
        const bool liste = ausdruck.nomen == "Liste" && variable && vars_[z->variable].typ.art == TypArt::LISTE;
        if (!liste) {
            if (const std::optional<VarId> v = sucheVariable(ausdruck.nomen)) {
                erwaehne(*v);
                return liesVariable(*v, ausdruck.stelle);
            }
        }
    }
    const Ziel ziel = mitNomen(*z, ausdruck.nomen, ausdruck.stelle);
    if (ziel.art == Ziel::Art::FEHLER) {
        return fehlerwert(ausdruck.stelle);
    }
    Wert w = lies(ziel);
    return feld ? std::move(w) : wendeWertnomenAn(std::move(w), ausdruck.nomen, ausdruck.stelle, fuerAusgabe);
}

/**
 * @brief Wandelt einen Wert für ein unpassendes Wertnomen um (REQ-SYN-10); nur dessen Warnung erscheint.
 * @param wert Wert; Listen bleiben unverändert. @param nomen Wertnomen. @param stelle Stelle.
 * @param fuerAusgabe Ein unbekannter Text behält in der Ausgabe die Schreibweise seiner Zahl (382 statt 382,0).
 * @return Passender Wert.
 */
Wert Analyse::wendeWertnomenAn(Wert wert, const std::string& nomen, Quellposition stelle, bool fuerAusgabe) {
    const std::optional<lexer::WertnomenKategorie> kategorie = lexer::wertnomenKategorie(nomen);
    if (!kategorie || wert.typ.art != TypArt::EINZELWERT) {
        return wert;
    }
    if (*kategorie == lexer::WertnomenKategorie::NUR_TEXT && istZahl(wert.typ)) {
        melde(WARNUNG_ZAHL_FUER_WERTNOMEN_IN_TEXT, stelle,
              {{"Wert", anzeige(wert)}, {"Wertnomen", lexer::grundform(nomen)}});
        return alsText(std::move(wert));
    }
    if (*kategorie == lexer::WertnomenKategorie::NUR_ZAHLEN && text(wert)) {
        melde(WARNUNG_TEXT_FUER_WERTNOMEN_IN_ZAHL, stelle,
              {{"Wert", anzeige(wert)}, {"Wertnomen", lexer::grundform(nomen)}});
        if (!wert.konst && fuerAusgabe) {
            return zahlAlsTextart(std::move(wert));
        }
        return alsZahl(std::move(wert), true);
    }
    return wert;
}

/** @brief Wertet "das Ergebnis", "die Summe" … aus (REQ-SYN-14). @param ausdruck Ausdruck. @param rueckgabe Steht in "gibt … zurück". @return Wert der letzten passenden Rechnung. */
Wert Analyse::werteErgebnisAus(const ast::ErgebnisAusdruck& ausdruck, bool rueckgabe) {
    return liesErgebnis(ausdruck.op ? ergebnisplatz(rechenart(*ausdruck.op)) : 0, ausdruck.stelle, rueckgabe);
}

/**
 * @brief Liest den Wert der letzten Rechnung.
 *
 * Auf oberster Ebene zählen die Rechnungen der obersten Ebene (Annahme). Steht
 * nicht fest, ob gerechnet wurde, prüft das Programm es zur Laufzeit; die
 * Spezifikation nennt dafür nur den Text der Rückgabe, er gilt hier für jeden
 * Zugriff (Annahme).
 * @param platz 0 für jede Rechnung, sonst Ergebnisplatz. @param stelle Stelle. @param rueckgabe Steht in einer Rückgabe.
 * @return Wert.
 */
Wert Analyse::liesErgebnis(std::size_t platz, Quellposition stelle, bool rueckgabe) {
    const Ergebniszustand e = k_.zustand.ergebnisse[platz];
    if (e.gerechnet == Sicher::NIE) {
        melde(rueckgabe ? std::string_view(FEHLER_RUECKGABE_OHNE_ERGEBNIS) : std::string_view(FEHLER_ERGEBNIS_OHNE_RECHNUNG), stelle);
        return fehlerwert(stelle);
    }
    const auto anzahl = std::count(e.arten.begin(), e.arten.end(), true);
    if (anzahl == 0) {
        return unbekannterWert(stelle);
    }
    Ergebnisbedarf& b = bedarf()[platz];
    const std::string name = "#Ergebnis" + std::to_string(platz);
    if (e.gerechnet == Sicher::VIELLEICHT) {
        geaendert_ = geaendert_ || !b.merker;
        b.merker = true;
        const VarId merker = hilfsvariable(kontextknoten(), name + "?", einzelwert(Wertart::GANZZAHL));
        k_.merker.insert(merker);
        MAnweisung& wenn = emittiere(MAnweisungArt::WENN);
        wenn.wert = std::move(merkerwert(merker, 0).modell);
        auto fehler = std::make_unique<MAnweisung>();
        fehler->art = MAnweisungArt::LAUFZEITFEHLER;
        fehler->fehler = DeuFehler::RUECKGABE_OHNE_ERGEBNIS;
        wenn.koerper.push_back(std::move(fehler));
    } else if (e.wert && konstanten_) {
        return ausKonst(*e.wert, stelle);
    }
    Wertart art = Wertart::GANZZAHL;
    std::string zusatz;
    if (anzahl == 1) {
        const auto i = static_cast<std::size_t>(std::find(e.arten.begin(), e.arten.end(), true) - e.arten.begin());
        art = static_cast<Wertart>(i);
        geaendert_ = geaendert_ || !b.art[i];
        b.art[i] = true;
        zusatz = std::to_string(i);
    } else {
        std::optional<Wertart> misch = b.misch;
        for (std::size_t i = 0; i < e.arten.size(); ++i) {
            if (e.arten[i]) {
                misch = misch ? gemeinsameArt(*misch, static_cast<Wertart>(i)) : static_cast<Wertart>(i);
            }
        }
        geaendert_ = geaendert_ || b.misch != misch;
        b.misch = misch;
        art = misch.value_or(Wertart::TEXT);
        zusatz = "m";
    }
    const VarId v = hilfsvariable(kontextknoten(), name + zusatz, einzelwert(art));
    Wert w = unbekannterWert(stelle);
    w.typ = einzelwert(art);
    w.modell = modellVariable(v);
    return w;
}

/** @brief Liest eine Variable. @param variable Variable. @param stelle Stelle. @param warnen false: keine Warnung, wenn sie noch keinen Wert hat. @return Wert. */
Wert Analyse::liesVariable(VarId variable, Quellposition stelle, bool warnen) {
    Wert w = unbekannterWert(stelle);
    const VarInfo& v = vars_[variable];
    VarZustand& z = zustandVon(variable);
    z.ungelesen = false;
    w.typ = v.typ;
    w.variable = variable;
    if (v.typ.art == TypArt::UNBEKANNT || v.typ.art == TypArt::FEHLER) {
        return w;
    }
    w.elementOffen = v.wahl.offen;
    if (v.typ.art != TypArt::EINZELWERT) {
        w.inhalt = inhaltVon(variable);
        w.modell = modellVariable(variable);
        return w;
    }
    if (warnen && z.belegt == Sicher::NIE && (!z.ersterDurchgang || z.tiefe == k_.verzweigung)) {
        melde(WARNUNG_VARIABLE_HAT_NOCH_KEINEN_WERT, stelle, {{"Name", v.name}});
    }
    if (z.wert && konstanten_) {
        Wert k = ausKonst(*z.wert, stelle);
        k.variable = variable;
        return k;
    }
    w.modell = modellVariable(variable);
    return w;
}

/** @brief Liest ein Ziel. @param ziel Ziel. @return Wert; FEHLER bei einer Position außerhalb der Grenzen. */
Wert Analyse::lies(const Ziel& ziel) {
    if (ziel.art == Ziel::Art::NUR_ERGEBNIS) {
        return liesErgebnis(0, ziel.stelle, false);
    }
    if (ziel.art == Ziel::Art::FEHLER) {
        return endgueltig_ ? fehlerwert(ziel.stelle) : unbekannterWert(ziel.stelle);
    }
    if (ziel.art == Ziel::Art::VARIABLE) {
        return liesVariable(ziel.variable, ziel.stelle);
    }
    zustandVon(ziel.variable).ungelesen = false;
    bool offen = false;
    Wert w = unbekannterWert(ziel.stelle);
    const Typ typ = zieltyp(ziel, offen);
    if (!pruefePosition(ziel)) {
        return fehlerwert(ziel.stelle);
    }
    if (offen) {
        return w;
    }
    const InhaltPtr inhalt = inhaltVon(ziel.variable);
    const std::optional<std::size_t> platz = festePosition(ziel);
    if (inhalt && platz && *platz < inhalt->size() && (*inhalt)[*platz]) {
        return ausKonst(*(*inhalt)[*platz], ziel.stelle);
    }
    w.typ = typ;
    w.modell = modellZiel(ziel);
    return w;
}

/** @brief Warnt vor der Umwandlung eines Texts in eine Zahl (REQ-SYN-02). @param umwandlung Anlass. @param stelle Stelle. */
void Analyse::warneText(deu::Textumwandlung umwandlung, Quellposition stelle) {
    if (umwandlung != deu::Textumwandlung::KEINE) {
        melde(umwandlung == deu::Textumwandlung::BYTE_SUMME ? std::string_view(WARNUNG_STRING_IN_ZAHL_BYTE_SUMME)
                                                            : std::string_view(WARNUNG_STRING_IN_ZAHL),
              stelle);
    }
}

/**
 * @brief Wandelt einen Einzelwert in eine andere Art um (REQ-SYN-02).
 * @param wert Wert. @param ziel Zielart. @param zielname Beschreibung des Speicherziels für die Rundungswarnung.
 * @param still true: keine Warnung, weil eine andere schon erschienen ist.
 * @return Wert der Zielart; UNBEKANNT und FEHLER bleiben.
 */
Wert Analyse::wandle(Wert wert, Wertart ziel, const std::string& zielname, bool still) {
    if (!istEinzelwert(wert, "eine Zahl oder ein Text") || wert.typ.element == ziel) {
        return wert;
    }
    const Quellposition stelle = wert.stelle;
    if (wert.konst) {
        const Konstantenumwandlung u = wandleKonst(*wert.konst, ziel);
        if (!still) {
            warneText(u.text, stelle);
        }
        if (u.fehler != deu::Rechenfehler::KEINER) {
            const bool ganz = u.fehler == deu::Rechenfehler::GANZZAHL_AUSSERHALB;
            melde(ganz ? std::string_view(FEHLER_GANZZAHL_AUSSERHALB_WERTEBEREICH)
                       : std::string_view(FEHLER_GLEITKOMMAZAHL_AUSSERHALB_WERTEBEREICH),
                  stelle, {{"Literal", semantik::alsText(*wert.konst)}});
            return fehlerwert(stelle);
        }
        if (u.gerundet && !still) {
            melde(WARNUNG_GLEITKOMMAZAHL_IN_GANZZAHLVARIABLE, stelle,
                  {{"Gleitkommazahl", u.vorher},
                   {"Variablenname", zielname},
                   {"Ganzzahlwert nach der Rundung", semantik::alsText(u.wert)}});
        }
        return ausKonst(u.wert, stelle);
    }
    Wert w = unbekannterWert(stelle);
    w.typ = einzelwert(ziel);
    w.modell = knoten(MAusdruckArt::UMWANDLUNG, w.typ, std::move(wert.modell));
    if (!still && ziel != Wertart::TEXT) {
        w.modell->warnen = (text(wert) ? DEU_WARNE_LINKS : 0) |
                           (ziel == Wertart::GANZZAHL ? DEU_WARNE_RUNDUNG : 0);
    }
    return w;
}

/** @brief Wandelt einen Text in die Zahl seiner natürlichen Art um. @param wert Einzelwert. @param still Ohne Warnung. @return Zahl; bei unbekanntem Inhalt double (Annahme), in der Ermittlung zunächst offen. */
Wert Analyse::alsZahl(Wert wert, bool still) {
    if (!text(wert)) {
        return wert;
    }
    if (!wert.konst) {
        return streng() ? unbekannterWert(wert.stelle) : wandle(std::move(wert), Wertart::KOMMAZAHL, {}, still);
    }
    return wandle(std::move(wert), zahlAusText(*wert.konst).wert.art, {}, still);
}

/** @brief Wandelt einen unbekannten Text in den Text seiner Zahl um ("05" zu "5"). Rechnet dazu 0 dazu. @param wert Text. @return Text. */
Wert Analyse::zahlAlsTextart(Wert wert) {
    Wert w = unbekannterWert(wert.stelle);
    w.typ = einzelwert(Wertart::TEXT);
    w.modell = knoten(MAusdruckArt::RECHNUNG, w.typ, std::move(wert.modell),
                      std::move(ausKonst(konstAus(std::int64_t{0}), w.stelle).modell));
    return w;
}

/** @brief Wandelt einen Wert ohne Warnung in den Text um, der ausgegeben wird. @param wert Einzelwert oder Liste. @return Text. */
Wert Analyse::alsText(Wert wert) {
    if (wert.typ.art == TypArt::UNBEKANNT) {
        wert.typ = einzelwert(Wertart::TEXT);
        wert.modell = nullptr;
        return wert;
    }
    if (wert.typ.art != TypArt::LISTE) {
        istEinzelwert(wert, "eine Zahl, ein Text oder eine Liste");
        return wandle(std::move(wert), Wertart::TEXT, {});
    }
    Wert w = unbekannterWert(wert.stelle);
    w.typ = einzelwert(Wertart::TEXT);
    if (wert.inhalt && std::all_of(wert.inhalt->begin(), wert.inhalt->end(), [](const OptKonst& k) { return k.has_value(); })) {
        std::string t;
        const std::size_t n = wert.inhalt->size();
        for (std::size_t i = 0; i < n && t.size() <= MAX_TEXTLAENGE; ++i) {
            t += (i == 0 ? "" : i + 1 == n ? " und " : ", ") + semantik::alsText(*(*wert.inhalt)[i]);
        }
        if (t.size() <= MAX_TEXTLAENGE) {
            return ausKonst(konstAus(std::move(t)), wert.stelle);
        }
    }
    w.modell = knoten(MAusdruckArt::UMWANDLUNG, w.typ, std::move(wert.modell));
    return w;
}

/** @brief Wertet einen Ausdruck mit Einheit aus (REQ-SYN-17). @param ausdruck Ausdruck. @param einheit Einheit oder leer. @param erwartet Art des Ziels. @return Wert; mit Einheit außer Jahr eine Kommazahl. */
Wert Analyse::mitEinheit(const ast::Ausdruck& ausdruck, const std::string& einheit, std::optional<Wertart> erwartet) {
    if (einheit.empty() || !lexer::einheitErgibtKommazahl(einheit)) {
        return werteAus(ausdruck, erwartet);
    }
    Wert w = werteAus(ausdruck, Wertart::KOMMAZAHL);
    return istZahl(w.typ) ? wandle(std::move(w), Wertart::KOMMAZAHL, {}) : std::move(w);
}

/** @brief Meldet einen Rechenfehler, der beim Kompilieren feststeht. @param fehler Fehler. @param stelle Stelle. @return true bei einem Fehler. */
bool Analyse::meldeRechenfehler(deu::Rechenfehler fehler, Quellposition stelle) {
    switch (fehler) {
    case deu::Rechenfehler::KEINER: return false;
    case deu::Rechenfehler::GANZZAHL_AUSSERHALB: melde(FEHLER_GANZZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH, stelle); break;
    case deu::Rechenfehler::KOMMAZAHL_AUSSERHALB: melde(FEHLER_KOMMAZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH, stelle); break;
    case deu::Rechenfehler::DIVISION_DURCH_NULL: melde(FEHLER_DIVISION_DURCH_NULL, stelle); break;
    case deu::Rechenfehler::NEGATIVE_WIEDERHOLUNG: melde(FEHLER_TEXT_WENIGER_ALS_NULL_MAL, stelle); break;
    }
    return true;
}

/** @brief Warnt vor der gerundeten Wiederholung eines Texts (REQ-SYN-14). @param text Wiederholter Text. @param rechnung Rechnung. @param stelle Stelle. */
void Analyse::warneWiederholung(const Wert& text, const Konstantenrechnung& rechnung, Quellposition stelle) {
    diagnose::Argumente argumente{{"Text", anzeige(text)},
                                  {"Gleitkommazahl", rechnung.vorher},
                                  {"Wert nach der Rundung", rechnung.nachher}};
    if (!text.variable) {
        melde(WARNUNG_TEXTLITERAL_GLEITKOMMAZAHL_MAL_WIEDERHOLT, stelle, argumente);
        return;
    }
    argumente.emplace_back("Variablenname", vars_[*text.variable].name);
    melde(WARNUNG_TEXT_GLEITKOMMAZAHL_MAL_WIEDERHOLT, stelle, argumente);
}

/**
 * @brief Bestimmt den Typ eines Rechenergebnisses (REQ-SYN-14).
 *
 * Annahmen bei unbekanntem Textinhalt: Addieren und Subtrahieren mit einer Zahl
 * ergibt double, Text + Text und Text mal etwas ergeben str.
 * @param op Operation. @param links Linker Operand. @param rechts Rechter Operand. @return Typ; UNBEKANNT, solange er offen ist.
 */
Typ Analyse::rechentyp(deu::Rechenart op, const Wert& links, const Wert& rechts) const {
    Typ offen;
    for (const Wert* w : {&links, &rechts}) {
        if (w->typ.art != TypArt::EINZELWERT) {
            offen.art = w->typ.art == TypArt::UNBEKANNT ? TypArt::UNBEKANNT : TypArt::FEHLER;
            return offen;
        }
    }
    if (op == deu::Rechenart::QUOTIENT) {
        return einzelwert(Wertart::KOMMAZAHL);
    }
    const auto zahlart = [](const Wert& w) -> std::optional<Wertart> {
        if (!text(w)) {
            return w.typ.element;
        }
        return w.konst ? std::optional<Wertart>(zahlAusText(*w.konst).wert.art) : std::nullopt;
    };
    const auto unbekannt = [](const Wert& w) { return text(w) && !w.konst; };
    if (op == deu::Rechenart::SUMME && text(links) && text(rechts)) {
        return unbekannt(links) || unbekannt(rechts) ? (streng() ? offen : einzelwert(Wertart::TEXT)) : einzelwert(Wertart::TEXT);
    }
    if (op == deu::Rechenart::PRODUKT) {
        for (const Wert* w : {&links, &rechts}) {
            if (text(*w) && w->konst && !istZahlString(w->konst->text)) {
                return einzelwert(Wertart::TEXT);
            }
        }
        if (unbekannt(links) || unbekannt(rechts)) {
            return streng() ? offen : einzelwert(Wertart::TEXT);
        }
    }
    const std::optional<Wertart> a = zahlart(links);
    const std::optional<Wertart> b = zahlart(rechts);
    if (!a || !b) {
        return streng() ? offen : einzelwert(Wertart::KOMMAZAHL);
    }
    return einzelwert(*a == Wertart::GANZZAHL && *b == Wertart::GANZZAHL ? Wertart::GANZZAHL : Wertart::KOMMAZAHL);
}

/**
 * @brief Rechnet zwei Werte (REQ-SYN-14).
 * @param op Operation. @param links Linker Operand. @param rechts Rechter Operand.
 * @param ziel Art des Speicherziels; bei TEXT zählt Leerraum von Zahl-Strings mit.
 * @param stelle Stelle der Rechnung.
 * @return Ergebnis in seiner natürlichen Art; bei unbekanntem Textinhalt schon in der Zielart.
 */
Wert Analyse::rechne(deu::Rechenart op, Wert links, Wert rechts, std::optional<Wertart> ziel, Quellposition stelle) {
    const bool gut = istEinzelwert(links, "eine Zahl oder ein Text");
    if (!istEinzelwert(rechts, "eine Zahl oder ein Text") || !gut) {
        const bool fehler = links.typ.art == TypArt::FEHLER || rechts.typ.art == TypArt::FEHLER;
        Wert w = fehler ? fehlerwert(stelle) : unbekannterWert(stelle);
        if (!fehler && op == deu::Rechenart::QUOTIENT) {
            w.typ = einzelwert(Wertart::KOMMAZAHL);
        }
        return w;
    }
    const deu::Zielart zielart = ziel ? static_cast<deu::Zielart>(*ziel) : deu::Zielart::NATUERLICH;
    Wert w = unbekannterWert(stelle);
    std::int64_t warnen = 0;
    if (links.konst && rechts.konst) {
        const Konstantenrechnung r = rechneKonst(op, *links.konst, *rechts.konst, zielart);
        warneText(r.links, links.stelle);
        warneText(r.rechts, rechts.stelle);
        if (r.textWiederholt && r.fehler == deu::Rechenfehler::KEINER) {
            melde(WARNUNG_MIT_TEXTEN_MULTIPLIZIERT, stelle);
        }
        if (r.gerundet && r.fehler == deu::Rechenfehler::KEINER) {
            warneWiederholung(r.textIstRechts ? rechts : links, r, stelle);
        }
        if (meldeRechenfehler(r.fehler, stelle)) {
            return fehlerwert(stelle);
        }
        if (r.wert) {
            return ausKonst(*r.wert, stelle);
        }
        w.typ = einzelwert(Wertart::TEXT);   // Der Text ist zum Falten zu lang.
    } else {
        w.typ = rechentyp(op, links, rechts);
        if (w.typ.art != TypArt::EINZELWERT) {
            return w;
        }
        const bool unbekannterText = (text(links) && !links.konst) || (text(rechts) && !rechts.konst);
        if (unbekannterText && ziel) {
            w.typ = einzelwert(*ziel);
        }
        if (op == deu::Rechenart::QUOTIENT && rechts.konst) {
            const Konst teiler = text(rechts) ? zahlAusText(*rechts.konst).wert : *rechts.konst;
            if (vergleicheZahlen(teiler, standardwert(Wertart::GANZZAHL)) == 0) {
                melde(FEHLER_DIVISION_DURCH_NULL, stelle);
                return fehlerwert(stelle);
            }
        }
        // Welcher Operand wiederholt wird, steht fest, sobald ein Text bekannt und kein Zahl-String ist.
        const auto reiner = [](const Wert& x) { return text(x) && x.konst && !istZahlString(x.konst->text); };
        const bool produkt = op == deu::Rechenart::PRODUKT;
        const bool rechtsWiederholt = produkt && reiner(rechts);
        const bool linksWiederholt = produkt && reiner(links) && !text(rechts);
        const bool beideTexte = text(links) && text(rechts);
        const auto behandle = [&](const Wert& x, bool wiederholt, std::int64_t maske) {
            if (!text(x) || wiederholt) {
                return;
            }
            const bool sicher = op == deu::Rechenart::DIFFERENZ || op == deu::Rechenart::QUOTIENT || !beideTexte ||
                                (produkt && rechtsWiederholt);
            if (x.konst && sicher) {
                warneText(zahlAusText(*x.konst).text, x.stelle);
            } else {
                warnen |= maske;
            }
        };
        behandle(links, linksWiederholt, DEU_WARNE_LINKS);
        behandle(rechts, rechtsWiederholt, DEU_WARNE_RECHTS);
        if (linksWiederholt || rechtsWiederholt || (produkt && reiner(links))) {
            melde(WARNUNG_MIT_TEXTEN_MULTIPLIZIERT, stelle);
        }
        if ((produkt && (text(links) || text(rechts))) || (unbekannterText && ziel == Wertart::GANZZAHL)) {
            warnen |= DEU_WARNE_RUNDUNG;
        }
    }
    w.modell = knoten(MAusdruckArt::RECHNUNG, w.typ, std::move(links.modell), std::move(rechts.modell));
    w.modell->op = op;
    w.modell->warnen = warnen;
    return w;
}

/**
 * @brief Rechnet eine Reihe von Werten von links nach rechts.
 * @param op Operation. @param werte Mindestens ein Wert. @param ziel Art des Speicherziels. @param stelle Stelle.
 * @return Ergebnis. Steht bei einer Addition eine Zahl dabei, wird jeder Text vorher zur Zahl (REQ-SYN-14).
 */
Wert Analyse::rechneReihe(deu::Rechenart op, std::vector<Wert> werte, std::optional<Wertart> ziel, Quellposition stelle) {
    if (werte.empty()) {
        return fehlerwert(stelle);
    }
    const bool mitZahl = std::any_of(werte.begin(), werte.end(), [](const Wert& w) { return istZahl(w.typ); });
    if (op == deu::Rechenart::SUMME && mitZahl && werte.size() > 2) {
        for (Wert& w : werte) {
            w = alsZahl(std::move(w));
        }
    }
    Wert summe = std::move(werte.front());
    for (std::size_t i = 1; i < werte.size(); ++i) {
        summe = rechne(op, std::move(summe), std::move(werte[i]), i + 1 == werte.size() ? ziel : std::nullopt, stelle);
    }
    return summe;
}

/** @brief Wertet eine Bedingung aus (REQ-SYN-15). @param bedingung Bedingung. @return Wert vom Typ WAHRHEIT; wahr ist gesetzt, wenn er feststeht. */
Wert Analyse::pruefeBedingung(const ast::Bedingung& bedingung) {
    if (bedingung.art == ast::BedingungsArt::VERGLEICH) {
        return vergleiche(bedingung);
    }
    const bool und = bedingung.art == ast::BedingungsArt::UND;
    Wert a = pruefeBedingung(*bedingung.a);
    k_.verzweigung += a.wahr ? 0U : 1U;   // Der rechte Operand wird nur bei Bedarf ausgewertet.
    Wert b = pruefeBedingung(*bedingung.b);
    k_.verzweigung -= a.wahr ? 0U : 1U;
    // Ein feststehender Operand entscheidet (falsch bei "und", wahr bei "oder") oder entfällt.
    if (a.wahr) {
        return *a.wahr == und ? std::move(b) : std::move(a);
    }
    if (b.wahr) {
        return *b.wahr == und ? std::move(a) : std::move(b);
    }
    Wert w = unbekannterWert(bedingung.stelle);
    w.typ = wahrheitstyp();
    w.modell = knoten(und ? MAusdruckArt::UND : MAusdruckArt::ODER, w.typ, std::move(a.modell), std::move(b.modell));
    return w;
}

/** @brief Wertet einen Vergleich aus und merkt Subjekt und Vergleichspartner. @param bedingung VERGLEICH. @return Wert vom Typ WAHRHEIT. */
Wert Analyse::vergleiche(const ast::Bedingung& bedingung) {
    Wert links = werteAus(*bedingung.links);
    // Das Subjekt der Bedingung gilt für Pronomen in der Aktion (REQ-LEX-02).
    if (bedingung.links->art == ast::AusdrucksArt::NAME) {
        setzeSubjekt(ast::als<ast::NameAusdruck>(*bedingung.links).name);
    } else if (bedingung.links->art == ast::AusdrucksArt::FELD && links.typ.art != TypArt::FEHLER) {
        const auto& f = ast::als<ast::FeldAusdruck>(*bedingung.links);
        if (const std::optional<VarId> v = findeBesitzer(f)) {
            Ziel z;
            z.art = Ziel::Art::VARIABLE;
            z.variable = *v;
            z.name = vars_[*v].name;
            z.stelle = f.stelle;
            setzeSubjekt(std::vector<Ziel>{z});
        }
    }
    const ast::Ausdruck* partner = bedingung.rechts ? bedingung.rechts.get() : partner_;
    if (partner == nullptr) {
        melde(FEHLER_SYNTAX, bedingung.stelle, {{"Grund", "Der Bedingung fehlt der Vergleichspartner."}});
        Wert w = fehlerwert(bedingung.stelle);
        w.typ = wahrheitstyp();
        return w;
    }
    partner_ = partner;
    Wert rechts = werteAus(*partner);
    return vergleicheWerte(bedingung.vergleich, bedingung.nachLaenge, std::move(links), std::move(rechts), bedingung.stelle);
}

/**
 * @brief Vergleicht zwei Werte.
 *
 * Annahme: "länger" und "kürzer" vergleichen auch zwischen Text und Zahl die
 * Länge; die Zahl zählt dabei mit ihrer Schreibweise.
 * @param art Vergleich. @param nachLaenge "länger" oder "kürzer". @param links Linker Wert. @param rechts Rechter Wert. @param stelle Stelle.
 * @return Wert vom Typ WAHRHEIT.
 */
Wert Analyse::vergleicheWerte(ast::Vergleichsart art, bool nachLaenge, Wert links, Wert rechts, Quellposition stelle) {
    Wert w = unbekannterWert(stelle);
    const bool gut = istEinzelwert(links, "eine Zahl oder ein Text");
    if (!istEinzelwert(rechts, "eine Zahl oder ein Text") || !gut) {
        w.typ = wahrheitstyp();
        return w;
    }
    w.typ = wahrheitstyp();
    if (nachLaenge && (text(links) || text(rechts))) {
        links = alsText(std::move(links));
        rechts = alsText(std::move(rechts));
        if (links.konst && rechts.konst) {
            const std::int64_t a = zeichenzahl(links.konst->text);
            const std::int64_t b = zeichenzahl(rechts.konst->text);
            return wahrheit(trifftZu(art, a < b ? -1 : a > b ? 1 : 0), stelle);
        }
        w.modell = knoten(MAusdruckArt::LAENGENVERGLEICH, w.typ, std::move(links.modell), std::move(rechts.modell));
        w.modell->vergleich = vergleichsart(art);
        return w;
    }
    const bool gleichheit = art == ast::Vergleichsart::GLEICH || art == ast::Vergleichsart::UNGLEICH;
    if (gleichheit && text(links) && text(rechts)) {
        if (links.konst && rechts.konst) {
            return wahrheit((links.konst->text == rechts.konst->text) == (art == ast::Vergleichsart::GLEICH), stelle);
        }
        w.modell = knoten(MAusdruckArt::TEXTGLEICH, w.typ, std::move(links.modell), std::move(rechts.modell));
        if (art == ast::Vergleichsart::UNGLEICH) {
            w.modell = knoten(MAusdruckArt::NICHT, w.typ, std::move(w.modell));
        }
        return w;
    }
    std::int64_t warnen = 0;
    if (text(links) && !links.konst) {
        warnen |= DEU_WARNE_LINKS;
    } else {
        links = alsZahl(std::move(links));
    }
    if (text(rechts) && !rechts.konst) {
        warnen |= DEU_WARNE_RECHTS;
    } else {
        rechts = alsZahl(std::move(rechts));
    }
    if (links.typ.art == TypArt::FEHLER || rechts.typ.art == TypArt::FEHLER) {
        return w;
    }
    if (links.konst && rechts.konst) {
        return wahrheit(trifftZu(art, vergleicheZahlen(*links.konst, *rechts.konst)), stelle);
    }
    w.modell = knoten(MAusdruckArt::VERGLEICH, w.typ, std::move(links.modell), std::move(rechts.modell));
    w.modell->vergleich = vergleichsart(art);
    w.modell->warnen = warnen;
    return w;
}

} // namespace deutsch::semantik

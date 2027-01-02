/**
 * @file Sammlungen.cpp
 * @brief Listen, Arrays und Strukturen (REQ-SYN-03, REQ-SYN-11 bis REQ-SYN-13).
 */
#include <algorithm>

#include "Analyse.hpp"
#include "deutsch/lexer/Wortschatz.hpp"

namespace deutsch::semantik {
namespace {

/** @brief Liefert eine Ganzzahl außerhalb des Wertebereichs; kein Element kann ihr gleichen. @return 2^200. */
Konst niemalsEnthalten() {
    Konst k;
    k.ganz.w[3] = 256;
    return k;
}

/** @brief Prüft, ob eine Kommazahl eine Ganzzahl im Wertebereich ist. @param k Kommazahl. @return Ganzzahl oder nullopt. */
OptKonst alsGleicheGanzzahl(const Konst& k) {
    const Konstantenumwandlung u = wandleKonst(k, Wertart::GANZZAHL);
    return u.fehler == deu::Rechenfehler::KEINER && vergleicheZahlen(u.wert, k) == 0 ? OptKonst(u.wert) : std::nullopt;
}

/** @brief Prüft auf einen Ausdruck ohne Rechenaufwand und ohne Warnungen. @param a Ausdruck. @return true bei Konstante und Variable. */
bool istEinfach(const MAusdruck& a) {
    return a.art == MAusdruckArt::KONSTANTE || a.art == MAusdruckArt::VARIABLE;
}

/** @brief Prüft, ob ein Feld ohne Initialisierung den Variablennamen erhält (REQ-SYN-11). @param name Feldname. @return true bei "Name" und "Namen". */
bool istNamensfeld(std::string_view name) {
    return name == "Name" || name == "Namen";
}

} // namespace

/** @brief Sucht die Angaben zu einem Strukturtyp. @param typ Typ. @return Angaben. */
StrukturInfo* Analyse::infoZu(const Strukturtyp* typ) {
    const auto s = std::find_if(strukturen_.begin(), strukturen_.end(),
                                [typ](const std::unique_ptr<StrukturInfo>& x) { return x->typ.get() == typ; });
    return s == strukturen_.end() ? nullptr : s->get();
}

/** @brief Sucht die Angaben zu einem Strukturtyp. @param typ Typ. @return Angaben. */
const StrukturInfo* Analyse::infoZu(const Strukturtyp* typ) const {
    const auto s = std::find_if(strukturen_.begin(), strukturen_.end(),
                                [typ](const std::unique_ptr<StrukturInfo>& x) { return x->typ.get() == typ; });
    return s == strukturen_.end() ? nullptr : s->get();
}

/** @brief Sucht ein Feld nach Namen, zuerst genau, dann in der Grundform ("Namen" findet "Name"). @param typ Typ. @param name Name. @return Nummer oder nullopt, auch wenn der Typ keine Struktur ist. */
std::optional<std::uint32_t> Analyse::feldnummer(const Typ& typ, std::string_view name) const {
    if (typ.art != TypArt::STRUKTUR || name.empty()) {
        return std::nullopt;
    }
    const std::vector<Strukturfeld>& felder = typ.struktur->felder;
    const std::string grund = lexer::grundform(name);
    for (const bool genau : {true, false}) {
        for (std::size_t i = 0; i < felder.size(); ++i) {
            if (genau ? felder[i].name == name : lexer::grundform(felder[i].name) == grund) {
                return static_cast<std::uint32_t>(i);
            }
        }
    }
    return std::nullopt;
}

/** @brief Sucht eine Struktur, die es geben muss. @param name Name, auch qualifiziert. @return Struktur oder nullptr nach einer Meldung. */
StrukturInfo* Analyse::findeStruktur(const ast::Name& name) {
    std::size_t modul = modul_;
    std::string gesucht = name.text;
    if (name.text.find('.') != std::string::npos) {
        const Aufgeloest a = loeseBibliothekAuf(name, "Struktur");
        if (a.art != Aufgeloest::Art::GEFUNDEN) {
            return nullptr;
        }
        modul = a.modul;
        gesucht = a.name;
    }
    const auto s = module_[modul].strukturen.find(gesucht);
    // In der eigenen Datei muss die Definition davor stehen (REQ-SYN-07).
    if (s == module_[modul].strukturen.end() || (modul == modul_ ? s->second->definiertIn != lauf_ : !s->second->exportiert)) {
        melde(FEHLER_UNBEKANNTE_STRUKTUR, name.stelle, {{"Name", name.text}});
        return nullptr;
    }
    return s->second;
}

/**
 * @brief Löst das Ziel einer ausdrücklichen Definition auf ("X ist eine Liste.", "Paul ist eine Person.").
 * @param name Name. @param art Verlangte Art. @param typwort Bezeichnung des Typs für die Meldung.
 * @return Variable mit dieser oder noch offener Art; nullopt nach einer Meldung.
 */
std::optional<Ziel> Analyse::definitionsziel(const ast::Name& name, TypArt art, const char* typwort) {
    const Ziel z = zielVariable(name, true);
    if (z.art == Ziel::Art::NUR_ERGEBNIS) {
        melde(FEHLER_NAME_MEHRFACH_VERWENDET, name.stelle, {{"Name", name.text}, {"Variable/Funktion/Struktur", "Funktion"}});
        return std::nullopt;
    }
    if (z.art != Ziel::Art::VARIABLE) {
        return std::nullopt;
    }
    if (!z.neu && !istObersteEbene() && vars_[z.variable].istGlobal) {
        melde(FEHLER_TOP_LEVEL_VARIABLE_ERNEUT_DEFINIERT, name.stelle);
        return std::nullopt;
    }
    const VarInfo& v = vars_[z.variable];
    if (v.typ.art != art && (!v.wahl.offen || v.typ.art != TypArt::UNBEKANNT || v.wahl.nurZahl)) {
        if (v.typ.art != TypArt::FEHLER && !v.wahl.offen) {
            melde(FEHLER_TYPWECHSEL_BESTEHENDER_VARIABLE, name.stelle,
                  {{"Typ der Variable", typname(v.typ)},
                   {"Typ, in den die Variable konvertiert werden sollte", typwort}});
        }
        return std::nullopt;
    }
    return z;
}

/** @brief Übersetzt "X ist eine Liste." @param a Anweisung. */
void Analyse::listeAnlegen(const ast::ListeAnlegen& a) {
    for (const ast::Name& name : namenVon(a.ziel)) {
        const std::optional<Ziel> z = definitionsziel(name, TypArt::LISTE, "list");
        if (!z) {
            continue;
        }
        VarInfo& v = vars_[z->variable];
        const bool bestehend = !z->neu && v.typ.art == TypArt::LISTE;
        if (v.typ.art != TypArt::LISTE) {   // Die Elementart bleibt offen, ohne spätere Werte zu sperren.
            v.typ = Typ{};
            v.typ.art = TypArt::LISTE;
            geaendert_ = true;
        }
        if (bestehend) {   // Annahme: Dieselbe Deklaration noch einmal ändert den Inhalt nicht.
            continue;
        }
        emittiere(MAnweisungArt::ANLEGEN).variable = z->variable;
        merkeSchreiben(z->variable, name.stelle);
        for (Wirkung* w : senken_) {
            w->listen = true;
            w->verweise = w->verweise || !z->neu;   // Andere Verweise behalten das alte Objekt.
        }
        neuesListenobjekt(z->variable, std::make_shared<Inhalt>());
        zustandVon(z->variable).belegt = Sicher::IMMER;
    }
    setzeSubjekt(a.ziel);
}

/**
 * @brief Baut eine Liste aus Werten (REQ-SYN-01).
 * @param elemente Werte. @param name Listenname für Meldungen. @param art Festgelegte Elementart oder nullopt. @param stelle Stelle.
 * @return Liste; gemischte Werte erhalten mit einer Warnung die gemeinsame Art.
 */
Wert Analyse::baueListe(const std::vector<Wert>& elemente, const std::string& name, std::optional<Wertart> art, Quellposition stelle) {
    std::vector<Wert> werte;
    bool unbekannt = false;
    bool gemischt = false;
    std::optional<Wertart> gemeinsam;
    for (const Wert& e : elemente) {
        werte.push_back(kopiere(e));
        Wert& w = werte.back();
        if (!istEinzelwert(w, "eine Zahl oder ein Text")) {
            if (w.typ.art == TypArt::FEHLER) {
                return fehlerwert(stelle);
            }
            unbekannt = true;
            continue;
        }
        gemischt = gemischt || (gemeinsam && *gemeinsam != w.typ.element);
        gemeinsam = gemeinsam ? gemeinsameArt(*gemeinsam, w.typ.element) : w.typ.element;
    }
    Wert liste = unbekannterWert(stelle);
    liste.typ = listeVon(art.value_or(gemeinsam.value_or(Wertart::TEXT)));
    liste.elementOffen = !art && (unbekannt || !gemeinsam);
    if (unbekannt) {
        return liste;
    }
    const Wertart ziel = liste.typ.element;
    const std::string typwort = typname(einzelwert(ziel));
    gemischt = gemischt && ziel == *gemeinsam;   // Eine bestehende Liste anderer Art wandelt jeden Wert einzeln um.
    if (gemischt) {
        melde(WARNUNG_LISTE_GEMISCHT, stelle, {{"Listenname", name}, {"Typ", typwort}});
    }
    auto inhalt = std::make_shared<Inhalt>();
    liste.modell = knoten(MAusdruckArt::LISTE, liste.typ);
    for (Wert& w : werte) {
        w = gemischt ? wandle(std::move(w), ziel, name, true) : wandleElement(std::move(w), ziel, name);
        if (w.typ.art == TypArt::FEHLER) {
            return fehlerwert(stelle);
        }
        inhalt->push_back(w.konst);
        liste.modell->kinder.push_back(std::move(w.modell));
    }
    if (konstanten_) {
        liste.inhalt = std::move(inhalt);
    }
    return liste;
}

/**
 * @brief Wandelt einen Wert für eine bestehende Liste um und wählt dabei die Warnung (REQ-SYN-02).
 *
 * Zur Ganzzahl gerundet und aus Text wird mit den allgemeinen Warnungen; nur
 * int → double und Zahl → Text haben eine eigene, weil beide sonst ohne Warnung bleiben.
 * @param wert Einzelwert. @param art Elementart. @param name Name der Liste. @return Wert der Elementart oder FEHLER.
 */
Wert Analyse::wandleElement(Wert wert, Wertart art, const std::string& name) {
    if (wert.typ.element == art) {
        return wert;
    }
    const bool eigene = art == Wertart::TEXT || (art == Wertart::KOMMAZAHL && wert.typ.element == Wertart::GANZZAHL);
    if (eigene) {
        melde(WARNUNG_LISTENWERT_UMGEWANDELT, wert.stelle,
              {{"Wert", anzeige(wert)}, {"Listenname", name}, {"Typ", typname(einzelwert(art))}});
    }
    return wandle(std::move(wert), art, "Liste " + name, eigene);
}

/** @brief Übersetzt "A, B und C sind Obst." @param a Anweisung. */
void Analyse::listenbildung(const ast::Listenbildung& a) {
    std::vector<Wert> elemente;
    for (const ast::AusdruckPtr& e : a.elemente) {
        elemente.push_back(werteAus(*e));
    }
    if (const std::optional<Ziel> z = definitionsziel(a.ziel, TypArt::LISTE, "list")) {
        const VarInfo& v = vars_[z->variable];
        weiseZu(*z, baueListe(elemente, a.ziel.text, v.wahl.offen ? std::nullopt : std::optional<Wertart>(v.typ.element), a.stelle));
    }
    setzeSubjekt(a.ziel);
}

/** @brief Löst die Gebenden einer Anweisung auf. @param name Name bei einem einzelnen Subjekt. @param plural Plural-Subjekt (REQ-LEX-09) oder nullopt. @param anlegen Unbekannte Variablen anlegen. @return Ziele. */
std::vector<Ziel> Analyse::gebende(const ast::Name& name, const std::optional<ast::Subjekt>& plural, bool anlegen) {
    if (plural) {
        return loeseSubjektAuf(*plural, anlegen);
    }
    std::vector<Ziel> ziele{zielVariable(name, anlegen)};
    setzeSubjekt(ziele);
    return ziele;
}

/** @brief Übersetzt "A übergibt B eine Liste, auf dieser stehen …"; alle erhalten eine eigene Liste (REQ-SYN-13). @param a Anweisung. */
void Analyse::listeUebergeben(const ast::ListeUebergeben& a) {
    if (a.subjekt) {
        setzeSubjekt(*a.subjekt);
    } else {
        setzeSubjekt(a.geber);
    }
    std::vector<Wert> elemente;
    for (const ast::AusdruckPtr& e : a.elemente) {
        elemente.push_back(werteAus(*e));
    }
    std::vector<Ziel> ziele = gebende(a.geber, a.subjekt, true);
    ziele.push_back(zielVariable(a.empfaenger, true));
    for (const Ziel& z : ziele) {
        if (z.art != Ziel::Art::VARIABLE) {
            return;
        }
        const TypArt art = vars_[z.variable].typ.art;
        if (art != TypArt::LISTE && art != TypArt::UNBEKANNT && art != TypArt::FEHLER) {
            melde(FEHLER_KEINE_LISTE_ALS_LISTE_UEBERGEBEN, z.stelle);
            return;
        }
    }
    const Ziel& erster = ziele.front();
    const VarInfo& v = vars_[erster.variable];
    const std::optional<Wertart> art = v.wahl.offen ? std::nullopt : std::optional<Wertart>(v.typ.element);
    // Die Meldungen nennen den Empfänger: Er steht im Satz bei der Liste.
    Wert liste = baueListe(elemente, a.empfaenger.text, art, a.stelle);
    if (liste.typ.art == TypArt::FEHLER) {
        return;
    }
    weiseZu(erster, std::move(liste));
    for (std::size_t i = 1; i < ziele.size(); ++i) {
        weiseZu(ziele[i], liesVariable(erster.variable, a.stelle));
    }
}

/** @brief Gibt einer Variable ihren Standardwert bzw. leert ihre Liste (REQ-SYN-03). @param variable Variable. @param stelle Stelle. */
void Analyse::leere(VarId variable, Quellposition stelle) {
    const Typ& typ = vars_[variable].typ;
    if (typ.art == TypArt::LISTE) {   // Das Objekt bleibt, damit Referenzen darauf gültig bleiben.
        emittiere(MAnweisungArt::LISTE_LEEREN).ziel = modellVariable(variable);
        merkeListenaenderung(variable, std::make_shared<Inhalt>(), stelle);
        return;
    }
    emittiere(MAnweisungArt::ANLEGEN).variable = variable;
    merkeSchreiben(variable, stelle);
    VarZustand& z = zustandVon(variable);
    z.belegt = Sicher::IMMER;
    z.inhalt = standardinhalt(typ);
    z.wert = konstanten_ && typ.art == TypArt::EINZELWERT && !vars_[variable].wahl.offen ? OptKonst(standardwert(typ.element)) : std::nullopt;
}

/** @brief Übersetzt "A schenkt B ihre Liste.", auch mit zwei Gebenden (REQ-SYN-13, REQ-LEX-09). @param a Anweisung. */
void Analyse::listeWeitergeben(const ast::ListeWeitergeben& a) {
    const std::vector<Ziel> geber = gebende(a.geber, a.subjekt, false);
    if (geber.empty() || std::any_of(geber.begin(), geber.end(), [](const Ziel& z) { return z.art != Ziel::Art::VARIABLE; })) {
        return;
    }
    const Ziel ziel = zielVariable(a.empfaenger, true);
    if (ziel.art != Ziel::Art::VARIABLE) {
        return;
    }
    for (const Ziel& g : geber) {
        const TypArt art = vars_[g.variable].typ.art;
        if (art != TypArt::LISTE && art != TypArt::UNBEKANNT && art != TypArt::FEHLER) {
            melde(WARNUNG_KEINE_LISTE_ALS_LISTE_UEBERGEBEN, g.stelle);
        }
    }
    const TypArt vorher = vars_[ziel.variable].typ.art;
    if (vorher != TypArt::LISTE && vorher != TypArt::UNBEKANNT && vorher != TypArt::FEHLER) {
        melde(FEHLER_KEINE_LISTE_ALS_LISTE_UEBERGEBEN, a.empfaenger.stelle);
        return;
    }
    if (geber.size() == 1) {
        gibWeiter(geber.front(), ziel, a.empfaenger.text, a.stelle);
    } else {
        gibAlleWeiter(geber, ziel, a.empfaenger.text, a.stelle);
    }
    if (a.quelleLeeren) {
        for (const Ziel& g : geber) {
            leere(g.variable, g.stelle);
        }
    }
}

/** @brief Gibt eine Liste bzw. den Wert einer anderen Variable an eine Liste weiter. @param geber Gebende Variable. @param ziel Liste oder neue Variable. @param name Name des Empfängers. @param stelle Stelle. */
void Analyse::gibWeiter(const Ziel& geber, const Ziel& ziel, const std::string& name, Quellposition stelle) {
    Wert wert = liesVariable(geber.variable, geber.stelle);
    const VarInfo& v = vars_[ziel.variable];
    if (vars_[geber.variable].typ.art == TypArt::LISTE) {
        weiseZu(ziel, std::move(wert));
    } else if (v.typ.art == TypArt::LISTE && !ziel.neu) {
        fuegeHinzu(ziel, std::move(wert));
    } else {
        std::vector<Wert> elemente;
        elemente.push_back(std::move(wert));
        weiseZu(ziel, baueListe(elemente, name, v.wahl.offen ? std::nullopt : std::optional<Wertart>(v.typ.element), stelle));
    }
}

/**
 * @brief Gibt die Werte mehrerer Variablen aneinandergehängt weiter (REQ-LEX-09).
 *
 * Annahme: Auch hier ersetzt der neue Inhalt den alten der empfangenden Liste;
 * ist keine der Gebenden eine Liste, werden ihre Werte wie bei einer einzelnen angehängt.
 * @param geber Gebende Variablen. @param ziel Liste oder neue Variable. @param name Name des Empfängers. @param stelle Stelle.
 */
void Analyse::gibAlleWeiter(const std::vector<Ziel>& geber, const Ziel& ziel, const std::string& name, Quellposition stelle) {
    std::optional<Wertart> gemeinsam;
    bool gemischt = false;
    bool offen = false;
    bool mitListe = false;
    for (const Ziel& g : geber) {
        const VarInfo& v = vars_[g.variable];
        mitListe = mitListe || v.typ.art == TypArt::LISTE;
        if (v.typ.art != TypArt::LISTE && v.typ.art != TypArt::EINZELWERT) {
            Wert w = liesVariable(g.variable, g.stelle);
            istEinzelwert(w, "eine Liste, eine Zahl oder ein Text");
            offen = true;
        } else if (v.wahl.offen) {
            offen = true;
        } else {
            gemischt = gemischt || (gemeinsam && *gemeinsam != v.typ.element);
            gemeinsam = gemeinsam ? gemeinsameArt(*gemeinsam, v.typ.element) : v.typ.element;
        }
    }
    const VarInfo& empfaenger = vars_[ziel.variable];
    if (!mitListe && empfaenger.typ.art == TypArt::LISTE && !ziel.neu) {
        for (const Ziel& g : geber) {
            fuegeHinzu(ziel, liesVariable(g.variable, g.stelle));
        }
        return;
    }
    Wert liste = unbekannterWert(stelle);
    liste.typ = listeVon(Wertart::TEXT);
    liste.elementOffen = true;
    if (offen || !gemeinsam) {
        weiseZu(ziel, std::move(liste));
        return;
    }
    const Wertart art = empfaenger.typ.art == TypArt::LISTE && !empfaenger.wahl.offen ? empfaenger.typ.element : *gemeinsam;
    const std::string typwort = typname(einzelwert(art));
    gemischt = gemischt && art == *gemeinsam;
    if (gemischt) {
        melde(WARNUNG_LISTE_GEMISCHT, stelle, {{"Listenname", name}, {"Typ", typwort}});
    }
    liste.typ = listeVon(art);
    liste.elementOffen = false;
    const VarId summe = hilfsvariable(kontextknoten(), "#Summe" + typwort, liste.typ);
    emittiere(MAnweisungArt::ANLEGEN).variable = summe;
    Inhalt inhalt;
    bool bekannt = true;
    for (const Ziel& g : geber) {
        Wert w = liesVariable(g.variable, g.stelle);
        if (w.typ.art == TypArt::LISTE) {
            if (!gemischt && w.typ.element != art) {
                w = wandleListe(std::move(w), art, name);
                if (w.typ.art == TypArt::FEHLER) {
                    macheUnbekannt(ziel);
                    return;
                }
            }
            bekannt = bekannt && w.inhalt;
            for (std::size_t i = 0; w.inhalt && i < w.inhalt->size(); ++i) {
                const OptKonst& k = (*w.inhalt)[i];
                inhalt.push_back(k ? wandle(ausKonst(*k, g.stelle), art, name, true).konst : std::nullopt);
            }
            haengeAn(MAnweisungArt::LISTE_ANHAENGEN, modellVariable(summe), std::move(w.modell));
            continue;
        }
        w = gemischt ? wandle(std::move(w), art, name, true) : wandleElement(std::move(w), art, name);
        inhalt.push_back(w.konst);
        haengeAn(MAnweisungArt::LISTE_ANHAENGEN, modellVariable(summe), std::move(w.modell));
    }
    liste.modell = modellVariable(summe);
    if (bekannt && konstanten_) {
        liste.inhalt = std::make_shared<Inhalt>(std::move(inhalt));
    }
    weiseZu(ziel, std::move(liste));
}

/**
 * @brief Wandelt eine Liste in eine andere Elementart um (REQ-SYN-02, REQ-SYN-13).
 *
 * Stehen alle Werte fest, erscheint eine Warnung je Wert. Sonst warnt bei Text → Zahl und
 * double → int das Programm je Wert, in den übrigen Fällen der Kompiler einmal für die ganze Liste.
 * @param liste Liste. @param art Elementart. @param name Name der Zielliste für Meldungen. @param still Ohne Warnung.
 * @return Liste der Elementart; FEHLER, wenn ein Wert außerhalb des Wertebereichs liegt.
 */
Wert Analyse::wandleListe(Wert liste, Wertart art, const std::string& name, bool still) {
    Wert w = unbekannterWert(liste.stelle);
    w.typ = listeVon(art);
    if (liste.inhalt && std::all_of(liste.inhalt->begin(), liste.inhalt->end(), [](const OptKonst& k) { return k.has_value(); })) {
        auto inhalt = std::make_shared<Inhalt>();
        w.modell = knoten(MAusdruckArt::LISTE, w.typ);
        for (const OptKonst& k : *liste.inhalt) {
            Wert x = ausKonst(*k, liste.stelle);
            x = still ? wandle(std::move(x), art, name, true) : wandleElement(std::move(x), art, name);
            if (x.typ.art == TypArt::FEHLER) {
                return x;
            }
            inhalt->push_back(x.konst);
            w.modell->kinder.push_back(std::move(x.modell));
        }
        w.inhalt = std::move(inhalt);
        return w;
    }
    const std::string typwort = typname(einzelwert(art));
    std::int64_t warnen = 0;
    if (still) {
        // Die Warnung ist schon gemeldet.
    } else if (art == Wertart::TEXT || (art == Wertart::KOMMAZAHL && liste.typ.element == Wertart::GANZZAHL)) {
        // Der Inhalt steht nicht fest; genannt wird der Standardwert der Elemente.
        Wert element = unbekannterWert(liste.stelle);
        element.typ = einzelwert(liste.typ.element);
        melde(WARNUNG_LISTENWERT_UMGEWANDELT, liste.stelle,
              {{"Wert", anzeige(element)}, {"Listenname", name}, {"Typ", typwort}});
    } else {
        warnen = (liste.typ.element == Wertart::TEXT ? DEU_WARNE_LINKS : 0) | (art == Wertart::GANZZAHL ? DEU_WARNE_RUNDUNG : 0);
    }
    if (liste.modell) {
        const VarId v = hilfsvariable(kontextknoten(), "#Liste" + typwort, w.typ);
        emittiere(MAnweisungArt::ANLEGEN).variable = v;
        haengeAn(MAnweisungArt::LISTE_ANHAENGEN, modellVariable(v), std::move(liste.modell));
        ausgabe_->back()->warnen = warnen;
        w.modell = modellVariable(v);
    }
    return w;
}

/** @brief Übersetzt "A zeigt B diese Liste.": B meint danach dasselbe Listenobjekt (REQ-SYN-03). @param a Anweisung. */
void Analyse::listeZeigen(const ast::ListeZeigen& a) {
    const std::vector<Ziel> quellen = gebende(a.quelle, a.subjekt, false);
    if (quellen.size() > 1) {   // "Sie zeigen …" nach zwei Subjekten: B kann nur ein Objekt meinen.
        melde(FEHLER_SYNTAX, a.stelle,
              {{"Grund", "Ein Name kann nur auf eine einzige Liste verweisen; deshalb muss hier genau eine Variable das Subjekt sein."}});
        return;
    }
    const Ziel quelle = quellen.empty() ? Ziel{} : quellen.front();
    if (quelle.art != Ziel::Art::VARIABLE || !verlangeListe(quelle)) {
        return;
    }
    const Ziel ziel = zielVariable(a.ziel, true);
    if (ziel.art != Ziel::Art::VARIABLE) {
        return;
    }
    VarInfo& von = vars_[quelle.variable];
    VarInfo& nach = vars_[ziel.variable];
    if (nach.typ.art != TypArt::LISTE && nach.typ.art != TypArt::UNBEKANNT && nach.typ.art != TypArt::FEHLER) {
        melde(FEHLER_KEINE_LISTE_ALS_LISTE_UEBERGEBEN, a.ziel.stelle);
        return;
    }
    // Beide Namen meinen ein Objekt: Wer zuerst einen Wert erhält, legt die Art für beide fest.
    if (nach.wahl.offen && (nach.typ.art != TypArt::LISTE || !von.wahl.offen)) {
        nach.typ = von.typ;
        nach.wahl.offen = von.wahl.offen;
        geaendert_ = true;
    } else if (von.wahl.offen && !nach.wahl.offen) {
        von.typ = nach.typ;
        von.wahl.offen = false;
        geaendert_ = true;
    }
    if (!von.wahl.offen && von.typ != nach.typ) {
        melde(FEHLER_TYP_NICHT_ERLAUBT, quelle.stelle, {{"Typ", typname(von.typ)}, {"Erwartet", typname(nach.typ)}});
        return;
    }
    MAnweisung& m = emittiere(MAnweisungArt::REFERENZ);
    m.variable = ziel.variable;
    m.wert = modellVariable(quelle.variable);
    const InhaltPtr inhalt = inhaltVon(quelle.variable);
    merkeSchreiben(ziel.variable, a.ziel.stelle);
    for (Wirkung* w : senken_) {
        w->verweise = true;
    }
    const std::uint32_t objekt = zustandVon(quelle.variable).objekt;
    zustandVon(ziel.variable).objekt = objekt;
    zustandVon(ziel.variable).belegt = Sicher::IMMER;
    k_.zustand.listen.setze(objekt, inhalt);
}

/** @brief Prüft, ob ein Ziel eine Liste ist. @param ziel Ziel. @return true bei einer Liste; sonst false, außer bei noch offenem Typ nach einer Meldung. */
bool Analyse::verlangeListe(const Ziel& ziel) {
    if (ziel.art == Ziel::Art::FEHLER) {
        return false;
    }
    if (ziel.art == Ziel::Art::VARIABLE) {
        const TypArt art = vars_[ziel.variable].typ.art;
        if (art == TypArt::LISTE) {
            return true;
        }
        if (art == TypArt::UNBEKANNT || art == TypArt::FEHLER) {
            return false;
        }
    }
    melde(FEHLER_KEINE_LISTE, ziel.stelle, {{"Name", ziel.name}});
    return false;
}

/** @brief Übersetzt "A löscht den letzten Wert der Liste." @param a Anweisung. */
void Analyse::letztesLoeschen(const ast::ListeLetztesLoeschen& a) {
    for (const Ziel& z : loeseSubjektAuf(a.liste, false)) {
        if (!verlangeListe(z)) {
            continue;
        }
        zustandVon(z.variable).ungelesen = false;
        const InhaltPtr alt = inhaltVon(z.variable);
        if (alt && alt->empty()) {
            melde(FEHLER_LEERE_LISTE_LETZTEN_WERT_HERAUSNEHMEN, a.stelle, {{"Listenname", vars_[z.variable].name}});
            continue;
        }
        if (!vars_[z.variable].wahl.offen) {   // Warnt, wenn "die letzte Zahl" einen Text meint (REQ-SYN-10).
            Wert letzter = unbekannterWert(a.stelle);
            letzter.typ = einzelwert(vars_[z.variable].typ.element);
            letzter.konst = alt ? alt->back() : std::nullopt;
            wendeWertnomenAn(std::move(letzter), a.nomen, a.stelle, false);
        }
        emittiere(MAnweisungArt::LISTE_ENTFERNE_LETZTES).ziel = modellVariable(z.variable);
        merkeListenaenderung(z.variable, alt ? std::make_shared<Inhalt>(alt->begin(), alt->end() - 1) : nullptr, a.stelle);
    }
}

/** @brief Übersetzt "A fügt der Liste 8 hinzu." @param a Anweisung. */
void Analyse::listeHinzufuegen(const ast::ListeHinzufuegen& a) {
    const std::vector<Ziel> ziele = loeseSubjektAuf(a.liste, false);
    std::optional<Wertart> art;
    if (!ziele.empty() && ziele.front().art == Ziel::Art::VARIABLE && !vars_[ziele.front().variable].wahl.offen) {
        art = vars_[ziele.front().variable].typ.element;
    }
    const Wert wert = werteAus(*a.wert, art);
    for (const Ziel& z : ziele) {
        if (verlangeListe(z)) {
            fuegeHinzu(z, kopiere(wert));
        }
    }
}

/** @brief Hängt einen Wert an eine Liste an und wandelt ihn in die Elementart um. @param liste Ziel, das eine Liste ist. @param wert Einzelwert. */
void Analyse::fuegeHinzu(const Ziel& liste, Wert wert) {
    VarInfo& v = vars_[liste.variable];
    zustandVon(liste.variable).ungelesen = false;
    const bool gut = istEinzelwert(wert, "eine Zahl oder ein Text");
    if (!bestimmeArt(v.wahl, v.typ, wert) || !gut) {
        macheUnbekannt(liste);
        return;
    }
    wert = wandleElement(std::move(wert), v.typ.element, v.name);
    if (wert.typ.art != TypArt::EINZELWERT) {
        macheUnbekannt(liste);
        return;
    }
    const InhaltPtr alt = inhaltVon(liste.variable);
    std::shared_ptr<Inhalt> neu = alt ? std::make_shared<Inhalt>(*alt) : nullptr;
    if (neu) {
        neu->push_back(wert.konst);
    }
    haengeAn(MAnweisungArt::LISTE_ANHAENGEN, modellVariable(liste.variable), std::move(wert.modell));
    merkeListenaenderung(liste.variable, neu, liste.stelle);
}

/** @brief Sichert einen Wert in einer Hilfsvariable, damit er nur einmal berechnet wird. @param wert Einzelwert. @param name Kennzeichen der Hilfsvariable. @return Wert, der die Hilfsvariable liest; einfache Werte unverändert. */
Wert Analyse::inHilfsvariable(Wert wert, const std::string& name) {
    if (!wert.modell || istEinfach(*wert.modell)) {
        return wert;
    }
    const VarId v = hilfsvariable(kontextknoten(), name + std::to_string(static_cast<int>(wert.typ.element)), wert.typ);
    haengeAn(MAnweisungArt::ZUWEISEN, modellVariable(v), std::move(wert.modell));
    wert.modell = modellVariable(v);
    return wert;
}

/**
 * @brief Wandelt einen gesuchten Wert in die Art der Elemente um; die Warnung erscheint einmal (REQ-SYN-13).
 * @param wert Gesuchter Wert. @param elementart Art der Elemente.
 * @param mehrereFelder true: Die Felder sind Zahlen verschiedener Art; der Wert wird nur zur Zahl.
 * @param unmoeglich Wird true, wenn kein Element diesem Wert gleichen kann (2,5 in einer Liste aus Ganzzahlen).
 * @return Umgewandelter Wert.
 */
Wert Analyse::suchwert(Wert wert, Wertart elementart, bool mehrereFelder, bool& unmoeglich) {
    unmoeglich = false;
    if (!istEinzelwert(wert, "eine Zahl oder ein Text")) {
        return wert;
    }
    if (elementart == Wertart::TEXT) {
        if (istZahl(wert.typ)) {
            melde(WARNUNG_ZAHL_BEI_SUCHE_IN_TEXT, wert.stelle, {{"Wert", anzeige(wert)}});
        }
        return alsText(std::move(wert));
    }
    if (istText(wert.typ)) {   // Hier zählt die genaue Zahl; gerundet wird bei der Suche nie.
        wert = wert.konst ? alsZahl(std::move(wert)) : wandle(std::move(wert), Wertart::KOMMAZAHL, {});
        if (wert.typ.art != TypArt::EINZELWERT) {
            return wert;
        }
    }
    if (mehrereFelder || wert.typ.element == elementart) {
        return wert;
    }
    if (elementart == Wertart::KOMMAZAHL) {
        return wandle(std::move(wert), elementart, {});
    }
    if (wert.konst) {
        const OptKonst ganz = alsGleicheGanzzahl(*wert.konst);
        unmoeglich = !ganz;
        return ganz ? ausKonst(*ganz, wert.stelle) : std::move(wert);
    }
    // Zur Laufzeit: Eine Kommazahl ohne gleiche Ganzzahl wird durch eine Zahl ersetzt, die nie vorkommt.
    const Quellposition stelle = wert.stelle;
    wert = inHilfsvariable(std::move(wert), "#Suche");
    if (!wert.modell) {
        return unbekannterWert(stelle);
    }
    const VarId ganz = hilfsvariable(kontextknoten(), "#Suche0", einzelwert(Wertart::GANZZAHL));
    haengeAn(MAnweisungArt::ZUWEISEN, modellVariable(ganz), std::move(ausKonst(niemalsEnthalten(), stelle).modell));
    Typ wahr;
    wahr.art = TypArt::WAHRHEIT;
    const auto vergleich = [&](Vergleich art, MAusdruckPtr rechts) {
        MAusdruckPtr k = knoten(MAusdruckArt::VERGLEICH, wahr, klone(*wert.modell), std::move(rechts));
        k->vergleich = art;
        return k;
    };
    const auto grenze = [&](const char* text) {
        Wert g = ausKonst(zahlAusText(konstAus(std::string(text))).wert, stelle);
        return std::move(g.modell);
    };
    const auto gerundet = [&] { return knoten(MAusdruckArt::UMWANDLUNG, einzelwert(Wertart::GANZZAHL), klone(*wert.modell)); };
    MAusdruckPtr imBereich = knoten(MAusdruckArt::UND, wahr,
                                    vergleich(Vergleich::GROESSER_GLEICH, grenze("-340282366920938463463374607431768211456")),
                                    vergleich(Vergleich::KLEINER_GLEICH, grenze("340282366920938463463374607431768211455")));
    MAnweisung& wenn = emittiere(MAnweisungArt::WENN);
    wenn.wert = knoten(MAusdruckArt::UND, wahr, std::move(imBereich), vergleich(Vergleich::GLEICH, gerundet()));
    auto setze = std::make_unique<MAnweisung>();
    setze->art = MAnweisungArt::ZUWEISEN;
    setze->ziel = modellVariable(ganz);
    setze->wert = gerundet();
    wenn.koerper.push_back(std::move(setze));
    Wert w = unbekannterWert(stelle);
    w.typ = einzelwert(Wertart::GANZZAHL);
    w.modell = modellVariable(ganz);
    return w;
}

/** @brief Sucht einen Wert in einem bekannten Inhalt. @param inhalt Inhalt oder nullptr. @param gesucht Umgewandelter Suchwert. @param stelle Nummer des Treffers ab 0. @return GEFUNDEN oder FEHLT nur, wenn es feststeht. */
Analyse::Suchergebnis Analyse::sucheKonst(const InhaltPtr& inhalt, const Wert& gesucht, std::size_t& stelle) {
    if (!inhalt) {
        return Suchergebnis::UNKLAR;
    }
    for (std::size_t i = 0; i < inhalt->size(); ++i) {
        const OptKonst& element = (*inhalt)[i];
        if (!element || !gesucht.konst) {
            return Suchergebnis::UNKLAR;
        }
        if (gleich(*element, *gesucht.konst)) {
            stelle = i;
            return Suchergebnis::GEFUNDEN;
        }
    }
    return Suchergebnis::FEHLT;
}

/** @brief Übersetzt "A nimmt aus sich die Zahl 55 heraus." und "… an Position 2 heraus." @param a Anweisung. */
void Analyse::listeHerausnehmen(const ast::ListeHerausnehmen& a) {
    Ziel liste;
    if (a.liste.text.empty()) {
        const std::vector<Ziel> ziele = loeseSubjektAuf(a.subjekt, false);
        liste = ziele.empty() ? liste : ziele.front();
    } else {
        setzeSubjekt(a.subjekt);
        liste = zielVariable(a.liste, false);
    }
    if (!verlangeListe(liste)) {
        return;
    }
    const VarInfo& v = vars_[liste.variable];
    zustandVon(liste.variable).ungelesen = false;
    const InhaltPtr alt = inhaltVon(liste.variable);
    std::optional<std::size_t> platz;
    if (a.position) {
        Ziel element = liste;
        element.art = Ziel::Art::LISTENELEMENT;
        element.position = a.position.get();
        Wert p = position(element);
        if (!pruefePosition(element) || !p.modell) {
            return;
        }
        platz = festePosition(element);
        MAnweisung& m = emittiere(MAnweisungArt::LISTE_ENTFERNE_POSITION);
        m.ziel = modellVariable(liste.variable);
        m.wert = std::move(p.modell);
    } else {
        Wert original = werteAus(*a.wert);
        if (original.typ.art == TypArt::FEHLER) {
            return;
        }
        if (v.wahl.offen || original.typ.art != TypArt::EINZELWERT) {
            istEinzelwert(original, "eine Zahl oder ein Text");
            macheUnbekannt(liste);
            return;
        }
        original = inHilfsvariable(std::move(original), "#Gesucht");
        bool unmoeglich = false;
        Wert gesucht = suchwert(kopiere(original), v.typ.element, false, unmoeglich);
        if (gesucht.typ.art == TypArt::FEHLER) {
            return;
        }
        std::size_t treffer = 0;
        const Suchergebnis ergebnis = unmoeglich ? Suchergebnis::FEHLT : sucheKonst(alt, gesucht, treffer);
        if (ergebnis == Suchergebnis::FEHLT) {
            melde(alt && alt->empty() ? std::string_view(FEHLER_LEERE_LISTE_WERT_HERAUSNEHMEN)
                                      : std::string_view(FEHLER_WERT_NICHT_IN_LISTE_HERAUSNEHMEN),
                  original.stelle, {{"Listenname", v.name}, {"Wert", anzeige(original)}});
            return;
        }
        if (ergebnis == Suchergebnis::GEFUNDEN) {
            platz = treffer;
        }
        Wert text = alsText(std::move(original));
        if (gesucht.modell && text.modell) {
            MAnweisung& m = emittiere(MAnweisungArt::LISTE_ENTFERNE_WERT);
            m.ziel = modellVariable(liste.variable);
            m.wert = std::move(gesucht.modell);
            m.anzeige = std::move(text.modell);
        }
    }
    std::shared_ptr<Inhalt> neu;
    if (alt && platz && *platz < alt->size()) {
        neu = std::make_shared<Inhalt>(*alt);
        neu->erase(neu->begin() + static_cast<std::ptrdiff_t>(*platz));
    } else if (alt && !alt->empty()) {   // Welches Element fehlt, ist offen; die Länge steht fest.
        neu = std::make_shared<Inhalt>(alt->size() - 1);
    }
    merkeListenaenderung(liste.variable, neu, a.stelle);
}

/** @brief Übersetzt "A liest aus F die Zahl 55." für Listen, Arrays und Strukturen. @param a Anweisung. */
void Analyse::wertSuchen(const ast::WertSuchen& a) {
    setzeSubjekt(a.ziel);
    Wert original = werteAus(*a.wert);
    const std::optional<VarId> quelle = verlangeVariable(a.quelle);
    Wert ergebnis = unbekannterWert(a.stelle);
    const VarInfo v = quelle ? vars_[*quelle] : VarInfo{};
    const bool liste = v.typ.art == TypArt::LISTE;
    if (!quelle || original.typ.art == TypArt::FEHLER) {
        ergebnis = endgueltig_ ? fehlerwert(a.stelle) : std::move(ergebnis);
    } else if (v.typ.art == TypArt::STRUKTUR) {
        zustandVon(*quelle).ungelesen = false;
        ergebnis = sucheInStruktur(a, *quelle, std::move(original));
    } else if (v.typ.art == TypArt::EINZELWERT && !v.wahl.offen) {
        melde(a.mitArtikel ? std::string_view(FEHLER_KEIN_ARRAY) : std::string_view(FEHLER_KEINE_LISTE), a.quelle.stelle,
              {{"Name", a.quelle.text}});
        ergebnis = fehlerwert(a.stelle);
    } else if (!istEinzelwert(original, "eine Zahl oder ein Text")) {
        ergebnis.typ.art = original.typ.art;
    } else if ((liste || v.typ.art == TypArt::ARRAY) && !v.wahl.offen) {
        zustandVon(*quelle).ungelesen = false;
        original = inHilfsvariable(std::move(original), "#Gesucht");
        bool unmoeglich = false;
        Wert gesucht = suchwert(kopiere(original), v.typ.element, false, unmoeglich);
        const InhaltPtr inhalt = inhaltVon(*quelle);
        std::size_t treffer = 0;
        const Suchergebnis s = unmoeglich ? Suchergebnis::FEHLT : sucheKonst(inhalt, gesucht, treffer);
        if (gesucht.typ.art == TypArt::FEHLER) {
            ergebnis = fehlerwert(a.stelle);
        } else if (s == Suchergebnis::FEHLT) {
            melde(liste ? std::string_view(FEHLER_WERT_NICHT_IN_LISTE) : std::string_view(FEHLER_WERT_NICHT_IM_ARRAY),
                  original.stelle, {{"Wert", anzeige(original)}, {"Listenname", v.name}, {"Arrayname", v.name}});
            ergebnis = fehlerwert(a.stelle);
        } else if (s == Suchergebnis::GEFUNDEN) {
            ergebnis = ausKonst(*(*inhalt)[treffer], a.stelle);
        } else {
            ergebnis.typ = einzelwert(v.typ.element);
            Wert text = alsText(std::move(original));
            if (gesucht.modell && text.modell) {
                ergebnis.modell = knoten(liste ? MAusdruckArt::LISTENSUCHE : MAusdruckArt::ARRAYSUCHE, ergebnis.typ,
                                         modellVariable(*quelle), std::move(gesucht.modell), std::move(text.modell));
            }
        }
    }
    weiseAllenZu(loeseSubjektAuf(a.ziel, true), std::move(ergebnis));
}

/**
 * @brief Bestimmt, welche Felder durchsucht werden (REQ-SYN-11).
 *
 * Annahme: Passt das Wertnomen zu jedem Typ ("den Wert 22"), zählen die Felder,
 * deren Art zum gesuchten Wert passt; gibt es keine, alle.
 * @param typ Struktur. @param nomen Wertnomen. @param gesucht Gesuchter Wert. @return Nummern in der Reihenfolge der Definition.
 */
std::vector<std::uint32_t> Analyse::suchfelder(const Strukturtyp& typ, const std::string& nomen, const Wert& gesucht) const {
    Typ t;
    t.art = TypArt::STRUKTUR;
    t.struktur = &typ;
    if (const std::optional<std::uint32_t> feld = feldnummer(t, nomen)) {
        return {*feld};
    }
    const std::optional<lexer::WertnomenKategorie> kategorie = lexer::wertnomenKategorie(nomen);
    const bool texte = kategorie == lexer::WertnomenKategorie::NUR_TEXT ||
                       (kategorie != lexer::WertnomenKategorie::NUR_ZAHLEN && istText(gesucht.typ));
    std::vector<std::uint32_t> passend;
    std::vector<std::uint32_t> alle;
    for (std::uint32_t i = 0; i < typ.felder.size(); ++i) {
        alle.push_back(i);
        if ((typ.felder[i].art == Wertart::TEXT) == texte) {
            passend.push_back(i);
        }
    }
    return passend.empty() ? alle : passend;
}

/** @brief Übersetzt die Suche in einer Strukturvariable. @param a Anweisung. @param struktur Strukturvariable. @param gesucht Gesuchter Wert. @return Gefundener Wert. */
Wert Analyse::sucheInStruktur(const ast::WertSuchen& a, VarId struktur, Wert gesucht) {
    const Strukturtyp& typ = *vars_[struktur].typ.struktur;
    const StrukturInfo* const info = infoZu(&typ);
    if (!istEinzelwert(gesucht, "eine Zahl oder ein Text")) {
        return gesucht;
    }
    if (info == nullptr || std::any_of(info->wahl.begin(), info->wahl.end(), [](const Artwahl& w) { return w.offen; })) {
        return unbekannterWert(a.stelle);
    }
    const std::vector<std::uint32_t> felder = suchfelder(typ, a.nomen, gesucht);
    if (felder.empty()) {
        return fehlerwert(a.stelle);
    }
    const bool texte = typ.felder[felder.front()].art == Wertart::TEXT;   // Alle durchsuchten Felder sind Texte oder alle Zahlen.
    gesucht = inHilfsvariable(std::move(gesucht), "#Gesucht");
    bool unmoeglich = false;
    Wert schluessel = suchwert(kopiere(gesucht), texte ? Wertart::TEXT : Wertart::KOMMAZAHL, !texte, unmoeglich);
    if (schluessel.typ.art != TypArt::EINZELWERT) {
        return schluessel;
    }
    const InhaltPtr inhalt = inhaltVon(struktur);
    Wertart art = typ.felder[felder.front()].art;
    bool unklar = !inhalt || !schluessel.konst;
    for (const std::uint32_t i : felder) {
        art = gemeinsameArt(art, typ.felder[i].art);
        const OptKonst wert = inhalt && i < inhalt->size() ? (*inhalt)[i] : std::nullopt;
        unklar = unklar || !wert;
        if (!unklar && (texte ? wert->text == schluessel.konst->text : vergleicheZahlen(*wert, *schluessel.konst) == 0)) {
            return ausKonst(*wert, a.stelle);
        }
    }
    if (!unklar) {
        melde(FEHLER_WERT_NICHT_IN_STRUKTUR, gesucht.stelle, {{"Wert", anzeige(gesucht)}, {"Strukturname", vars_[struktur].name}});
        return fehlerwert(a.stelle);
    }
    const bool gemischt = std::any_of(felder.begin(), felder.end(), [&](std::uint32_t i) { return typ.felder[i].art != art; });
    if (gemischt && streng()) {   // Steht das Feld später doch noch fest, gilt sein eigener Typ (REQ-SYN-11).
        return unbekannterWert(a.stelle);
    }
    schluessel = inHilfsvariable(std::move(schluessel), "#Suche");
    Wert text = alsText(std::move(gesucht));
    if (!schluessel.modell || !text.modell) {
        return unbekannterWert(a.stelle);
    }
    const VarId fund = hilfsvariable(kontextknoten(), "#Fund" + std::to_string(static_cast<int>(art)), einzelwert(art));
    MBlock sonst;
    sonst.push_back(std::make_unique<MAnweisung>());
    sonst.back()->art = MAnweisungArt::LAUFZEITFEHLER;
    sonst.back()->fehler = DeuFehler::WERT_NICHT_IN_STRUKTUR;
    sonst.back()->anzeige = std::move(text.modell);
    Typ wahr;
    wahr.art = TypArt::WAHRHEIT;
    for (auto i = felder.rbegin(); i != felder.rend(); ++i) {   // Von hinten, damit das erste Feld zuerst geprüft wird.
        Wert feld = unbekannterWert(a.stelle);
        feld.typ = einzelwert(typ.felder[*i].art);
        feld.modell = knoten(MAusdruckArt::FELD, feld.typ, modellVariable(struktur));
        feld.modell->index = *i;
        auto wenn = std::make_unique<MAnweisung>();
        wenn->art = MAnweisungArt::WENN;
        wenn->wert = knoten(texte ? MAusdruckArt::TEXTGLEICH : MAusdruckArt::VERGLEICH, wahr, klone(*feld.modell), klone(*schluessel.modell));
        wenn->wert->vergleich = Vergleich::GLEICH;
        auto setze = std::make_unique<MAnweisung>();
        setze->art = MAnweisungArt::ZUWEISEN;
        setze->ziel = modellVariable(fund);
        setze->wert = std::move(wandle(std::move(feld), art, {}, true).modell);
        wenn->koerper.push_back(std::move(setze));
        wenn->sonst = std::move(sonst);
        sonst = MBlock{};
        sonst.push_back(std::move(wenn));
    }
    uebernimm(sonst);
    Wert w = unbekannterWert(a.stelle);
    w.typ = einzelwert(art);
    w.modell = modellVariable(fund);
    return w;
}

/** @brief Übersetzt "X ist der Wert, der … steht." und "X liest aus L die Stelle 2." @param a Anweisung. */
void Analyse::wertLesen(const ast::WertLesen& a) {
    Wert wert = lies(zielElement(*a.quelle));
    weiseAllenZu(loeseSubjektAuf(a.ziel, true), std::move(wert));
}

/** @brief Übersetzt "Der Verkäufer wählt ein Obst aus." (REQ-SEM-03). @param a Anweisung. */
void Analyse::auswahl(const ast::Auswahl& a) {
    merkeZufall();
    const Ziel liste = zielVariable(a.liste, false);
    Wert wert = unbekannterWert(a.stelle);
    if (verlangeListe(liste)) {
        zustandVon(liste.variable).ungelesen = false;
        const InhaltPtr inhalt = inhaltVon(liste.variable);
        if (inhalt && inhalt->empty()) {
            melde(FEHLER_LEERE_LISTE_WERT_AUSWAEHLEN, a.stelle, {{"Listenname", a.liste.text}});
            wert = fehlerwert(a.stelle);
        } else if (!vars_[liste.variable].wahl.offen) {
            wert.typ = einzelwert(vars_[liste.variable].typ.element);
            wert.modell = knoten(MAusdruckArt::LISTENAUSWAHL, wert.typ, modellVariable(liste.variable));
        }
    } else if (endgueltig_) {
        wert = fehlerwert(a.stelle);
    }
    weiseAllenZu(loeseSubjektAuf(a.ziel, true), std::move(wert));
}

/** @brief Prüft eine Strukturdefinition und macht sie ab hier sichtbar (REQ-SYN-11). @param a Anweisung; außerhalb der obersten Ebene hat der Parser sie schon gemeldet. */
void Analyse::strukturdefinition(const ast::StrukturDefinition& a) {
    if (!istObersteEbene()) {
        return;
    }
    pruefeName(a.name, "Struktur");
    const ModulInfo& m = module_[modul_];
    const auto s = m.strukturen.find(a.name.text);
    if (s != m.strukturen.end() && s->second->knoten == &a) {
        s->second->definiertIn = lauf_;
    } else {
        melde(FEHLER_STRUKTUR_DOPPELT, a.name.stelle, {{"Name", a.name.text}});
    }
    if (m.funktionen.contains(a.name.text)) {
        melde(FEHLER_NAME_MEHRFACH_VERWENDET, a.name.stelle,
              {{"Name", a.name.text}, {"Variable/Funktion/Struktur", "Funktion"}});
    }
    std::set<std::string_view> namen;
    for (const ast::Name& feld : a.felder) {
        if (!namen.insert(feld.text).second) {
            melde(FEHLER_FELD_DOPPELT, feld.stelle, {{"Name", feld.text}, {"Strukturname", a.name.text}});
        }
        const std::optional<lexer::Wortart> art = lexer::reservierteWortart(feld.text);
        if (!art || *art == lexer::Wortart::WERTNOMEN) {   // Wertnomen sind als Feld erlaubt (REQ-LEX-01).
            continue;
        }
        if (*art == lexer::Wortart::ARTIKEL) {
            melde(FEHLER_VERBOTENER_ARTIKEL_ALS_FELD, feld.stelle, {{"Name", feld.text}, {"Strukturname", a.name.text}});
            continue;
        }
        const char* wortart = *art == lexer::Wortart::SCHLUESSELNOMEN ? "Schlüsselnomen"
                              : *art == lexer::Wortart::PRONOMEN      ? "Pronomen"
                                                                      : "Schlüsselwort";
        melde(FEHLER_VERBOTENES_WORT_ALS_FELD, feld.stelle,
              {{"Schlüsselnomen/Pronomen/Schlüsselwort", wortart}, {"Name", feld.text}, {"Strukturname", a.name.text}});
    }
}

/** @brief Legt eine Strukturvariable mit Standardwerten an. @param name Name. @param typ STRUKTUR, oder FEHLER bei einer unbekannten Struktur. @return Variable oder nullopt, wenn es nichts zu initialisieren gibt. */
std::optional<Ziel> Analyse::legeStrukturAn(const ast::Name& name, const Typ& typ) {
    const std::string typwort = typname(typ);
    std::optional<Ziel> ziel = definitionsziel(name, TypArt::STRUKTUR, typwort.c_str());
    if (!ziel) {
        return std::nullopt;
    }
    ziel->neu = false;
    const bool gut = typ.art == TypArt::STRUKTUR;
    VarInfo& v = vars_[ziel->variable];
    if (v.wahl.offen) {
        v.typ = typ;
        v.wahl.offen = false;
        geaendert_ = true;
    } else if (v.typ != typ) {
        if (gut && v.typ.art != TypArt::FEHLER) {
            melde(FEHLER_TYPWECHSEL_BESTEHENDER_VARIABLE, name.stelle,
                  {{"Typ der Variable", typname(v.typ)}, {"Typ, in den die Variable konvertiert werden sollte", typwort}});
        }
        return std::nullopt;
    }
    if (!gut) {
        return std::nullopt;
    }
    emittiere(MAnweisungArt::ANLEGEN).variable = ziel->variable;
    merkeSchreiben(ziel->variable, name.stelle);
    setzeInhalt(ziel->variable, standardinhalt(typ));
    return ziel;
}

/** @brief Übersetzt "Paul ist eine Person, …", auch mit mehreren Variablen (REQ-SYN-11, REQ-LEX-09). @param a Anweisung. */
void Analyse::strukturinstanz(const ast::StrukturInstanz& a) {
    const StrukturInfo* s = findeStruktur(a.struktur);
    Typ typ;
    typ.art = s != nullptr ? TypArt::STRUKTUR : TypArt::FEHLER;
    typ.struktur = s != nullptr ? s->typ.get() : nullptr;
    std::vector<Ziel> variablen;
    for (const ast::Name& name : a.subjekt ? namenVon(*a.subjekt) : std::vector<ast::Name>{a.variable}) {
        if (const std::optional<Ziel> z = legeStrukturAn(name, typ)) {
            variablen.push_back(*z);
        }
    }
    if (variablen.empty()) {
        return;
    }
    setzeSubjekt(variablen);
    const auto felder = [&variablen](std::uint32_t nummer, std::optional<Quellposition> stelle) {
        std::vector<Ziel> ziele = variablen;
        for (Ziel& z : ziele) {
            z.art = Ziel::Art::FELD;
            z.feld = nummer;
            z.stelle = stelle.value_or(z.stelle);
        }
        return ziele;
    };

    std::vector<bool> gesetzt(typ.struktur->felder.size(), false);
    for (const ast::FeldInit& init : a.felder) {
        const std::optional<std::uint32_t> nummer = feldnummer(typ, init.feld.text);
        if (!nummer) {
            melde(FEHLER_FELD_UNBEKANNT, init.feld.stelle, {{"Strukturname", typ.struktur->name}, {"Name", init.feld.text}});
            continue;
        }
        if (gesetzt[*nummer]) {
            melde(FEHLER_FELD_DOPPELT, init.feld.stelle, {{"Name", init.feld.text}, {"Strukturname", typ.struktur->name}});
            continue;
        }
        gesetzt[*nummer] = true;
        const std::vector<Ziel> ziele = felder(*nummer, init.feld.stelle);
        const std::optional<Wertart> art = zielart(ziele.front());
        weiseAllenZu(ziele, nachVerb(mitEinheit(*init.wert, init.einheit, art), init.verb, art));
    }
    for (std::uint32_t i = 0; i < gesetzt.size(); ++i) {
        const std::string& feldname = typ.struktur->felder[i].name;
        if (gesetzt[i]) {
            continue;
        }
        for (const Ziel& feld : felder(i, std::nullopt)) {
            const std::string& name = vars_[feld.variable].name;
            if (istNamensfeld(feldname)) {   // Erhält ohne Angabe den Namen der Variable (Beispiel 30).
                weiseZu(feld, ausKonst(konstAus(name), feld.stelle));
            } else {
                melde(WARNUNG_FELD_NICHT_INITIALISIERT, feld.stelle, {{"Name", feldname}, {"Variablenname", name}});
            }
        }
    }
}

/** @brief Übersetzt "Ein Spielbrett besteht aus 3 * 3 Feldern …" (REQ-SYN-12). @param a Anweisung. */
void Analyse::arraydefinition(const ast::ArrayDefinition& a) {
    Typ typ;
    typ.art = TypArt::ARRAY;
    const auto groesse = [this](const ast::ZahlAusdruck& zahl) -> std::int64_t {
        const Konstantenumwandlung u = zahlAusText(konstAus(zahl.text));
        const std::optional<std::int64_t> n = u.fehler == deu::Rechenfehler::KEINER ? alsIndex(u.wert) : std::nullopt;
        if (n && *n >= 1) {
            return *n;
        }
        melde(FEHLER_ARRAYGROESSE, zahl.stelle, {{"Zahl", zahl.original}});
        return 0;
    };
    typ.felder = groesse(*a.felder);
    typ.zeilen = a.zeilen ? groesse(*a.zeilen) : 0;
    bool gut = typ.felder > 0 && (!a.zeilen || typ.zeilen > 0);
    // Annahme: Mehr Felder, als sich mit 64 Bit adressieren lassen, sind keine erlaubte Größe.
    constexpr std::int64_t hoechstens = INT64_MAX / 64;
    if (gut && (typ.felder > hoechstens || (typ.zeilen > 0 && typ.zeilen > hoechstens / typ.felder))) {
        melde(FEHLER_ARRAYGROESSE, a.felder->stelle, {{"Zahl", a.felder->original}});
        gut = false;
    }
    const std::optional<Ziel> ziel = definitionsziel(a.name, TypArt::ARRAY, "array");
    if (!ziel) {
        return;
    }
    VarInfo& v = vars_[ziel->variable];
    if (!gut) {
        v.typ = Typ{};
        v.typ.art = TypArt::FEHLER;
        geaendert_ = geaendert_ || v.wahl.offen;
        v.wahl.offen = false;
        return;
    }
    switch (a.elementart) {
    case ast::ArrayElementart::KOMMAZAHL: typ.element = Wertart::KOMMAZAHL; break;
    case ast::ArrayElementart::GANZZAHL: typ.element = Wertart::GANZZAHL; break;
    case ast::ArrayElementart::TEXT: typ.element = Wertart::TEXT; break;
    case ast::ArrayElementart::UNBESTIMMT: typ.element = v.typ.art == TypArt::ARRAY ? v.typ.element : Wertart::TEXT; break;
    }
    if (v.typ.art != TypArt::ARRAY) {
        v.typ = typ;
        v.wahl.offen = a.elementart == ast::ArrayElementart::UNBESTIMMT;
        geaendert_ = true;
    } else if (v.typ != typ) {
        melde(FEHLER_TYPWECHSEL_BESTEHENDER_VARIABLE, a.name.stelle,
              {{"Typ der Variable", "array"}, {"Typ, in den die Variable konvertiert werden sollte", "array"}});
        return;
    }
    emittiere(MAnweisungArt::ANLEGEN).variable = ziel->variable;
    merkeSchreiben(ziel->variable, a.name.stelle);
    setzeInhalt(ziel->variable, v.wahl.offen ? nullptr : standardinhalt(v.typ));
    setzeSubjekt(std::vector<Ziel>{*ziel});
}

/** @brief Wertet eine Position aus. @param ausdruck Zahl oder Bezeichner. @return Ganzzahl; eine Kommazahl wird mit Warnung gerundet (REQ-SYN-02). */
Wert Analyse::position(const ast::Ausdruck& ausdruck) {
    Wert w = werteAus(ausdruck);
    if (w.typ.art == TypArt::UNBEKANNT) {
        return w;
    }
    const std::string name = w.variable ? vars_[*w.variable].name : "Position";
    return wandle(std::move(w), Wertart::GANZZAHL, name);
}

/** @brief Liefert die Position eines Elements. @param ziel Element. @return Ganzzahl; liest eine schon gesicherte Position. */
Wert Analyse::position(const Ziel& ziel) {
    return ziel.festePosition ? liesVariable(*ziel.festePosition, ziel.position->stelle, false) : position(*ziel.position);
}

/** @brief Liefert die Zeile eines Arrayelements. @param ziel Element mit Zeile. @return Ganzzahl; liest eine schon gesicherte Zeile. */
Wert Analyse::zeile(const Ziel& ziel) {
    return ziel.festeZeile ? liesVariable(*ziel.festeZeile, ziel.zeile->stelle, false) : position(*ziel.zeile);
}

/** @brief Liefert den Platz eines Elements oder Felds im bekannten Inhalt. @param ziel Ziel. @return Nummer ab 0 oder nullopt, wenn die Position nicht feststeht oder außerhalb liegt. */
std::optional<std::size_t> Analyse::festePosition(const Ziel& ziel) {
    if (ziel.art == Ziel::Art::FELD) {
        return ziel.feld;
    }
    if (ziel.position == nullptr) {
        return std::nullopt;
    }
    ++stumm_;   // Die Warnungen zur Position meldet schon pruefePosition.
    const auto liesIndex = [](const Wert& w) -> std::optional<std::int64_t> {
        return w.konst ? alsIndex(*w.konst) : std::nullopt;
    };
    const std::optional<std::int64_t> p = liesIndex(position(ziel));
    const std::optional<std::int64_t> z = ziel.zeile != nullptr ? liesIndex(zeile(ziel)) : std::optional<std::int64_t>(1);
    --stumm_;
    const Typ& typ = vars_[ziel.variable].typ;
    if (!p || !z || *p < 1 || *z < 1) {
        return std::nullopt;
    }
    if (ziel.art != Ziel::Art::ARRAYELEMENT) {
        return static_cast<std::size_t>(*p - 1);
    }
    if (*p > typ.felder || *z > std::max<std::int64_t>(typ.zeilen, 1)) {
        return std::nullopt;
    }
    return static_cast<std::size_t>((*z - 1) * typ.felder + *p - 1);
}

/** @brief Prüft eine feststehende Position gegen die Grenzen (REQ-SYN-12, REQ-SYN-13). @param ziel Ziel. @return false nach einem Fehler. */
bool Analyse::pruefePosition(const Ziel& ziel) {
    if (ziel.art != Ziel::Art::LISTENELEMENT && ziel.art != Ziel::Art::ARRAYELEMENT) {
        return ziel.art != Ziel::Art::FEHLER;
    }
    const bool liste = ziel.art == Ziel::Art::LISTENELEMENT;
    const auto pruefe = [&](const Wert& w, std::optional<std::int64_t> laenge) {
        if (w.typ.art == TypArt::FEHLER) {
            return false;
        }
        if (!w.konst || !laenge) {
            return true;
        }
        const std::optional<std::int64_t> n = alsIndex(*w.konst);
        if (n && *n >= 1 && *n <= *laenge) {
            return true;
        }
        melde(liste ? std::string_view(FEHLER_LISTENINDEX_AUSSERHALB) : std::string_view(FEHLER_ARRAYINDEX_AUSSERHALB), w.stelle,
              {{"Index", semantik::alsText(*w.konst)},
               {"Länge der Liste", std::to_string(*laenge)},
               {"Länge des Arrays", std::to_string(*laenge)}});
        return false;
    };
    const Typ typ = vars_[ziel.variable].typ;
    std::optional<std::int64_t> laenge = typ.felder;
    if (liste) {
        const InhaltPtr inhalt = inhaltVon(ziel.variable);
        laenge = inhalt ? std::optional<std::int64_t>(static_cast<std::int64_t>(inhalt->size())) : std::nullopt;
    }
    const bool gut = pruefe(position(ziel), laenge);
    return (ziel.zeile == nullptr || pruefe(zeile(ziel), typ.zeilen)) && gut;
}

} // namespace deutsch::semantik

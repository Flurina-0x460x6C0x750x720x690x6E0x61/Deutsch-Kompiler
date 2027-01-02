/**
 * @file Funktionen.cpp
 * @brief Funktionsdefinitionen, Parameter, Aufrufe und Rückgaben (REQ-SYN-07).
 */
#include <algorithm>

#include "Analyse.hpp"
#include "Parameternamen.hpp"

namespace deutsch::semantik {

/** @brief Vermerkt eine erreichbare Zufallsanweisung (REQ-SEM-03). */
void Analyse::merkeZufall() {
    if (!k_.zustand.erreichbar) {
        return;
    }
    if (k_.funktion != nullptr) {
        k_.funktion->zufall = true;
    } else if (modul_ == 0) {   // Top-Level-Code von Bibliotheken läuft nie (REQ-MOD-08).
        hauptZufall_ = true;
    }
}

/** @brief Vermerkt einen erreichbaren Aufruf. @param f Aufgerufene Funktion. */
void Analyse::merkeAufruf(const FunktionInfo& f) {
    if (!k_.zustand.erreichbar) {
        return;
    }
    if (k_.funktion != nullptr) {
        k_.funktion->ruft.insert(&f);
    } else if (modul_ == 0) {
        hauptRuft_.insert(&f);
    }
}

/** @brief Übersetzt eine Funktionsdefinition. @param a Definition; außerhalb der obersten Ebene hat der Parser sie schon gemeldet. */
void Analyse::funktionsdefinition(const ast::Funktionsdefinition& a) {
    const auto stelle = std::find_if(funktionen_.begin(), funktionen_.end(),
                                     [&a](const std::unique_ptr<FunktionInfo>& f) { return f->knoten == &a; });
    if (!istObersteEbene() || stelle == funktionen_.end()) {
        return;
    }
    FunktionInfo& f = **stelle;
    pruefeName(a.name, "Funktion");
    if (!f.gueltig) {
        melde(FEHLER_FUNKTION_DOPPELT, a.name.stelle, {{"Name", a.name.text}, {"Anzahl", std::to_string(f.deklariert.size())}});
    }
    f.definiertIn = lauf_;   // Schon jetzt, damit der eigene Aufruf im Körper erlaubt ist.

    Kontext innen;
    innen.funktion = &f;
    innen.bereiche.push_back(k_.bereiche.front());   // Sichtbar sind nur die vor der Funktion definierten (REQ-SYN-08).
    Kontext aussen = std::exchange(k_, std::move(innen));
    const ast::Ausdruck* const altesDies = std::exchange(dies_, nullptr);
    const ast::Ausdruck* const alterPartner = std::exchange(partner_, nullptr);
    Wirkung alles;
    std::vector<Wirkung*> alteSenken = std::exchange(senken_, {&alles});

    betreteBereich(&a);
    legeParameterAn(f);
    MBlock koerper = block(a.koerper, &a, false);
    stelleKopfVoran(koerper);

    // Nach außen wirken nur globale Variablen und Referenzparameter.
    Wirkung wirkung;
    bool liste = false;
    for (const VarId v : alles.geschrieben) {
        const bool eigenerReferenzparameter =
            vars_[v].istReferenz && std::find(f.parameter.begin(), f.parameter.end(), v) != f.parameter.end();
        if (vars_[v].istGlobal || eigenerReferenzparameter) {
            wirkung.geschrieben.insert(v);
            liste = liste || vars_[v].typ.art == TypArt::LISTE;
        }
    }
    wirkung.verweise = alles.verweise;
    wirkung.listen = alles.listen && (liste || alles.verweise);
    geaendert_ = f.wirkung.vereinige(wirkung) || geaendert_;

    Funktion& modell = modellfunktionen_[f.id];
    modell.name = (f.modul == 0 ? std::string() : graph_.module[f.modul].name + ".") + a.name.text;
    modell.parameter = f.parameter;
    modell.lokale = k_.lokale;
    modell.rueckgabe = f.rueckgabe;
    if (!f.gibtZurueck) {
        modell.rueckgabe = Typ{};
        modell.rueckgabe.art = TypArt::KEIN;
    }
    modell.koerper = std::move(koerper);

    k_ = std::move(aussen);
    dies_ = altesDies;
    partner_ = alterPartner;
    senken_ = std::move(alteSenken);
}

/**
 * @brief Legt die Parameter einer Funktion im aktuellen Bereich an.
 *
 * Annahme: Trägt ein anderer Parameter derselben Funktion schon den nächsten
 * automatischen Namen, wird dieser Name übersprungen. Dasselbe gilt, wenn beide
 * Namen ein Genitivpaar wären ("As" neben "A"): Ein solches Paar ist verboten
 * (REQ-LEX-09), und "As" meint im Funktionskörper immer den Genitiv von "A".
 * @param f Funktion.
 */
void Analyse::legeParameterAn(FunktionInfo& f) {
    std::set<std::string, std::less<>> vergeben;
    for (const ast::Parameter* p : f.deklariert) {
        vergeben.insert(p->name.text);
    }
    const auto belegt = [&vergeben](const std::string& name) {
        return vergeben.contains(name) || vergeben.contains(name + "s") ||
               (name.back() == 's' && vergeben.contains(std::string_view(name).substr(0, name.size() - 1)));
    };
    std::vector<VarId> parameter;
    std::size_t nummer = 0;
    for (const ast::Parameter* p : f.deklariert) {
        ast::Name name = p->name;
        if (name.text.empty()) {
            do {
                name.text = automatischerName(nummer++);
            } while (belegt(name.text));
            vergeben.insert(name.text);
        } else if (k_.bereiche.back().namen.contains(name.text)) {
            melde(FEHLER_PARAMETER_DOPPELT, name.stelle, {{"Name", name.text}});
            continue;
        }
        const VarId v = legeAn(name);
        parameter.push_back(v);
        VarInfo& info = vars_[v];
        const auto setzeTyp = [&](const Typ& typ) {
            geaendert_ = geaendert_ || info.typ != typ || info.wahl.offen;
            info.typ = typ;
            info.wahl.offen = false;
        };
        info.istParameter = true;
        info.istReferenz = p->istReferenz;
        switch (p->art) {
        case ast::Parameterart::ZAHL:
            info.wahl.nurZahl = true;
            info.wahl.vorgabeZahl = true;
            info.wahl.vorgabeFest = true;
            break;
        case ast::Parameterart::GLEITKOMMAZAHL: setzeTyp(einzelwert(Wertart::KOMMAZAHL)); break;
        case ast::Parameterart::TEXT: setzeTyp(einzelwert(Wertart::TEXT)); break;
        case ast::Parameterart::STRUKTUR: {
            Typ typ;
            typ.art = TypArt::FEHLER;
            if (const StrukturInfo* s = findeStruktur(p->struktur)) {
                typ.art = TypArt::STRUKTUR;
                typ.struktur = s->typ.get();
            }
            setzeTyp(typ);
            break;
        }
        case ast::Parameterart::VARIABLE: break;
        }
        VarZustand& z = zustandVon(v);   // Der übergebene Wert ist hier unbekannt.
        z.wert.reset();
        z.inhalt = nullptr;
        z.belegt = Sicher::IMMER;
        z.ungelesen = true;
        k_.zustand.listen.setze(z.objekt, nullptr);
    }
    geaendert_ = geaendert_ || f.parameter != parameter;
    f.parameter = std::move(parameter);
    k_.lokale.clear();   // Parameter zählen im Modell nicht zu den lokalen Variablen.
}

/** @brief Übersetzt "X gibt … zurück."; die erste Rückgabe legt den Typ fest (Annahme). @param a Anweisung; außerhalb einer Funktion hat der Parser sie schon gemeldet. */
void Analyse::rueckgabe(const ast::Rueckgabe& a) {
    if (k_.funktion == nullptr) {
        return;
    }
    FunktionInfo& f = *k_.funktion;
    if (!f.gibtZurueck) {
        f.gibtZurueck = true;
        geaendert_ = true;
    }
    Wert wert = a.wert->art == ast::AusdrucksArt::ERGEBNIS ? werteErgebnisAus(ast::als<ast::ErgebnisAusdruck>(*a.wert), true)
                                                           : werteAus(*a.wert);
    const TypArt art = wert.typ.art;
    const bool zusammengesetzt = art == TypArt::LISTE || art == TypArt::ARRAY || art == TypArt::STRUKTUR;
    if (f.wahl.offen && zusammengesetzt) {
        if (f.wahl.blockiert != lauf_ && (f.rueckgabe != wert.typ || !wert.elementOffen)) {
            f.rueckgabe = wert.typ;
            f.wahl.offen = wert.elementOffen;
            geaendert_ = true;
        }
        if (wert.elementOffen && !gelockert_) {
            f.wahl.blockiert = lauf_;
        }
    } else if (f.wahl.offen && bestimmeArt(f.wahl, f.rueckgabe, wert)) {
        f.rueckgabe.art = TypArt::EINZELWERT;
    }
    if (!f.wahl.offen && art != TypArt::FEHLER && art != TypArt::UNBEKANNT) {
        if (f.rueckgabe.art == TypArt::EINZELWERT) {
            wert = wandle(std::move(wert), f.rueckgabe.element, f.knoten->name.text);
        } else if (wert.typ.art == TypArt::LISTE && f.rueckgabe.art == TypArt::LISTE) {
            wert = wert.typ == f.rueckgabe ? std::move(wert) : wandleListe(std::move(wert), f.rueckgabe.element, f.knoten->name.text);
        } else if (wert.typ != f.rueckgabe) {
            melde(FEHLER_TYP_NICHT_ERLAUBT, wert.stelle, {{"Typ", typname(wert.typ)}, {"Erwartet", typname(f.rueckgabe)}});
        }
    }
    verlasseSchleifen();
    emittiere(MAnweisungArt::RUECKGABE).wert = std::move(wert.modell);
    beendeStelle();
}

/**
 * @brief Sucht die aufgerufene Funktion nach Name und Anzahl der Argumente.
 * @param name Name, auch qualifiziert. @param argumente Anzahl. @param gemeldet Wird true, wenn schon ein Fehler gemeldet ist.
 * @return Funktion oder nullptr.
 */
FunktionInfo* Analyse::findeFunktion(const ast::Name& name, std::size_t argumente, bool& gemeldet) {
    gemeldet = false;
    std::size_t modul = modul_;
    std::string gesucht = name.text;
    if (name.text.find('.') != std::string::npos) {
        const Aufgeloest a = loeseBibliothekAuf(name, "Funktion");
        gemeldet = a.art != Aufgeloest::Art::GEFUNDEN;
        if (gemeldet) {
            return nullptr;
        }
        modul = a.modul;
        gesucht = a.name;
    }
    const auto eintrag = module_[modul].funktionen.find(gesucht);
    if (eintrag == module_[modul].funktionen.end()) {
        return nullptr;
    }
    std::vector<FunktionInfo*> moeglich;
    for (FunktionInfo* f : eintrag->second) {
        if (modul == modul_ || f->exportiert) {
            moeglich.push_back(f);
        }
    }
    if (moeglich.empty()) {
        return nullptr;
    }
    const auto treffer = std::find_if(moeglich.begin(), moeglich.end(),
                                      [argumente](const FunktionInfo* f) { return f->deklariert.size() == argumente; });
    if (treffer == moeglich.end()) {
        // Genannt wird die Überladung mit der nächstliegenden Parameteranzahl.
        const auto abstand = [argumente](const FunktionInfo* f) {
            return std::max(f->deklariert.size(), argumente) - std::min(f->deklariert.size(), argumente);
        };
        const FunktionInfo* f = *std::min_element(moeglich.begin(), moeglich.end(),
                                                  [&](const FunktionInfo* x, const FunktionInfo* y) { return abstand(x) < abstand(y); });
        const std::size_t erwartet = f->deklariert.size();
        melde(argumente > erwartet ? std::string_view(FEHLER_ZU_VIELE_PARAMETER) : std::string_view(FEHLER_ZU_WENIGE_PARAMETER),
              name.stelle,
              {{"Funktionsname", name.text},
               {"Anzahl erwartet", std::to_string(erwartet)},
               {"Anzahl übergeben", std::to_string(argumente)}});
        gemeldet = true;
        return nullptr;
    }
    // Annahme: Zwischen Dateien eines Zyklus gibt es keine Reihenfolge; geprüft wird nur innerhalb einer Datei.
    if (modul == modul_ && (*treffer)->definiertIn != lauf_) {
        melde(FEHLER_FUNKTION_VOR_DEFINITION, name.stelle, {{"Name", name.text}});
        gemeldet = true;
        return nullptr;
    }
    return *treffer;
}

/** @brief Übersetzt einen Aufruf oder "Emma übergibt Paul …" an eine Variable. @param a Anweisung. */
void Analyse::aufruf(const ast::Aufruf& a) {
    if (a.uebergebende) {
        setzeSubjekt(*a.uebergebende);
    } else {
        setzeSubjekt(a.uebergebender);
    }
    bool gemeldet = false;
    FunktionInfo* f = findeFunktion(a.funktion, a.argumente.size(), gemeldet);
    if (f == nullptr && !gemeldet && a.istUebergabe && a.argumente.size() == 1) {
        bool variableGemeldet = false;
        if (findeVariable(a.funktion, variableGemeldet)) {
            const Ziel ziel = zielVariable(a.funktion, false);
            const std::optional<Wertart> art = zielart(ziel);
            weiseZu(ziel, werteAus(*a.argumente.front().wert, art), true);
            return;
        }
        gemeldet = variableGemeldet;
    }
    Wert ergebnis = fehlerwert(a.stelle);
    if (f != nullptr) {
        if (!a.zurueckgebende.text.empty() && a.zurueckgebende.text != a.funktion.text) {
            melde(FEHLER_FALSCHE_FUNKTION_GIBT_ZURUECK, a.zurueckgebende.stelle,
                  {{"Name", a.funktion.text}, {"Zurückgebende", a.zurueckgebende.text}});
        }
        ergebnis = rufeAuf(*f, a);
    } else if (!gemeldet) {
        melde(FEHLER_UNBEKANNTE_FUNKTION, a.funktion.stelle, {{"Name", a.funktion.text}});
    }
    if (!a.ziel) {
        if (ergebnis.modell) {
            emittiere(MAnweisungArt::AUSWERTEN).wert = std::move(ergebnis.modell);
        }
        return;
    }
    if (ergebnis.typ.art == TypArt::KEIN) {
        melde(FEHLER_FUNKTION_OHNE_ERGEBNIS, a.funktion.stelle, {{"Name", a.funktion.text}});
        // In der Ermittlung kann die Rückgabe noch unentdeckt sein (Zyklus zwischen Dateien).
        ergebnis = endgueltig_ ? fehlerwert(a.stelle) : unbekannterWert(a.stelle);
    }
    std::vector<Ziel> ziele = loeseSubjektAuf(*a.ziel, true);
    for (Ziel& z : ziele) {   // "merkt sich das Alter" meint bei einer Strukturvariable ihr Feld (REQ-SYN-10).
        if (z.art == Ziel::Art::VARIABLE && feldnummer(vars_[z.variable].typ, a.nomen)) {
            z = mitNomen(z, a.nomen, z.stelle);
        }
    }
    weiseAllenZu(ziele, std::move(ergebnis));
}

/** @brief Übersetzt den Aufruf einer gefundenen Funktion samt ihren Wirkungen. @param f Funktion. @param a Aufruf. @return Ergebnis; KEIN bei void, FEHLER nach einer Meldung. */
Wert Analyse::rufeAuf(FunktionInfo& f, const ast::Aufruf& a) {
    if (k_.funktion == &f) {
        pruefeRekursion(f, a);
    }
    merkeAufruf(f);
    const bool kommazahl = std::any_of(f.parameter.begin(), f.parameter.end(), [this](VarId v) {
        return !vars_[v].wahl.offen && vars_[v].typ == einzelwert(Wertart::KOMMAZAHL);
    });
    std::vector<Wert> werte;
    for (const ast::Argument& argument : a.argumente) {
        werte.push_back(werteAus(*argument.wert, kommazahl ? std::optional<Wertart>(Wertart::KOMMAZAHL) : std::nullopt));
    }
    if (f.parameter.size() != werte.size()) {   // Noch nicht analysiert oder mit doppelten Parametern.
        return endgueltig_ ? fehlerwert(a.stelle) : unbekannterWert(a.stelle);
    }
    bool fehler = false;
    const std::vector<std::size_t> zuordnung = ordneZu(f, a, werte, fehler);
    if (fehler) {
        return fehlerwert(a.stelle);
    }
    MAusdruckPtr modell = knoten(MAusdruckArt::AUFRUF, f.rueckgabe);
    modell->funktion = f.id;
    std::vector<std::optional<VarId>> variablen;
    std::vector<Rueckschreibung> zurueck;
    bool vollstaendig = true;
    for (std::size_t p = 0; p < f.parameter.size(); ++p) {
        Wert wert = uebergebe(f, p, std::move(werte[zuordnung[p]]), zurueck);
        variablen.push_back(wert.variable);
        vollstaendig = vollstaendig && wert.modell;
        modell->kinder.push_back(std::move(wert.modell));
    }
    uebernimmWirkung(f, variablen, a.stelle);
    Wert ergebnis = unbekannterWert(a.stelle);
    if (!f.gibtZurueck) {
        ergebnis.typ.art = TypArt::KEIN;
        modell->typ = ergebnis.typ;
    } else if (f.rueckgabe.art != TypArt::UNBEKANNT && (!f.wahl.offen || f.rueckgabe.art != TypArt::EINZELWERT)) {
        ergebnis.typ = f.rueckgabe;
        ergebnis.elementOffen = f.wahl.offen;
    }
    if (vollstaendig && ergebnis.typ.art != TypArt::UNBEKANNT) {
        ergebnis.modell = std::move(modell);
    } else if (endgueltig_) {
        ergebnis = fehlerwert(a.stelle);
    }
    schreibeZurueck(zurueck, ergebnis);
    return ergebnis;
}

/**
 * @brief Ordnet Argumente den Parametern zu: zuerst benannte, dann das n-te eines Typs dem n-ten Parameter dieses Typs, dann der Reihe nach.
 * @param f Funktion mit gleich vielen Parametern. @param a Aufruf. @param werte Ausgewertete Argumente. @param fehler Wird true nach einer Meldung.
 * @return Je Parameter die Nummer des Arguments.
 */
std::vector<std::size_t> Analyse::ordneZu(const FunktionInfo& f, const ast::Aufruf& a, const std::vector<Wert>& werte, bool& fehler) {
    const std::size_t n = werte.size();
    std::vector<std::size_t> zuordnung(n, n);
    std::vector<bool> vergeben(n, false);
    const auto nimm = [&](std::size_t parameter, std::size_t argument) {
        zuordnung[parameter] = argument;
        vergeben[argument] = true;
    };
    for (std::size_t i = 0; i < n; ++i) {
        const ast::Name& fuer = a.argumente[i].fuer;
        if (fuer.text.empty()) {
            continue;
        }
        const std::size_t punkt = fuer.text.rfind('.');
        const std::string name = punkt == std::string::npos ? fuer.text : fuer.text.substr(punkt + 1);
        const bool funktionPasst = punkt == std::string::npos || fuer.text.substr(0, punkt) == a.funktion.text;
        const auto p = std::find_if(f.parameter.begin(), f.parameter.end(), [&](VarId v) { return vars_[v].name == name; });
        if (p == f.parameter.end() || !funktionPasst) {
            melde(FEHLER_PARAMETER_UNBEKANNT, fuer.stelle,
                  {{"Funktionsname", a.funktion.text}, {"Name", funktionPasst ? name : fuer.text}});
            fehler = true;
            continue;
        }
        const auto nummer = static_cast<std::size_t>(p - f.parameter.begin());
        if (zuordnung[nummer] != n) {
            melde(FEHLER_PARAMETER_MEHRFACH_UEBERGEBEN, fuer.stelle, {{"Name", name}, {"Funktionsname", a.funktion.text}});
            fehler = true;
            continue;
        }
        nimm(nummer, i);
    }
    for (const bool nurGleicherTyp : {true, false}) {
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t p = 0; p < n && !vergeben[i]; ++p) {
                const bool passt = !vars_[f.parameter[p]].wahl.offen && vars_[f.parameter[p]].typ == werte[i].typ;
                if (zuordnung[p] == n && (passt || !nurGleicherTyp)) {
                    nimm(p, i);
                }
            }
        }
    }
    return zuordnung;
}

/**
 * @brief Wandelt ein Argument in den Typ seines Parameters um (REQ-SYN-07).
 *
 * Eine Variable mit dem Typ des Referenzparameters wird selbst übergeben. Jeder
 * andere Wert für einen Referenzparameter steht in einer Hilfsvariable; war er
 * eine Variable, die die Funktion ändern kann, wird er danach zurückgeschrieben.
 * @param f Funktion. @param parameter Nummer. @param wert Argument. @param zurueck Wird um das Nötige ergänzt.
 * @return Passender Wert; "variable" nennt bei Referenzen die übergebene Variable.
 */
Wert Analyse::uebergebe(const FunktionInfo& f, std::size_t parameter, Wert wert, std::vector<Rueckschreibung>& zurueck) {
    const VarInfo& p = vars_[f.parameter[parameter]];
    if (p.wahl.offen || p.typ.art == TypArt::FEHLER || wert.typ.art == TypArt::FEHLER || wert.typ.art == TypArt::UNBEKANNT) {
        wert.modell = nullptr;
        return wert;
    }
    if (p.istReferenz && wert.variable && wert.typ == p.typ) {
        wert.modell = modellVariable(*wert.variable);
        return wert;
    }
    const std::optional<VarId> quelle = p.istReferenz ? wert.variable : std::nullopt;
    const Quellposition stelle = wert.stelle;
    wert.variable.reset();
    const bool beideListen = wert.typ.art == TypArt::LISTE && p.typ.art == TypArt::LISTE;
    if (!beideListen && (p.typ.art != TypArt::EINZELWERT || wert.typ.art != TypArt::EINZELWERT)) {
        if (wert.typ != p.typ) {
            melde(FEHLER_TYP_NICHT_ERLAUBT, stelle, {{"Typ", typname(wert.typ)}, {"Erwartet", typname(p.typ)}});
            return fehlerwert(stelle);
        }
    } else if (wert.typ != p.typ) {
        const bool still = wert.typ.element == Wertart::GANZZAHL && p.typ.element == Wertart::KOMMAZAHL;
        if (wert.typ.element != p.typ.element && !still) {
            melde(WARNUNG_UEBERGABEWERT_UMGEWANDELT, stelle,
                  {{"Wert", anzeige(beideListen ? alsText(kopiere(wert)) : kopiere(wert))},
                   {"Parametername", p.name},
                   {"Typ des Übergabewerts", typname(wert.typ)},
                   {"Typ des Parameters", typname(p.typ)}});
        }
        wert = beideListen ? wandleListe(std::move(wert), p.typ.element, p.name, true)
                           : wandle(std::move(wert), p.typ.element, p.name, true);
    }
    if ((!p.istReferenz && !beideListen) || wert.typ.art == TypArt::FEHLER || !wert.modell) {
        return wert;
    }
    // Auch umgewandelte Listen brauchen je Parameter eine eigene Variable, weil alle Argumente vor dem Aufruf entstehen.
    const auto schon = std::find_if(zurueck.begin(), zurueck.end(), [&](const Rueckschreibung& r) {
        return r.variable == quelle && vars_[r.hilfsvariable].typ == p.typ;
    });
    VarId v = 0;
    if (schon != zurueck.end()) {   // Dieselbe Variable für zwei Referenzparameter: Beide meinen dasselbe.
        v = schon->hilfsvariable;
    } else {
        v = hilfsvariable(kontextknoten(), "#Argument" + std::to_string(f.id) + "." + std::to_string(parameter), p.typ);
        if (p.typ.art != TypArt::EINZELWERT) {
            emittiere(MAnweisungArt::ANLEGEN).variable = v;
        }
        haengeAn(MAnweisungArt::ZUWEISEN, modellVariable(v), std::move(wert.modell));
        setzeInhalt(v, nullptr);
        if (quelle && f.wirkung.geschrieben.contains(f.parameter[parameter])) {
            zurueck.push_back({*quelle, v, stelle});
        }
    }
    wert.modell = modellVariable(v);
    wert.variable = p.istReferenz ? std::optional<VarId>(v) : std::nullopt;
    return wert;
}

/**
 * @brief Gibt Variablen nach einem Aufruf den Wert ihres Referenzparameters, umgewandelt in ihren Typ (REQ-SYN-02).
 * @param zurueck Betroffene Variablen; ist keine dabei, geschieht nichts.
 * @param ergebnis Aufruf; wird vorher ausgeführt und liest danach eine Hilfsvariable, damit "merkt sich" zuletzt schreibt.
 */
void Analyse::schreibeZurueck(const std::vector<Rueckschreibung>& zurueck, Wert& ergebnis) {
    if (zurueck.empty()) {
        return;
    }
    if (ergebnis.modell && ergebnis.typ.art == TypArt::KEIN) {
        emittiere(MAnweisungArt::AUSWERTEN).wert = std::move(ergebnis.modell);
    } else if (ergebnis.modell) {
        const VarId v = hilfsvariable(kontextknoten(), "#Rückgabe " + typname(ergebnis.typ), ergebnis.typ);
        if (ergebnis.typ.art != TypArt::EINZELWERT) {
            emittiere(MAnweisungArt::ANLEGEN).variable = v;
        }
        haengeAn(MAnweisungArt::ZUWEISEN, modellVariable(v), std::move(ergebnis.modell));
        ergebnis.modell = modellVariable(v);
    }
    for (const Rueckschreibung& r : zurueck) {
        Ziel ziel;
        ziel.art = Ziel::Art::VARIABLE;
        ziel.variable = r.variable;
        ziel.stelle = r.stelle;
        ziel.name = vars_[r.variable].name;
        weiseZu(ziel, liesVariable(r.hilfsvariable, r.stelle, false));
    }
}

/** @brief Überträgt die Wirkungen eines Aufrufs auf den aktuellen Zustand. @param f Funktion. @param argumente Je Parameter die übergebene Variable; nullopt bei Werten. @param stelle Stelle des Aufrufs. */
void Analyse::uebernimmWirkung(const FunktionInfo& f, const std::vector<std::optional<VarId>>& argumente, Quellposition stelle) {
    Wirkung hier;
    hier.listen = f.wirkung.listen;
    hier.verweise = f.wirkung.verweise;
    for (const VarId v : f.wirkung.geschrieben) {
        if (vars_[v].istGlobal) {
            hier.geschrieben.insert(v);
            continue;
        }
        const auto p = std::find(f.parameter.begin(), f.parameter.end(), v);
        if (p != f.parameter.end()) {
            if (const std::optional<VarId>& argument = argumente[static_cast<std::size_t>(p - f.parameter.begin())]) {
                hier.geschrieben.insert(*argument);
            }
        }
    }
    for (const VarId v : hier.geschrieben) {
        merkeSchreiben(v, stelle);
    }
    for (Wirkung* w : senken_) {
        w->listen = w->listen || hier.listen;
        w->verweise = w->verweise || hier.verweise;
    }
    wendeWirkungAn(hier);
}

/**
 * @brief Prüft, ob vor einem eigenen Aufruf eine Bedingung steht, die ihn beenden kann (REQ-SYN-07).
 *
 * Verlangt wird eine Variable, die davor verändert wurde, in der Bedingung
 * einer Wenn-Verzweigung vorkam und als Argument übergeben wird. Annahme: Eine
 * Rechnung nur im Argument ("<N - 1>") ist keine Veränderung.
 * @param f Aktuelle Funktion. @param a Aufruf.
 */
void Analyse::pruefeRekursion(const FunktionInfo& f, const ast::Aufruf& a) {
    std::vector<VarId> uebergeben;
    for (const ast::Argument& argument : a.argumente) {
        sammleVariablen(argument.wert.get(), uebergeben);
    }
    if (std::none_of(uebergeben.begin(), uebergeben.end(),
                     [this](VarId v) { return k_.veraendert.contains(v) && k_.inBedingung.contains(v); })) {
        melde(FEHLER_REKURSION_OHNE_ENDE, a.stelle, {{"Name", f.knoten->name.text}});
    }
}

} // namespace deutsch::semantik

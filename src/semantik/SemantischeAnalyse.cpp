/**
 * @file SemantischeAnalyse.cpp
 * @brief Ablauf der Analyse: Durchläufe, Module und Aufbau des Modells.
 */
#include "deutsch/semantik/SemantischeAnalyse.hpp"

#include <algorithm>
#include <string>
#include <utility>

#include "Analyse.hpp"

namespace deutsch::semantik {

/** @brief Prüft das ganze Programm und löst es in ein Modell auf. @param graph Module. @param quellen Quellverwaltung. @param sammler Erhält die Meldungen. @return Modell, nie nullptr. */
std::unique_ptr<Modell> analysiere(const module::Modulgraph& graph, const quelle::Quellverwaltung& quellen,
                                   diagnose::DiagnoseSammler& sammler) {
    return Analyse(graph, quellen, sammler).fuehreAus();
}

/** @brief Übersetzt die Rechenart des AST. @param op Operation. @return Operation der Laufzeit. */
deu::Rechenart rechenart(ast::Rechenart op) {
    switch (op) {
    case ast::Rechenart::SUMME: return deu::Rechenart::SUMME;
    case ast::Rechenart::DIFFERENZ: return deu::Rechenart::DIFFERENZ;
    case ast::Rechenart::PRODUKT: return deu::Rechenart::PRODUKT;
    case ast::Rechenart::QUOTIENT: break;
    }
    return deu::Rechenart::QUOTIENT;
}

/** @brief Liefert den Ergebnisplatz einer Operation. @param op Operation. @return 1 bis 4. */
std::size_t ergebnisplatz(deu::Rechenart op) {
    return static_cast<std::size_t>(op) + 1;
}

/** @brief Nimmt Wirkungen auf. @param andere Weitere Wirkungen. @return true, wenn etwas neu ist. */
bool Wirkung::vereinige(const Wirkung& andere) {
    const std::size_t vorher = geschrieben.size();
    geschrieben.insert(andere.geschrieben.begin(), andere.geschrieben.end());
    const bool neu = geschrieben.size() != vorher || (andere.listen && !listen) || (andere.verweise && !verweise);
    listen = listen || andere.listen;
    verweise = verweise || andere.verweise;
    return neu;
}

/** @brief Bereitet die Analyse vor. @param graph Module. @param quellen Quellverwaltung. @param sammler Erhält die Meldungen; alle müssen länger leben als das Objekt. */
Analyse::Analyse(const module::Modulgraph& graph, const quelle::Quellverwaltung& quellen,
                 diagnose::DiagnoseSammler& sammler)
    : graph_(graph), quellen_(quellen), sammler_(sammler) {}

/** @brief Führt alle Durchläufe aus. @return Modell. */
std::unique_ptr<Modell> Analyse::fuehreAus() {
    auto modell = std::make_unique<Modell>();
    modell->hauptprogramm.rueckgabe.art = TypArt::KEIN;
    if (graph_.module.empty()) {
        return modell;
    }
    module_.resize(graph_.module.size());
    for (std::size_t i = 0; i < graph_.module.size(); ++i) {
        sammleDefinitionen(i);
    }
    ermittle();
    durchlauf(true);
    for (std::size_t i = 0; i < graph_.module.size(); ++i) {
        pruefeParameterGegenBibliotheken(i);
    }
    baueModell(*modell);
    return modell;
}

/**
 * @brief Merkt sich alle Funktionen, Strukturen und Einbindungen auf oberster Ebene eines Moduls.
 * @param modul Modul. Bei Bibliotheken zählt nur der Teil vor dem Marker (REQ-MOD-06).
 */
void Analyse::sammleDefinitionen(std::size_t modul) {
    ModulInfo& info = module_[modul];
    bool nachMarker = false;
    for (const ast::AnweisungPtr& a : graph_.module[modul].programm->anweisungen) {
        if (a->art == ast::AnweisungsArt::PROGRAMMENDE) {
            return;
        }
        if (a->art == ast::AnweisungsArt::EINSTIEGSPUNKT) {
            if (modul != 0) {
                return;
            }
            nachMarker = true;
        } else if (a->art == ast::AnweisungsArt::MODUL_IMPORT) {
            info.eingebunden.insert(ast::als<ast::ModulImport>(*a).modul.text);
        } else if (a->art == ast::AnweisungsArt::STRUKTUR_DEFINITION) {
            const auto& definition = ast::als<ast::StrukturDefinition>(*a);
            auto s = std::make_unique<StrukturInfo>();
            s->typ = std::make_unique<Strukturtyp>();
            s->typ->name = definition.name.text;
            s->typ->datei = graph_.module[modul].datei;
            for (const ast::Name& feld : definition.felder) {
                s->typ->felder.push_back({feld.text, Wertart::TEXT});
                s->wahl.emplace_back();
            }
            s->modul = modul;
            s->exportiert = !nachMarker;
            s->knoten = &definition;
            info.strukturen.try_emplace(definition.name.text, s.get());
            strukturen_.push_back(std::move(s));
        } else if (a->art == ast::AnweisungsArt::FUNKTIONSDEFINITION) {
            const auto& definition = ast::als<ast::Funktionsdefinition>(*a);
            auto f = std::make_unique<FunktionInfo>();
            f->knoten = &definition;
            f->modul = modul;
            f->id = static_cast<FunktionId>(funktionen_.size());
            f->exportiert = !nachMarker;
            for (const ast::AnweisungPtr& b : definition.koerper) {
                if (b->art == ast::AnweisungsArt::PARAMETER_DEKLARATION) {
                    for (const ast::Parameter& p : ast::als<ast::ParameterDeklaration>(*b).parameter) {
                        f->deklariert.push_back(&p);
                    }
                }
            }
            std::vector<FunktionInfo*>& gleiche = info.funktionen[definition.name.text];
            f->gueltig = std::none_of(gleiche.begin(), gleiche.end(), [&f](const FunktionInfo* g) {
                return g->deklariert.size() == f->deklariert.size();
            });
            gleiche.push_back(f.get());
            funktionen_.push_back(std::move(f));
        }
    }
}

/**
 * @brief Wiederholt Durchläufe ohne Meldungen, bis alle Typen feststehen (REQ-SYN-01, Backtracking).
 *
 * Zuerst ohne bekannte Werte, bis die Schreibmengen der Schleifen und
 * Funktionen stabil sind; erst dann dürfen Werte zu Typen beitragen. Bei
 * Stillstand erhalten Variablen ohne offene Zuweisung ihren Vorgabetyp, danach
 * zählen Zuweisungen mit nicht bestimmbarem Typ nicht mehr mit.
 */
void Analyse::ermittle() {
    for (;;) {
        geaendert_ = false;
        durchlauf(false);
        if (geaendert_) {
            gelockert_ = false;
            continue;
        }
        if (!konstanten_) {
            konstanten_ = true;
            continue;
        }
        const Vorgaben vorgaben = setzeVorgaben(gelockert_);
        if (vorgaben == Vorgaben::ALLES_FEST) {
            return;
        }
        gelockert_ = vorgaben == Vorgaben::BLOCKIERT;
    }
}

/**
 * @brief Gibt offenen Variablen, Feldern und Rückgaben ihren Vorgabetyp (REQ-SYN-01).
 * @param alle true: auch solchen, deren Zuweisung noch von Unbekanntem abhängt.
 * @return Ob etwas offen war und gesetzt wurde.
 */
Analyse::Vorgaben Analyse::setzeVorgaben(bool alle) {
    Vorgaben ergebnis = Vorgaben::ALLES_FEST;
    const auto setze = [&](Artwahl& wahl) {
        if (!wahl.offen) {
            return false;
        }
        if (!alle && wahl.blockiert == lauf_) {
            ergebnis = ergebnis == Vorgaben::GESETZT ? ergebnis : Vorgaben::BLOCKIERT;
            return false;
        }
        wahl.offen = false;
        ergebnis = Vorgaben::GESETZT;
        return true;
    };
    for (VarInfo& v : vars_) {
        if (setze(v.wahl)) {
            v.typ.art = v.typ.art == TypArt::UNBEKANNT ? TypArt::EINZELWERT : v.typ.art;
            v.typ.element = v.wahl.vorgabeZahl ? Wertart::KOMMAZAHL : Wertart::TEXT;
        }
    }
    for (const auto& s : strukturen_) {
        for (std::size_t i = 0; i < s->wahl.size(); ++i) {
            if (setze(s->wahl[i])) {
                s->typ->felder[i].art = s->wahl[i].vorgabeZahl ? Wertart::KOMMAZAHL : Wertart::TEXT;
            }
        }
    }
    for (const auto& f : funktionen_) {
        if (f->gibtZurueck && setze(f->wahl)) {
            f->rueckgabe = f->rueckgabe.art == TypArt::UNBEKANNT ? einzelwert(Wertart::TEXT) : f->rueckgabe;
        }
    }
    return ergebnis;
}

/** @brief Analysiert alle Module einmal. @param endgueltig true: mit Meldungen, für das Modell. */
void Analyse::durchlauf(bool endgueltig) {
    ++lauf_;
    endgueltig_ = endgueltig;
    gelockert_ = gelockert_ || endgueltig;
    globale_.clear();
    modellfunktionen_.clear();
    modellfunktionen_.resize(funktionen_.size());
    hauptRuft_.clear();
    hauptZufall_ = false;
    naechstesObjekt_ = 0;
    for (const auto& f : funktionen_) {
        f->ruft.clear();
        f->zufall = false;
    }
    for (const std::size_t modul : graph_.reihenfolge) {
        verarbeiteModul(modul);
    }
}

/** @brief Analysiert die oberste Ebene eines Moduls samt seiner Funktionen. @param modul Modul. */
void Analyse::verarbeiteModul(std::size_t modul) {
    const ast::Programm& programm = *graph_.module[modul].programm;
    modul_ = modul;
    nachMarker_ = false;
    k_ = Kontext{};
    senken_.clear();
    dies_ = nullptr;
    partner_ = nullptr;
    betreteBereich(&programm);
    MBlock koerper = block(programm.anweisungen, &programm, false);
    stelleKopfVoran(koerper);
    if (modul == 0) {   // Top-Level-Code von Bibliotheken wird nie ausgeführt (REQ-MOD-08).
        hauptprogramm_ = Funktion{};
        hauptprogramm_.name = graph_.module[modul].name;
        hauptprogramm_.lokale = k_.lokale;
        hauptprogramm_.rueckgabe.art = TypArt::KEIN;
        hauptprogramm_.koerper = std::move(koerper);
    }
    k_ = Kontext{};
}

/** @brief Meldet etwas, aber nur im letzten Durchlauf. @param vorlage Makro. @param stelle Stelle. @param argumente Platzhalter. */
void Analyse::melde(std::string_view vorlage, Quellposition stelle, const diagnose::Argumente& argumente) {
    if (endgueltig_ && stumm_ == 0) {
        sammler_.melde(vorlage, stelle, argumente);
    }
}

/** @brief Wie melde, aber auch mehrfach bei gleichem Text, wenn mehrere Werte derselben Anweisung betroffen sind. @param vorlage Makro. @param stelle Stelle. @param argumente Platzhalter. */
void Analyse::meldeJeWert(std::string_view vorlage, Quellposition stelle, const diagnose::Argumente& argumente) {
    if (endgueltig_ && stumm_ == 0) {
        sammler_.meldeAuchGleiche(vorlage, stelle, argumente);
    }
}

/**
 * @brief Prüft, ob ein benanntes Argument "für Zug.Hallo" mit "Zug.Hallo" einer Bibliothek verwechselt werden kann (REQ-SYN-07).
 * @param modul Modul, das die Bibliotheken einbindet.
 */
void Analyse::pruefeParameterGegenBibliotheken(std::size_t modul) {
    for (const module::Einbindung& e : graph_.module[modul].einbindungen) {
        const auto gleichnamig = module_[modul].funktionen.find(e.name);
        if (gleichnamig == module_[modul].funktionen.end()) {
            continue;
        }
        for (const FunktionInfo* f : gleichnamig->second) {
            for (std::size_t i = 0; i < f->parameter.size(); ++i) {
                const std::string& name = vars_[f->parameter[i]].name;
                const auto treffer = module_[e.ziel].funktionen.find(name);
                if (treffer == module_[e.ziel].funktionen.end() || !treffer->second.front()->exportiert) {
                    continue;
                }
                // "<Funktionsname>" steht zweimal in der Vorlage, setzeEin ersetzt gleiche Platzhalter aber
                // gleich. Der zweite wird deshalb zusammen mit dem Text vor ihm ersetzt.
                melde(FEHLER_FUNKTION_NICHT_VON_PARAMETER_UNTERSCHEIDBAR, f->deklariert[i]->name.stelle,
                      {{"Parametername>' von der Funktion '<Funktionsname", name + "' von der Funktion '" + e.name},
                       {"Funktionsname", name},
                       {"Bibliothekname", e.name},
                       {"Zeile der Funktion", std::to_string(treffer->second.front()->knoten->stelle.zeile)}});
            }
        }
    }
}

/** @brief Prüft, ob das Hauptprogramm eine Zufallsanweisung erreichen kann (REQ-SEM-03). @return true bei einer erreichbaren Zufallsanweisung. */
bool Analyse::istZufallErreichbar() const {
    if (hauptZufall_) {
        return true;
    }
    std::set<const FunktionInfo*> besucht = hauptRuft_;
    std::vector<const FunktionInfo*> offen(besucht.begin(), besucht.end());
    while (!offen.empty()) {
        const FunktionInfo* f = offen.back();
        offen.pop_back();
        if (f->zufall) {
            return true;
        }
        for (const FunktionInfo* g : f->ruft) {
            if (besucht.insert(g).second) {
                offen.push_back(g);
            }
        }
    }
    return false;
}

/** @brief Füllt das Modell mit dem Ergebnis des letzten Durchlaufs. @param modell Leeres Modell. */
void Analyse::baueModell(Modell& modell) {
    modell.brauchtWerteArrays = istZufallErreichbar();
    for (const VarInfo& v : vars_) {
        modell.variablen.push_back({v.name, v.typ, v.istGlobal, v.istReferenz});
    }
    modell.globale = globale_;
    modell.funktionen = std::move(modellfunktionen_);
    modell.hauptprogramm = std::move(hauptprogramm_);
    for (auto& s : strukturen_) {
        modell.strukturen.push_back(std::move(s->typ));
    }
}

} // namespace deutsch::semantik

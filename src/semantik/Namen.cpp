/**
 * @file Namen.cpp
 * @brief Gültigkeitsbereiche, Namen, Subjekte und der bekannte Zustand der Variablen.
 */
#include <algorithm>

#include "Analyse.hpp"
#include "deutsch/lexer/Wortschatz.hpp"

namespace deutsch::semantik {
namespace {

/** @brief Ab dieser Nummer liegen Listenobjekte, die während der Analyse entstehen; darunter das ursprüngliche Objekt je Variable. */
constexpr std::uint32_t NEUE_OBJEKTE = 1U << 30U;

/** @brief Verbindet zwei Wahrscheinlichkeiten an einer Zusammenführung. @param a Erster Weg. @param b Zweiter Weg. @return Gemeinsame Aussage. */
Sicher verbinde(Sicher a, Sicher b) {
    return a == b ? a : Sicher::VIELLEICHT;
}

/** @brief Vermerkt, dass der erste Durchgang einer Schleife diese Stelle nicht sicher erreicht. @param zustand Zustand. */
void verunsichere(Zustand& zustand) {
    std::vector<VarId> betroffen;
    zustand.variablen.besuche([&betroffen](VarId v, const VarZustand& z) {
        if (z.ersterDurchgang && z.belegt == Sicher::NIE) {
            betroffen.push_back(v);
        }
    });
    for (const VarId v : betroffen) {
        if (VarZustand* const z = zustand.variablen.findeAenderbar(v)) {
            z->belegt = Sicher::VIELLEICHT;
        }
    }
}

/** @brief Vergisst die Inhalte aller Listenobjekte. @param zustand Zustand. */
void vergissListen(Zustand& zustand) {
    zustand.listen.wandleAlle([](const InhaltPtr& inhalt) { return inhalt ? std::optional<InhaltPtr>(nullptr) : std::nullopt; });
}

/** @brief Behält nur gleiche Werte. @param a Wert. @param b Wert. @return Wert oder nullopt. */
OptKonst gemeinsam(const OptKonst& a, const OptKonst& b) {
    return a && b && gleich(*a, *b) ? a : std::nullopt;
}

/** @brief Behält nur gleiche Elemente. @param a Inhalt. @param b Inhalt. @return Inhalt oder nullptr bei verschiedener Größe. */
InhaltPtr gemeinsam(const InhaltPtr& a, const InhaltPtr& b) {
    if (a == b || !a || !b || a->size() != b->size()) {
        return a == b ? a : nullptr;
    }
    auto ergebnis = std::make_shared<Inhalt>(a->size());
    for (std::size_t i = 0; i < a->size(); ++i) {
        (*ergebnis)[i] = gemeinsam((*a)[i], (*b)[i]);
    }
    return ergebnis;
}

} // namespace

/** @brief Löst "Bibliothek.Name" auf (REQ-MOD-05, REQ-MOD-10). @param name Name mit Punkt. @param artname "Funktion", "Struktur" oder "Variable" für die Meldung. @return Modul und Name; STILL, wenn der Fehler schon gemeldet ist. */
Analyse::Aufgeloest Analyse::loeseBibliothekAuf(const ast::Name& name, const char* artname) {
    const std::size_t punkt = name.text.find('.');
    const std::string bibliothek = name.text.substr(0, punkt);
    const std::vector<module::Einbindung>& einbindungen = graph_.module[modul_].einbindungen;
    const auto e = std::find_if(einbindungen.begin(), einbindungen.end(),
                                [&bibliothek](const module::Einbindung& x) { return x.name == bibliothek; });
    if (e == einbindungen.end()) {
        // Eine Einbindung, die es nicht in den Graphen geschafft hat, ist schon gemeldet.
        if (!module_[modul_].eingebunden.contains(bibliothek)) {
            melde(FEHLER_BIBLIOTHEK_NICHT_EINGEBUNDEN, name.stelle, {{"Bibliothekname", bibliothek}});
        }
        return {Aufgeloest::Art::STILL, 0, {}};
    }
    const std::string rest = name.text.substr(punkt + 1);
    if (rest.find('.') != std::string::npos) {
        melde(FEHLER_AUFRUF_UEBER_ZYKLUS, name.stelle,
              {{"Funktion/Struktur/Variable", artname},
               {"Name der Funktion/Struktur/Variable", name.text.substr(name.text.rfind('.') + 1)}});
        return {Aufgeloest::Art::STILL, 0, {}};
    }
    return {Aufgeloest::Art::GEFUNDEN, e->ziel, rest};
}

/** @brief Sucht eine sichtbare Variable der eigenen Datei. @param name Name ohne Punkt. @return Variable oder nullopt. */
std::optional<VarId> Analyse::sucheVariable(std::string_view name) const {
    for (auto b = k_.bereiche.rbegin(); b != k_.bereiche.rend(); ++b) {
        if (const auto v = b->namen.find(name); v != b->namen.end()) {
            return v->second;
        }
    }
    return std::nullopt;
}

/** @brief Sucht eine Variable, auch qualifiziert. @param name Name. @param gemeldet Wird true, wenn schon ein Fehler gemeldet ist. @return Variable oder nullopt. */
std::optional<VarId> Analyse::findeVariable(const ast::Name& name, bool& gemeldet) {
    gemeldet = false;
    std::optional<VarId> v;
    if (name.text.find('.') == std::string::npos) {
        v = sucheVariable(name.text);
    } else {
        const Aufgeloest a = loeseBibliothekAuf(name, "Variable");
        gemeldet = a.art != Aufgeloest::Art::GEFUNDEN;
        if (!gemeldet) {
            const ModulInfo& m = module_[a.modul];
            const auto treffer = m.globale.find(a.name);
            if (treffer != m.globale.end() && m.exporte.contains(treffer->second)) {
                v = treffer->second;
            }
        }
    }
    if (v) {
        erwaehne(*v);
    }
    return v;
}

/** @brief Sucht eine Variable, die es geben muss. @param name Name. @return Variable oder nullopt nach einer Meldung. */
std::optional<VarId> Analyse::verlangeVariable(const ast::Name& name) {
    bool gemeldet = false;
    const std::optional<VarId> v = findeVariable(name, gemeldet);
    if (!v && !gemeldet) {
        melde(FEHLER_NICHT_EXISTIERENDE_VARIABLE, name.stelle);
    }
    return v;
}

/** @brief Findet die Variable in "Pauls Alter" bzw. "Alter von Paul" (REQ-LEX-09). @param feld Feldzugriff. @return Variable oder nullopt nach einer Meldung. */
std::optional<VarId> Analyse::findeBesitzer(const ast::FeldAusdruck& feld) {
    if (feld.istGenitiv && feld.besitzer.text.size() > 1 && feld.besitzer.text.back() == 's') {
        ast::Name ohne = feld.besitzer;
        ohne.text.pop_back();
        bool gemeldet = false;
        ++stumm_;
        const std::optional<VarId> v = findeVariable(ohne, gemeldet);
        --stumm_;
        if (v) {
            return v;
        }
    }
    return verlangeVariable(feld.besitzer);
}

/** @brief Meldet reservierte Wörter als Name (REQ-LEX-01). @param name Name. @param verwendung "Variable", "Funktion" oder "Struktur". @return true, wenn der Name erlaubt ist. */
bool Analyse::pruefeName(const ast::Name& name, const char* verwendung) {
    const std::optional<lexer::Wortart> art = lexer::reservierteWortart(name.text);
    if (!art) {
        return true;
    }
    if (*art == lexer::Wortart::ARTIKEL) {
        melde(FEHLER_VERBOTENER_ARTIKEL_ALS_NAME, name.stelle,
              {{"Name", name.text}, {"Variable/Funktion/Struktur", verwendung}});
        return false;
    }
    const char* wortart = *art == lexer::Wortart::WERTNOMEN         ? "Wertnomen"
                          : *art == lexer::Wortart::SCHLUESSELNOMEN ? "Schlüsselnomen"
                          : *art == lexer::Wortart::PRONOMEN        ? "Pronomen"
                                                                    : "Schlüsselwort";
    melde(FEHLER_VERBOTENES_WORT_ALS_NAME, name.stelle,
          {{"Schlüsselnomen/Wertnomen/Pronomen/Schlüsselwort", wortart},
           {"Name", name.text},
           {"Variable/Funktion/Struktur", verwendung}});
    return false;
}

/** @brief Gibt an, ob gerade außerhalb jeder Funktion und jedes Blocks gearbeitet wird. @return true auf oberster Ebene. */
bool Analyse::istObersteEbene() const {
    return k_.funktion == nullptr && k_.bereiche.size() == 1;
}

/** @brief Gibt an, ob ein noch unbekannter Typ offen bleiben muss. @return true in der Ermittlung vor der Lockerung. */
bool Analyse::streng() const {
    return !endgueltig_ && !gelockert_;
}

/** @brief Legt eine noch nicht sichtbare Variable im innersten Bereich an. @param name Name ohne Punkt. @return Variable. */
VarId Analyse::legeAn(const ast::Name& name) {
    pruefeName(name, "Variable");
    const ModulInfo& m = module_[modul_];
    const bool global = istObersteEbene();
    if (m.funktionen.contains(name.text)) {
        melde(FEHLER_NAME_MEHRFACH_VERWENDET, name.stelle, {{"Name", name.text}, {"Variable/Funktion/Struktur", "Funktion"}});
    } else if (m.strukturen.contains(name.text)) {
        melde(FEHLER_NAME_MEHRFACH_VERWENDET, name.stelle, {{"Name", name.text}, {"Variable/Funktion/Struktur", "Struktur"}});
    }
    if (!global && m.globale.contains(name.text)) {
        melde(FEHLER_TOP_LEVEL_VARIABLE_ERNEUT_DEFINIERT, name.stelle);
    }
    if (sucheVariable(name.text + "s")) {
        melde(FEHLER_GENITIV_NAME_OHNE_S_ANGELEGT, name.stelle, {{"Name", name.text}});
    } else if (name.text.size() > 1 && name.text.back() == 's') {
        const std::string ohne = name.text.substr(0, name.text.size() - 1);
        if (sucheVariable(ohne)) {
            melde(FEHLER_GENITIV_NAME_MIT_S_ANGELEGT, name.stelle, {{"Name", ohne}});
        }
    }
    const VarId v = registriere(k_.bereiche.back().knoten, name.text, global);
    Bereich& bereich = k_.bereiche.back();
    bereich.namen.emplace(name.text, v);
    bereich.reihenfolge.push_back(v);
    if (global) {
        globale_.push_back(v);
        ModulInfo& modul = module_[modul_];
        modul.globale.emplace(name.text, v);
        if (!nachMarker_ && modul.exporte.insert(v).second) {
            geaendert_ = true;
        }
    } else {
        k_.lokale.push_back(v);
    }
    k_.zustand.variablen.loesche(v);
    VarZustand z = vorgabezustand(v);
    z.belegt = Sicher::NIE;
    if (konstanten_ && !vars_[v].wahl.offen && vars_[v].typ.art == TypArt::EINZELWERT) {
        z.wert = standardwert(vars_[v].typ.element);
    }
    z.inhalt = standardinhalt(vars_[v].typ);
    k_.zustand.variablen.setze(v, std::move(z));
    neuesListenobjekt(v, std::make_shared<Inhalt>());
    erwaehne(v);
    return v;
}

/** @brief Liefert die über alle Durchläufe gleiche Nummer einer Variable. @param knoten Bereich. @param name Name. @param global Top-Level-Variable. @return Variable. */
VarId Analyse::registriere(const void* knoten, const std::string& name, bool global) {
    const auto [stelle, neu] = ids_.try_emplace({knoten, name}, static_cast<VarId>(vars_.size()));
    if (neu) {
        VarInfo v;
        v.name = name;
        v.istGlobal = global;
        v.funktion = k_.funktion;
        vars_.push_back(std::move(v));
        geaendert_ = true;
    }
    return stelle->second;
}

/** @brief Liefert eine lokale Hilfsvariable. @param knoten Knoten, zu dem sie gehört. @param name Kennzeichen, beginnt mit "#". @param typ Fester Typ. @return Variable. */
VarId Analyse::hilfsvariable(const void* knoten, const std::string& name, Typ typ) {
    const VarId v = registriere(knoten, name, false);
    vars_[v].typ = typ;
    vars_[v].wahl.offen = false;
    vars_[v].istHilfsvariable = true;
    if (std::find(k_.lokale.begin(), k_.lokale.end(), v) == k_.lokale.end()) {
        k_.lokale.push_back(v);
    }
    return v;
}

/** @brief Liefert den Knoten der aktuellen Funktion bzw. Datei. @return Knoten. */
const void* Analyse::kontextknoten() const {
    return k_.funktion != nullptr ? static_cast<const void*>(k_.funktion->knoten)
                                  : static_cast<const void*>(graph_.module[modul_].programm);
}

/** @brief Liefert den Bedarf an Ergebnisvariablen der aktuellen Funktion bzw. Datei. @return Bedarf je Platz. */
std::array<Ergebnisbedarf, ANZAHL_ERGEBNISSE>& Analyse::bedarf() {
    return k_.funktion != nullptr ? k_.funktion->bedarf : module_[modul_].bedarf;
}

/** @brief Stellt die Anlage aller Merker vor einen Funktionskörper. @param koerper Körper. */
void Analyse::stelleKopfVoran(MBlock& koerper) {
    MBlock kopf;
    for (const VarId v : k_.merker) {
        auto a = std::make_unique<MAnweisung>();
        a->art = MAnweisungArt::ANLEGEN;
        a->variable = v;
        kopf.push_back(std::move(a));
    }
    koerper.insert(koerper.begin(), std::make_move_iterator(kopf.begin()), std::make_move_iterator(kopf.end()));
}

/** @brief Öffnet einen Gültigkeitsbereich. @param knoten Kennzeichnet ihn über alle Durchläufe. */
void Analyse::betreteBereich(const void* knoten) {
    k_.bereiche.push_back({knoten, {}, {}});
}

/** @brief Schließt den innersten Gültigkeitsbereich und vergisst seine Variablen. */
void Analyse::verlasseBereich() {
    for (const VarId v : k_.bereiche.back().reihenfolge) {
        k_.zustand.variablen.loesche(v);
    }
    k_.bereiche.pop_back();
}

/** @brief Merkt eine im aktuellen Satz genannte Variable für "die zwei" (REQ-LEX-09). @param variable Variable. */
void Analyse::erwaehne(VarId variable) {
    if (k_.erwaehnt.empty()) {
        return;
    }
    auto& saetze = k_.erwaehnt.back();
    if (saetze.empty() || saetze.back().first != satz_) {
        saetze.push_back({satz_, {}});
    }
    std::vector<VarId>& namen = saetze.back().second;
    if (std::find(namen.begin(), namen.end(), variable) == namen.end()) {
        namen.push_back(variable);
    }
}

/** @brief Prüft, ob ein Name im Funktionskörper die Funktion selbst meint; dann steht er für ihr Ergebnis. @param name Name. @return true beim Namen der aktuellen Funktion. */
bool Analyse::istFunktionsname(const ast::Name& name) const {
    return k_.funktion != nullptr && k_.funktion->knoten->name.text == name.text && !sucheVariable(name.text);
}

/** @brief Löst einen Namen als Ziel auf. @param name Name. @param anlegen true: Eine unbekannte Variable wird angelegt (REQ-SYN-09). @return Ziel; FEHLER nach einer Meldung. */
Ziel Analyse::zielVariable(const ast::Name& name, bool anlegen) {
    Ziel z;
    z.stelle = name.stelle;
    z.name = name.text;
    if (istFunktionsname(name)) {
        z.art = Ziel::Art::NUR_ERGEBNIS;
        return z;
    }
    bool gemeldet = false;
    std::optional<VarId> v = findeVariable(name, gemeldet);
    if (!v && !gemeldet && anlegen && name.text.find('.') == std::string::npos) {
        v = legeAn(name);
        z.neu = true;
    } else if (!v && !gemeldet) {
        melde(FEHLER_NICHT_EXISTIERENDE_VARIABLE, name.stelle);
    }
    if (v) {
        z.art = Ziel::Art::VARIABLE;
        z.variable = *v;
    }
    return z;
}

/** @brief Löst ein Element oder Feld als Ziel auf (EBNF element_ref). @param element ELEMENT oder FELD. @return Ziel; FEHLER nach einer Meldung. */
Ziel Analyse::zielElement(const ast::Ausdruck& element) {
    Ziel z;
    z.stelle = element.stelle;
    if (element.art == ast::AusdrucksArt::FELD) {
        const auto& f = ast::als<ast::FeldAusdruck>(element);
        const std::optional<VarId> v = findeBesitzer(f);
        if (!v) {
            return z;
        }
        z.art = Ziel::Art::VARIABLE;
        z.variable = *v;
        z.name = f.besitzer.text;
        return mitNomen(z, f.feld.text, f.feld.stelle);
    }
    const auto& e = ast::als<ast::ElementAusdruck>(element);
    std::optional<VarId> v;
    z.name = e.behaelter.text;
    Quellposition stelle = e.behaelter.stelle;
    if (e.behaelter.text.empty()) {   // Plural-Subjekt: gemeint ist das Element des gerade ausgegebenen Subjekts.
        stelle = element.stelle;
        const std::optional<Ziel> bezug = bezugsziel(subjektnummer_, "Element", stelle);
        if (bezug && bezug->art == Ziel::Art::VARIABLE) {
            v = bezug->variable;
            z.name = vars_[*v].name;
        }
    } else {
        v = verlangeVariable(e.behaelter);
    }
    if (!v) {
        return z;
    }
    z.variable = *v;
    const Typ& typ = vars_[*v].typ;
    if (typ.art == TypArt::UNBEKANNT) {
        return z;
    }
    if (e.worin == ast::ElementArt::STRUKTUR) {
        if (typ.art != TypArt::STRUKTUR) {
            melde(FEHLER_KEINE_STRUKTUR, stelle, {{"Name", z.name}});
            return z;
        }
        const std::optional<std::uint32_t> nummer = feldnummer(typ, e.feld.text);
        if (!nummer) {
            melde(FEHLER_FELD_UNBEKANNT, e.feld.stelle, {{"Strukturname", typ.struktur->name}, {"Name", e.feld.text}});
            return z;
        }
        z.art = Ziel::Art::FELD;
        z.feld = *nummer;
        return z;
    }
    z.position = e.position.get();
    z.zeile = e.zeile.get();
    if (e.worin == ast::ElementArt::LISTE) {
        if (typ.art != TypArt::LISTE) {
            melde(FEHLER_KEINE_LISTE, stelle, {{"Name", z.name}});
            return z;
        }
        z.art = Ziel::Art::LISTENELEMENT;
        return z;
    }
    if (typ.art != TypArt::ARRAY) {
        melde(FEHLER_KEIN_ARRAY, stelle, {{"Name", z.name}});
        return z;
    }
    if ((typ.zeilen > 0) != (e.zeile != nullptr)) {
        melde(FEHLER_ARRAYDIMENSION, element.stelle,
              {{"Name", z.name},
               {"eine Dimension/zwei Dimensionen", typ.zeilen > 0 ? "zwei Dimensionen" : "eine Dimension"}});
        return z;
    }
    z.art = Ziel::Art::ARRAYELEMENT;
    return z;
}

/** @brief Löst ein Subjekt in alle gemeinten Ziele auf und merkt es für Pronomen. @param subjekt Subjekt. @param anlegen Unbekannte Variablen anlegen. @return Ziele; FEHLER-Ziele nach Meldungen. */
std::vector<Ziel> Analyse::loeseSubjektAuf(const ast::Subjekt& subjekt, bool anlegen) {
    std::vector<Ziel> ziele;
    switch (subjekt.art) {
    case ast::SubjektArt::NAME:
    case ast::SubjektArt::MEHRERE:
        for (const ast::Name& name : subjekt.namen) {
            ziele.push_back(zielVariable(name, anlegen));
        }
        break;
    case ast::SubjektArt::PRONOMEN:
        if (k_.subjekt.empty()) {
            melde(FEHLER_KEIN_SUBJEKT, subjekt.stelle,
                  {{"Wort", subjekt.namen.empty() ? std::string("er") : subjekt.namen.front().text}});
            ziele.emplace_back();
        }
        for (const Bezug& b : std::vector<Bezug>(k_.subjekt)) {
            ziele.push_back(b.ziel ? *b.ziel : zielVariable(b.name, anlegen));
            ziele.back().stelle = subjekt.stelle;
        }
        break;
    case ast::SubjektArt::DIE_ZWEI:
    case ast::SubjektArt::BEIDE:
        ziele = zweiErwaehnte(subjekt);
        break;
    case ast::SubjektArt::ELEMENT:
        ziele.push_back(zielElement(*subjekt.element));
        break;
    }
    setzeSubjekt(ziele);
    return ziele;
}

/** @brief Liefert die Namen eines Subjekts, auch hinter "die zwei" und Pronomen. @param subjekt Subjekt. @return Namen. */
std::vector<ast::Name> Analyse::namenVon(const ast::Subjekt& subjekt) {
    if (subjekt.art == ast::SubjektArt::NAME || subjekt.art == ast::SubjektArt::MEHRERE) {
        return subjekt.namen;
    }
    std::vector<ast::Name> namen;
    for (const Ziel& z : loeseSubjektAuf(subjekt, false)) {
        if (z.art == Ziel::Art::VARIABLE) {
            namen.push_back({vars_[z.variable].name, z.stelle});
        }
    }
    return namen;
}

/** @brief Ermittelt die Art eines schon bestehenden Ziels, ohne etwas anzulegen oder zu melden. @param subjekt Subjekt. @return Gemeinsame Art aller Ziele oder nullopt. */
std::optional<Wertart> Analyse::bekannteArt(const ast::Subjekt& subjekt) {
    ++stumm_;
    const std::vector<Ziel> ziele = loeseSubjektAuf(subjekt, false);
    --stumm_;
    std::optional<Wertart> art;
    for (const Ziel& z : ziele) {
        const std::optional<Wertart> a = zielart(z);
        if (!a || (art && *art != *a)) {
            return std::nullopt;
        }
        art = a;
    }
    return art;
}

/**
 * @brief Sucht die mit "die zwei" bzw. "beide" gemeinten Variablen (REQ-LEX-09).
 *
 * Annahme: Nennen mehrere Sätze zusammen die zwei Variablen, zählt je Satz die
 * zuerst genannte; die Reihenfolge folgt dem Quelltext.
 * @param subjekt Subjekt. @return Zwei Ziele oder ein FEHLER-Ziel nach einer Meldung.
 */
std::vector<Ziel> Analyse::zweiErwaehnte(const ast::Subjekt& subjekt) {
    std::vector<VarId> gefunden;
    if (!k_.erwaehnt.empty()) {
        const auto saetze = k_.erwaehnt.back();
        for (auto satz = saetze.rbegin(); satz != saetze.rend() && gefunden.size() < 2; ++satz) {
            std::vector<VarId> hier;
            for (const VarId v : satz->second) {
                if (gefunden.size() + hier.size() < 2 &&
                    std::find(gefunden.begin(), gefunden.end(), v) == gefunden.end()) {
                    hier.push_back(v);
                }
            }
            hier.insert(hier.end(), gefunden.begin(), gefunden.end());
            gefunden = std::move(hier);
        }
    }
    std::vector<Ziel> ziele;
    if (gefunden.size() < 2) {
        melde(FEHLER_PLURAL_SUBJEKT_KEINE_ZWEI_VARIABLEN, subjekt.stelle,
              {{"die zwei/beide", subjekt.art == ast::SubjektArt::BEIDE ? "beide" : "die zwei"}});
        ziele.emplace_back();
        return ziele;
    }
    for (const VarId v : gefunden) {
        Ziel z;
        z.art = Ziel::Art::VARIABLE;
        z.variable = v;
        z.stelle = subjekt.stelle;
        z.name = vars_[v].name;
        ziele.push_back(z);
        erwaehne(v);
    }
    return ziele;
}

/** @brief Liefert das Subjekt, auf das sich ein Pronomen bezieht (REQ-LEX-02). @param nummer Nummer bei mehreren Subjekten. @param wort Geschriebenes Wort. @param stelle Stelle. @return Ziel oder nullopt nach einer Meldung. */
std::optional<Ziel> Analyse::bezugsziel(std::size_t nummer, const std::string& wort, Quellposition stelle) {
    if (nummer >= k_.subjekt.size()) {
        melde(FEHLER_KEIN_SUBJEKT, stelle, {{"Wort", wort}});
        return std::nullopt;
    }
    const Bezug bezug = k_.subjekt[nummer];
    Ziel z = bezug.ziel ? *bezug.ziel : zielVariable(bezug.name, false);
    z.neu = false;
    return z.art == Ziel::Art::FEHLER ? std::nullopt : std::optional<Ziel>(z);
}

/** @brief Merkt ein Subjekt für Pronomen, ohne Namen schon aufzulösen: "Anna sagt 5." verlangt keine Variable Anna. @param subjekt Subjekt. */
void Analyse::setzeSubjekt(const ast::Subjekt& subjekt) {
    if (subjekt.art == ast::SubjektArt::PRONOMEN) {
        return;
    }
    if (subjekt.art != ast::SubjektArt::NAME && subjekt.art != ast::SubjektArt::MEHRERE) {
        loeseSubjektAuf(subjekt, false);
        return;
    }
    k_.subjekt.clear();
    for (const ast::Name& name : subjekt.namen) {
        k_.subjekt.push_back({std::nullopt, name});
    }
}

/** @brief Merkt einen Namen als Subjekt. @param name Name; ein leerer ändert nichts. */
void Analyse::setzeSubjekt(const ast::Name& name) {
    if (!name.text.empty()) {
        k_.subjekt.assign(1, {std::nullopt, name});
    }
}

/** @brief Merkt aufgelöste Ziele als Subjekt. @param ziele Ziele. */
void Analyse::setzeSubjekt(const std::vector<Ziel>& ziele) {
    k_.subjekt.clear();
    for (const Ziel& z : ziele) {
        Bezug b;
        if (z.art == Ziel::Art::FEHLER && !z.name.empty()) {
            b.name = {z.name, z.stelle};
        } else {   // Ohne Namen ist der Fehler schon gemeldet; das Pronomen meldet ihn nicht noch einmal.
            b.ziel = z;
            b.ziel->neu = false;
        }
        k_.subjekt.push_back(std::move(b));
    }
}

/** @brief Liefert den Anfangsinhalt eines Arrays oder einer Struktur. @param typ Typ. @return Standardwerte oder nullptr, wenn nichts verfolgt wird. */
InhaltPtr Analyse::standardinhalt(const Typ& typ) const {
    if (!konstanten_) {
        return nullptr;
    }
    if (typ.art == TypArt::ARRAY) {
        const std::int64_t zeilen = typ.zeilen > 0 ? typ.zeilen : 1;
        constexpr auto grenze = static_cast<std::int64_t>(MAX_VERFOLGTE_ELEMENTE);
        if (typ.felder > grenze || zeilen > grenze / typ.felder) {
            return nullptr;
        }
        return std::make_shared<Inhalt>(static_cast<std::size_t>(zeilen * typ.felder), standardwert(typ.element));
    }
    if (typ.art != TypArt::STRUKTUR || typ.struktur == nullptr) {
        return nullptr;
    }
    auto inhalt = std::make_shared<Inhalt>();
    for (const Strukturfeld& feld : typ.struktur->felder) {
        inhalt->push_back(standardwert(feld.art));
    }
    return inhalt;
}

/**
 * @brief Liefert den Zustand einer Variable, über die noch nichts vermerkt ist.
 *
 * Das sind Top-Level-Variablen von Bibliotheken (Standardwert, REQ-SYN-08) und
 * innerhalb einer Funktion alle globalen (dort ist nichts über sie bekannt).
 * @param variable Variable. @return Zustand.
 */
VarZustand Analyse::vorgabezustand(VarId variable) const {
    VarZustand z;
    z.objekt = variable + 1;
    if (k_.funktion != nullptr || !vars_[variable].istGlobal) {
        z.belegt = Sicher::IMMER;
        return z;
    }
    const Typ& typ = vars_[variable].typ;
    if (konstanten_ && typ.art == TypArt::EINZELWERT && !vars_[variable].wahl.offen) {
        z.wert = standardwert(typ.element);
    }
    z.inhalt = standardinhalt(typ);
    return z;
}

/** @brief Liefert den änderbaren Zustand einer Variable an der aktuellen Stelle. @param variable Variable. @return Zustand. */
VarZustand& Analyse::zustandVon(VarId variable) {
    if (VarZustand* const bekannt = k_.zustand.variablen.findeAenderbar(variable)) {
        return *bekannt;
    }
    VarZustand z = vorgabezustand(variable);
    if (!k_.zustand.erreichbar) {
        z.wert.reset();
        z.inhalt = nullptr;
        z.belegt = Sicher::VIELLEICHT;
    }
    return k_.zustand.variablen.setze(variable, std::move(z));
}

/** @brief Liefert den Inhalt eines Listenobjekts. @param zustand Zustand. @param objekt Nummer. @return Inhalt oder nullptr. */
InhaltPtr Analyse::inhaltIn(const Zustand& zustand, std::uint32_t objekt) const {
    if (const InhaltPtr* const inhalt = zustand.listen.finde(objekt)) {
        return *inhalt;
    }
    // Eine noch nie berührte Liste einer Bibliothek ist leer; in Funktionen ist nichts bekannt.
    const bool leer = k_.funktion == nullptr && zustand.erreichbar && !zustand.verweiseUnklar && objekt < NEUE_OBJEKTE;
    return leer ? std::make_shared<Inhalt>() : nullptr;
}

/**
 * @brief Führt zwei Wege zusammen; nur was auf beiden gilt, bleibt bekannt.
 *
 * Was beide Zustände teilen, ist gleich und bleibt unverändert; betrachtet werden nur die Unterschiede.
 * @param a Zustand. @param b Zustand. @return Gemeinsamer Zustand.
 */
Zustand Analyse::vereinige(const Zustand& a, const Zustand& b) const {
    if (a.erreichbar != b.erreichbar) {
        Zustand r = a.erreichbar ? a : b;   // Auf dem anderen Weg wurde die Stelle verlassen.
        verunsichere(r);
        return r;
    }
    Zustand r = a;
    r.verweiseUnklar = a.verweiseUnklar || b.verweiseUnklar;
    bool objekteVerschieden = false;
    GeteilteKarte<VarZustand>::besucheUnterschiede(a.variablen, b.variablen, [&](VarId v, const VarZustand* x, const VarZustand* y0) {
        VarZustand z = x != nullptr ? *x : vorgabezustand(v);
        const VarZustand y = y0 != nullptr ? *y0 : vorgabezustand(v);
        z.wert = gemeinsam(z.wert, y.wert);
        z.inhalt = gemeinsam(z.inhalt, y.inhalt);
        z.belegt = verbinde(z.belegt, y.belegt);
        z.ungelesen = z.ungelesen && y.ungelesen;
        z.ersterDurchgang = z.ersterDurchgang || y.ersterDurchgang;
        z.tiefe = std::max(z.tiefe, y.tiefe);
        objekteVerschieden = objekteVerschieden || z.objekt != y.objekt;
        r.variablen.setze(v, std::move(z));
    });
    GeteilteKarte<InhaltPtr>::besucheUnterschiede(a.listen, b.listen, [&](std::uint32_t objekt, const InhaltPtr* x, const InhaltPtr* y) {
        if (objekt < NEUE_OBJEKTE || (x != nullptr && y != nullptr)) {
            r.listen.setze(objekt, gemeinsam(inhaltIn(a, objekt), inhaltIn(b, objekt)));
        } else if (x == nullptr) {   // Das Objekt entstand nur auf dem zweiten Weg.
            r.listen.setze(objekt, *y);
        }
    });
    if (objekteVerschieden) {   // Welche Variablen dasselbe Objekt meinen, hängt vom Weg ab.
        r.verweiseUnklar = true;
        vergissListen(r);
    }
    for (std::size_t i = 0; i < ANZAHL_ERGEBNISSE; ++i) {
        Ergebniszustand& e = r.ergebnisse[i];
        const Ergebniszustand& f = b.ergebnisse[i];
        e.gerechnet = verbinde(e.gerechnet, f.gerechnet);
        e.wert = gemeinsam(e.wert, f.wert);
        for (std::size_t k = 0; k < e.arten.size(); ++k) {
            e.arten[k] = e.arten[k] || f.arten[k];
        }
    }
    return r;
}

/**
 * @brief Macht einen Zustand unerreichbar und vergisst alle Werte.
 *
 * Code an einer solchen Stelle läuft nie; ohne bekannte Werte entstehen dort
 * keine Fehler, die nur wegen eines bestimmten Werts gelten.
 * @param zustand Zustand.
 */
void Analyse::macheUnbekannt(Zustand& zustand) const {
    zustand.erreichbar = false;
    zustand.verweiseUnklar = true;
    zustand.variablen.wandleAlle([](const VarZustand& bekannt) -> std::optional<VarZustand> {
        if (!bekannt.wert && !bekannt.inhalt && bekannt.belegt != Sicher::NIE && !bekannt.ungelesen) {
            return std::nullopt;
        }
        VarZustand z = bekannt;
        z.wert.reset();
        z.inhalt = nullptr;
        z.belegt = z.belegt == Sicher::NIE ? Sicher::VIELLEICHT : z.belegt;
        z.ungelesen = false;
        return z;
    });
    vergissListen(zustand);
    for (Ergebniszustand& e : zustand.ergebnisse) {
        e.wert.reset();
    }
}

/** @brief Kennzeichnet die Stelle hinter einem Sprung als unerreichbar. */
void Analyse::beendeStelle() {
    macheUnbekannt(k_.zustand);
}

/** @brief Vergisst alles, was ein Schleifenkörper oder ein Aufruf geändert haben kann. @param wirkung Wirkungen. */
void Analyse::wendeWirkungAn(const Wirkung& wirkung) {
    for (const VarId v : wirkung.geschrieben) {
        VarZustand& z = zustandVon(v);
        z.wert.reset();
        z.inhalt = nullptr;
        z.belegt = z.belegt == Sicher::NIE ? Sicher::VIELLEICHT : z.belegt;
        if (vars_[v].typ.art == TypArt::LISTE) {
            k_.zustand.listen.setze(z.objekt, nullptr);
        }
    }
    k_.zustand.verweiseUnklar = k_.zustand.verweiseUnklar || wirkung.verweise;
    if (wirkung.verweise || (wirkung.listen && k_.zustand.verweiseUnklar)) {
        vergissListen(k_.zustand);
    }
}

/** @brief Vermerkt, dass eine Variable beschrieben wird, und warnt bei ungelesenen Parametern (REQ-SYN-08). @param variable Variable. @param stelle Stelle des Schreibens. */
void Analyse::merkeSchreiben(VarId variable, Quellposition stelle) {
    for (Wirkung* w : senken_) {
        w->geschrieben.insert(variable);
    }
    k_.veraendert.insert(variable);
    VarZustand& z = zustandVon(variable);
    if (z.ungelesen && k_.funktion != nullptr) {
        melde(WARNUNG_PARAMETER_VOR_VERWENDUNG_GESCHRIEBEN, stelle,
              {{"Parametername", vars_[variable].name}, {"Funktionsname", k_.funktion->knoten->name.text}});
        z.ungelesen = false;
    }
    const VarInfo& geschrieben = vars_[variable];
    if (k_.funktion == nullptr || (!geschrieben.istReferenz && !geschrieben.istGlobal)) {
        return;
    }
    // Ein Referenzparameter kann dieselbe Variable meinen wie eine globale oder ein anderer Referenzparameter.
    const auto istListe = [this, &geschrieben](VarId v) {
        return vars_[v].typ.art == TypArt::LISTE && geschrieben.typ.art == TypArt::LISTE;
    };
    std::vector<VarId> betroffen;
    k_.zustand.variablen.besuche([&](VarId v, const VarZustand& y) {
        const bool gemeint = vars_[v].istReferenz || (vars_[v].istGlobal && (geschrieben.istReferenz || istListe(v)));
        if (v != variable && gemeint && (y.wert || y.inhalt || istListe(v))) {
            betroffen.push_back(v);
        }
    });
    for (const VarId v : betroffen) {
        VarZustand& y = zustandVon(v);
        y.wert.reset();
        y.inhalt = nullptr;
        if (istListe(v)) {
            k_.zustand.listen.setze(y.objekt, nullptr);
        }
    }
}

/** @brief Vermerkt eine Änderung am Inhalt einer Liste. @param liste Listenvariable. @param inhalt Neuer Inhalt oder nullptr. @param stelle Stelle. */
void Analyse::merkeListenaenderung(VarId liste, const InhaltPtr& inhalt, Quellposition stelle) {
    merkeSchreiben(liste, stelle);
    for (Wirkung* w : senken_) {
        w->listen = true;
    }
    if (k_.zustand.verweiseUnklar) {
        vergissListen(k_.zustand);
    }
    setzeInhalt(liste, inhalt);
}

/** @brief Setzt den bekannten Inhalt einer Liste, eines Arrays oder einer Struktur. @param variable Variable. @param inhalt Inhalt oder nullptr. */
void Analyse::setzeInhalt(VarId variable, const InhaltPtr& inhalt) {
    const InhaltPtr bekannt = konstanten_ && inhalt && inhalt->size() <= MAX_VERFOLGTE_ELEMENTE ? inhalt : nullptr;
    VarZustand& z = zustandVon(variable);
    z.belegt = Sicher::IMMER;
    if (vars_[variable].typ.art == TypArt::LISTE) {
        k_.zustand.listen.setze(z.objekt, bekannt);
    } else {
        z.inhalt = bekannt;
    }
}

/** @brief Liefert den bekannten Inhalt einer Liste, eines Arrays oder einer Struktur. @param variable Variable. @return Inhalt oder nullptr. */
InhaltPtr Analyse::inhaltVon(VarId variable) {
    const VarZustand& z = zustandVon(variable);
    if (!konstanten_) {
        return nullptr;
    }
    return vars_[variable].typ.art == TypArt::LISTE ? inhaltIn(k_.zustand, z.objekt) : z.inhalt;
}

/** @brief Gibt einer Listenvariable ein eigenes neues Objekt. @param liste Variable. @param inhalt Inhalt. */
void Analyse::neuesListenobjekt(VarId liste, const InhaltPtr& inhalt) {
    const std::uint32_t objekt = NEUE_OBJEKTE + naechstesObjekt_++;
    zustandVon(liste).objekt = objekt;
    k_.zustand.listen.setze(objekt, konstanten_ ? inhalt : nullptr);
}

/**
 * @brief Legt eine offene Art nach der ersten Zuweisung fest (REQ-SYN-01).
 *
 * Steht die Art des Werts noch nicht fest, bleibt auch das Ziel offen, und
 * spätere Zuweisungen desselben Durchlaufs zählen nicht.
 * @param wahl Artwahl. @param typ Typ, dessen Element gesetzt wird. @param wert Zugewiesener Wert.
 * @return true, wenn die Art danach feststeht.
 */
bool Analyse::bestimmeArt(Artwahl& wahl, Typ& typ, const Wert& wert) {
    if (!wahl.offen) {
        return true;
    }
    const auto blockiere = [&] {
        if (!gelockert_) {
            wahl.blockiert = lauf_;
        }
        return false;
    };
    if (wert.typ.art != TypArt::EINZELWERT) {
        return blockiere();
    }
    Wertart art = wert.typ.element;
    if (wahl.nurZahl && art == Wertart::TEXT) {
        if (!wert.konst) {
            return blockiere();
        }
        art = zahlAusText(*wert.konst).wert.art;
    }
    if (wahl.blockiert == lauf_) {
        return false;
    }
    typ.element = art;
    wahl.offen = false;
    geaendert_ = true;
    return true;
}

/** @brief Gibt einer Variable bei ihrer ersten Zuweisung den Typ des Werts. @param variable Variable mit offenem Typ. @param wert Zugewiesener Wert. */
void Analyse::uebernimmTyp(VarId variable, const Wert& wert) {
    VarInfo& v = vars_[variable];
    if (!v.wahl.offen) {
        return;
    }
    const bool zusammengesetzt =
        wert.typ.art == TypArt::LISTE || wert.typ.art == TypArt::ARRAY || wert.typ.art == TypArt::STRUKTUR;
    if (!zusammengesetzt || v.wahl.nurZahl) {
        if (v.typ.art != TypArt::LISTE && v.typ.art != TypArt::ARRAY && bestimmeArt(v.wahl, v.typ, wert)) {
            v.typ.art = TypArt::EINZELWERT;
        }
        return;
    }
    if (v.wahl.blockiert == lauf_ || (v.typ.art != TypArt::UNBEKANNT && v.typ.art != wert.typ.art)) {
        return;
    }
    if (v.typ.art == TypArt::UNBEKANNT || !wert.elementOffen) {
        v.typ = wert.typ;
        v.wahl.offen = wert.elementOffen;
        geaendert_ = true;
    }
    if (wert.elementOffen && !gelockert_) {
        v.wahl.blockiert = lauf_;
    }
}

} // namespace deutsch::semantik

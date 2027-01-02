/**
 * @file Ablauf.cpp
 * @brief Blöcke, Verzweigungen, Schleifen sowie Programm- und Funktionsende.
 */
#include <algorithm>

#include "Analyse.hpp"

namespace deutsch::semantik {

/** @brief Hängt alle Anweisungen eines Blocks an den aktuellen an. @param quelle Block; danach leer. */
void Analyse::uebernimm(MBlock& quelle) {
    for (std::unique_ptr<MAnweisung>& a : quelle) {
        ausgabe_->push_back(std::move(a));
    }
    quelle.clear();
}

/** @brief Erzeugt die Bedingung "Merker gleich Zahl". @param merker Ganzzahlige Hilfsvariable. @param zahl Zahl. @return Wert vom Typ WAHRHEIT. */
Wert Analyse::merkerwert(VarId merker, std::int64_t zahl) {
    Wert w;
    w.typ.art = TypArt::WAHRHEIT;
    w.modell = knoten(MAusdruckArt::VERGLEICH, w.typ, modellVariable(merker), std::move(ausKonst(konstAus(zahl), {}).modell));
    w.modell->vergleich = Vergleich::GLEICH;
    return w;
}

/** @brief Setzt einen Merker. @param merker Ganzzahlige Hilfsvariable. @param zahl Zahl. */
void Analyse::setzeMerker(VarId merker, std::int64_t zahl) {
    haengeAn(MAnweisungArt::ZUWEISEN, modellVariable(merker), std::move(ausKonst(konstAus(zahl), {}).modell));
}

/**
 * @brief Übersetzt eine Folge von Anweisungen.
 * @param anweisungen Anweisungen. @param knoten Kennzeichnet den Gültigkeitsbereich.
 * @param eigenerBereich false: Der Bereich ist schon offen.
 * @param bedingungsvariablen Variablen der Bedingung davor; "die zwei" findet sie (REQ-LEX-09).
 * @return Block.
 */
MBlock Analyse::block(const ast::Anweisungen& anweisungen, const void* knoten, bool eigenerBereich,
                      const std::vector<VarId>& bedingungsvariablen) {
    MBlock ergebnis;
    MBlock* const aussen = std::exchange(ausgabe_, &ergebnis);
    const std::uint32_t satz = satz_;
    if (eigenerBereich) {
        betreteBereich(knoten);
    }
    k_.erwaehnt.emplace_back();
    if (!bedingungsvariablen.empty()) {
        k_.erwaehnt.back().push_back({UINT32_MAX, bedingungsvariablen});
    }
    for (const ast::AnweisungPtr& a : anweisungen) {
        satz_ = a->satz;
        if (a->art == ast::AnweisungsArt::EINSTIEGSPUNKT && istObersteEbene()) {
            if (modul_ != 0) {   // Code hinter dem Marker einer Bibliothek wird nicht kompiliert (REQ-MOD-06).
                break;
            }
            nachMarker_ = true;
            continue;
        }
        anweisung(*a);
        if (a->art == ast::AnweisungsArt::PROGRAMMENDE || a->art == ast::AnweisungsArt::FUNKTIONSENDE) {
            break;   // Alles dahinter wird ignoriert (REQ-SEM-07).
        }
    }
    k_.erwaehnt.pop_back();
    if (eigenerBereich) {
        verlasseBereich();
    }
    satz_ = satz;
    ausgabe_ = aussen;
    return ergebnis;
}

/** @brief Übersetzt eine Anweisung. @param a Anweisung. */
void Analyse::anweisung(const ast::Anweisung& a) {
    using Art = ast::AnweisungsArt;
    switch (a.art) {
    case Art::MODUL_IMPORT:     // Hat die Modulauflösung schon ausgewertet.
    case Art::EINSTIEGSPUNKT:   // Außerhalb der obersten Ebene vom Parser gemeldet.
        break;
    case Art::PROGRAMMENDE: programmende(); break;
    case Art::FUNKTIONSENDE: funktionsende(a); break;
    case Art::DEKLARATION: deklaration(ast::als<ast::Deklaration>(a)); break;
    case Art::ZUWEISUNG: zuweisung(ast::als<ast::Zuweisung>(a)); break;
    case Art::LISTENBILDUNG: listenbildung(ast::als<ast::Listenbildung>(a)); break;
    case Art::STRUKTUR_DEFINITION: strukturdefinition(ast::als<ast::StrukturDefinition>(a)); break;
    case Art::STRUKTUR_INSTANZ: strukturinstanz(ast::als<ast::StrukturInstanz>(a)); break;
    case Art::ARRAY_DEFINITION: arraydefinition(ast::als<ast::ArrayDefinition>(a)); break;
    case Art::WERT_LESEN: wertLesen(ast::als<ast::WertLesen>(a)); break;
    case Art::BERECHNUNG: berechnung(ast::als<ast::Berechnung>(a)); break;
    case Art::WERTE_RECHNUNG: werteRechnung(ast::als<ast::WerteRechnung>(a)); break;
    case Art::DURCH_ERGEBNIS: durchErgebnis(ast::als<ast::DurchErgebnis>(a)); break;
    case Art::ERGEBNIS_SAGEN:
        for (const Ziel& z : loeseSubjektAuf(ast::als<ast::ErgebnisSagen>(a).ziel, false)) {
            gibAus(lies(z), DeuModus::NORMAL);
            break;   // Alle Subjekte haben denselben Wert; ausgegeben wird einmal (REQ-LEX-09).
        }
        break;
    case Art::ZUFALLSZAHL: zufallszahl(ast::als<ast::Zufallszahl>(a)); break;
    case Art::AUSGABE: ausgabe(ast::als<ast::Ausgabe>(a)); break;
    case Art::EINGABE: eingabe(ast::als<ast::Eingabe>(a)); break;
    case Art::FRAGE: frage(ast::als<ast::Frage>(a)); break;
    case Art::ANTWORT: antwort(ast::als<ast::Antwort>(a)); break;
    case Art::WENN: {
        const ast::Ausdruck* const alt = std::exchange(partner_, nullptr);
        wenn(ast::als<ast::Wenn>(a), 0);
        partner_ = alt;
        break;
    }
    case Art::SCHLEIFE: {
        const ast::Ausdruck* const alt = std::exchange(partner_, nullptr);
        schleife(ast::als<ast::Schleife>(a));
        partner_ = alt;
        break;
    }
    case Art::SCHLEIFENSTEUERUNG: schleifensteuerung(ast::als<ast::Schleifensteuerung>(a)); break;
    case Art::FUNKTIONSDEFINITION: funktionsdefinition(ast::als<ast::Funktionsdefinition>(a)); break;
    case Art::PARAMETER_DEKLARATION: break;   // Im Funktionskörper schon vorab verarbeitet.
    case Art::RUECKGABE: rueckgabe(ast::als<ast::Rueckgabe>(a)); break;
    case Art::AUFRUF: aufruf(ast::als<ast::Aufruf>(a)); break;
    case Art::LISTE_ANLEGEN: listeAnlegen(ast::als<ast::ListeAnlegen>(a)); break;
    case Art::LISTE_UEBERGEBEN: listeUebergeben(ast::als<ast::ListeUebergeben>(a)); break;
    case Art::LISTE_WEITERGEBEN: listeWeitergeben(ast::als<ast::ListeWeitergeben>(a)); break;
    case Art::LISTE_ZEIGEN: listeZeigen(ast::als<ast::ListeZeigen>(a)); break;
    case Art::LISTE_LETZTES_LOESCHEN: letztesLoeschen(ast::als<ast::ListeLetztesLoeschen>(a)); break;
    case Art::LISTE_HINZUFUEGEN: listeHinzufuegen(ast::als<ast::ListeHinzufuegen>(a)); break;
    case Art::LISTE_HERAUSNEHMEN: listeHerausnehmen(ast::als<ast::ListeHerausnehmen>(a)); break;
    case Art::WERT_SUCHEN: wertSuchen(ast::als<ast::WertSuchen>(a)); break;
    case Art::AUSWAHL: auswahl(ast::als<ast::Auswahl>(a)); break;
    case Art::BEFOERDERUNG: befoerderung(ast::als<ast::Befoerderung>(a)); break;
    case Art::AENDERUNG: aenderung(ast::als<ast::Aenderung>(a)); break;
    case Art::DATEI_SCHREIBEN: dateiSchreiben(ast::als<ast::DateiSchreiben>(a)); break;
    case Art::DATEI_LESEN: dateiLesen(ast::als<ast::DateiLesen>(a)); break;
    case Art::FEHLER: break;   // Vom Parser gemeldet.
    }
}

/**
 * @brief Übersetzt eine Verzweigung ab einem Zweig (REQ-SEM-05).
 *
 * Steht eine Bedingung beim Kompilieren fest, entfällt der nie ausgeführte
 * Zweig; er wird trotzdem geprüft, zählt aber als nicht erreichbar (REQ-SEM-03).
 * @param a Anweisung. @param zweig Nummer des Zweigs.
 */
void Analyse::wenn(const ast::Wenn& a, std::size_t zweig) {
    if (zweig >= a.zweige.size()) {
        return;
    }
    const ast::Zweig& z = a.zweige[zweig];
    std::vector<VarId> genannt;
    for (std::size_t i = zweig + 1; i-- > 0;) {
        for (const VarId v : variablenIn(a.zweige[i].bedingung.get())) {
            if (std::find(genannt.begin(), genannt.end(), v) == genannt.end()) {
                genannt.push_back(v);
            }
        }
    }
    if (!z.bedingung) {
        MBlock koerper = block(z.koerper, &z, true, genannt);
        uebernimm(koerper);
        return;
    }
    Wert bedingung = pruefeBedingung(*z.bedingung);
    for (const VarId v : variablenIn(z.bedingung.get())) {
        k_.inBedingung.insert(v);
    }
    const std::vector<Bezug> subjekt = k_.subjekt;
    const Zustand vorher = k_.zustand;
    const auto fragen = static_cast<std::ptrdiff_t>(k_.fragen.size());
    k_.verzweigung += bedingung.wahr ? 0U : 1U;
    if (bedingung.wahr == false) {
        beendeStelle();
    }
    MBlock dann = block(z.koerper, &z, true, genannt);
    Zustand nachDann = std::move(k_.zustand);
    // Der andere Zweig kennt die Fragen dieses Zweigs nicht.
    std::vector<Dialogfrage> fragenDann(std::make_move_iterator(k_.fragen.begin() + fragen), std::make_move_iterator(k_.fragen.end()));
    k_.fragen.erase(k_.fragen.begin() + fragen, k_.fragen.end());
    k_.zustand = vorher;
    k_.subjekt = subjekt;
    if (bedingung.wahr == true) {
        beendeStelle();
    }
    MBlock sonst;
    MBlock* const aussen = std::exchange(ausgabe_, &sonst);
    wenn(a, zweig + 1);
    ausgabe_ = aussen;
    k_.verzweigung -= bedingung.wahr ? 0U : 1U;
    k_.subjekt = subjekt;
    if (bedingung.wahr) {
        if (*bedingung.wahr) {
            k_.zustand = std::move(nachDann);
            k_.fragen.erase(k_.fragen.begin() + fragen, k_.fragen.end());
            k_.fragen.insert(k_.fragen.end(), std::make_move_iterator(fragenDann.begin()), std::make_move_iterator(fragenDann.end()));
        }
        uebernimm(*bedingung.wahr ? dann : sonst);
        return;
    }
    k_.zustand = vereinige(nachDann, k_.zustand);
    // Annahme: Welcher Zweig lief, steht nicht fest; danach zählt die zuletzt geschriebene Frage.
    k_.fragen.insert(k_.fragen.begin() + fragen, std::make_move_iterator(fragenDann.begin()), std::make_move_iterator(fragenDann.end()));
    if (bedingung.modell) {
        MAnweisung& w = emittiere(MAnweisungArt::WENN);
        w.wert = std::move(bedingung.modell);
        w.koerper = std::move(dann);
        w.sonst = std::move(sonst);
    }
}

/**
 * @brief Übersetzt eine Schleife (REQ-SEM-02).
 *
 * Was der Körper laut vorigem Durchlauf schreibt, gilt vor ihm als unbekannt;
 * so stimmen alle bekannten Werte in jedem Durchgang. Ob eine Variable noch
 * keinen Wert hat, gilt dagegen für den ersten Durchgang: Läuft er sicher, warnt
 * das Lesen vor der ersten Zuweisung (REQ-SYN-01).
 * @param a Anweisung.
 */
void Analyse::schleife(const ast::Schleife& a) {
    Schleifenkontext s;
    s.knoten = &a;
    const std::vector<Bezug> subjekt = k_.subjekt;
    const Zustand vorher = k_.zustand;
    const auto fragen = static_cast<std::ptrdiff_t>(k_.fragen.size());
    std::optional<bool> erste;
    if (a.kopfgeprueft) {
        MBlock verworfen;
        MBlock* const aussen = std::exchange(ausgabe_, &verworfen);
        ++stumm_;
        erste = schleifenbedingung(a).wahr;
        --stumm_;
        ausgabe_ = aussen;
        k_.zustand = vorher;
    }
    const Wirkung bekannt = schleifen_[&a];
    wendeWirkungAn(bekannt);
    std::vector<VarId> nochOhneWert;   // Erst im Körper belegt.
    for (const VarId v : bekannt.geschrieben) {
        const VarZustand* const stelle = vorher.variablen.finde(v);
        if (stelle == nullptr || stelle->belegt != Sicher::NIE) {
            continue;
        }
        VarZustand& z = zustandVon(v);
        z.belegt = Sicher::NIE;
        if (!z.ersterDurchgang) {
            z.ersterDurchgang = true;
            z.tiefe = k_.verzweigung;
        }
        nochOhneWert.push_back(v);
    }
    Wirkung neu;
    senken_.push_back(&neu);
    Wert bedingung;
    if (a.kopfgeprueft) {
        bedingung = schleifenbedingung(a);
        k_.subjekt = subjekt;
        if (erste == false) {
            beendeStelle();
        } else if (!erste) {   // Die Bedingung wird sicher geprüft, der Körper vielleicht nie betreten.
            for (const VarId v : nochOhneWert) {
                zustandVon(v).belegt = Sicher::VIELLEICHT;
            }
        }
    }
    const unsigned unsicher = a.kopfgeprueft && erste != true ? 1U : 0U;
    k_.verzweigung += unsicher;
    const bool erreichbar = k_.zustand.erreichbar;
    auto m = std::make_unique<MAnweisung>();
    m->art = MAnweisungArt::SCHLEIFE;
    m->kopfgeprueft = a.kopfgeprueft;
    betreteBereich(&a);
    k_.schleifen.push_back(&s);
    m->koerper = block(a.koerper, &a, false, a.kopfgeprueft ? variablenIn(a.bedingung.get()) : std::vector<VarId>{});
    k_.schleifen.pop_back();
    for (const Zustand& z : s.weiter) {
        k_.zustand = vereinige(k_.zustand, z);
    }
    MBlock* const aussen = std::exchange(ausgabe_, &m->schritt);
    k_.subjekt = subjekt;
    schritt(a);
    if (s.ersterDurchlauf) {
        setzeMerker(*s.ersterDurchlauf, 1);
    }
    if (!a.kopfgeprueft) {   // Darf Variablen des Körpers verwenden (REQ-SYN-08).
        bedingung = schleifenbedingung(a);
    }
    ausgabe_ = aussen;
    k_.subjekt = subjekt;
    k_.verzweigung -= unsicher;

    std::vector<VarId> variablen;
    if (a.bis) {
        if (const std::optional<VarId> v = sucheVariable(a.laufvariable.text)) {
            variablen.push_back(*v);
        }
    } else {
        variablen = variablenIn(a.bedingung.get());
    }
    const bool veraendert = variablen.empty() || std::any_of(variablen.begin(), variablen.end(), [&](VarId v) {
        return neu.geschrieben.contains(v) || (neu.listen && vars_[v].typ.art == TypArt::LISTE);
    });
    if (!veraendert) {
        melde(WARNUNG_SCHLEIFENVARIABLE_NIE_VERAENDERT, a.stelle, {{"Name", vars_[variablen.front()].name}});
    }
    const bool immerWahr = bedingung.wahr == true;
    if (erreichbar && immerWahr && s.abbruch.empty() && !s.verlaesstFunktion) {
        melde(WARNUNG_ENDLOSSCHLEIFE, a.stelle);
    }

    // Hinter der Schleife: Bedingung nach einem Durchgang falsch, Körper nie betreten oder abgebrochen.
    const std::vector<VarId> lokale = k_.bereiche.back().reihenfolge;
    if (immerWahr) {
        beendeStelle();
    }
    verlasseBereich();
    if (a.kopfgeprueft && erste != true) {
        k_.zustand = vereinige(vorher, k_.zustand);
    }
    for (Zustand& z : s.abbruch) {
        for (const VarId v : lokale) {
            z.variablen.loesche(v);
        }
        k_.zustand = vereinige(k_.zustand, z);
    }
    senken_.pop_back();
    geaendert_ = schleifen_[&a].vereinige(neu) || geaendert_;
    if (erste == false) {
        k_.fragen.erase(k_.fragen.begin() + fragen, k_.fragen.end());
        return;   // Der Körper läuft nie.
    }
    if (s.ersterDurchlauf) {
        emittiere(MAnweisungArt::ANLEGEN).variable = *s.ersterDurchlauf;
    }
    if (bedingung.modell) {
        m->wert = std::move(bedingung.modell);
        ausgabe_->push_back(std::move(m));
    }
}

/** @brief Wertet die Bedingung einer Schleife aus. @param a Schleife; bei "bis X N ist" gilt X <= N. @return Wert vom Typ WAHRHEIT. */
Wert Analyse::schleifenbedingung(const ast::Schleife& a) {
    if (!a.bis) {
        return pruefeBedingung(*a.bedingung);
    }
    const std::optional<VarId> v = verlangeVariable(a.laufvariable);
    Wert links = v ? liesVariable(*v, a.laufvariable.stelle) : fehlerwert(a.laufvariable.stelle);
    return vergleicheWerte(ast::Vergleichsart::KLEINER_GLEICH, false, std::move(links), werteAus(*a.grenze), a.laufvariable.stelle);
}

/** @brief Übersetzt die automatische Schrittweite (REQ-SEM-02). @param a Schleife; nur "bis" und Vergleiche mit "als" haben eine. */
void Analyse::schritt(const ast::Schleife& a) {
    if (a.bis) {
        ++stumm_;   // Eine fehlende Laufvariable meldet schon die Bedingung.
        const Ziel z = zielVariable(a.laufvariable, false);
        --stumm_;
        aendere(z, true, ausKonst(konstAus(std::int64_t{1}), a.stelle), a.laufvariable.stelle, false);
        return;
    }
    std::set<VarId> schon;
    schrittAusBedingung(*a.bedingung, schon);
}

/** @brief Setzt die Schrittweite für jeden Vergleich mit "als". @param bedingung Bedingung. @param schon Variablen, die ihren Schritt schon haben (Annahme: je Variable nur einer). */
void Analyse::schrittAusBedingung(const ast::Bedingung& bedingung, std::set<VarId>& schon) {
    if (bedingung.art != ast::BedingungsArt::VERGLEICH) {
        schrittAusBedingung(*bedingung.a, schon);
        schrittAusBedingung(*bedingung.b, schon);
        return;
    }
    const bool groesser = bedingung.vergleich == ast::Vergleichsart::GROESSER || bedingung.vergleich == ast::Vergleichsart::GROESSER_GLEICH;
    const bool kleiner = bedingung.vergleich == ast::Vergleichsart::KLEINER || bedingung.vergleich == ast::Vergleichsart::KLEINER_GLEICH;
    if (!bedingung.mitAls || (!groesser && !kleiner)) {
        return;
    }
    const ast::Ausdruck& links = *bedingung.links;
    Ziel z;
    ++stumm_;
    if (links.art == ast::AusdrucksArt::NAME) {
        z = zielVariable(ast::als<ast::NameAusdruck>(links).name, false);
    } else if (links.art == ast::AusdrucksArt::FELD || links.art == ast::AusdrucksArt::ELEMENT) {
        z = zielElement(links);
    } else if (links.art == ast::AusdrucksArt::PRONOMEN || links.art == ast::AusdrucksArt::NOMEN) {
        const std::string nomen = links.art == ast::AusdrucksArt::NOMEN ? ast::als<ast::NomenAusdruck>(links).nomen : std::string();
        if (const std::optional<Ziel> bezug = bezugsziel(0, nomen, links.stelle)) {
            z = mitNomen(*bezug, nomen, links.stelle);
        }
    }
    --stumm_;
    if (z.art == Ziel::Art::FEHLER || z.art == Ziel::Art::NUR_ERGEBNIS || !schon.insert(z.variable).second) {
        return;
    }
    aendere(z, kleiner, ausKonst(konstAus(std::int64_t{1}), links.stelle), links.stelle, false);
}

/** @brief Übersetzt "wird dieser Schleifendurchgang übersprungen" und "wird diese Schleife abgebrochen". @param a Anweisung. */
void Analyse::schleifensteuerung(const ast::Schleifensteuerung& a) {
    if (k_.schleifen.empty()) {   // Vom Parser gemeldet.
        return;
    }
    emittiere(a.abbruch ? MAnweisungArt::ABBRUCH : MAnweisungArt::WEITER);
    if (k_.zustand.erreichbar) {
        Schleifenkontext& s = *k_.schleifen.back();
        (a.abbruch ? s.abbruch : s.weiter).push_back(k_.zustand);
    }
    beendeStelle();
}

/** @brief Vermerkt in allen offenen Schleifen, dass sie an dieser Stelle verlassen werden können. */
void Analyse::verlasseSchleifen() {
    if (k_.zustand.erreichbar) {
        for (Schleifenkontext* s : k_.schleifen) {
            s->verlaesstFunktion = true;
        }
    }
}

/** @brief Übersetzt "Das Programm endet hier." (REQ-SEM-07). */
void Analyse::programmende() {
    if (k_.funktion != nullptr) {   // Vom Parser gemeldet.
        return;
    }
    verlasseSchleifen();
    emittiere(MAnweisungArt::PROGRAMMENDE);
    beendeStelle();
}

/** @brief Übersetzt "Die Funktion endet hier." mit dem Standardwert des Rückgabetyps (REQ-SEM-07). @param a Anweisung. */
void Analyse::funktionsende(const ast::Anweisung& a) {
    if (k_.funktion == nullptr) {   // Vom Parser gemeldet.
        return;
    }
    verlasseSchleifen();
    const FunktionInfo& f = *k_.funktion;
    MAusdruckPtr wert;
    if (f.gibtZurueck && !f.wahl.offen) {
        if (f.rueckgabe.art == TypArt::EINZELWERT) {
            wert = std::move(ausKonst(standardwert(f.rueckgabe.element), a.stelle).modell);
        } else {
            const VarId leer = hilfsvariable(kontextknoten(), "#Leer", f.rueckgabe);
            emittiere(MAnweisungArt::ANLEGEN).variable = leer;
            wert = modellVariable(leer);
        }
    }
    emittiere(MAnweisungArt::RUECKGABE).wert = std::move(wert);
    beendeStelle();
}

/** @brief Sammelt die Variablen einer Bedingung ohne Meldungen. @param bedingung Bedingung oder nullptr. @return Variablen in der Reihenfolge des Quelltexts, jede einmal. */
std::vector<VarId> Analyse::variablenIn(const ast::Bedingung* bedingung) {
    std::vector<VarId> gefunden;
    if (bedingung == nullptr) {
        return gefunden;
    }
    if (bedingung->art == ast::BedingungsArt::VERGLEICH) {
        sammleVariablen(bedingung->links.get(), gefunden);
        sammleVariablen(bedingung->rechts.get(), gefunden);
        return gefunden;
    }
    for (const ast::Bedingung* teil : {bedingung->a.get(), bedingung->b.get()}) {
        for (const VarId v : variablenIn(teil)) {
            if (std::find(gefunden.begin(), gefunden.end(), v) == gefunden.end()) {
                gefunden.push_back(v);
            }
        }
    }
    return gefunden;
}

/** @brief Sammelt die Variablen eines Ausdrucks ohne Meldungen. @param ausdruck Ausdruck oder nullptr. @param ziel Nimmt neue Variablen auf. */
void Analyse::sammleVariablen(const ast::Ausdruck* ausdruck, std::vector<VarId>& ziel) {
    if (ausdruck == nullptr) {
        return;
    }
    const auto nimm = [&ziel](const std::optional<VarId>& v) {
        if (v && std::find(ziel.begin(), ziel.end(), *v) == ziel.end()) {
            ziel.push_back(*v);
        }
    };
    bool gemeldet = false;
    ++stumm_;
    switch (ausdruck->art) {
    case ast::AusdrucksArt::NAME: nimm(findeVariable(ast::als<ast::NameAusdruck>(*ausdruck).name, gemeldet)); break;
    case ast::AusdrucksArt::FELD: nimm(findeBesitzer(ast::als<ast::FeldAusdruck>(*ausdruck))); break;
    case ast::AusdrucksArt::ELEMENT: {
        const auto& e = ast::als<ast::ElementAusdruck>(*ausdruck);
        nimm(findeVariable(e.behaelter, gemeldet));
        sammleVariablen(e.position.get(), ziel);
        sammleVariablen(e.zeile.get(), ziel);
        break;
    }
    case ast::AusdrucksArt::PRONOMEN:
    case ast::AusdrucksArt::NOMEN:
        if (const std::optional<Ziel> z = bezugsziel(0, {}, ausdruck->stelle); z && z->art != Ziel::Art::NUR_ERGEBNIS) {
            nimm(z->variable);
        }
        break;
    case ast::AusdrucksArt::RECHNUNG:
        sammleVariablen(ast::als<ast::RechnungAusdruck>(*ausdruck).links.get(), ziel);
        sammleVariablen(ast::als<ast::RechnungAusdruck>(*ausdruck).rechts.get(), ziel);
        break;
    case ast::AusdrucksArt::NEGATION: sammleVariablen(ast::als<ast::NegationAusdruck>(*ausdruck).operand.get(), ziel); break;
    case ast::AusdrucksArt::TEXT:
        for (const ast::Textteil& teil : ast::als<ast::TextAusdruck>(*ausdruck).teile) {
            sammleVariablen(teil.ausdruck.get(), ziel);
        }
        break;
    case ast::AusdrucksArt::ZAHL:
    case ast::AusdrucksArt::DIES:
    case ast::AusdrucksArt::ERGEBNIS:
    case ast::AusdrucksArt::FEHLER: break;
    }
    --stumm_;
}

} // namespace deutsch::semantik

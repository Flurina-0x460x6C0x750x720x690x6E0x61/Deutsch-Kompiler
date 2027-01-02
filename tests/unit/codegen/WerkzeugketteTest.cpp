/**
 * @file WerkzeugketteTest.cpp
 * @brief Tests der Codegenerierung: Modelle von Hand bauen, Programme erzeugen, ausführen und beobachten.
 *
 * Grundlage sind nur Werkzeugkette.hpp, Modell.hpp, Typ.hpp, die Header der
 * Laufzeit und Fehlermeldungen.hpp.
 */
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "TestRahmen.hpp"
#include "deutsch/codegen/Werkzeugkette.hpp"
#include "deutsch/diagnose/Fehlermeldungen.hpp"

namespace {

using namespace deutsch;
using namespace deutsch::semantik;
using deu::Rechenart;
namespace fs = std::filesystem;

using Ausdruck = MAusdruckPtr;
using Anweisung = std::unique_ptr<MAnweisung>;

constexpr Wertart GANZ = Wertart::GANZZAHL;
constexpr Wertart KOMMA = Wertart::KOMMAZAHL;
constexpr Wertart TEXT = Wertart::TEXT;
/** @brief Steht für einen beliebigen Exit-Code ungleich 0, wenn die Dokumentation keinen nennt. */
constexpr int IRGENDEIN_FEHLER = -1000;

// ----------------------------------------------------------------- Typen

/** @brief Erzeugt einen Arraytyp. @param art Elementart. @param zeilen Zeilen, 0 bei einer Dimension. @param felder Felder je Zeile. @return Typ. */
Typ arrayTyp(Wertart art, std::int64_t zeilen, std::int64_t felder) {
    Typ typ;
    typ.art = TypArt::ARRAY;
    typ.element = art;
    typ.zeilen = zeilen;
    typ.felder = felder;
    return typ;
}

/** @brief Erzeugt den Typ void oder WAHRHEIT. @param art Art. @return Typ. */
Typ nurArt(TypArt art) {
    Typ typ;
    typ.art = art;
    return typ;
}

// ------------------------------------------------------------- Ausdrücke

/** @brief Legt einen Ausdruck mit Operanden an. @param art Art. @param typ Ergebnistyp. @param kinder Operanden. @return Ausdruck. */
template <class... K> Ausdruck knoten(MAusdruckArt art, Typ typ, K... kinder) {
    auto a = std::make_unique<MAusdruck>();
    a->art = art;
    a->typ = typ;
    (a->kinder.push_back(std::move(kinder)), ...);
    return a;
}

/** @brief Erzeugt eine Ganzzahlkonstante. @param wert Wert. @return Ausdruck. */
Ausdruck ganz(std::int64_t wert) {
    auto a = knoten(MAusdruckArt::KONSTANTE, einzelwert(GANZ));
    a->ganz = deu::ganzzahlAus(wert);
    return a;
}

/** @brief Erzeugt die größte Ganzzahl 2^128 - 1. @return Ausdruck. */
Ausdruck groessteGanzzahl() {
    auto a = ganz(0);
    a->ganz = deu::Ganzzahl{{~0ULL, ~0ULL, 0, 0}};
    return a;
}

/** @brief Erzeugt die kleinste Ganzzahl -2^128. @return Ausdruck. */
Ausdruck kleinsteGanzzahl() {
    auto a = ganz(0);
    a->ganz = deu::Ganzzahl{{0, 0, ~0ULL, ~0ULL}};
    return a;
}

/** @brief Liest eine Kommazahl. @param literal Zahl, z. B. "1,5". @return Wert. */
deu::Kommazahl kommaWert(const std::string& literal) {
    deu::Kommazahl wert{};
    VERLANGE(deu::liesKommazahl(wert, literal.data(), literal.size()) == deu::Zahlstatus::OK);
    return wert;
}

/** @brief Erzeugt eine Kommazahlkonstante. @param literal Zahl, z. B. "1,5". @return Ausdruck. */
Ausdruck komma(const std::string& literal) {
    auto a = knoten(MAusdruckArt::KONSTANTE, einzelwert(KOMMA));
    a->komma = kommaWert(literal);
    return a;
}

/** @brief Erzeugt eine Textkonstante. @param wert Inhalt. @return Ausdruck. */
Ausdruck text(const std::string& wert) {
    auto a = knoten(MAusdruckArt::KONSTANTE, einzelwert(TEXT));
    a->text = wert;
    return a;
}

/** @brief Wandelt in einen Einzelwert um. @param ziel Zielart. @param a Ausgangswert. @param warnen Bitmaske. @return Ausdruck. */
Ausdruck alsArt(Wertart ziel, Ausdruck a, std::int64_t warnen = 0) {
    auto u = knoten(MAusdruckArt::UMWANDLUNG, einzelwert(ziel), std::move(a));
    u->warnen = warnen;
    return u;
}

/** @brief Erzeugt eine Rechnung. @param ziel Art des Ergebnisses. @param a Links. @param op Operation. @param b Rechts. @param warnen Bitmaske. @return Ausdruck. */
Ausdruck rechnung(Wertart ziel, Ausdruck a, Rechenart op, Ausdruck b, std::int64_t warnen = 0) {
    auto r = knoten(MAusdruckArt::RECHNUNG, einzelwert(ziel), std::move(a), std::move(b));
    r->op = op;
    r->warnen = warnen;
    return r;
}

/** @brief Addiert zwei Ganzzahlen. @param a Links. @param b Rechts. @return Ausdruck. */
Ausdruck plus(Ausdruck a, Ausdruck b) { return rechnung(GANZ, std::move(a), Rechenart::SUMME, std::move(b)); }

/** @brief Hängt Texte aneinander. @param teile Texte. @return Ausdruck. */
template <class... K> Ausdruck verkette(K... teile) {
    return knoten(MAusdruckArt::VERKETTUNG, einzelwert(TEXT), std::move(teile)...);
}

/** @brief Vergleicht als Zahlen oder nach Länge. @param a Links. @param v Operation. @param b Rechts. @param art VERGLEICH oder LAENGENVERGLEICH. @param warnen Bitmaske. @return Ausdruck. */
Ausdruck vergleich(Ausdruck a, Vergleich v, Ausdruck b, MAusdruckArt art = MAusdruckArt::VERGLEICH, std::int64_t warnen = 0) {
    auto r = knoten(art, nurArt(TypArt::WAHRHEIT), std::move(a), std::move(b));
    r->vergleich = v;
    r->warnen = warnen;
    return r;
}

/** @brief Verknüpft Wahrheitswerte. @param art UND, ODER, NICHT oder TEXTGLEICH. @param kinder Operanden. @return Ausdruck. */
template <class... K> Ausdruck logik(MAusdruckArt art, K... kinder) {
    return knoten(art, nurArt(TypArt::WAHRHEIT), std::move(kinder)...);
}

/** @brief Erzeugt eine immer wahre Bedingung. @return Ausdruck. */
Ausdruck wahr() { return logik(MAusdruckArt::WAHR); }
/** @brief Erzeugt eine immer falsche Bedingung. @return Ausdruck. */
Ausdruck falsch() { return logik(MAusdruckArt::NICHT, wahr()); }

/** @brief Erzeugt eine neue Liste. @param art Elementart. @param elemente Elemente in dieser Art. @return Ausdruck. */
template <class... K> Ausdruck liste(Wertart art, K... elemente) {
    return knoten(MAusdruckArt::LISTE, listeVon(art), std::move(elemente)...);
}

// ----------------------------------------------------------- Anweisungen

/** @brief Sammelt Anweisungen. @param anweisungen Anweisungen in Reihenfolge. @return Block. */
template <class... A> MBlock block(A... anweisungen) {
    MBlock b;
    (b.push_back(std::move(anweisungen)), ...);
    return b;
}

/** @brief Legt eine Anweisung an. @param art Art. @param ziel Ziel oder nullptr. @param wert Wert oder nullptr. @param anzeige Anzeigetext, Dateiname oder nullptr. @return Anweisung. */
Anweisung anweisung(MAnweisungArt art, Ausdruck ziel = nullptr, Ausdruck wert = nullptr, Ausdruck anzeige = nullptr) {
    auto a = std::make_unique<MAnweisung>();
    a->art = art;
    a->ziel = std::move(ziel);
    a->wert = std::move(wert);
    a->anzeige = std::move(anzeige);
    return a;
}

/** @brief Weist zu. @param ziel Ziel. @param wert Wert gleichen Typs. @return Anweisung. */
Anweisung setze(Ausdruck ziel, Ausdruck wert) { return anweisung(MAnweisungArt::ZUWEISEN, std::move(ziel), std::move(wert)); }

/** @brief Setzt eine Variable auf den Standardwert. @param id Variable. @return Anweisung. */
Anweisung anlegen(VariableId id) {
    auto a = anweisung(MAnweisungArt::ANLEGEN);
    a->variable = id;
    return a;
}

/** @brief Gibt einen Einzelwert aus. @param wert Wert. @param modus Ausgabemodus. @return Anweisung. */
Anweisung ausgabe(Ausdruck wert, DeuModus modus = DeuModus::NORMAL) {
    auto a = anweisung(MAnweisungArt::AUSGEBEN, nullptr, std::move(wert));
    a->modus = modus;
    return a;
}

/** @brief Gibt eine Liste oder ein Array in eckigen Klammern aus, damit auch leere sichtbar sind. @param wert Liste oder Array. @return Anweisung. */
Anweisung zeigeAlles(Ausdruck wert) { return ausgabe(verkette(text("["), alsArt(TEXT, std::move(wert)), text("]"))); }

/** @brief Hängt an eine Liste an. @param ziel Liste. @param wert Element. @return Anweisung. */
Anweisung haengeAn(Ausdruck ziel, Ausdruck wert) { return anweisung(MAnweisungArt::LISTE_ANHAENGEN, std::move(ziel), std::move(wert)); }

/** @brief Lässt eine Listenvariable auf eine andere Liste zeigen. @param id Variable. @param quelle VARIABLE. @return Anweisung. */
Anweisung referenz(VariableId id, Ausdruck quelle) {
    auto a = anweisung(MAnweisungArt::REFERENZ, nullptr, std::move(quelle));
    a->variable = id;
    return a;
}

/** @brief Verzweigt. @param bedingung Bedingung. @param dann Block bei wahr. @param sonst Block bei falsch. @return Anweisung. */
Anweisung wenn(Ausdruck bedingung, MBlock dann, MBlock sonst = {}) {
    auto a = anweisung(MAnweisungArt::WENN, nullptr, std::move(bedingung));
    a->koerper = std::move(dann);
    a->sonst = std::move(sonst);
    return a;
}

/** @brief Gibt "ja" oder "nein" aus. @param bedingung Bedingung. @return Anweisung. */
Anweisung frage(Ausdruck bedingung) {
    return wenn(std::move(bedingung), block(ausgabe(text("ja"))), block(ausgabe(text("nein"))));
}

/** @brief Erzeugt eine Schleife. @param kopf true: auch vor dem ersten Durchlauf prüfen. @param bedingung Bedingung. @param koerper Körper. @param schritt Schritt. @return Anweisung. */
Anweisung schleife(bool kopf, Ausdruck bedingung, MBlock koerper, MBlock schritt = {}) {
    auto a = anweisung(MAnweisungArt::SCHLEIFE, nullptr, std::move(bedingung));
    a->kopfgeprueft = kopf;
    a->koerper = std::move(koerper);
    a->schritt = std::move(schritt);
    return a;
}

/** @brief Springt zum Schritt. @return Anweisung. */
Anweisung weiter() { return anweisung(MAnweisungArt::WEITER); }
/** @brief Verlässt die Schleife. @return Anweisung. */
Anweisung abbruch() { return anweisung(MAnweisungArt::ABBRUCH); }
/** @brief Kehrt zurück. @param wert Wert oder nullptr. @return Anweisung. */
Anweisung rueckgabe(Ausdruck wert = nullptr) { return anweisung(MAnweisungArt::RUECKGABE, nullptr, std::move(wert)); }
/** @brief Wertet aus und verwirft. @param wert Ausdruck. @return Anweisung. */
Anweisung auswerten(Ausdruck wert) { return anweisung(MAnweisungArt::AUSWERTEN, nullptr, std::move(wert)); }

/** @brief Liest eine Zeile. @param ziel Ziel. @param zahlenabfrage Ob nach einer Zahl gefragt wurde. @return Anweisung. */
Anweisung eingabe(Ausdruck ziel, bool zahlenabfrage) {
    auto a = anweisung(MAnweisungArt::EINGEBEN, std::move(ziel));
    a->zahlenabfrage = zahlenabfrage;
    return a;
}

/** @brief Schreibt in eine Datei. @param name Dateiname. @param inhalt Text. @param anhaengen true: anhängen. @return Anweisung. */
Anweisung schreibe(Ausdruck name, Ausdruck inhalt, bool anhaengen) {
    auto a = anweisung(MAnweisungArt::DATEI_SCHREIBEN, nullptr, std::move(inhalt), std::move(name));
    a->anhaengen = anhaengen;
    return a;
}

/** @brief Liest eine Datei. @param name Dateiname. @return Ausdruck. */
Ausdruck dateiinhalt(const std::string& name) { return knoten(MAusdruckArt::DATEIINHALT, einzelwert(TEXT), text(name)); }

/** @brief Löst einen Laufzeitfehler aus. @param fehler Fehler. @param anzeige Anzeigetext oder nullptr. @return Anweisung. */
Anweisung laufzeitfehler(DeuFehler fehler, Ausdruck anzeige = nullptr) {
    auto a = anweisung(MAnweisungArt::LAUFZEITFEHLER, nullptr, nullptr, std::move(anzeige));
    a->fehler = fehler;
    return a;
}

// ---------------------------------------------------------------- Modell

/** @brief Baut ein Modell schrittweise auf. */
struct Bau {
    Modell modell;   ///< Entstehendes Modell.

    /** @brief Beginnt ein leeres Programm. */
    Bau() { modell.hauptprogramm.rueckgabe = nurArt(TypArt::KEIN); }

    /** @brief Nimmt eine Variable auf. @param typ Typ. @param istGlobal Ob global. @param istReferenz Ob Referenzparameter. @param name Name. @return Index. */
    VariableId neu(Typ typ, bool istGlobal, bool istReferenz, const std::string& name) {
        modell.variablen.push_back(Variable{name, typ, istGlobal, istReferenz});
        return static_cast<VariableId>(modell.variablen.size() - 1);
    }
    /** @brief Legt eine globale Variable an. @param typ Typ. @param name Name. @return Index. */
    VariableId global(Typ typ, const std::string& name = "g") {
        modell.globale.push_back(neu(typ, true, false, name));
        return modell.globale.back();
    }
    /** @brief Legt eine lokale Variable an. @param f Funktion. @param typ Typ. @param name Name. @return Index. */
    VariableId lokal(FunktionId f, Typ typ, const std::string& name = "l") {
        modell.funktionen[f].lokale.push_back(neu(typ, false, false, name));
        return modell.funktionen[f].lokale.back();
    }
    /** @brief Legt eine Hilfsvariable des Hauptprogramms an. @param typ Typ. @return Index. */
    VariableId hilfs(Typ typ) {
        modell.hauptprogramm.lokale.push_back(neu(typ, false, false, "h"));
        return modell.hauptprogramm.lokale.back();
    }
    /** @brief Fügt einen Parameter hinzu. @param f Funktion. @param typ Typ. @param istReferenz Ob Referenz. @param name Name. @return Index. */
    VariableId param(FunktionId f, Typ typ, bool istReferenz = false, const std::string& name = "p") {
        modell.funktionen[f].parameter.push_back(neu(typ, false, istReferenz, name));
        return modell.funktionen[f].parameter.back();
    }
    /** @brief Legt eine Funktion mit leerem Körper an. @param rueck Rückgabetyp. @param name Name. @return Index. */
    FunktionId funktion(Typ rueck = nurArt(TypArt::KEIN), const std::string& name = "f") {
        Funktion f;
        f.name = name;
        f.rueckgabe = rueck;
        modell.funktionen.push_back(std::move(f));
        return static_cast<FunktionId>(modell.funktionen.size() - 1);
    }
    /** @brief Setzt den Körper einer Funktion. @param f Funktion. @param anweisungen Anweisungen. */
    template <class... A> void koerper(FunktionId f, A... anweisungen) {
        modell.funktionen[f].koerper = block(std::move(anweisungen)...);
    }
    /** @brief Hängt Anweisungen an das Hauptprogramm an. @param anweisungen Anweisungen. */
    template <class... A> void haupt(A... anweisungen) {
        (modell.hauptprogramm.koerper.push_back(std::move(anweisungen)), ...);
    }
    /** @brief Legt einen Strukturtyp an. @param felder Arten der Felder. @param name Name. @return Typ. */
    Typ struktur(const std::vector<Wertart>& felder, const std::string& name = "S") {
        auto s = std::make_unique<Strukturtyp>();
        s->name = name;
        for (Wertart art : felder) s->felder.push_back({name + "Feld" + std::to_string(s->felder.size()), art});
        Typ typ;
        typ.art = TypArt::STRUKTUR;
        typ.struktur = s.get();
        modell.strukturen.push_back(std::move(s));
        return typ;
    }
    /** @brief Liest eine Variable. @param id Variable. @return Ausdruck. */
    Ausdruck v(VariableId id) const {
        auto a = knoten(MAusdruckArt::VARIABLE, modell.variablen[id].typ);
        a->variable = id;
        return a;
    }
    /** @brief Liest ein Strukturfeld. @param id Strukturvariable. @param nummer Feld ab 0. @return Ausdruck. */
    Ausdruck feld(VariableId id, std::uint32_t nummer) const {
        auto a = knoten(MAusdruckArt::FELD, einzelwert(modell.variablen[id].typ.struktur->felder[nummer].art), v(id));
        a->index = nummer;
        return a;
    }
    /** @brief Liest ein Listenelement. @param id Liste. @param position Position ab 1. @return Ausdruck. */
    Ausdruck element(VariableId id, Ausdruck position) const {
        return knoten(MAusdruckArt::LISTENELEMENT, einzelwert(modell.variablen[id].typ.element), v(id), std::move(position));
    }
    /** @brief Liest ein Feld eines eindimensionalen Arrays. @param id Array. @param nummer Feld ab 1. @return Ausdruck. */
    Ausdruck zelle(VariableId id, Ausdruck nummer) const {
        return knoten(MAusdruckArt::ARRAYELEMENT, einzelwert(modell.variablen[id].typ.element), v(id), std::move(nummer));
    }
    /** @brief Liest ein Feld eines zweidimensionalen Arrays. @param id Array. @param zeile Zeile ab 1. @param nummer Feld ab 1. @return Ausdruck. */
    Ausdruck zelle2(VariableId id, Ausdruck zeile, Ausdruck nummer) const {
        return knoten(MAusdruckArt::ARRAYELEMENT, einzelwert(modell.variablen[id].typ.element), v(id), std::move(nummer),
                      std::move(zeile));
    }
    /** @brief Ruft eine Funktion auf. @param f Funktion. @param argumente Argumente. @return Ausdruck. */
    template <class... K> Ausdruck ruf(FunktionId f, K... argumente) const {
        auto a = knoten(MAusdruckArt::AUFRUF, modell.funktionen[f].rueckgabe, std::move(argumente)...);
        a->funktion = f;
        return a;
    }
    /** @brief Erhöht eine Ganzzahlvariable um 1. @param id Variable. @return Anweisung. */
    Anweisung hoch(VariableId id) const { return setze(v(id), plus(v(id), ganz(1))); }
    /** @brief Zählt eine Variable von 1 bis zu einer Grenze. @param id Zähler, vorher angelegt. @param bis Letzter Wert. @param inhalt Körper. @return Anweisungen für das Setzen und die Schleife. */
    Anweisung zaehle(VariableId id, std::int64_t bis, MBlock inhalt) const {
        MBlock alles = block(setze(v(id), ganz(1)),
                             schleife(true, vergleich(v(id), Vergleich::KLEINER_GLEICH, ganz(bis)), std::move(inhalt), block(hoch(id))));
        return wenn(wahr(), std::move(alles));
    }
};

// ------------------------------------------------------------- Ausführen

/** @brief Temporärer Ordner, der am Ende gelöscht wird. */
struct Ordner {
    fs::path pfad;   ///< Absoluter Pfad.
    /** @brief Legt den Ordner an. */
    Ordner() {
        std::string muster = (fs::temp_directory_path() / "deutsch-codegen-XXXXXX").string();
        VERLANGE(mkdtemp(muster.data()) != nullptr);
        pfad = muster;
    }
    /** @brief Löscht den Ordner samt Inhalt. */
    ~Ordner() {
        std::error_code fehler;
        fs::permissions(pfad, fs::perms::owner_all, fehler);
        fs::remove_all(pfad, fehler);
    }
    Ordner(const Ordner&) = delete;
    Ordner& operator=(const Ordner&) = delete;
    /** @brief Zählt die Einträge. @return Anzahl. */
    std::size_t anzahl() const {
        return static_cast<std::size_t>(std::distance(fs::directory_iterator(pfad), fs::directory_iterator()));
    }
};

/** @brief Liest eine Datei. @param pfad Pfad. @return Inhalt, leer bei einem Fehler. */
std::string lies(const fs::path& pfad) {
    std::ifstream ein(pfad, std::ios::binary);
    return {std::istreambuf_iterator<char>(ein), {}};
}

/** @brief Schreibt eine Datei. @param pfad Pfad. @param inhalt Inhalt. */
void lege(const fs::path& pfad, const std::string& inhalt) { std::ofstream(pfad, std::ios::binary) << inhalt; }

/** @brief Beobachtetes Verhalten eines Programms. */
struct Lauf {
    std::string aus;      ///< stdout.
    std::string fehler;   ///< stderr ohne letzten Zeilenumbruch.
    int code = 0;         ///< Exit-Code, bei einem Signal dessen negative Nummer.
};

/** @brief Führt ein Programm aus; nach 60 s bricht es ab. @param programm Pfad. @param ein Inhalt von stdin. @return Verhalten. */
Lauf starte(const fs::path& programm, const std::string& ein = "") {
    Ordner protokoll;
    const std::string e = protokoll.pfad / "ein", a = protokoll.pfad / "aus", f = protokoll.pfad / "fehler", p = programm;
    lege(e, ein);
    const pid_t kind = fork();
    VERLANGE(kind >= 0);
    if (kind == 0) {
        dup2(open(e.c_str(), O_RDONLY), 0);
        dup2(open(a.c_str(), O_WRONLY | O_CREAT, 0600), 1);
        dup2(open(f.c_str(), O_WRONLY | O_CREAT, 0600), 2);
        alarm(60);
        execl(p.c_str(), p.c_str(), static_cast<char*>(nullptr));
        _exit(127);
    }
    int status = 0;
    waitpid(kind, &status, 0);
    Lauf lauf{lies(a), lies(f), WIFEXITED(status) ? WEXITSTATUS(status) : -WTERMSIG(status)};
    if (lauf.fehler.ends_with('\n')) lauf.fehler.pop_back();
    return lauf;
}

/** @brief Erzeugt ein Programm und verlangt Erfolg. @param bau Modell. @param werte Werte-Arrays. @return ELF-Datei. */
std::string erzeuge(const Bau& bau, const codegen::WerteArrays& werte = {}) {
    std::string fehler;
    std::string programm = codegen::erzeugeProgramm(bau.modell, werte, codegen::eingebetteteLaufzeit(), fehler);
    PRUEFE_GLEICH(std::string(), fehler);
    VERLANGE(!programm.empty());
    return programm;
}

/** @brief Erzeugt ein Programm in einem Ordner und führt es aus. @param bau Modell. @param ordner Zielordner. @param ein stdin. @param werte Werte-Arrays. @return Verhalten. */
Lauf fuehreAus(const Bau& bau, const Ordner& ordner, const std::string& ein = "", const codegen::WerteArrays& werte = {}) {
    const fs::path pfad = ordner.pfad / "programm";
    VERLANGE(codegen::schreibeProgramm(pfad, erzeuge(bau, werte)));
    return starte(pfad, ein);
}

/** @brief Ersetzt einen Platzhalter. @param meldung Meldung. @param platzhalter Platzhalter samt Klammern. @param wert Ersatz. @return Meldung. */
std::string ersetze(std::string meldung, const std::string& platzhalter, const std::string& wert) {
    const auto stelle = meldung.find(platzhalter);
    VERLANGE(stelle != std::string::npos);
    return meldung.replace(stelle, platzhalter.size(), wert);
}

/** @brief Prüft Ausgabe, stderr und Exit-Code 0. @param bau Modell. @param aus Erwartetes stdout. @param ein stdin. @param fehler Erwartetes stderr. */
void pruefe(const Bau& bau, const std::string& aus, const std::string& ein = "", const std::string& fehler = "") {
    Ordner ordner;
    const Lauf lauf = fuehreAus(bau, ordner, ein);
    PRUEFE_GLEICH(aus, lauf.aus);
    PRUEFE_GLEICH(fehler, lauf.fehler);
    PRUEFE_GLEICH(0, lauf.code);
}

/** @brief Prüft einen Laufzeitfehler. @param bau Modell. @param meldung Erwartetes stderr. @param code Erwarteter Exit-Code oder IRGENDEIN_FEHLER. */
void pruefeFehler(const Bau& bau, const std::string& meldung, int code) {
    Ordner ordner;
    const Lauf lauf = fuehreAus(bau, ordner);
    PRUEFE_GLEICH(meldung, lauf.fehler);
    if (code == IRGENDEIN_FEHLER) {
        PRUEFE(lauf.code > 0);
    } else {
        PRUEFE_GLEICH(code, lauf.code);
    }
}

/** @brief Erwartete Meldung für einen Index außerhalb. @param vorlage Meldung. @param index Index. @param platzhalter Platzhalter der Länge. @param laenge Länge. @return Meldung. */
std::string indexMeldung(const char* vorlage, const std::string& index, const std::string& platzhalter, const std::string& laenge) {
    return ersetze(ersetze(vorlage, "<Index>", index), platzhalter, laenge);
}

/** @brief Erwartete Rundungswarnung. @param vorher Kommazahl. @param nachher Ganzzahl. @return Meldung. */
std::string rundungsMeldung(const std::string& vorher, const std::string& nachher) {
    return ersetze(ersetze(WARNUNG_LAUFZEIT_GLEITKOMMAZAHL_ALS_GANZZAHL, "<Gleitkommazahl>", vorher),
                   "<Ganzzahlwert nach der Rundung>", nachher);
}

/** @brief Erzeugt Werte-Arrays mit 250001 verschiedenen Ganzzahlen und Brüchen ab 0 unter 1. @return Arrays. */
codegen::WerteArrays werteArrays() {
    codegen::WerteArrays werte;
    const char* brueche[] = {"0,0", "0,125", "0,25", "0,5", "0,75", "0,999"};
    std::vector<deu::Kommazahl> vorrat;
    for (const char* b : brueche) vorrat.push_back(kommaWert(b));
    for (std::size_t i = 0; i < codegen::MASTERTABELLE_EINTRAEGE; ++i) {
        werte.ganzzahlen.push_back(deu::ganzzahlAus(static_cast<std::int64_t>(i * 7919)));
        werte.brueche.push_back(vorrat[i % vorrat.size()]);
    }
    return werte;
}

} // namespace

// ======================================================== Werkzeugkette

TEST(Werkzeugkette, EingebetteteLaufzeitIstArArchivMitElfDateien) {
    const std::string_view laufzeit = codegen::eingebetteteLaufzeit();
    PRUEFE(laufzeit.starts_with("!<arch>\n"));
    PRUEFE(laufzeit.find("\x7f" "ELF") != std::string_view::npos);
}

TEST(Werkzeugkette, LeeresProgrammEndetMitNull) { pruefe(Bau(), ""); }

TEST(Werkzeugkette, ProgrammIstStatischesElfFuerX86) {
    const std::string elf = erzeuge(Bau());
    VERLANGE(elf.size() > 64);
    PRUEFE(elf.starts_with("\x7f" "ELF"));
    PRUEFE_GLEICH(2, static_cast<int>(elf[4]));    // 64 Bit
    PRUEFE_GLEICH(1, static_cast<int>(elf[5]));    // Little Endian
    PRUEFE_GLEICH(62, static_cast<int>(elf[18]));  // x86-64
    std::uint64_t tabelle = 0;
    std::uint16_t groesse = 0, anzahl = 0;
    std::memcpy(&tabelle, elf.data() + 32, 8);
    std::memcpy(&groesse, elf.data() + 54, 2);
    std::memcpy(&anzahl, elf.data() + 56, 2);
    VERLANGE(anzahl > 0 && tabelle + std::uint64_t{groesse} * anzahl <= elf.size());
    for (std::size_t i = 0; i < anzahl; ++i) {
        std::uint32_t art = 0;
        std::memcpy(&art, elf.data() + tabelle + i * groesse, 4);
        PRUEFE(art != 3);  // PT_INTERP: dynamisch gelinkt
    }
}

TEST(Werkzeugkette, UnbrauchbareLaufzeitLiefertBeschreibung) {
    std::string fehler;
    PRUEFE(codegen::erzeugeProgramm(Bau().modell, {}, "", fehler).empty());
    PRUEFE(!fehler.empty());
}

TEST(Werkzeugkette, KeineNamenImProgramm) {
    Bau b;
    const Typ s = b.struktur({TEXT, GANZ}, "Quastenflosser");
    const auto g = b.global(s, "Zwergpinguin");
    const auto f = b.funktion(einzelwert(GANZ), "Nebelkraehe");
    const auto p = b.param(f, einzelwert(GANZ), false, "Siebenschlaefer");
    const auto r = b.param(f, listeVon(GANZ), true, "Wanderfalke");
    const auto l = b.lokal(f, einzelwert(GANZ), "Mauersegler");
    const auto liste1 = b.global(listeVon(GANZ), "Eichelhaeher");
    b.modell.hauptprogramm.name = "Haubentaucher";
    b.koerper(f, anlegen(l), setze(b.v(l), plus(b.v(p), ganz(1))), haengeAn(b.v(r), b.v(l)), rueckgabe(b.v(l)));
    b.haupt(setze(b.feld(g, 1), b.ruf(f, ganz(4), b.v(liste1))), ausgabe(b.feld(g, 1)));
    const std::string elf = erzeuge(b);
    for (const char* name : {"Quastenflosser", "Zwergpinguin", "Nebelkraehe", "Siebenschlaefer", "Wanderfalke", "Mauersegler",
                             "Eichelhaeher", "Haubentaucher"}) {
        if (elf.find(name) != std::string::npos) deutsch::test::fehlschlag(__FILE__, __LINE__, std::string("Name im Programm: ") + name);
    }
    pruefe(b, "5\n");
}

TEST(SchreibeProgramm, SchreibtInhaltUndMachtAusfuehrbar) {
    Ordner o;
    const std::string inhalt("a\0b\xff\n", 5);
    PRUEFE(codegen::schreibeProgramm(o.pfad / "ziel", inhalt));
    PRUEFE_GLEICH(inhalt, lies(o.pfad / "ziel"));
    PRUEFE_GLEICH(0, access((o.pfad / "ziel").c_str(), X_OK));
    PRUEFE_GLEICH(1, o.anzahl());
}

TEST(SchreibeProgramm, ErsetztVorhandeneDateiDurchUmbenennen) {
    Ordner o;
    lege(o.pfad / "ziel", "eine viel längere alte Fassung");
    fs::create_hard_link(o.pfad / "ziel", o.pfad / "alt");
    PRUEFE(codegen::schreibeProgramm(o.pfad / "ziel", "neu"));
    PRUEFE_GLEICH(std::string("neu"), lies(o.pfad / "ziel"));
    PRUEFE_GLEICH(std::string("eine viel längere alte Fassung"), lies(o.pfad / "alt"));
    PRUEFE_GLEICH(0, access((o.pfad / "ziel").c_str(), X_OK));
    PRUEFE_GLEICH(2, o.anzahl());
}

TEST(SchreibeProgramm, FehlenderOrdner) {
    Ordner o;
    PRUEFE(!codegen::schreibeProgramm(o.pfad / "fehlt" / "ziel", "x"));
    PRUEFE_GLEICH(0, o.anzahl());
}

TEST(SchreibeProgramm, ZielIstOrdnerLaesstKeineZwischendateiZurueck) {
    Ordner o;
    fs::create_directory(o.pfad / "ziel");
    lege(o.pfad / "ziel" / "datei", "bleibt");
    PRUEFE(!codegen::schreibeProgramm(o.pfad / "ziel", "x"));
    PRUEFE_GLEICH(1, o.anzahl());
    PRUEFE_GLEICH(std::string("bleibt"), lies(o.pfad / "ziel" / "datei"));
}

TEST(SchreibeProgramm, OrdnerOhneSchreibrecht) {
    if (geteuid() == 0) return;
    Ordner o;
    fs::permissions(o.pfad, fs::perms::owner_read | fs::perms::owner_exec);
    PRUEFE(!codegen::schreibeProgramm(o.pfad / "ziel", "x"));
    PRUEFE_GLEICH(0, o.anzahl());
}

// ======================================== Konstanten, Variablen, Ausgabe

TEST(Ausdruck, Konstanten) {
    Bau b;
    b.haupt(ausgabe(ganz(0)), ausgabe(ganz(-42)), ausgabe(groessteGanzzahl()), ausgabe(kleinsteGanzzahl()), ausgabe(komma("1,25")),
            ausgabe(komma("5")), ausgabe(komma("-0,00001")), ausgabe(text("")), ausgabe(text("Grüße, 世界")), ausgabe(text("a\nb\tc")));
    pruefe(b, "0\n-42\n340282366920938463463374607431768211455\n-340282366920938463463374607431768211456\n1,25\n5,0\n-0,00001\n"
              "\nGrüße, 世界\na\nb\tc\n");
}

TEST(Ausdruck, LangerText) {
    const std::string lang(100000, 'x');
    Bau b;
    b.haupt(ausgabe(text(lang)));
    pruefe(b, lang + "\n");
}

TEST(Anweisung, AusgabeModi) {
    Bau b;
    b.haupt(ausgabe(text("Hallo Welt"), DeuModus::NORMAL), ausgabe(text("Hallo Welt"), DeuModus::GROSS),
            ausgabe(text("Hallo Welt"), DeuModus::KLEIN));
    pruefe(b, "Hallo Welt\nHALLO WELT\nhallo welt\n");
}

TEST(Variablen, GlobaleHabenStandardwert) {
    Bau b;
    const Typ s = b.struktur({GANZ, KOMMA, TEXT});
    const auto i = b.global(einzelwert(GANZ)), d = b.global(einzelwert(KOMMA)), t = b.global(einzelwert(TEXT));
    const auto l = b.global(listeVon(TEXT)), a = b.global(arrayTyp(GANZ, 0, 3)), st = b.global(s);
    b.haupt(ausgabe(b.v(i)), ausgabe(b.v(d)), ausgabe(verkette(text("<"), b.v(t), text(">"))), zeigeAlles(b.v(l)), zeigeAlles(b.v(a)),
            ausgabe(b.feld(st, 0)), ausgabe(b.feld(st, 1)), ausgabe(verkette(text("<"), b.feld(st, 2), text(">"))));
    pruefe(b, "0\n0,0\n<>\n[]\n[0, 0 und 0]\n0\n0,0\n<>\n");
}

TEST(Variablen, AnlegenSetztJedenTypZurueck) {
    Bau b;
    const Typ s = b.struktur({GANZ, KOMMA, TEXT});
    const auto f = b.funktion();
    const auto i = b.lokal(f, einzelwert(GANZ)), d = b.lokal(f, einzelwert(KOMMA)), t = b.lokal(f, einzelwert(TEXT));
    const auto l = b.lokal(f, listeVon(GANZ)), a = b.lokal(f, arrayTyp(TEXT, 0, 2)), st = b.lokal(f, s);
    const auto n = b.global(einzelwert(GANZ));
    b.koerper(f, b.zaehle(n, 2, block(
        anlegen(i), anlegen(d), anlegen(t), anlegen(l), anlegen(a), anlegen(st),
        ausgabe(b.v(i)), ausgabe(b.v(d)), ausgabe(verkette(text("<"), b.v(t), text(">"))), zeigeAlles(b.v(l)),
        ausgabe(verkette(text("<"), b.zelle(a, ganz(1)), b.zelle(a, ganz(2)), text(">"))),
        ausgabe(b.feld(st, 0)), ausgabe(b.feld(st, 1)), ausgabe(verkette(text("<"), b.feld(st, 2), text(">"))),
        setze(b.v(i), ganz(9)), setze(b.v(d), komma("9,5")), setze(b.v(t), text("alt")), haengeAn(b.v(l), ganz(9)),
        setze(b.zelle(a, ganz(1)), text("alt")), setze(b.feld(st, 0), ganz(9)), setze(b.feld(st, 1), komma("9,5")),
        setze(b.feld(st, 2), text("alt")))));
    b.haupt(auswerten(b.ruf(f)));
    const std::string einmal = "0\n0,0\n<>\n[]\n<>\n0\n0,0\n<>\n";
    pruefe(b, einmal + einmal);
}

TEST(Variablen, HilfsvariablenDesHauptprogramms) {
    Bau b;
    const auto h = b.hilfs(einzelwert(GANZ)), l = b.hilfs(listeVon(TEXT));
    b.haupt(anlegen(h), anlegen(l), setze(b.v(h), ganz(7)), haengeAn(b.v(l), text("x")), ausgabe(b.v(h)), zeigeAlles(b.v(l)));
    pruefe(b, "7\n[x]\n");
}

TEST(Variablen, SehrViele) {
    Bau b;
    const auto f = b.funktion(einzelwert(GANZ));
    std::vector<VariableId> globale, lokale;
    for (int i = 0; i < 400; ++i) {
        globale.push_back(b.global(einzelwert(GANZ)));
        lokale.push_back(b.lokal(f, einzelwert(GANZ)));
    }
    MBlock koerper;
    for (std::size_t i = 0; i < lokale.size(); ++i) {
        koerper.push_back(anlegen(lokale[i]));
        koerper.push_back(setze(b.v(lokale[i]), plus(b.v(globale[i]), ganz(1))));
    }
    Ausdruck summe = ganz(0);
    for (VariableId id : lokale) summe = plus(std::move(summe), b.v(id));
    koerper.push_back(rueckgabe(std::move(summe)));
    b.modell.funktionen[f].koerper = std::move(koerper);
    for (std::size_t i = 0; i < globale.size(); ++i) b.haupt(setze(b.v(globale[i]), ganz(static_cast<std::int64_t>(i))));
    b.haupt(ausgabe(b.ruf(f)), ausgabe(b.v(globale[0])), ausgabe(b.v(globale[399])));
    pruefe(b, "80200\n0\n399\n");  // Summe 0..399 plus 400
}

// ========================================================== Umwandlung

TEST(Umwandlung, ZwischenEinzelwerten) {
    Bau b;
    b.haupt(ausgabe(alsArt(TEXT, ganz(-5))), ausgabe(alsArt(TEXT, komma("2,5"))), ausgabe(alsArt(KOMMA, ganz(3))),
            ausgabe(alsArt(GANZ, komma("2,5"))), ausgabe(alsArt(GANZ, komma("3,5"))), ausgabe(alsArt(GANZ, komma("-2,5"))),
            ausgabe(alsArt(GANZ, text(" 22 "))), ausgabe(alsArt(GANZ, text("Anna"))), ausgabe(alsArt(GANZ, text(""))),
            ausgabe(alsArt(KOMMA, text("1,25"))), ausgabe(alsArt(KOMMA, text("Anna"))), ausgabe(alsArt(GANZ, text("  "))));
    pruefe(b, "-5\n2,5\n3,0\n2\n4\n-2\n22\n382\n0\n1,25\n382,0\n0\n");
}

TEST(Umwandlung, WarntNurMitGesetztemBit) {
    Bau a;
    a.haupt(ausgabe(alsArt(GANZ, text("22"), DEU_WARNE_LINKS)));
    pruefe(a, "22\n", "", WARNUNG_LAUFZEIT_STRING_IN_ZAHL);
    Bau b;
    b.haupt(ausgabe(alsArt(GANZ, text("Anna"), DEU_WARNE_LINKS)));
    pruefe(b, "382\n", "", WARNUNG_LAUFZEIT_STRING_IN_ZAHL_BYTE_SUMME);
    Bau c;
    c.haupt(ausgabe(alsArt(GANZ, komma("2,5"), DEU_WARNE_RUNDUNG)));
    pruefe(c, "2\n", "", rundungsMeldung("2,5", "2"));
    Bau d;
    d.haupt(ausgabe(alsArt(GANZ, komma("3,0"), DEU_WARNE_RUNDUNG)));  // auch bei glatten Werten
    pruefe(d, "3\n", "", rundungsMeldung("3,0", "3"));
}

TEST(Umwandlung, ListeUndArrayInText) {
    Bau b;
    const auto a = b.global(arrayTyp(GANZ, 2, 2));
    b.haupt(zeigeAlles(liste(GANZ)), zeigeAlles(liste(GANZ, ganz(1))), zeigeAlles(liste(GANZ, ganz(1), ganz(2))),
            zeigeAlles(liste(GANZ, ganz(1), ganz(2), ganz(3))), zeigeAlles(liste(KOMMA, komma("1,5"), komma("2"))),
            zeigeAlles(liste(TEXT, text("a"), text("b"), text("c"))), setze(b.zelle2(a, ganz(1), ganz(1)), ganz(1)),
            setze(b.zelle2(a, ganz(1), ganz(2)), ganz(2)), setze(b.zelle2(a, ganz(2), ganz(1)), ganz(3)),
            setze(b.zelle2(a, ganz(2), ganz(2)), ganz(4)), zeigeAlles(b.v(a)));
    pruefe(b, "[]\n[1]\n[1 und 2]\n[1, 2 und 3]\n[1,5 und 2,0]\n[a, b und c]\n[1, 2, 3 und 4]\n");
}

// ============================================================= Rechnen

TEST(Rechnung, GanzzahlenUndKommazahlen) {
    Bau b;
    b.haupt(ausgabe(rechnung(GANZ, ganz(7), Rechenart::SUMME, ganz(2))), ausgabe(rechnung(GANZ, ganz(7), Rechenart::DIFFERENZ, ganz(9))),
            ausgabe(rechnung(GANZ, ganz(7), Rechenart::PRODUKT, ganz(-2))), ausgabe(rechnung(KOMMA, ganz(7), Rechenart::QUOTIENT, ganz(2))),
            ausgabe(rechnung(KOMMA, komma("1,5"), Rechenart::SUMME, komma("2,25"))),
            ausgabe(rechnung(KOMMA, komma("1,5"), Rechenart::DIFFERENZ, ganz(2))),
            ausgabe(rechnung(KOMMA, ganz(3), Rechenart::PRODUKT, komma("0,5"))),
            ausgabe(rechnung(KOMMA, komma("1"), Rechenart::QUOTIENT, komma("8"))));
    pruefe(b, "9\n-2\n-14\n3,5\n3,75\n-0,5\n1,5\n0,125\n");
}

TEST(Rechnung, SpeichertInDerZielart) {
    Bau b;
    b.haupt(ausgabe(rechnung(GANZ, ganz(7), Rechenart::QUOTIENT, ganz(2))), ausgabe(rechnung(KOMMA, ganz(7), Rechenart::SUMME, ganz(2))),
            ausgabe(rechnung(TEXT, ganz(7), Rechenart::SUMME, ganz(2))), ausgabe(rechnung(GANZ, komma("1,25"), Rechenart::SUMME, komma("1,25"))));
    pruefe(b, "4\n9,0\n9\n2\n");
    Bau c;
    c.haupt(ausgabe(rechnung(GANZ, ganz(7), Rechenart::QUOTIENT, ganz(2), DEU_WARNE_RUNDUNG)));
    pruefe(c, "4\n", "", rundungsMeldung("3,5", "4"));
}

TEST(Rechnung, MitTexten) {
    Bau b;
    b.haupt(ausgabe(rechnung(TEXT, text("ab"), Rechenart::SUMME, text("cd"))), ausgabe(rechnung(TEXT, text("ab"), Rechenart::PRODUKT, ganz(3))),
            ausgabe(rechnung(TEXT, ganz(2), Rechenart::PRODUKT, text("xy"))),
            ausgabe(verkette(text("<"), rechnung(TEXT, text("ab"), Rechenart::PRODUKT, ganz(0)), text(">"))),
            ausgabe(rechnung(GANZ, text("10"), Rechenart::DIFFERENZ, text("3"))));
    pruefe(b, "abcd\nababab\nxyxy\n<>\n7\n");
}

TEST(Rechnung, WarnbitsGeltenJeOperand) {
    Bau a;
    a.haupt(ausgabe(rechnung(GANZ, text("10"), Rechenart::DIFFERENZ, text("Anna"), DEU_WARNE_LINKS)));
    pruefe(a, "-372\n", "", WARNUNG_LAUFZEIT_STRING_IN_ZAHL);
    Bau b;
    b.haupt(ausgabe(rechnung(GANZ, text("10"), Rechenart::DIFFERENZ, text("Anna"), DEU_WARNE_RECHTS)));
    pruefe(b, "-372\n", "", WARNUNG_LAUFZEIT_STRING_IN_ZAHL_BYTE_SUMME);
}

TEST(Rechnung, WiederholungMitGerundeterAnzahl) {
    Bau b;
    b.haupt(ausgabe(rechnung(TEXT, text("ab"), Rechenart::PRODUKT, komma("2,5"), DEU_WARNE_RUNDUNG)));
    pruefe(b, "abab\n", "",
           ersetze(ersetze(ersetze(WARNUNG_LAUFZEIT_TEXT_GLEITKOMMAZAHL_MAL_WIEDERHOLT, "<Text>", "ab"), "<Gleitkommazahl>", "2,5"),
                   "<Wert nach der Rundung>", "2"));
}

TEST(Rechnung, ZielIstZugleichOperand) {
    Bau b;
    const auto x = b.global(einzelwert(GANZ)), t = b.global(einzelwert(TEXT));
    b.haupt(setze(b.v(x), ganz(3)), setze(b.v(x), rechnung(GANZ, b.v(x), Rechenart::PRODUKT, b.v(x))), ausgabe(b.v(x)),
            setze(b.v(t), text("a")), setze(b.v(t), verkette(b.v(t), b.v(t), b.v(t))), ausgabe(b.v(t)));
    pruefe(b, "9\naaa\n");
}

TEST(Rechnung, TiefVerschachtelt) {
    Bau b;
    Ausdruck links = ganz(0), rechts = ganz(0);
    for (int i = 1; i <= 300; ++i) {
        links = plus(std::move(links), ganz(i));
        rechts = plus(ganz(i), std::move(rechts));
    }
    b.haupt(ausgabe(rechnung(GANZ, std::move(links), Rechenart::DIFFERENZ, std::move(rechts))));
    pruefe(b, "0\n");
}

TEST(Rechnung, Laufzeitfehler) {
    Bau a;
    a.haupt(ausgabe(rechnung(KOMMA, ganz(1), Rechenart::QUOTIENT, ganz(0))));
    pruefeFehler(a, LAUFZEITFEHLER_DIVISION_DURCH_NULL, 8);
    Bau b;
    b.haupt(ausgabe(rechnung(TEXT, text("x"), Rechenart::PRODUKT, ganz(-1))));
    pruefeFehler(b, LAUFZEITFEHLER_TEXT_WENIGER_ALS_NULL_MAL, 8);
    Bau c;
    c.haupt(ausgabe(plus(groessteGanzzahl(), ganz(1))));
    pruefeFehler(c, LAUFZEITFEHLER_GANZZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH, 7);
    Bau d;
    d.haupt(ausgabe(rechnung(KOMMA, komma("1e78912"), Rechenart::PRODUKT, komma("1e78912"))));
    pruefeFehler(d, LAUFZEITFEHLER_KOMMAZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH, 7);
}

TEST(Ausdruck, Verkettung) {
    Bau b;
    b.haupt(ausgabe(verkette(text("allein"))), ausgabe(verkette(text("a"), text(""), text("ö"), alsArt(TEXT, ganz(1)))));
    pruefe(b, "allein\naö1\n");
}

TEST(Ausdruck, Negation) {
    Bau b;
    b.haupt(ausgabe(knoten(MAusdruckArt::NEGATION, einzelwert(GANZ), ganz(5))),
            ausgabe(knoten(MAusdruckArt::NEGATION, einzelwert(GANZ), ganz(-5))),
            ausgabe(knoten(MAusdruckArt::NEGATION, einzelwert(KOMMA), komma("1,5"))),
            ausgabe(knoten(MAusdruckArt::NEGATION, einzelwert(KOMMA), komma("0"))));
    pruefe(b, "-5\n5\n-1,5\n0,0\n");
    Bau c;
    c.haupt(ausgabe(knoten(MAusdruckArt::NEGATION, einzelwert(GANZ), kleinsteGanzzahl())));
    Ordner o;
    PRUEFE_GLEICH(7, fuehreAus(c, o).code);
}

// ========================================================= Bedingungen

TEST(Bedingung, VergleichAlleOperationen) {
    struct Fall { Vergleich v; const char* ergebnis; };  // kleiner, gleich, größer
    for (const Fall& f : {Fall{Vergleich::GROESSER, "nein\nnein\nja\n"}, Fall{Vergleich::KLEINER, "ja\nnein\nnein\n"},
                          Fall{Vergleich::GROESSER_GLEICH, "nein\nja\nja\n"}, Fall{Vergleich::KLEINER_GLEICH, "ja\nja\nnein\n"},
                          Fall{Vergleich::GLEICH, "nein\nja\nnein\n"}, Fall{Vergleich::UNGLEICH, "ja\nnein\nja\n"}}) {
        Bau b;
        b.haupt(frage(vergleich(ganz(-1), f.v, ganz(2))), frage(vergleich(ganz(2), f.v, ganz(2))), frage(vergleich(ganz(3), f.v, ganz(2))));
        b.haupt(frage(vergleich(komma("1,5"), f.v, ganz(2))), frage(vergleich(ganz(2), f.v, komma("2"))),
                frage(vergleich(komma("2,5"), f.v, komma("2,25"))));
        b.haupt(frage(vergleich(text("1"), f.v, ganz(2))), frage(vergleich(komma("2"), f.v, text("2"))),
                frage(vergleich(text("Anna"), f.v, text("381"))));
        const auto laenge = MAusdruckArt::LAENGENVERGLEICH;
        b.haupt(frage(vergleich(text("äöü"), f.v, text("abcd"), laenge)), frage(vergleich(text("äöü"), f.v, text("abc"), laenge)),
                frage(vergleich(text("a"), f.v, text(""), laenge)));
        const std::string e = f.ergebnis;
        pruefe(b, e + e + e + e);
    }
}

TEST(Bedingung, VergleichWarntJeOperand) {
    Bau a;
    a.haupt(frage(vergleich(text("2"), Vergleich::GLEICH, ganz(2), MAusdruckArt::VERGLEICH, DEU_WARNE_LINKS)));
    pruefe(a, "ja\n", "", WARNUNG_LAUFZEIT_STRING_IN_ZAHL);
    Bau b;
    b.haupt(frage(vergleich(ganz(382), Vergleich::GLEICH, text("Anna"), MAusdruckArt::VERGLEICH, DEU_WARNE_RECHTS)));
    pruefe(b, "ja\n", "", WARNUNG_LAUFZEIT_STRING_IN_ZAHL_BYTE_SUMME);
}

TEST(Bedingung, Textgleich) {
    Bau b;
    const auto art = MAusdruckArt::TEXTGLEICH;
    b.haupt(frage(logik(art, text("Öl"), verkette(text("Ö"), text("l")))), frage(logik(art, text("a"), text("A"))),
            frage(logik(art, text("a"), text("a "))), frage(logik(art, text(""), text(""))), frage(logik(art, text("1"), text("1,0"))));
    pruefe(b, "ja\nnein\nnein\nja\nnein\n");
}

TEST(Bedingung, WahrheitstafelnUndKurzschluss) {
    for (bool und : {true, false}) {
        for (bool l : {false, true}) {
            for (bool r : {false, true}) {
                Bau b;
                const auto f = b.funktion(einzelwert(GANZ));
                b.koerper(f, ausgabe(text("rechts")), rueckgabe(ganz(r ? 1 : 0)));
                b.haupt(frage(logik(und ? MAusdruckArt::UND : MAusdruckArt::ODER, l ? wahr() : falsch(),
                                    vergleich(b.ruf(f), Vergleich::GLEICH, ganz(1)))));
                const bool ergebnis = und ? l && r : l || r;
                pruefe(b, std::string(und == l ? "rechts\n" : "") + (ergebnis ? "ja\n" : "nein\n"));
            }
        }
    }
}

TEST(Bedingung, KurzschlussVermeidetLaufzeitfehler) {
    Bau b;
    const auto l = b.global(listeVon(GANZ));
    b.haupt(frage(logik(MAusdruckArt::UND, falsch(), vergleich(b.element(l, ganz(1)), Vergleich::GLEICH, ganz(1)))),
            frage(logik(MAusdruckArt::ODER, wahr(), vergleich(b.element(l, ganz(1)), Vergleich::GLEICH, ganz(1)))));
    pruefe(b, "nein\nja\n");
}

TEST(Bedingung, Verschachtelt) {
    Bau b;
    b.haupt(frage(logik(MAusdruckArt::NICHT, logik(MAusdruckArt::UND, logik(MAusdruckArt::ODER, falsch(), wahr()),
                                                   logik(MAusdruckArt::NICHT, logik(MAusdruckArt::ODER, falsch(), falsch()))))),
            frage(logik(MAusdruckArt::ODER, logik(MAusdruckArt::UND, wahr(), falsch()), logik(MAusdruckArt::UND, wahr(), wahr()))));
    pruefe(b, "nein\nja\n");
}

// ========================================== Verzweigungen und Schleifen

TEST(Ablauf, LeereBloecke) {
    Bau b;
    const auto i = b.global(einzelwert(GANZ));
    b.haupt(wenn(wahr(), {}), wenn(falsch(), {}), wenn(wahr(), {}, block(ausgabe(text("falsch")))),
            wenn(falsch(), block(ausgabe(text("falsch"))), {}), schleife(true, falsch(), {}), schleife(false, falsch(), {}),
            schleife(true, vergleich(b.v(i), Vergleich::KLEINER, ganz(3)), {}, block(b.hoch(i))), ausgabe(b.v(i)));
    pruefe(b, "3\n");
}

TEST(Ablauf, KopfUndFussgepruefteSchleife) {
    Bau b;
    const auto i = b.global(einzelwert(GANZ));
    b.haupt(schleife(true, falsch(), block(ausgabe(text("kopf")))), schleife(false, falsch(), block(ausgabe(text("fuss"))), block(ausgabe(text("schritt")))),
            schleife(true, vergleich(b.v(i), Vergleich::KLEINER, ganz(2)), block(ausgabe(b.v(i))), block(b.hoch(i), ausgabe(text("s")))),
            schleife(false, vergleich(b.v(i), Vergleich::KLEINER, ganz(4)), block(ausgabe(b.v(i))), block(b.hoch(i))));
    pruefe(b, "fuss\nschritt\n0\ns\n1\ns\n2\n3\n");
}

TEST(Ablauf, WeiterUndAbbruchVerschachtelt) {
    Bau b;
    const auto i = b.global(einzelwert(GANZ)), j = b.global(einzelwert(GANZ));
    auto gib = [&] { return ausgabe(verkette(alsArt(TEXT, b.v(i)), text("-"), alsArt(TEXT, b.v(j)))); };
    b.haupt(b.zaehle(i, 4, block(
        wenn(vergleich(b.v(i), Vergleich::GLEICH, ganz(2)), block(weiter())),
        b.zaehle(j, 5, block(wenn(vergleich(b.v(j), Vergleich::GLEICH, ganz(2)), block(weiter())),
                             wenn(vergleich(b.v(j), Vergleich::GLEICH, ganz(4)), block(wenn(wahr(), block(abbruch())))), gib())),
        ausgabe(text("nach innen")), wenn(vergleich(b.v(i), Vergleich::GLEICH, ganz(3)), block(abbruch())), ausgabe(text("ende")))),
        ausgabe(b.v(i)), ausgabe(b.v(j)));
    pruefe(b, "1-1\n1-3\nnach innen\nende\n3-1\n3-3\nnach innen\n3\n4\n");
}

TEST(Ablauf, EndlosschleifeMitAbbruchUndWeiterInFussgeprueft) {
    Bau b;
    const auto i = b.global(einzelwert(GANZ));
    b.haupt(schleife(true, wahr(), block(b.hoch(i), wenn(vergleich(b.v(i), Vergleich::GROESSER, ganz(5)), block(abbruch())), weiter(), ausgabe(text("nie"))),
                     block(ausgabe(text("schritt")))),
            ausgabe(b.v(i)), schleife(false, falsch(), block(weiter(), ausgabe(text("nie"))), block(ausgabe(text("letzter")))));
    pruefe(b, "schritt\nschritt\nschritt\nschritt\nschritt\n6\nletzter\n");
}

TEST(Ablauf, TiefVerschachtelteVerzweigungen) {
    Bau b;
    MBlock innen = block(ausgabe(text("innen")));
    for (int i = 0; i < 100; ++i) {
        MBlock aussen = i % 2 == 0 ? block(wenn(wahr(), std::move(innen), block(ausgabe(text("nie")))))
                                   : block(wenn(falsch(), block(ausgabe(text("nie"))), std::move(innen)));
        innen = std::move(aussen);
    }
    for (auto& a : innen) b.haupt(std::move(a));
    pruefe(b, "innen\n");
}

TEST(Ablauf, GrosserSchleifenkoerper) {
    Bau b;
    const auto i = b.global(einzelwert(GANZ)), s = b.global(einzelwert(GANZ));
    MBlock koerper;
    for (int k = 0; k < 2000; ++k) koerper.push_back(b.hoch(s));
    b.haupt(b.zaehle(i, 3, std::move(koerper)), ausgabe(b.v(s)));
    pruefe(b, "6000\n");
}

TEST(Ablauf, Programmende) {
    Bau b;
    const auto f = b.funktion();
    b.koerper(f, ausgabe(text("vorher")), anweisung(MAnweisungArt::PROGRAMMENDE), ausgabe(text("nie")));
    b.haupt(schleife(true, wahr(), block(auswerten(b.ruf(f)))), ausgabe(text("nie")));
    pruefe(b, "vorher\n");
}

TEST(Ablauf, AusgeloesteLaufzeitfehler) {
    Bau a;
    a.haupt(laufzeitfehler(DeuFehler::RUECKGABE_OHNE_ERGEBNIS));
    pruefeFehler(a, LAUFZEITFEHLER_RUECKGABE_OHNE_ERGEBNIS, 8);
    Bau b;
    b.haupt(laufzeitfehler(DeuFehler::WERT_NICHT_IN_STRUKTUR, verkette(text("Bir"), text("ne"))));
    pruefeFehler(b, ersetze(LAUFZEITFEHLER_WERT_NICHT_IN_STRUKTUR, "<Wert>", "Birne"), 8);
}

// ========================================================== Funktionen

TEST(Funktionen, RueckgabeOhneAnweisungAmEnde) {
    Bau b;
    const Typ s = b.struktur({GANZ, TEXT, KOMMA});
    const auto i = b.funktion(einzelwert(GANZ)), d = b.funktion(einzelwert(KOMMA)), t = b.funktion(einzelwert(TEXT));
    const auto l = b.funktion(listeVon(GANZ)), a = b.funktion(arrayTyp(GANZ, 0, 2)), st = b.funktion(s), v = b.funktion();
    const auto ziel = b.global(s);
    b.haupt(ausgabe(b.ruf(i)), ausgabe(b.ruf(d)), ausgabe(verkette(text("<"), b.ruf(t), text(">"))), zeigeAlles(b.ruf(l)), zeigeAlles(b.ruf(a)),
            setze(b.feld(ziel, 0), ganz(5)), setze(b.feld(ziel, 1), text("alt")), setze(b.v(ziel), b.ruf(st)), ausgabe(b.feld(ziel, 0)),
            ausgabe(verkette(text("<"), b.feld(ziel, 1), text(">"))), ausgabe(b.feld(ziel, 2)), auswerten(b.ruf(v)));
    pruefe(b, "0\n0,0\n<>\n[]\n[0 und 0]\n0\n<>\n0,0\n");
}

TEST(Funktionen, RueckgabeVerlaesstSchleifen) {
    Bau b;
    const auto f = b.funktion(einzelwert(GANZ));
    const auto i = b.lokal(f, einzelwert(GANZ));
    b.koerper(f, anlegen(i), schleife(true, wahr(), block(schleife(false, wahr(), block(b.hoch(i), wenn(vergleich(b.v(i), Vergleich::GLEICH, ganz(4)), block(rueckgabe(b.v(i)))))))),
              ausgabe(text("nie")));
    const auto v = b.funktion();
    b.koerper(v, ausgabe(text("v")), rueckgabe(), ausgabe(text("nie")));
    b.haupt(ausgabe(b.ruf(f)), auswerten(b.ruf(v)), auswerten(b.ruf(f)), ausgabe(text("ende")));
    pruefe(b, "4\nv\nende\n");
}

TEST(Funktionen, RekursionBehaeltLokaleWerte) {
    Bau b;
    const auto f = b.funktion(einzelwert(GANZ));
    const auto n = b.param(f, einzelwert(GANZ));
    b.koerper(f, wenn(vergleich(b.v(n), Vergleich::KLEINER, ganz(2)), block(rueckgabe(b.v(n)))),
              rueckgabe(plus(b.ruf(f, plus(b.v(n), ganz(-1))), b.ruf(f, plus(b.v(n), ganz(-2))))));
    const auto h = b.funktion(listeVon(GANZ));
    const auto m = b.param(h, einzelwert(GANZ));
    const auto l = b.lokal(h, listeVon(GANZ));
    b.koerper(h, anlegen(l), wenn(vergleich(b.v(m), Vergleich::GROESSER, ganz(0)), block(setze(b.v(l), b.ruf(h, plus(b.v(m), ganz(-1)))))),
              haengeAn(b.v(l), b.v(m)), rueckgabe(b.v(l)));
    b.haupt(ausgabe(b.ruf(f, ganz(15))), zeigeAlles(b.ruf(h, ganz(4))));
    pruefe(b, "610\n[0, 1, 2, 3 und 4]\n");
}

TEST(Funktionen, WechselseitigeRekursion) {
    Bau b;
    const auto gerade = b.funktion(einzelwert(TEXT)), ungerade = b.funktion(einzelwert(TEXT));
    const auto g = b.param(gerade, einzelwert(GANZ)), u = b.param(ungerade, einzelwert(GANZ));
    b.koerper(gerade, wenn(vergleich(b.v(g), Vergleich::GLEICH, ganz(0)), block(rueckgabe(text("gerade")))), rueckgabe(b.ruf(ungerade, plus(b.v(g), ganz(-1)))));
    b.koerper(ungerade, wenn(vergleich(b.v(u), Vergleich::GLEICH, ganz(0)), block(rueckgabe(text("ungerade")))), rueckgabe(b.ruf(gerade, plus(b.v(u), ganz(-1)))));
    b.haupt(ausgabe(b.ruf(gerade, ganz(1001))), ausgabe(b.ruf(gerade, ganz(500))));
    pruefe(b, "ungerade\ngerade\n");
}

TEST(Funktionen, EndloseRekursionMeldetVollenStapel) {
    Bau b;
    const auto f = b.funktion();
    b.koerper(f, auswerten(b.ruf(f)));
    b.haupt(auswerten(b.ruf(f)));
    pruefeFehler(b, LAUFZEITFEHLER_STAPEL_VOLL, IRGENDEIN_FEHLER);
}

TEST(Funktionen, VieleParameterAllerArten) {
    Bau b;
    const Typ s = b.struktur({TEXT});
    const auto f = b.funktion(einzelwert(TEXT));
    const auto x = b.global(einzelwert(GANZ)), st = b.global(s);
    Ausdruck aufruf = b.ruf(f);
    std::vector<Ausdruck> teile;
    std::string erwartet;
    for (int i = 0; i < 20; ++i) {
        const auto g = b.param(f, einzelwert(GANZ)), k = b.param(f, einzelwert(KOMMA)), t = b.param(f, einzelwert(TEXT));
        const auto l = b.param(f, listeVon(GANZ));
        teile.push_back(alsArt(TEXT, b.v(g)));
        teile.push_back(alsArt(TEXT, b.v(k)));
        teile.push_back(b.v(t));
        teile.push_back(alsArt(TEXT, b.v(l)));
        const std::string z = std::to_string(i);
        aufruf->kinder.push_back(ganz(i));
        aufruf->kinder.push_back(komma(z + ",5"));
        aufruf->kinder.push_back(text("t" + z + ":"));
        aufruf->kinder.push_back(liste(GANZ, ganz(i), ganz(i + 1)));
        erwartet += z + z + ",5t" + z + ":" + z + " und " + std::to_string(i + 1);
    }
    const auto r = b.param(f, einzelwert(GANZ), true), p = b.param(f, s);
    aufruf->kinder.push_back(b.v(x));
    aufruf->kinder.push_back(b.v(st));
    teile.push_back(b.feld(p, 0));
    Ausdruck alles = verkette(text(""));
    for (auto& t : teile) alles->kinder.push_back(std::move(t));
    b.koerper(f, setze(b.v(r), ganz(77)), rueckgabe(std::move(alles)));
    b.haupt(setze(b.feld(st, 0), text("!")), ausgabe(std::move(aufruf)), ausgabe(b.v(x)));
    pruefe(b, erwartet + "!\n77\n");
}

TEST(Funktionen, WertparameterSindTiefeKopien) {
    Bau b;
    const Typ s = b.struktur({GANZ, TEXT});
    const auto f = b.funktion();
    const auto pi = b.param(f, einzelwert(GANZ)), pt = b.param(f, einzelwert(TEXT)), pl = b.param(f, listeVon(GANZ));
    const auto pa = b.param(f, arrayTyp(GANZ, 0, 2)), ps = b.param(f, s);
    const auto i = b.global(einzelwert(GANZ)), t = b.global(einzelwert(TEXT)), l = b.global(listeVon(GANZ));
    const auto a = b.global(arrayTyp(GANZ, 0, 2)), st = b.global(s);
    b.koerper(f, setze(b.v(pi), ganz(9)), setze(b.v(pt), text("neu")), setze(b.element(pl, ganz(1)), ganz(9)), haengeAn(b.v(pl), ganz(9)),
              setze(b.zelle(pa, ganz(1)), ganz(9)), setze(b.feld(ps, 0), ganz(9)), zeigeAlles(b.v(pl)), zeigeAlles(b.v(pa)), ausgabe(b.feld(ps, 0)));
    b.haupt(setze(b.v(i), ganz(1)), setze(b.v(t), text("alt")), setze(b.v(l), liste(GANZ, ganz(1))), setze(b.feld(st, 0), ganz(1)),
            auswerten(b.ruf(f, b.v(i), b.v(t), b.v(l), b.v(a), b.v(st))), ausgabe(b.v(i)), ausgabe(b.v(t)), zeigeAlles(b.v(l)), zeigeAlles(b.v(a)),
            ausgabe(b.feld(st, 0)));
    pruefe(b, "[9 und 9]\n[9 und 0]\n9\n1\nalt\n[1]\n[0 und 0]\n1\n");
}

TEST(Funktionen, ReferenzparameterAllerTypen) {
    Bau b;
    const Typ s = b.struktur({GANZ, TEXT});
    const auto f = b.funktion();
    const auto pi = b.param(f, einzelwert(GANZ), true), pk = b.param(f, einzelwert(KOMMA), true), pt = b.param(f, einzelwert(TEXT), true);
    const auto pl = b.param(f, listeVon(GANZ), true), pa = b.param(f, arrayTyp(GANZ, 2, 2), true), ps = b.param(f, s, true);
    const auto i = b.global(einzelwert(GANZ)), k = b.global(einzelwert(KOMMA)), t = b.global(einzelwert(TEXT)), l = b.global(listeVon(GANZ));
    const auto a = b.global(arrayTyp(GANZ, 2, 2)), st = b.global(s);
    b.koerper(f, b.hoch(pi), setze(b.v(pk), komma("2,5")), setze(b.v(pt), verkette(b.v(pt), text("+"))), haengeAn(b.v(pl), b.v(pi)),
              setze(b.element(pl, ganz(1)), ganz(8)), setze(b.zelle2(pa, ganz(2), ganz(1)), ganz(7)), setze(b.feld(ps, 1), text("feld")));
    b.haupt(setze(b.v(i), ganz(4)), setze(b.v(t), text("t")), setze(b.v(l), liste(GANZ, ganz(0))),
            auswerten(b.ruf(f, b.v(i), b.v(k), b.v(t), b.v(l), b.v(a), b.v(st))), ausgabe(b.v(i)), ausgabe(b.v(k)), ausgabe(b.v(t)), zeigeAlles(b.v(l)),
            zeigeAlles(b.v(a)), ausgabe(b.feld(st, 1)));
    pruefe(b, "5\n2,5\nt+\n[8 und 5]\n[0, 0, 7 und 0]\nfeld\n");
}

TEST(Funktionen, ReferenzWirdWeitergereicht) {
    Bau b;
    const auto f = b.funktion();
    const auto n = b.param(f, einzelwert(GANZ)), r = b.param(f, einzelwert(GANZ), true), l = b.param(f, listeVon(GANZ), true);
    b.koerper(f, wenn(vergleich(b.v(n), Vergleich::GLEICH, ganz(0)), block(rueckgabe())), b.hoch(r), haengeAn(b.v(l), b.v(n)),
              auswerten(b.ruf(f, plus(b.v(n), ganz(-1)), b.v(r), b.v(l))));
    const auto aussen = b.funktion();
    const auto x = b.lokal(aussen, einzelwert(GANZ)), y = b.lokal(aussen, listeVon(GANZ));
    b.koerper(aussen, anlegen(x), anlegen(y), auswerten(b.ruf(f, ganz(4), b.v(x), b.v(y))), ausgabe(b.v(x)), zeigeAlles(b.v(y)));
    b.haupt(auswerten(b.ruf(aussen)));
    pruefe(b, "4\n[4, 3, 2 und 1]\n");
}

TEST(Funktionen, ReferenzparameterAlsWertargument) {
    Bau b;
    const auto wert = b.funktion();
    const auto w = b.param(wert, listeVon(GANZ));
    b.koerper(wert, haengeAn(b.v(w), ganz(2)), zeigeAlles(b.v(w)));
    const auto ref = b.funktion();
    const auto r = b.param(ref, listeVon(GANZ), true);
    b.koerper(ref, auswerten(b.ruf(wert, b.v(r))), zeigeAlles(b.v(r)));
    const auto l = b.global(listeVon(GANZ));
    b.haupt(haengeAn(b.v(l), ganz(1)), auswerten(b.ruf(ref, b.v(l))));
    pruefe(b, "[1 und 2]\n[1]\n");
}

TEST(Funktionen, AufrufeAlsArgumente) {
    Bau b;
    const auto f = b.funktion(einzelwert(GANZ));
    const auto x = b.param(f, einzelwert(GANZ)), y = b.param(f, einzelwert(GANZ)), z = b.param(f, einzelwert(GANZ));
    b.koerper(f, rueckgabe(plus(rechnung(GANZ, b.v(x), Rechenart::PRODUKT, ganz(100)), plus(rechnung(GANZ, b.v(y), Rechenart::PRODUKT, ganz(10)), b.v(z)))));
    b.haupt(ausgabe(b.ruf(f, b.ruf(f, ganz(0), ganz(0), ganz(1)), b.ruf(f, ganz(0), ganz(0), ganz(2)), b.ruf(f, ganz(0), ganz(0), ganz(3)))));
    pruefe(b, "123\n");
}

TEST(Funktionen, ZugewiesenesErgebnisIstKopie) {
    Bau b;
    const auto g = b.global(listeVon(GANZ)), x = b.global(listeVon(GANZ));
    const auto f = b.funktion(listeVon(GANZ));
    b.koerper(f, rueckgabe(b.v(g)));
    const auto h = b.funktion();
    const auto p = b.param(h, listeVon(GANZ));
    b.koerper(h, haengeAn(b.v(p), ganz(3)));
    b.haupt(haengeAn(b.v(g), ganz(1)), setze(b.v(x), b.ruf(f)), haengeAn(b.v(x), ganz(2)), auswerten(b.ruf(h, b.ruf(f))), zeigeAlles(b.v(g)), zeigeAlles(b.v(x)));
    pruefe(b, "[1]\n[1 und 2]\n");
}

// ============================================================== Listen

TEST(Listen, ElementeLesenUndSetzen) {
    Bau b;
    const auto g = b.global(listeVon(GANZ)), k = b.global(listeVon(KOMMA)), t = b.global(listeVon(TEXT));
    b.haupt(setze(b.v(g), liste(GANZ, ganz(1), ganz(2), ganz(3))), setze(b.v(k), liste(KOMMA, komma("1,5"), komma("2,5"))), setze(b.v(t), liste(TEXT, text("a"), text("b"))),
            setze(b.element(g, ganz(3)), plus(b.element(g, ganz(1)), b.element(g, ganz(3)))), setze(b.element(k, ganz(1)), komma("9")), setze(b.element(t, b.element(g, ganz(2))), text("z")),
            ausgabe(b.element(g, ganz(3))), ausgabe(b.element(k, ganz(1))), ausgabe(b.element(t, ganz(1))), ausgabe(b.element(t, ganz(2))));
    pruefe(b, "4\n9,0\na\nz\n");
}

TEST(Listen, IndexAusserhalb) {
    for (const std::int64_t index : {0, 3, -1}) {
        for (bool lesen : {true, false}) {
            Bau b;
            const auto l = b.global(listeVon(GANZ));
            b.haupt(setze(b.v(l), liste(GANZ, ganz(1), ganz(2))));
            if (lesen) b.haupt(ausgabe(b.element(l, ganz(index))));
            else b.haupt(setze(b.element(l, ganz(index)), ganz(5)));
            pruefeFehler(b, indexMeldung(LAUFZEITFEHLER_LISTENINDEX_AUSSERHALB, std::to_string(index), "<Länge der Liste>", "2"), 8);
        }
    }
}

TEST(Listen, ZuweisungKopiertReferenzTeilt) {
    Bau b;
    const auto a = b.global(listeVon(GANZ)), kopie = b.global(listeVon(GANZ)), ref = b.global(listeVon(GANZ));
    b.haupt(setze(b.v(a), liste(GANZ, ganz(1))), setze(b.v(kopie), b.v(a)), referenz(ref, b.v(a)), haengeAn(b.v(a), ganz(2)), zeigeAlles(b.v(kopie)), zeigeAlles(b.v(ref)),
            haengeAn(b.v(ref), ganz(3)), zeigeAlles(b.v(a)), setze(b.v(a), liste(GANZ, ganz(7), ganz(8))), zeigeAlles(b.v(ref)), setze(b.v(a), b.v(a)), zeigeAlles(b.v(a)),
            anweisung(MAnweisungArt::LISTE_LEEREN, b.v(ref)), zeigeAlles(b.v(a)), zeigeAlles(b.v(kopie)));
    pruefe(b, "[1]\n[1 und 2]\n[1, 2 und 3]\n[7 und 8]\n[7 und 8]\n[]\n[1]\n");
}

TEST(Listen, AnlegenLoestReferenz) {
    Bau b;
    const auto a = b.global(listeVon(GANZ)), ref = b.global(listeVon(GANZ));
    b.haupt(haengeAn(b.v(a), ganz(1)), referenz(ref, b.v(a)), anlegen(a), haengeAn(b.v(a), ganz(2)), zeigeAlles(b.v(ref)), zeigeAlles(b.v(a)));
    pruefe(b, "[1]\n[2]\n");
}

TEST(Listen, ReferenzAufReferenzparameter) {
    Bau b;
    const auto f = b.funktion();
    const auto p = b.param(f, listeVon(TEXT), true), r = b.lokal(f, listeVon(TEXT));
    b.koerper(f, anlegen(r), referenz(r, b.v(p)), haengeAn(b.v(r), text("neu")));
    const auto g = b.global(listeVon(TEXT));
    b.haupt(auswerten(b.ruf(f, b.v(g))), zeigeAlles(b.v(g)));
    pruefe(b, "[neu]\n");
}

TEST(Listen, Entfernen) {
    Bau b;
    const auto l = b.global(listeVon(GANZ));
    b.haupt(setze(b.v(l), liste(GANZ, ganz(5), ganz(6), ganz(5), ganz(7), ganz(8))), anweisung(MAnweisungArt::LISTE_ENTFERNE_WERT, b.v(l), ganz(5), text("5")), zeigeAlles(b.v(l)),
            anweisung(MAnweisungArt::LISTE_ENTFERNE_POSITION, b.v(l), ganz(3)), zeigeAlles(b.v(l)), anweisung(MAnweisungArt::LISTE_ENTFERNE_LETZTES, b.v(l)), zeigeAlles(b.v(l)),
            anweisung(MAnweisungArt::LISTE_ENTFERNE_POSITION, b.v(l), ganz(1)), anweisung(MAnweisungArt::LISTE_ENTFERNE_LETZTES, b.v(l)), zeigeAlles(b.v(l)),
            anweisung(MAnweisungArt::LISTE_LEEREN, b.v(l)), haengeAn(b.v(l), ganz(1)), zeigeAlles(b.v(l)));
    pruefe(b, "[6, 5, 7 und 8]\n[6, 5 und 8]\n[6 und 5]\n[]\n[1]\n");
}

TEST(Listen, EntfernenFehler) {
    Bau a;
    const auto la = a.global(listeVon(TEXT));
    a.haupt(haengeAn(a.v(la), text("a")), anweisung(MAnweisungArt::LISTE_ENTFERNE_WERT, a.v(la), text("x"), text("Anzeige")));
    pruefeFehler(a, ersetze(LAUFZEITFEHLER_WERT_NICHT_IN_LISTE_HERAUSNEHMEN, "<Wert>", "Anzeige"), IRGENDEIN_FEHLER);
    Bau b;
    const auto lb = b.global(listeVon(GANZ));
    b.haupt(anweisung(MAnweisungArt::LISTE_ENTFERNE_WERT, b.v(lb), ganz(3), text("drei")));
    pruefeFehler(b, ersetze(LAUFZEITFEHLER_LEERE_LISTE_WERT_HERAUSNEHMEN, "<Wert>", "drei"), IRGENDEIN_FEHLER);
    Bau c;
    const auto lc = c.global(listeVon(GANZ));
    c.haupt(anweisung(MAnweisungArt::LISTE_ENTFERNE_LETZTES, c.v(lc)));
    pruefeFehler(c, LAUFZEITFEHLER_LEERE_LISTE_LETZTEN_WERT_HERAUSNEHMEN, IRGENDEIN_FEHLER);
    Bau d;
    const auto ld = d.global(listeVon(GANZ));
    d.haupt(haengeAn(d.v(ld), ganz(1)), anweisung(MAnweisungArt::LISTE_ENTFERNE_POSITION, d.v(ld), ganz(2)));
    pruefeFehler(d, indexMeldung(LAUFZEITFEHLER_LISTENINDEX_AUSSERHALB, "2", "<Länge der Liste>", "1"), 8);
}

TEST(Listen, Suche) {
    Bau b;
    const auto art = MAusdruckArt::LISTENSUCHE;
    b.haupt(ausgabe(knoten(art, einzelwert(GANZ), liste(GANZ, ganz(4), ganz(5)), ganz(5), text("5"))),
            ausgabe(knoten(art, einzelwert(KOMMA), liste(KOMMA, komma("4,5")), komma("4,5"), text("4,5"))),
            ausgabe(knoten(art, einzelwert(TEXT), liste(TEXT, text("a"), text("b")), text("b"), text("b"))));
    pruefe(b, "5\n4,5\nb\n");
    Bau c;
    c.haupt(ausgabe(knoten(art, einzelwert(GANZ), liste(GANZ), ganz(5), text("fünf"))));
    pruefeFehler(c, ersetze(LAUFZEITFEHLER_WERT_NICHT_IN_LISTE, "<Wert>", "fünf"), 8);
}

TEST(Listen, VerschachtelteLiterale) {
    Bau b;
    const auto f = b.funktion(einzelwert(TEXT));
    const auto p = b.param(f, listeVon(TEXT));
    b.koerper(f, rueckgabe(alsArt(TEXT, b.v(p))));
    b.haupt(zeigeAlles(liste(TEXT, b.ruf(f, liste(TEXT, text("a"), text("b"))), b.ruf(f, liste(TEXT, b.ruf(f, liste(TEXT, text("c"))))), text("d"))));
    pruefe(b, "[a und b, c und d]\n");
}

// ============================================================== Arrays

TEST(Arrays, EindimensionalAllerArten) {
    Bau b;
    const auto g = b.global(arrayTyp(GANZ, 0, 3)), k = b.global(arrayTyp(KOMMA, 0, 1)), t = b.global(arrayTyp(TEXT, 0, 2));
    b.haupt(setze(b.zelle(g, ganz(1)), ganz(1)), setze(b.zelle(g, ganz(3)), ganz(3)), setze(b.zelle(k, ganz(1)), komma("0,5")), setze(b.zelle(t, ganz(2)), text("x")), zeigeAlles(b.v(g)),
            ausgabe(b.zelle(k, ganz(1))), ausgabe(b.zelle(t, b.zelle(g, ganz(1)))), ausgabe(b.zelle(t, ganz(2))));
    pruefe(b, "[1, 0 und 3]\n0,5\n\nx\n");
}

TEST(Arrays, ZweidimensionalMitUngleichenGrenzen) {
    Bau b;
    const auto a = b.global(arrayTyp(GANZ, 2, 3)), z = b.global(einzelwert(GANZ)), f = b.global(einzelwert(GANZ));
    b.haupt(b.zaehle(z, 2, block(b.zaehle(f, 3, block(setze(b.zelle2(a, b.v(z), b.v(f)), plus(rechnung(GANZ, b.v(z), Rechenart::PRODUKT, ganz(10)), b.v(f))))))), zeigeAlles(b.v(a)),
            ausgabe(b.zelle2(a, ganz(1), ganz(3))), ausgabe(b.zelle2(a, ganz(2), ganz(1))));
    pruefe(b, "[11, 12, 13, 21, 22 und 23]\n13\n21\n");
}

TEST(Arrays, IndexAusserhalbNenntBetroffeneGrenze) {
    struct Fall { std::int64_t zeile, feld; const char *index, *grenze; };
    for (const Fall& f : {Fall{1, 4, "4", "3"}, Fall{3, 1, "3", "2"}, Fall{0, 1, "0", "2"}, Fall{2, 0, "0", "3"}}) {
        for (bool lesen : {true, false}) {
            Bau b;
            const auto a = b.global(arrayTyp(GANZ, 2, 3));
            if (lesen) b.haupt(ausgabe(b.zelle2(a, ganz(f.zeile), ganz(f.feld))));
            else b.haupt(setze(b.zelle2(a, ganz(f.zeile), ganz(f.feld)), ganz(1)));
            pruefeFehler(b, indexMeldung(LAUFZEITFEHLER_ARRAYINDEX_AUSSERHALB, f.index, "<Länge des Arrays>", f.grenze), IRGENDEIN_FEHLER);
        }
    }
    Bau c;
    const auto a = c.global(arrayTyp(TEXT, 0, 2));
    c.haupt(ausgabe(c.zelle(a, ganz(3))));
    pruefeFehler(c, indexMeldung(LAUFZEITFEHLER_ARRAYINDEX_AUSSERHALB, "3", "<Länge des Arrays>", "2"), IRGENDEIN_FEHLER);
}

TEST(Arrays, ZuweisungIstTiefeKopie) {
    Bau b;
    const Typ typ = arrayTyp(TEXT, 2, 1);
    const auto a = b.global(typ), c = b.global(typ);
    b.haupt(setze(b.zelle2(a, ganz(2), ganz(1)), text("x")), setze(b.v(c), b.v(a)), setze(b.zelle2(a, ganz(2), ganz(1)), text("y")), ausgabe(b.zelle2(c, ganz(2), ganz(1))),
            ausgabe(b.zelle2(a, ganz(2), ganz(1))));
    pruefe(b, "x\ny\n");
}

TEST(Arrays, Suche) {
    Bau b;
    const auto a = b.global(arrayTyp(TEXT, 2, 2));
    b.haupt(setze(b.zelle2(a, ganz(2), ganz(2)), text("da")), ausgabe(knoten(MAusdruckArt::ARRAYSUCHE, einzelwert(TEXT), b.v(a), text("da"), text("da"))));
    pruefe(b, "da\n");
    b.haupt(ausgabe(knoten(MAusdruckArt::ARRAYSUCHE, einzelwert(TEXT), b.v(a), text("weg"), text("Anzeige"))));
    pruefeFehler(b, ersetze(LAUFZEITFEHLER_WERT_NICHT_IM_ARRAY, "<Wert>", "Anzeige"), IRGENDEIN_FEHLER);
}

// =========================================================== Strukturen

TEST(Strukturen, FelderUndTiefeKopie) {
    Bau b;
    const Typ s = b.struktur({TEXT, GANZ, KOMMA, TEXT});
    const auto a = b.global(s), c = b.global(s);
    b.haupt(setze(b.feld(a, 0), text("Anna")), setze(b.feld(a, 1), ganz(30)), setze(b.feld(a, 2), komma("1,75")), setze(b.feld(a, 3), text("Ende")), setze(b.v(c), b.v(a)),
            setze(b.feld(a, 0), text("Otto")), setze(b.feld(a, 1), plus(b.feld(a, 1), ganz(1))), ausgabe(b.feld(c, 0)), ausgabe(b.feld(c, 1)), ausgabe(b.feld(c, 2)), ausgabe(b.feld(c, 3)),
            ausgabe(b.feld(a, 0)), ausgabe(b.feld(a, 1)), setze(b.v(a), b.v(a)), ausgabe(b.feld(a, 0)));
    pruefe(b, "Anna\n30\n1,75\nEnde\nOtto\n31\nOtto\n");
}

TEST(Strukturen, AlsRueckgabewert) {
    Bau b;
    const Typ s = b.struktur({TEXT, GANZ});
    const auto f = b.funktion(s);
    const auto p = b.param(f, einzelwert(GANZ)), l = b.lokal(f, s);
    b.koerper(f, anlegen(l), setze(b.feld(l, 0), text("neu")), setze(b.feld(l, 1), b.v(p)), rueckgabe(b.v(l)));
    const auto x = b.global(s), y = b.global(s);
    b.haupt(setze(b.v(x), b.ruf(f, ganz(1))), setze(b.v(y), b.ruf(f, ganz(2))), ausgabe(b.feld(x, 1)), ausgabe(b.feld(y, 1)), ausgabe(b.feld(y, 0)));
    pruefe(b, "1\n2\nneu\n");
}

// ============================================================== Zufall

TEST(Zufall, WerteLiegenImBereich) {
    Bau b;
    b.modell.brauchtWerteArrays = true;
    const auto i = b.global(einzelwert(GANZ)), g = b.global(einzelwert(GANZ)), k = b.global(einzelwert(KOMMA)), fehler = b.global(einzelwert(GANZ));
    auto ausserhalb = [&](VariableId x, Ausdruck von, Ausdruck bis) {
        return wenn(logik(MAusdruckArt::ODER, vergleich(b.v(x), Vergleich::KLEINER, std::move(von)), vergleich(b.v(x), Vergleich::GROESSER, std::move(bis))), block(b.hoch(fehler)));
    };
    b.haupt(b.zaehle(i, 500, block(setze(b.v(g), knoten(MAusdruckArt::ZUFALL_GANZZAHL, einzelwert(GANZ), ganz(-3), ganz(4))), ausserhalb(g, ganz(-3), ganz(4)),
                                  setze(b.v(k), knoten(MAusdruckArt::ZUFALL_KOMMAZAHL, einzelwert(KOMMA), text("1,5"), text("2,25"))), ausserhalb(k, komma("1,5"), komma("2,25")))),
            ausgabe(b.v(fehler)), ausgabe(knoten(MAusdruckArt::ZUFALL_GANZZAHL, einzelwert(GANZ), ganz(6), ganz(6))));
    Ordner o;
    const Lauf lauf = fuehreAus(b, o, "", werteArrays());
    PRUEFE_GLEICH(std::string("0\n6\n"), lauf.aus);
    PRUEFE_GLEICH(std::string(), lauf.fehler);
    PRUEFE_GLEICH(0, lauf.code);
}

TEST(Zufall, Listenauswahl) {
    Bau b;
    b.modell.brauchtWerteArrays = true;
    const auto l = b.global(listeVon(TEXT)), i = b.global(einzelwert(GANZ)), t = b.global(einzelwert(TEXT));
    b.haupt(setze(b.v(l), liste(TEXT, text("a"), text("b"), text("c"))),
            b.zaehle(i, 100, block(setze(b.v(t), knoten(MAusdruckArt::LISTENAUSWAHL, einzelwert(TEXT), b.v(l))), auswerten(knoten(MAusdruckArt::LISTENSUCHE, einzelwert(TEXT), b.v(l), b.v(t), b.v(t))))),
            ausgabe(knoten(MAusdruckArt::LISTENAUSWAHL, einzelwert(GANZ), liste(GANZ, ganz(9)))));
    Ordner o;
    const Lauf lauf = fuehreAus(b, o, "", werteArrays());
    PRUEFE_GLEICH(std::string("9\n"), lauf.aus);
    PRUEFE_GLEICH(0, lauf.code);
    Bau c;
    c.modell.brauchtWerteArrays = true;
    c.haupt(ausgabe(knoten(MAusdruckArt::LISTENAUSWAHL, einzelwert(GANZ), liste(GANZ))));
    Ordner o2;
    const Lauf leer = fuehreAus(c, o2, "", werteArrays());
    PRUEFE_GLEICH(std::string(LAUFZEITFEHLER_LEERE_LISTE_WERT_AUSWAEHLEN), leer.fehler);
    PRUEFE(leer.code > 0);
}

// ============================================================= Eingabe

TEST(Eingabe, JedesZiel) {
    for (int ziel = 0; ziel < 7; ++ziel) {
        Bau b;
        const Typ s = b.struktur({TEXT, GANZ});
        const auto t = b.global(einzelwert(TEXT)), g = b.global(einzelwert(GANZ)), k = b.global(einzelwert(KOMMA)), st = b.global(s);
        const auto l = b.global(listeVon(TEXT)), a = b.global(arrayTyp(GANZ, 2, 2));
        auto ort = [&] {
            switch (ziel) {
                case 0: return b.v(t);
                case 1: return b.v(g);
                case 2: return b.v(k);
                case 3: return b.feld(st, 0);
                case 4: return b.feld(st, 1);
                case 5: return b.element(l, ganz(2));
                default: return b.zelle2(a, ganz(2), ganz(1));
            }
        };
        const bool zahl = !istText(ort()->typ);
        const std::string zeile = ziel == 2 ? "1,5" : zahl ? "-42" : "Hallo schöne Welt";
        b.haupt(setze(b.v(l), liste(TEXT, text("a"), text("b"))), eingabe(ort(), zahl), ausgabe(ort()));
        pruefe(b, zeile + "\n", zeile + "\n");
    }
}

// Der Rest einer umgeleiteten Datei wird nach der ersten Zeile verworfen (Laufzeit.hpp, deu_eingabe).
TEST(Eingabe, WeitereZeilenEinerDateiWerdenVerworfen) {
    Bau b;
    const auto t = b.global(einzelwert(TEXT)), g = b.global(einzelwert(GANZ)), u = b.global(einzelwert(TEXT));
    b.haupt(eingabe(b.v(t), false), eingabe(b.v(g), true), eingabe(b.v(u), false), ausgabe(b.v(t)), ausgabe(b.v(g)), ausgabe(b.v(u)));
    const std::string hinweis = "[HINWEIS]: Die Datei ein ist leer.\n";
    pruefe(b, hinweis + hinweis + "eins\n0\n\n", "eins\n2\ndrei\n");
}

TEST(Eingabe, ReferenzparameterAlsZiel) {
    Bau b;
    const auto f = b.funktion();
    const auto p = b.param(f, einzelwert(GANZ), true);
    b.koerper(f, eingabe(b.v(p), true));
    const auto g = b.global(einzelwert(GANZ));
    b.haupt(auswerten(b.ruf(f, b.v(g))), ausgabe(b.v(g)));
    pruefe(b, "12\n", "12\n");
}

TEST(Eingabe, KeineZahlBeiZahlenabfrage) {
    const std::string hinweis = ersetze(ersetze(HINWEIS_EINGABE_KEINE_ZAHL, "<Eingabe>", "abc"), "<Wert>", "294");
    for (const Wertart art : {GANZ, TEXT}) {
        Bau b;
        const auto x = b.global(einzelwert(art));
        b.haupt(eingabe(b.v(x), true), ausgabe(verkette(text("Wert: "), alsArt(TEXT, b.v(x)))));
        Ordner o;
        const Lauf lauf = fuehreAus(b, o, "abc\n");
        PRUEFE_GLEICH(0, lauf.code);
        PRUEFE_ENTHAELT(lauf.aus, std::string(art == GANZ ? "Wert: 294\n" : "Wert: abc\n"));
        PRUEFE_ENTHAELT(lauf.aus + "\n" + lauf.fehler, hinweis);  // Ob stdout oder stderr, legt die Dokumentation nicht fest.
    }
}

// ============================================================= Dateien

TEST(Dateien, SchreibenAnhaengenLesen) {
    Ordner o;
    lege(o.pfad / "alt.txt", "wird überschrieben, weil es alt ist");
    lege(o.pfad / "ein.txt", "Zeile 1\nZeile 2");
    Bau b;
    const auto absolut = (o.pfad / "absolut.txt").string();
    b.haupt(schreibe(text("alt.txt"), text("eins"), false), schreibe(text("alt.txt"), text("zwei"), true), schreibe(text("neu.txt"), text("Ö"), true),
            schreibe(text(absolut), text(""), false), ausgabe(dateiinhalt("ein.txt")), ausgabe(verkette(text("<"), dateiinhalt("alt.txt"), text(">"))));
    const Lauf lauf = fuehreAus(b, o);
    PRUEFE_GLEICH(0, lauf.code);
    PRUEFE_GLEICH(std::string(), lauf.fehler);
    PRUEFE_GLEICH(std::string("Zeile 1\nZeile 2\n<eins\nzwei\n>\n"), lauf.aus);
    PRUEFE_GLEICH(std::string("eins\nzwei\n"), lies(o.pfad / "alt.txt"));
    PRUEFE_GLEICH(std::string("Ö\n"), lies(o.pfad / "neu.txt"));
    PRUEFE_GLEICH(std::string("\n"), lies(absolut));
}

TEST(Dateien, LeereUndGrosseDatei) {
    Ordner o;
    std::string gross;
    for (int i = 0; i < 50000; ++i) gross += "Zeile " + std::to_string(i) + "\n";
    lege(o.pfad / "leer.txt", "");
    lege(o.pfad / "gross.txt", gross);
    Bau b;
    b.haupt(ausgabe(dateiinhalt("leer.txt")), ausgabe(dateiinhalt("gross.txt")));
    const Lauf lauf = fuehreAus(b, o);
    PRUEFE_GLEICH(0, lauf.code);
    PRUEFE("\n" + gross + "\n" == lauf.aus);
}

TEST(Dateien, Fehler) {
    Ordner o;
    lege(o.pfad / "kaputt.txt", "\xff\xfe");
    lege(o.pfad / "gesperrt.txt", "x");
    fs::permissions(o.pfad / "gesperrt.txt", fs::perms::none);
    struct Fall { const char* name; bool lesen; const char* meldung; bool rechte; };
    for (const Fall& f : {Fall{"fehlt.txt", true, LAUFZEITFEHLER_DATEI_NICHT_VORHANDEN, false}, Fall{"kaputt.txt", true, LAUFZEITFEHLER_DATEI_NICHT_UTF8, false},
                          Fall{"kaputt.txt/neu.txt", false, LAUFZEITFEHLER_DATEI_NICHT_ANGELEGT, false}, Fall{"gesperrt.txt", true, LAUFZEITFEHLER_DATEI_KEINE_LESERECHTE, true},
                          Fall{"gesperrt.txt", false, LAUFZEITFEHLER_DATEI_KEINE_SCHREIBRECHTE, true}}) {
        if (f.rechte && geteuid() == 0) continue;
        Bau b;
        if (f.lesen) b.haupt(ausgabe(dateiinhalt(f.name)));
        else b.haupt(schreibe(text(f.name), text("x"), false));
        const Lauf lauf = fuehreAus(b, o);
        PRUEFE_GLEICH(3, lauf.code);
        const std::string meldung = f.meldung;
        const auto stelle = meldung.find("<Dateiname>");
        PRUEFE_ENTHAELT(lauf.fehler, meldung.substr(0, stelle));
        PRUEFE_ENTHAELT(lauf.fehler, std::string(f.name));
        PRUEFE_ENTHAELT(lauf.fehler, meldung.substr(stelle + std::strlen("<Dateiname>")));
    }
}

// ============================================================ Speicher

TEST(Speicher, LebendeObjekteUeberstehenVieleZwischenwerte) {
    Bau b;
    const auto f = b.funktion(einzelwert(GANZ));
    const auto i = b.lokal(f, einzelwert(GANZ)), lebt = b.lokal(f, listeVon(TEXT)), t = b.lokal(f, einzelwert(TEXT)), weg = b.lokal(f, listeVon(TEXT));
    const auto g = b.global(listeVon(TEXT));
    b.koerper(f, anlegen(i), anlegen(lebt), anlegen(t), haengeAn(b.v(lebt), verkette(text("le"), text("bt"))), haengeAn(b.v(g), verkette(text("glo"), text("bal"))),
              b.zaehle(i, 20000, block(anlegen(weg), setze(b.v(t), rechnung(TEXT, text("0123456789"), Rechenart::PRODUKT, ganz(1000))),
                                       setze(b.v(weg), liste(TEXT, b.v(t), verkette(b.v(t), text("x")))))),
              ausgabe(b.element(lebt, ganz(1))), ausgabe(b.element(g, ganz(1))), rueckgabe(b.v(i)));
    b.haupt(ausgabe(b.ruf(f)));
    pruefe(b, "lebt\nglobal\n20001\n");
}

/**
 * @file Modulaufloesung.cpp
 * @brief Ordnet Einbindungen den übergebenen Dateien zu (REQ-MOD-01 bis REQ-MOD-10, REQ-FILE-03, 07, 08).
 */
#include "deutsch/module/Modulaufloesung.hpp"

#include <algorithm>
#include <filesystem>
#include <limits>
#include <map>
#include <system_error>

#include "deutsch/lexer/Wortschatz.hpp"
#include "deutsch/module/Abhaengigkeitsgraph.hpp"

namespace deutsch::module {
namespace {

constexpr std::size_t KEINE = std::numeric_limits<std::size_t>::max();

/** @brief Liefert einen Pfad, der für dieselbe Datei immer gleich ist (REQ-MOD-07). @param pfad Pfad wie übergeben. @return Absoluter Pfad ohne symbolische Verknüpfungen. */
std::filesystem::path eindeutigerPfad(const std::string& pfad) {
    std::error_code fehler;
    const std::filesystem::path absolut = std::filesystem::absolute(pfad, fehler);
    if (fehler) {
        return pfad;
    }
    std::filesystem::path aufgeloest = std::filesystem::weakly_canonical(absolut, fehler);
    return fehler ? absolut.lexically_normal() : aufgeloest;
}

/** @brief Führt eine Modulauflösung durch. */
class Aufloeser {
public:
    /** @brief Legt den Auflöser an. @param dateien Übergebene Dateien. @param quellen Gelesene Dateien. @param sammler Erhält die Meldungen. */
    Aufloeser(const std::vector<UebergebeneDatei>& dateien, const quelle::Quellverwaltung& quellen,
              diagnose::DiagnoseSammler& sammler)
        : dateien_(dateien), quellen_(quellen), sammler_(sammler), einbindungen_(dateien.size()),
          einbindende_(dateien.size()) {}

    /** @brief Löst alles auf und meldet Fehler und Hinweise. @return Modulgraph. */
    Modulgraph loese() {
        if (dateien_.empty()) {
            return {};
        }
        gruppiere();
        for (std::size_t i = 0; i < dateien_.size(); ++i) {
            if (dateien_[i].programm) {
                pruefeEinbindungen(i);
            }
        }
        for (std::size_t i = 0; i < dateien_.size(); ++i) {
            meldeDateifehler(i);
        }
        meldeMehrfacheUebergabe();
        meldeUngenutzteUndLeere();
        // Der feste Endpunkt wird nur im Hauptprogramm verlangt (REQ-SEM-07).
        if (dateien_[0].programm && !dateien_[0].programm->hatEndpunkt) {
            sammler_.meldeOhneStelle(FEHLER_KEIN_FESTER_ENDPUNKT,
                                     {{"Dateiname des Hauptprogramms", quelle::dateinameVon(dateien_[0].pfad)}});
        }
        Modulgraph graph = baueGraph();
        graph.vollstaendig = vollstaendig_;
        return graph;
    }

private:
    /** @brief Ordnet die Dateien nach Bibliotheknamen und sucht mehrfache Übergaben des Hauptprogramms. */
    void gruppiere() {
        const std::filesystem::path hauptpfad = eindeutigerPfad(dateien_[0].pfad);
        hauptprogrammUebergaben_ = 1;
        namen_.reserve(dateien_.size());
        for (std::size_t i = 0; i < dateien_.size(); ++i) {
            namen_.push_back(quelle::bibliotheknameVon(dateien_[i].pfad));
            gruppen_[namen_.back()].push_back(i);
            if (i > 0 && eindeutigerPfad(dateien_[i].pfad) == hauptpfad) {
                ++hauptprogrammUebergaben_;
            }
        }
    }

    /** @brief Prüft, ob ein Name zum mehrfach übergebenen Hauptprogramm gehört. @param name Bibliothekname. @return true, wenn dafür schon die Meldung zum Hauptprogramm gilt. */
    bool istMehrfachesHauptprogramm(const std::string& name) const {
        return hauptprogrammUebergaben_ > 1 && name == namen_[0];
    }

    /** @brief Löst die Einbindungen einer Datei auf und meldet Fehler und Hinweise dazu. @param index Index der Datei. */
    void pruefeEinbindungen(std::size_t index) {
        for (const ast::AnweisungPtr& anweisung : dateien_[index].programm->anweisungen) {
            if (!anweisung || anweisung->art != ast::AnweisungsArt::MODUL_IMPORT) {
                continue;
            }
            const ast::Name& modul = ast::als<ast::ModulImport>(*anweisung).modul;
            const auto gruppe = gruppen_.find(modul.text);
            if (gruppe == gruppen_.end()) {
                sammler_.melde(FEHLER_BIBLIOTHEK_NICHT_UEBERGEBEN, modul.stelle, {{"Bibliothekname", modul.text}});
                vollstaendig_ = false;
                continue;
            }
            for (const std::size_t ziel : gruppe->second) {
                // Eine Datei, die sich selbst einbindet, zählt nicht als "von einer anderen Datei eingebunden".
                if (ziel != index) {
                    merkeEinbindende(ziel, index);
                }
            }
            if (gruppe->second.size() > 1) {
                if (!istMehrfachesHauptprogramm(modul.text)) {
                    sammler_.melde(FEHLER_BIBLIOTHEK_MEHRERE_PFADE, modul.stelle,
                                   {{"Bibliothekname", modul.text},
                                    {"Anzahl", lexer::anzahlAlsWort(gruppe->second.size())}});
                }
                vollstaendig_ = false;
                continue;
            }
            const std::size_t ziel = gruppe->second.front();
            if (!dateien_[ziel].programm) {
                vollstaendig_ = false;
            }
            std::vector<Einbindung>& bisher = einbindungen_[index];
            if (std::any_of(bisher.begin(), bisher.end(), [&](const Einbindung& e) { return e.ziel == ziel; })) {
                sammler_.melde(HINWEIS_BIBLIOTHEK_MEHRFACH_EINGEBUNDEN, modul.stelle, {{"Bibliothekname", modul.text}});
                continue;
            }
            bisher.push_back({modul.text, ziel});
        }
    }

    /** @brief Merkt sich je Datei einmal, von wem sie eingebunden wird. @param ziel Eingebundene Datei. @param von Einbindende Datei. */
    void merkeEinbindende(std::size_t ziel, std::size_t von) {
        std::vector<std::size_t>& liste = einbindende_[ziel];
        if (std::find(liste.begin(), liste.end(), von) == liste.end()) {
            liste.push_back(von);
        }
    }

    /** @brief Meldet eine fehlende oder unlesbare Datei (REQ-FILE-07). @param index Index der Datei. */
    void meldeDateifehler(std::size_t index) {
        const UebergebeneDatei& datei = dateien_[index];
        const std::string name = quelle::dateinameVon(datei.pfad);
        if (datei.ladefehler == quelle::Ladefehler::KEINE_LESERECHTE) {
            sammler_.meldeOhneStelle(FEHLER_DATEI_KEINE_LESERECHTE, {{"Datei", name}});
        } else if (datei.ladefehler == quelle::Ladefehler::FEHLT) {
            if (einbindende_[index].empty()) {
                sammler_.meldeOhneStelle(FEHLER_DATEI_FEHLT, {{"Datei", name}});
            }
            // Annahme: Binden mehrere Dateien die fehlende Datei ein, erscheint je einbindender Datei eine Meldung.
            for (const std::size_t von : einbindende_[index]) {
                sammler_.meldeOhneStelle(
                    FEHLER_EINGEBUNDENE_DATEI_FEHLT,
                    {{"Datei", name},
                     {"Dateiname der Datei, in der ihre Funktionen bzw. Strukturen verwendet werden",
                      quelle::dateinameVon(dateien_[von].pfad)}});
            }
        }
    }

    /** @brief Meldet das mehrfach übergebene Hauptprogramm und nicht eingebundene Bibliotheken mit gleichem Namen (REQ-MOD-07). */
    void meldeMehrfacheUebergabe() {
        if (hauptprogrammUebergaben_ > 1) {
            std::error_code fehler;
            const std::filesystem::path absolut = std::filesystem::absolute(dateien_[0].pfad, fehler);
            sammler_.meldeOhneStelle(FEHLER_HAUPTPROGRAMM_MEHRFACH_UEBERGEBEN,
                                     {{"Datei", fehler ? dateien_[0].pfad : absolut.lexically_normal().string()},
                                      {"Anzahl", lexer::anzahlAlsWort(hauptprogrammUebergaben_)}});
        }
        for (std::size_t i = 0; i < dateien_.size(); ++i) {
            const std::vector<std::size_t>& gruppe = gruppen_.at(namen_[i]);
            if (gruppe.size() < 2 || gruppe.front() != i || istMehrfachesHauptprogramm(namen_[i]) ||
                wirdEingebunden(gruppe)) {
                continue;
            }
            if (gruppe.size() == 2) {
                sammler_.meldeOhneStelle(
                    FEHLER_ZWEI_BIBLIOTHEKEN_GLEICHER_NAME,
                    {{"Datei 1", dateien_[gruppe[0]].pfad}, {"Datei 2", dateien_[gruppe[1]].pfad}});
            } else {
                meldeVieleGleichnamige(gruppe);
            }
        }
    }

    /** @brief Prüft, ob eine der Dateien eingebunden wird. @param gruppe Dateien mit gleichem Bibliotheknamen. @return true, wenn dafür schon an den Einbindungen gemeldet wurde. */
    bool wirdEingebunden(const std::vector<std::size_t>& gruppe) const {
        return std::any_of(gruppe.begin(), gruppe.end(), [&](std::size_t i) { return !einbindende_[i].empty(); });
    }

    /** @brief Meldet mehr als zwei Dateien mit gleichem Bibliotheknamen in einer Meldung. @param gruppe Indizes der Dateien in Übergabereihenfolge. */
    void meldeVieleGleichnamige(const std::vector<std::size_t>& gruppe) {
        constexpr std::string_view VORLAGE = FEHLER_MEHRERE_BIBLIOTHEKEN_GLEICHER_NAME;
        constexpr std::string_view ANFANG = "<Datei 1>";
        constexpr std::string_view ENDE = "<Datei n>";
        // "<Datei 1>, <Datei 2>, <Datei 3> ... und <Datei n>" steht für beliebig viele Namen und wird als Ganzes ersetzt.
        std::string namen;
        for (std::size_t i = 0; i < gruppe.size(); ++i) {
            if (i > 0) {
                namen += i + 1 == gruppe.size() ? " und " : ", ";
            }
            namen += dateien_[gruppe[i]].pfad;
        }
        std::string text = diagnose::setzeEin(VORLAGE, {{"Anzahl", lexer::anzahlAlsWort(gruppe.size())}});
        const std::size_t von = text.find(ANFANG);
        text.replace(von, text.find(ENDE) + ENDE.size() - von, namen);

        diagnose::Diagnose meldung;
        meldung.schwere = diagnose::schwereVon(VORLAGE);
        meldung.vorlage = VORLAGE;
        meldung.fehlercode = diagnose::fehlercodeVon(VORLAGE);
        meldung.text = std::move(text);
        sammler_.nimmAuf(std::move(meldung));
    }

    /** @brief Meldet leere und nirgends eingebundene Bibliotheken (REQ-FILE-08, REQ-MOD-03). */
    void meldeUngenutzteUndLeere() {
        for (std::size_t i = 1; i < dateien_.size(); ++i) {
            // Dateien mit eigenem Dateifehler und doppelt übergebene haben schon eine Meldung mit derselben Ursache.
            if (!dateien_[i].programm || istMehrfachesHauptprogramm(namen_[i])) {
                continue;
            }
            const diagnose::Argumente argumente = {{"Datei", quelle::dateinameVon(dateien_[i].pfad)},
                                                   {"Bibliothekname", namen_[i]}};
            if (dateien_[i].programm->anweisungen.empty()) {
                sammler_.meldeOhneStelle(HINWEIS_BIBLIOTHEK_LEER, argumente);
            }
            if (einbindende_[i].empty() && gruppen_.at(namen_[i]).size() == 1) {
                sammler_.meldeOhneStelle(HINWEIS_BIBLIOTHEK_NICHT_EINGEBUNDEN, argumente);
            }
        }
    }

    /** @brief Baut den Graphen aller vom Hauptprogramm aus erreichbaren Dateien. @return Graph; leer, wenn das Hauptprogramm nicht geparst wurde. */
    Modulgraph baueGraph() const {
        Modulgraph graph;
        if (!dateien_[0].programm) {
            return graph;
        }
        std::vector<bool> erreicht(dateien_.size(), false);
        std::vector<std::size_t> offen = {0};
        erreicht[0] = true;
        while (!offen.empty()) {
            const std::size_t index = offen.back();
            offen.pop_back();
            for (const Einbindung& e : einbindungen_[index]) {
                if (!erreicht[e.ziel] && dateien_[e.ziel].programm) {
                    erreicht[e.ziel] = true;
                    offen.push_back(e.ziel);
                }
            }
        }

        // Die Module behalten die Reihenfolge der Kommandozeile; sie gilt innerhalb eines Zyklus (REQ-MOD-10).
        std::vector<std::size_t> modulnummer(dateien_.size(), KEINE);
        for (std::size_t i = 0; i < dateien_.size(); ++i) {
            if (erreicht[i]) {
                modulnummer[i] = graph.module.size();
                const ast::Programm& programm = *dateien_[i].programm;
                graph.module.push_back({quellen_.datei(programm.datei).bibliothekname, programm.datei, &programm, {}});
            }
        }
        std::vector<std::vector<std::size_t>> kanten(graph.module.size());
        for (std::size_t i = 0; i < dateien_.size(); ++i) {
            if (!erreicht[i]) {
                continue;
            }
            for (const Einbindung& e : einbindungen_[i]) {
                if (modulnummer[e.ziel] != KEINE) {
                    graph.module[modulnummer[i]].einbindungen.push_back({e.name, modulnummer[e.ziel]});
                    kanten[modulnummer[i]].push_back(modulnummer[e.ziel]);
                }
            }
        }
        graph.reihenfolge = sortiereTopologisch(kanten);
        return graph;
    }

    const std::vector<UebergebeneDatei>& dateien_;
    const quelle::Quellverwaltung& quellen_;
    diagnose::DiagnoseSammler& sammler_;
    std::vector<std::string> namen_;                                ///< Bibliothekname je Datei.
    std::map<std::string, std::vector<std::size_t>> gruppen_;       ///< Dateien je Bibliothekname.
    bool vollstaendig_ = true;                                      ///< Jede Einbindung führt zu einer geparsten Datei.
    std::vector<std::vector<Einbindung>> einbindungen_;             ///< Gültige Einbindungen je Datei; ziel ist hier der Dateiindex.
    std::vector<std::vector<std::size_t>> einbindende_;             ///< Je Datei die anderen Dateien, die sie einbinden.
    std::size_t hauptprogrammUebergaben_ = 0;                       ///< Wie oft das Hauptprogramm übergeben wurde.
};

} // namespace

/** @brief Löst alle Einbindungen auf und meldet Fehler und Hinweise zu Dateien und Bibliotheken. @param dateien Übergebene Dateien; die erste ist das Hauptprogramm. @param quellen Gelesene Dateien. @param sammler Erhält die Meldungen. @return Modulgraph; ohne Module, wenn das Hauptprogramm nicht geparst werden konnte. */
Modulgraph loeseAuf(const std::vector<UebergebeneDatei>& dateien, const quelle::Quellverwaltung& quellen,
                    diagnose::DiagnoseSammler& sammler) {
    return Aufloeser(dateien, quellen, sammler).loese();
}

} // namespace deutsch::module

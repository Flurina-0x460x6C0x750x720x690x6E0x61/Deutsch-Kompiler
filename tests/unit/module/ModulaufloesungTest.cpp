/**
 * @file ModulaufloesungTest.cpp
 * @brief Tests der Modulauflösung (REQ-MOD-01 bis REQ-MOD-10, REQ-FILE-03, 07, 08, REQ-SEM-07).
 */
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <string_view>
#include <unistd.h>
#include <utility>
#include <vector>

#include "TestRahmen.hpp"
#include "deutsch/module/Modulaufloesung.hpp"

using namespace deutsch;
using diagnose::Diagnose;
using diagnose::DiagnoseSammler;
using module::Modulgraph;
using quelle::Ladefehler;

/** @brief Übergebene Dateien eines Testfalls. */
struct Aufbau {
    quelle::Quellverwaltung quellen;                  ///< Gelesene Dateien.
    std::vector<module::UebergebeneDatei> dateien;    ///< Dateien in Reihenfolge der Kommandozeile.
    DiagnoseSammler sammler{quellen};                 ///< Meldungen.

    /** @brief Übergibt eine geparste Datei; Einbindung i steht in Zeile i + 1, danach folgt eine Deklaration. @param pfad Pfad. @param einbindungen Eingebundene Bibliotheken. @param endpunkt Mit "Das Programm endet hier.". */
    void datei(const std::string& pfad, const std::vector<std::string>& einbindungen = {}, bool endpunkt = false) {
        std::string inhalt;
        for (const std::string& name : einbindungen) inhalt += "Das Modul " + name + " wird eingebunden.\n";
        inhalt += "Anna ist ein Text.\n";
        if (endpunkt) inhalt += "Das Programm endet hier.\n";
        ast::Programm programm;
        programm.datei = quellen.fuegeHinzu(pfad, inhalt);
        std::uint32_t zeile = 1;
        for (const std::string& name : einbindungen) {
            auto import = std::make_unique<ast::ModulImport>(quelle::Quellposition{programm.datei, zeile, 1});
            import->modul = {name, {programm.datei, zeile, 11}};
            programm.anweisungen.push_back(std::move(import));
            ++zeile;
        }
        auto deklaration = std::make_unique<ast::Deklaration>(quelle::Quellposition{programm.datei, zeile, 1});
        deklaration->ziel.stelle = deklaration->stelle;
        deklaration->ziel.namen.push_back({"Anna", deklaration->stelle});
        programm.anweisungen.push_back(std::move(deklaration));
        if (endpunkt) {
            programm.anweisungen.push_back(std::make_unique<ast::EinfacheAnweisung>(
                ast::AnweisungsArt::PROGRAMMENDE, quelle::Quellposition{programm.datei, zeile + 1, 1}));
            programm.hatEndpunkt = true;
        }
        nimmAuf(pfad, std::move(programm));
    }

    /** @brief Übergibt das Hauptprogramm "Haupt.deu" mit festem Endpunkt. @param einbindungen Eingebundene Bibliotheken. */
    void haupt(const std::vector<std::string>& einbindungen = {}) { datei("Haupt.deu", einbindungen, true); }

    /** @brief Übergibt eine Datei ohne Anweisung. @param pfad Pfad. @param inhalt Inhalt ohne Anweisung. */
    void leer(const std::string& pfad, const std::string& inhalt = "") {
        ast::Programm programm;
        programm.datei = quellen.fuegeHinzu(pfad, inhalt);
        nimmAuf(pfad, std::move(programm));
    }

    /** @brief Übergibt eine nicht lesbare Datei. @param pfad Pfad. @param fehler Grund. */
    void unlesbar(const std::string& pfad, Ladefehler fehler) {
        module::UebergebeneDatei datei;
        datei.pfad = pfad;
        datei.ladefehler = fehler;
        dateien.push_back(std::move(datei));
    }

    /** @brief Löst die Einbindungen auf. @return Modulgraph. */
    Modulgraph loese() { return module::loeseAuf(dateien, quellen, sammler); }

    /** @brief Zählt Meldungen. @param vorlage Vorlage. @return Anzahl. */
    std::size_t anzahl(std::string_view vorlage) const { return sammler.anzahl(vorlage); }

    /** @brief Sucht Meldungen. @param vorlage Vorlage. @return Meldungen in Aufnahmereihenfolge. */
    std::vector<Diagnose> meldungen(std::string_view vorlage) const {
        std::vector<Diagnose> treffer;
        for (const Diagnose& d : sammler.alle())
            if (d.vorlage == vorlage) treffer.push_back(d);
        return treffer;
    }

private:
    /** @brief Nimmt eine geparste Datei auf. @param pfad Pfad. @param programm AST. */
    void nimmAuf(const std::string& pfad, ast::Programm programm) {
        module::UebergebeneDatei datei;
        datei.pfad = pfad;
        datei.programm = std::move(programm);
        dateien.push_back(std::move(datei));
    }
};

/** @brief Sucht ein Modul nach Namen. @param graph Modulgraph. @param name Bibliothekname. @return Index oder -1. */
static int modul(const Modulgraph& graph, std::string_view name) {
    for (std::size_t i = 0; i < graph.module.size(); ++i)
        if (graph.module[i].name == name) return static_cast<int>(i);
    return -1;
}

/** @brief Stellt die Verarbeitungsreihenfolge dar. @param graph Modulgraph. @return Modulnamen, durch Leerzeichen getrennt. */
static std::string reihenfolge(const Modulgraph& graph) {
    std::string text;
    for (std::size_t i : graph.reihenfolge) text += (text.empty() ? "" : " ") + graph.module.at(i).name;
    return text;
}

/** @brief Ordner für echte Dateien; wird am Ende gelöscht. */
struct TempOrdner {
    std::filesystem::path pfad;   ///< Absoluter Pfad.
    /** @brief Legt den Ordner an. */
    TempOrdner() {
        std::string muster = (std::filesystem::temp_directory_path() / "deutsch-modul-XXXXXX").string();
        if (mkdtemp(muster.data()) == nullptr) throw std::runtime_error("Temporärer Ordner nicht anlegbar");
        pfad = std::filesystem::canonical(muster);
    }
    /** @brief Löscht den Ordner samt Inhalt. */
    ~TempOrdner() {
        std::error_code fehler;
        std::filesystem::remove_all(pfad, fehler);
    }
    TempOrdner(const TempOrdner&) = delete;
    TempOrdner& operator=(const TempOrdner&) = delete;
    /** @brief Legt eine Datei an. @param name Dateiname. @return Absoluter Pfad. */
    std::string lege(const std::string& name) const {
        std::ofstream(pfad / name) << "Das Programm endet hier.\n";
        return (pfad / name).string();
    }
};

TEST(Modul, NurHauptprogramm) {
    Aufbau a;
    a.haupt();
    const Modulgraph graph = a.loese();
    VERLANGE(graph.module.size() == 1);
    PRUEFE_GLEICH(std::string("Haupt"), graph.module[0].name);
    PRUEFE_GLEICH(a.dateien[0].programm->datei, graph.module[0].datei);
    PRUEFE(graph.module[0].programm == &*a.dateien[0].programm);
    PRUEFE(graph.module[0].einbindungen.empty());
    PRUEFE_GLEICH(std::string("Haupt"), reihenfolge(graph));
    PRUEFE(a.sammler.alle().empty());
}

TEST(Modul, EingebundeneBibliothek) {
    Aufbau a;
    a.haupt({"Multiplikation"});
    a.datei("ordner/Multiplikation.deu");
    const Modulgraph graph = a.loese();
    VERLANGE(graph.module.size() == 2);
    PRUEFE_GLEICH(std::string("Haupt"), graph.module[0].name);
    PRUEFE_GLEICH(std::string("Multiplikation"), graph.module[1].name);
    PRUEFE_GLEICH(a.dateien[1].programm->datei, graph.module[1].datei);
    PRUEFE(graph.module[1].programm == &*a.dateien[1].programm);
    VERLANGE(graph.module[0].einbindungen.size() == 1);
    PRUEFE_GLEICH(std::string("Multiplikation"), graph.module[0].einbindungen[0].name);
    PRUEFE_GLEICH(1, graph.module[0].einbindungen[0].ziel);
    PRUEFE(graph.module[1].einbindungen.empty());
    PRUEFE_GLEICH(std::string("Multiplikation Haupt"), reihenfolge(graph));
    PRUEFE(a.sammler.alle().empty());
}

TEST(Modul, BibliothekOhneEndpunktIstErlaubt) {
    Aufbau a;
    a.haupt({"A"});
    a.datei("A.deu", {}, false);
    a.loese();
    PRUEFE_GLEICH(0, a.anzahl(FEHLER_KEIN_FESTER_ENDPUNKT));
    Aufbau b;
    b.haupt({"A"});
    b.datei("A.deu", {}, true);
    b.loese();
    PRUEFE(b.sammler.alle().empty());
}

TEST(Modul, IndirekteEinbindung) {
    Aufbau a;
    a.haupt({"A"});
    a.datei("A.deu", {"B"});
    a.datei("B.deu");
    const Modulgraph graph = a.loese();
    PRUEFE_GLEICH(3, graph.module.size());
    PRUEFE_GLEICH(std::string("B A Haupt"), reihenfolge(graph));
    // Das Hauptprogramm bindet nur A ein (REQ-MOD-05).
    VERLANGE(!graph.module.empty());
    PRUEFE_GLEICH(1, graph.module[0].einbindungen.size());
    const int b = modul(graph, "A");
    VERLANGE(b > 0);
    VERLANGE(graph.module[static_cast<std::size_t>(b)].einbindungen.size() == 1);
    PRUEFE_GLEICH(modul(graph, "B"), graph.module[static_cast<std::size_t>(b)].einbindungen[0].ziel);
    PRUEFE(a.sammler.alle().empty());
}

TEST(Modul, MehrereDateienBindenDieselbeBibliothekEin) {
    Aufbau a;
    a.haupt({"A", "B"});
    a.datei("A.deu", {"B"});
    a.datei("B.deu");
    const Modulgraph graph = a.loese();
    PRUEFE_GLEICH(3, graph.module.size());   // B nur einmal (REQ-MOD-04).
    PRUEFE_GLEICH(std::string("B A Haupt"), reihenfolge(graph));
    PRUEFE(a.sammler.alle().empty());
}

TEST(Modul, ZyklusInKommandozeilenreihenfolge) {
    Aufbau a;
    a.haupt({"A"});
    a.datei("B.deu", {"A"});
    a.datei("A.deu", {"B"});
    const Modulgraph graph = a.loese();
    PRUEFE_GLEICH(std::string("B A Haupt"), reihenfolge(graph));
    PRUEFE(a.sammler.alle().empty());
}

TEST(Modul, ZyklusMitHauptprogramm) {
    Aufbau a;
    a.haupt({"A"});
    a.datei("A.deu", {"Haupt"});
    const Modulgraph graph = a.loese();
    PRUEFE_GLEICH(2, graph.module.size());
    PRUEFE_GLEICH(std::string("Haupt A"), reihenfolge(graph));
    PRUEFE(a.sammler.alle().empty());
}

TEST(Modul, NichtUebergebeneBibliothek) {
    Aufbau a;
    a.haupt({"A", "Fehlt"});
    a.datei("A.deu");
    const Modulgraph graph = a.loese();
    const auto treffer = a.meldungen(FEHLER_BIBLIOTHEK_NICHT_UEBERGEBEN);
    VERLANGE(treffer.size() == 1);
    VERLANGE(treffer[0].stelle.has_value());
    PRUEFE_GLEICH(0, treffer[0].stelle->datei);
    PRUEFE_GLEICH(2, treffer[0].stelle->zeile);
    PRUEFE_ENTHAELT(treffer[0].text, "'Fehlt'");
    PRUEFE_GLEICH(FEHLERCODE_BIBLIOTHEK_NICHT_UEBERGEBEN, treffer[0].fehlercode);
    PRUEFE_GLEICH(1, a.sammler.alle().size());
    VERLANGE(!graph.module.empty());
    PRUEFE_GLEICH(1, graph.module[0].einbindungen.size());   // Nur gültige Einbindungen.
}

TEST(Modul, NichtUebergebeneBibliothekInBibliothek) {
    Aufbau a;
    a.haupt({"A"});
    a.datei("A.deu", {"Fehlt"});
    a.loese();
    const auto treffer = a.meldungen(FEHLER_BIBLIOTHEK_NICHT_UEBERGEBEN);
    VERLANGE(treffer.size() == 1);
    VERLANGE(treffer[0].stelle.has_value());
    PRUEFE_GLEICH(1, treffer[0].stelle->datei);
    PRUEFE_GLEICH(1, treffer[0].stelle->zeile);
}

TEST(Modul, NichtEingebundeneBibliothek) {
    Aufbau a;
    a.haupt();
    a.datei("ordner/A.deu");
    const Modulgraph graph = a.loese();
    const auto treffer = a.meldungen(HINWEIS_BIBLIOTHEK_NICHT_EINGEBUNDEN);
    VERLANGE(treffer.size() == 1);
    PRUEFE(treffer[0].schwere == diagnose::Schwere::HINWEIS);
    PRUEFE_ENTHAELT(treffer[0].text, "[HINWEIS]: A.deu:");
    PRUEFE_ENTHAELT(treffer[0].text, "'A'");
    PRUEFE(!a.sammler.hatFehler());
    PRUEFE_GLEICH(1, graph.module.size());
    PRUEFE_GLEICH(1, a.sammler.alle().size());
}

TEST(Modul, MehrfacheEinbindungInEinerDatei) {
    Aufbau a;
    a.haupt({"A", "A", "B", "A"});
    a.datei("A.deu");
    a.datei("B.deu");
    const Modulgraph graph = a.loese();
    const auto treffer = a.meldungen(HINWEIS_BIBLIOTHEK_MEHRFACH_EINGEBUNDEN);
    VERLANGE(treffer.size() == 2);
    VERLANGE(treffer[0].stelle.has_value() && treffer[1].stelle.has_value());
    PRUEFE_GLEICH(2, treffer[0].stelle->zeile);
    PRUEFE_GLEICH(4, treffer[1].stelle->zeile);
    PRUEFE(!a.sammler.hatFehler());
    VERLANGE(!graph.module.empty());
    PRUEFE_GLEICH(2, graph.module[0].einbindungen.size());
    PRUEFE_GLEICH(3, graph.module.size());
}

TEST(Modul, FehlendeBibliothekOhneEinbindung) {
    Aufbau a;
    a.haupt();
    a.unlesbar("ordner/A.deu", Ladefehler::FEHLT);
    a.loese();
    const auto treffer = a.meldungen(FEHLER_DATEI_FEHLT);
    VERLANGE(treffer.size() == 1);
    PRUEFE_ENTHAELT(treffer[0].text, "[FEHLER]: A.deu:");
    PRUEFE_GLEICH(0, a.anzahl(FEHLER_EINGEBUNDENE_DATEI_FEHLT));
}

TEST(Modul, FehlendeBibliothekMitEinbindung) {
    Aufbau a;
    a.haupt({"A"});
    a.unlesbar("ordner/A.deu", Ladefehler::FEHLT);
    a.loese();
    const auto treffer = a.meldungen(FEHLER_EINGEBUNDENE_DATEI_FEHLT);
    VERLANGE(treffer.size() == 1);
    PRUEFE_ENTHAELT(treffer[0].text, "[FEHLER]: A.deu:");
    PRUEFE_ENTHAELT(treffer[0].text, "\"Haupt.deu\"");
    PRUEFE_GLEICH(0, a.anzahl(FEHLER_DATEI_FEHLT));
    PRUEFE_GLEICH(0, a.anzahl(FEHLER_BIBLIOTHEK_NICHT_UEBERGEBEN));
    PRUEFE_GLEICH(0, a.anzahl(HINWEIS_BIBLIOTHEK_NICHT_EINGEBUNDEN));
}

TEST(Modul, BibliothekOhneLeserechte) {
    for (const bool eingebunden : {false, true}) {
        Aufbau a;
        a.haupt(eingebunden ? std::vector<std::string>{"A"} : std::vector<std::string>{});
        a.unlesbar("A.deu", Ladefehler::KEINE_LESERECHTE);
        a.loese();
        PRUEFE_GLEICH(1, a.anzahl(FEHLER_DATEI_KEINE_LESERECHTE));
        PRUEFE_GLEICH(0, a.anzahl(FEHLER_DATEI_FEHLT));
        PRUEFE_GLEICH(0, a.anzahl(FEHLER_EINGEBUNDENE_DATEI_FEHLT));
        PRUEFE_GLEICH(0, a.anzahl(FEHLER_BIBLIOTHEK_NICHT_UEBERGEBEN));
    }
}

TEST(Modul, UnlesbaresHauptprogramm) {
    Aufbau a;
    a.unlesbar("Haupt.deu", Ladefehler::FEHLT);
    a.datei("A.deu");
    PRUEFE(a.loese().module.empty());
    PRUEFE_GLEICH(1, a.anzahl(FEHLER_DATEI_FEHLT));
    Aufbau b;
    b.unlesbar("Haupt.deu", Ladefehler::KEINE_LESERECHTE);
    PRUEFE(b.loese().module.empty());
    PRUEFE_GLEICH(1, b.anzahl(FEHLER_DATEI_KEINE_LESERECHTE));
}

TEST(Modul, AbgewieseneBibliothekNichtErneutGemeldet) {
    Aufbau a;
    a.haupt({"A"});
    a.quellen.fuegeHinzu("A.deu", "");
    module::UebergebeneDatei datei;
    datei.pfad = "A.deu";
    datei.abgewiesen = true;
    a.dateien.push_back(std::move(datei));
    const Modulgraph graph = a.loese();
    PRUEFE_GLEICH(0, a.anzahl(FEHLER_BIBLIOTHEK_NICHT_UEBERGEBEN));
    PRUEFE_GLEICH(0, a.anzahl(FEHLER_DATEI_FEHLT));
    PRUEFE_GLEICH(0, a.anzahl(FEHLER_EINGEBUNDENE_DATEI_FEHLT));
    PRUEFE_GLEICH(0, a.anzahl(FEHLER_DATEI_KEINE_LESERECHTE));
    PRUEFE_GLEICH(0, a.anzahl(HINWEIS_BIBLIOTHEK_LEER));
}

TEST(Modul, AbgewiesenesHauptprogramm) {
    Aufbau a;
    a.quellen.fuegeHinzu("Haupt.deu", "");
    module::UebergebeneDatei datei;
    datei.pfad = "Haupt.deu";
    datei.abgewiesen = true;
    a.dateien.push_back(std::move(datei));
    PRUEFE(a.loese().module.empty());
    PRUEFE_GLEICH(0, a.anzahl(FEHLER_DATEI_FEHLT));
}

TEST(Modul, LeereBibliothek) {
    for (const char* inhalt : {"", " \n\t\n", "(Nur eine Anmerkung.)"}) {
        Aufbau a;
        a.haupt({"A"});
        a.leer("ordner/A.deu", inhalt);
        const Modulgraph graph = a.loese();
        const auto treffer = a.meldungen(HINWEIS_BIBLIOTHEK_LEER);
        VERLANGE(treffer.size() == 1);
        PRUEFE_ENTHAELT(treffer[0].text, "[HINWEIS]: A.deu:1:1:");
        PRUEFE_ENTHAELT(treffer[0].text, "'A'");
        PRUEFE_GLEICH(1, a.sammler.alle().size());
        PRUEFE_GLEICH(2, graph.module.size());
    }
}

TEST(Modul, LeereNichtEingebundeneBibliothek) {
    Aufbau a;
    a.haupt();
    a.leer("A.deu");
    a.loese();
    PRUEFE_GLEICH(1, a.anzahl(HINWEIS_BIBLIOTHEK_LEER));
    PRUEFE_GLEICH(1, a.anzahl(HINWEIS_BIBLIOTHEK_NICHT_EINGEBUNDEN));
    PRUEFE(!a.sammler.hatFehler());
}

TEST(Modul, FehlenderEndpunkt) {
    Aufbau a;
    a.datei("ordner/Haupt.deu", {}, false);
    a.loese();
    const auto treffer = a.meldungen(FEHLER_KEIN_FESTER_ENDPUNKT);
    VERLANGE(treffer.size() == 1);
    PRUEFE(!treffer[0].stelle.has_value());
    PRUEFE_ENTHAELT(treffer[0].text, "[FEHLER]: Haupt.deu: ");
    PRUEFE_GLEICH(1, a.sammler.alle().size());
}

TEST(Modul, LeeresHauptprogramm) {
    Aufbau a;
    a.leer("Haupt.deu");
    a.loese();
    PRUEFE_GLEICH(1, a.anzahl(FEHLER_KEIN_FESTER_ENDPUNKT));
    PRUEFE_GLEICH(0, a.anzahl(HINWEIS_BIBLIOTHEK_LEER));
    PRUEFE_GLEICH(1, a.sammler.alle().size());
}

TEST(Modul, ZweiGleichnamigeOhneEinbindung) {
    Aufbau a;
    a.haupt();
    a.datei("A.deu");
    a.datei("x/A.deu");
    a.loese();
    const auto treffer = a.meldungen(FEHLER_ZWEI_BIBLIOTHEKEN_GLEICHER_NAME);
    VERLANGE(treffer.size() == 1);
    PRUEFE(!treffer[0].stelle.has_value());
    PRUEFE_ENTHAELT(treffer[0].text, "mit A.deu und x/A.deu zwei");
    PRUEFE_GLEICH(0, a.anzahl(FEHLER_MEHRERE_BIBLIOTHEKEN_GLEICHER_NAME));
    PRUEFE_GLEICH(0, a.anzahl(FEHLER_BIBLIOTHEK_MEHRERE_PFADE));
}

TEST(Modul, GleichnamigeMitAndererEndung) {
    // Der Bibliothekname ist der Dateiname ohne Endung (REQ-MOD-01).
    Aufbau a;
    a.haupt();
    a.datei("A.deu");
    a.datei("A.txt");
    a.loese();
    PRUEFE_GLEICH(1, a.anzahl(FEHLER_ZWEI_BIBLIOTHEKEN_GLEICHER_NAME));
}

TEST(Modul, DieselbeBibliothekZweimalUebergeben) {
    Aufbau a;
    a.haupt();
    a.datei("A.deu");
    a.datei("A.deu");
    a.loese();
    const auto treffer = a.meldungen(FEHLER_ZWEI_BIBLIOTHEKEN_GLEICHER_NAME);
    VERLANGE(treffer.size() == 1);
    PRUEFE_ENTHAELT(treffer[0].text, "mit A.deu und A.deu zwei");
}

TEST(Modul, MehrereGleichnamigeOhneEinbindung) {
    Aufbau a;
    a.haupt();
    a.datei("A.deu");
    a.datei("x/A.deu");
    a.datei("y/A.deu");
    a.loese();
    const auto treffer = a.meldungen(FEHLER_MEHRERE_BIBLIOTHEKEN_GLEICHER_NAME);
    VERLANGE(treffer.size() == 1);
    PRUEFE_ENTHAELT(treffer[0].text, "mit A.deu, x/A.deu und y/A.deu drei Bibliotheken");
    PRUEFE_GLEICH(0, a.anzahl(FEHLER_ZWEI_BIBLIOTHEKEN_GLEICHER_NAME));
}

TEST(Modul, AnzahlAlsZahlwortBisZwoelf) {
    for (const int anzahl : {12, 13}) {
        Aufbau a;
        a.haupt();
        for (int i = 0; i < anzahl; ++i) a.datei("o" + std::to_string(i) + "/A.deu");
        a.loese();
        const auto treffer = a.meldungen(FEHLER_MEHRERE_BIBLIOTHEKEN_GLEICHER_NAME);
        VERLANGE(treffer.size() == 1);
        PRUEFE_ENTHAELT(treffer[0].text, anzahl == 12 ? " zwölf Bibliotheken" : " 13 Bibliotheken");
    }
}

TEST(Modul, GleichnamigeMitEinbindung) {
    Aufbau a;
    a.haupt({"B", "A"});
    a.datei("A.deu");
    a.datei("x/A.deu");
    a.datei("B.deu", {"A"});
    a.loese();
    const auto treffer = a.meldungen(FEHLER_BIBLIOTHEK_MEHRERE_PFADE);
    VERLANGE(treffer.size() == 2);   // An jeder Einbindung.
    bool inHaupt = false;
    bool inB = false;
    for (const Diagnose& d : treffer) {
        VERLANGE(d.stelle.has_value());
        inHaupt = inHaupt || (d.stelle->datei == 0 && d.stelle->zeile == 2);
        inB = inB || (d.stelle->datei == 3 && d.stelle->zeile == 1);
        PRUEFE_ENTHAELT(d.text, "mit zwei unterschiedlichen Pfaden");
    }
    PRUEFE(inHaupt);
    PRUEFE(inB);
    PRUEFE_GLEICH(0, a.anzahl(FEHLER_ZWEI_BIBLIOTHEKEN_GLEICHER_NAME));
}

TEST(Modul, DreiGleichnamigeMitEinbindung) {
    Aufbau a;
    a.haupt({"A"});
    a.datei("A.deu");
    a.datei("A.deu");   // Jede Übergabe zählt mit, auch mit demselben Pfad.
    a.datei("x/A.deu");
    a.loese();
    const auto treffer = a.meldungen(FEHLER_BIBLIOTHEK_MEHRERE_PFADE);
    VERLANGE(treffer.size() == 1);
    PRUEFE_ENTHAELT(treffer[0].text, "mit drei unterschiedlichen Pfaden");
    PRUEFE_GLEICH(0, a.anzahl(FEHLER_MEHRERE_BIBLIOTHEKEN_GLEICHER_NAME));
}

TEST(Modul, HauptprogrammMehrfachUebergeben) {
    const TempOrdner ordner;
    const std::string pfad = ordner.lege("Haupt.deu");
    for (const int anzahl : {2, 3}) {
        Aufbau a;
        for (int i = 0; i < anzahl; ++i) a.datei(pfad, {}, true);
        a.loese();
        const auto treffer = a.meldungen(FEHLER_HAUPTPROGRAMM_MEHRFACH_UEBERGEBEN);
        VERLANGE(treffer.size() == 1);
        PRUEFE(!treffer[0].stelle.has_value());
        PRUEFE_ENTHAELT(treffer[0].text, "[FEHLER]: " + pfad + ": ");
        PRUEFE_ENTHAELT(treffer[0].text, anzahl == 2 ? "zwei mal" : "drei mal");
        PRUEFE_GLEICH(0, a.anzahl(FEHLER_ZWEI_BIBLIOTHEKEN_GLEICHER_NAME));
        PRUEFE_GLEICH(0, a.anzahl(FEHLER_MEHRERE_BIBLIOTHEKEN_GLEICHER_NAME));
    }
}

TEST(Modul, HauptprogrammRelativUndAbsolut) {
    const TempOrdner ordner;
    const std::string absolut = ordner.lege("Haupt.deu");
    const std::string relativ = std::filesystem::relative(absolut).string();
    Aufbau a;
    a.datei(relativ, {}, true);
    a.datei(absolut, {}, true);
    a.loese();
    const auto treffer = a.meldungen(FEHLER_HAUPTPROGRAMM_MEHRFACH_UEBERGEBEN);
    VERLANGE(treffer.size() == 1);
    PRUEFE_ENTHAELT(treffer[0].text, "[FEHLER]: " + absolut + ": ");
}

TEST(Modul, MehrfachesHauptprogrammMitEinbindungNurEineMeldung) {
    const TempOrdner ordner;
    const std::string pfad = ordner.lege("Haupt.deu");
    Aufbau a;
    a.datei(pfad, {"A"}, true);
    a.datei(pfad, {"A"}, true);
    a.datei("A.deu", {"Haupt"});
    a.loese();
    PRUEFE_GLEICH(1, a.anzahl(FEHLER_HAUPTPROGRAMM_MEHRFACH_UEBERGEBEN));
    PRUEFE_GLEICH(0, a.anzahl(FEHLER_BIBLIOTHEK_MEHRERE_PFADE));
    PRUEFE_GLEICH(0, a.anzahl(FEHLER_ZWEI_BIBLIOTHEKEN_GLEICHER_NAME));
}

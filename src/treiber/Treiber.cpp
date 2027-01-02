/**
 * @file Treiber.cpp
 * @brief Ablauf eines vollständigen Kompilerlaufs.
 */
#include "deutsch/treiber/Treiber.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <memory>
#include <ostream>
#include <system_error>
#include <utility>

#include "deutsch/codegen/Werkzeugkette.hpp"
#include "deutsch/diagnose/DiagnoseSammler.hpp"
#include "deutsch/module/Modulaufloesung.hpp"
#include "deutsch/parser/Parser.hpp"
#include "deutsch/quelle/Quelldatei.hpp"
#include "deutsch/semantik/SemantischeAnalyse.hpp"
#include "deutsch/treiber/Kommandozeile.hpp"
#include "deutsch/treiber/Version.hpp"
#include "deutsch/vorpruefung/Dateipruefung.hpp"

namespace deutsch::treiber {
namespace {

namespace fs = std::filesystem;

constexpr const char* TABELLENNAME = "Mastertabelle_Ganzzahl.txt";

/**
 * @brief Liest, prüft und parst alle übergebenen Dateien.
 * @param pfade Pfade wie übergeben.
 * @param quellen Nimmt die gültigen Dateien auf.
 * @param sammler Erhält die Meldungen; fehlende und unlesbare Dateien meldet erst die Modulauflösung.
 * @return Je Pfad ein Eintrag in gleicher Reihenfolge.
 */
std::vector<module::UebergebeneDatei> ladeDateien(const std::vector<std::string>& pfade,
                                                  quelle::Quellverwaltung& quellen,
                                                  diagnose::DiagnoseSammler& sammler) {
    std::vector<module::UebergebeneDatei> dateien;
    for (const std::string& pfad : pfade) {
        module::UebergebeneDatei& datei = dateien.emplace_back();
        datei.pfad = pfad;
        quelle::Ladeergebnis geladen = quelle::ladeDatei(pfad);
        datei.ladefehler = geladen.fehler;
        if (geladen.fehler != quelle::Ladefehler::KEINER) {
            continue;
        }
        if (!vorpruefung::pruefeDatei(pfad, geladen.bytes, sammler)) {
            datei.abgewiesen = true;
            continue;
        }
        const quelle::DateiId id = quellen.fuegeHinzu(pfad, std::move(geladen.bytes));
        datei.programm = parser::parseDatei(quellen.datei(id), sammler);
    }
    return dateien;
}

/**
 * @brief Entscheidet, ob die semantische Analyse sinnvolle Meldungen liefert.
 *
 * Annahme: Fehlt eine eingebundene Datei oder ist ein Satz nicht lesbar, würde
 * die Semantik nur Folgefehler melden (z. B. unbekannte Variablen). Sie läuft
 * deshalb nur, wenn alle Einbindungen aufgelöst sind und höchstens Fehler
 * vorliegen, die den Inhalt der Sätze nicht verändern. Fehler in Dateien, die
 * niemand einbindet, stören nicht (REQ-FILE-04).
 * @param graph Aufgelöste Module.
 * @param sammler Bisherige Meldungen.
 * @return true, wenn analysiert werden soll.
 */
bool istAnalysierbar(const module::Modulgraph& graph, const diagnose::DiagnoseSammler& sammler) {
    return !graph.module.empty() && graph.vollstaendig && std::ranges::all_of(sammler.alle(), [](const diagnose::Diagnose& meldung) {
        return meldung.schwere != diagnose::Schwere::FEHLER || meldung.vorlage == FEHLER_KEIN_FESTER_ENDPUNKT ||
               meldung.vorlage == FEHLER_ZU_VIELE_LEERZEICHEN || meldung.vorlage == FEHLER_TABULATOR ||
               diagnose::exitCodeVon(meldung.fehlercode) == EXITCODE_DATEIFEHLER;
    });
}

/**
 * @brief Erzeugt das Programm und speichert es.
 * @param modell Fehlerfreies Modell.
 * @param aufruf Kommandozeile (Zielordner, Name, Quelldateien).
 * @param tabellenordner Ordner der Master-Tabellen.
 * @param sammler Erhält die Fehler.
 */
void erzeuge(const semantik::Modell& modell, const Aufrufkonfiguration& aufruf, const std::string& tabellenordner,
             diagnose::DiagnoseSammler& sammler) {
    codegen::WerteArrays werte;
    if (modell.brauchtWerteArrays) {
        const auto jetzt = std::chrono::system_clock::now().time_since_epoch();
        werte = codegen::erzeugeWerteArrays(tabellenordner, static_cast<std::uint64_t>(jetzt.count()), sammler);
        if (sammler.hatFehler()) {
            return;
        }
    }

    const fs::path ziel = fs::path(aufruf.zielordner) / aufruf.programmname;
    std::error_code fehler;
    for (const std::string& datei : aufruf.dateien) {
        if (fs::equivalent(ziel, datei, fehler)) {
            sammler.meldeOhneStelle(FEHLER_AUSGABE_UEBERSCHREIBT_QUELLDATEI, {{"Datei", aufruf.programmname}});
            return;
        }
    }

    std::string grund;
    const std::string programm = codegen::erzeugeProgramm(modell, werte, codegen::eingebetteteLaufzeit(), grund);
    if (programm.empty()) {
        sammler.meldeOhneStelle(FEHLER_INTERN, {{"Grund", grund}});
        return;
    }
    // Annahme: Ein fehlender Zielordner wird angelegt. Ob das gelang, zeigt das Schreiben.
    fs::create_directories(aufruf.zielordner, fehler);
    if (!codegen::schreibeProgramm(ziel.string(), programm)) {
        sammler.meldeOhneStelle(FEHLER_AUSGABE_NICHT_GESCHRIEBEN, {{"Datei", aufruf.programmname}});
    }
}

/**
 * @brief Kompiliert ein Programm.
 * @param aufruf Kommandozeile.
 * @param tabellenordner Ordner der Master-Tabellen.
 * @param quellen Leere Quellverwaltung.
 * @param sammler Erhält alle Meldungen.
 */
void kompiliere(const Aufrufkonfiguration& aufruf, const std::string& tabellenordner,
                quelle::Quellverwaltung& quellen, diagnose::DiagnoseSammler& sammler) {
    const std::vector<module::UebergebeneDatei> dateien = ladeDateien(aufruf.dateien, quellen, sammler);
    const module::Modulgraph graph = module::loeseAuf(dateien, quellen, sammler);
    if (!istAnalysierbar(graph, sammler)) {
        return;
    }
    const std::unique_ptr<semantik::Modell> modell = semantik::analysiere(graph, quellen, sammler);
    if (!sammler.hatFehler()) {
        erzeuge(*modell, aufruf, tabellenordner, sammler);
    }
}

} // namespace

/**
 * @brief Führt den Kompiler aus.
 * @param argumente Argumente ohne den Programmnamen.
 * @param standardausgabe Ziel für Hinweise, Version und verlangten Hilfetext.
 * @param fehlerausgabe Ziel für Fehler, Warnungen und den Hilfetext bei falschen Argumenten.
 * @param tabellenordner Ordner der Master-Tabellen.
 * @return Exit-Code nach NFR-04.
 */
int fuehreAus(const std::vector<std::string>& argumente, std::ostream& standardausgabe, std::ostream& fehlerausgabe,
              const std::string& tabellenordner) {
    const std::optional<Aufrufkonfiguration> aufruf = werteAus(argumente);
    if (!aufruf) {
        // Annahme: Der nicht verlangte Hilfetext geht wie ein Fehler nach stderr.
        fehlerausgabe << hilfetext();
        return diagnose::exitCodeVon(FEHLERCODE_FALSCHE_ARGUMENTE);
    }
    if (aufruf->aktion == Aktion::HILFE) {
        standardausgabe << hilfetext();
        return EXITCODE_ERFOLG;
    }
    if (aufruf->aktion == Aktion::VERSION) {
        standardausgabe << version() << '\n';
        return EXITCODE_ERFOLG;
    }

    quelle::Quellverwaltung quellen;
    diagnose::DiagnoseSammler sammler(quellen);
    try {
        kompiliere(*aufruf, tabellenordner, quellen, sammler);
    } catch (const std::exception& ausnahme) {
        sammler.meldeOhneStelle(FEHLER_INTERN, {{"Grund", ausnahme.what()}});
    }
    sammler.gibAus(standardausgabe, fehlerausgabe);
    return sammler.exitCode();
}

/**
 * @brief Sucht den Ordner der Master-Tabellen.
 * @return Installationsordner, sonst der Ordner der Programmdatei, sonst der Quellordner des Projekts.
 */
std::string findeTabellenordner() {
    std::error_code fehler;
    const fs::path programm = fs::read_symlink("/proc/self/exe", fehler);
    if (!fehler) {
        const fs::path ordner = programm.parent_path();
        const fs::path installiert = (ordner / ".." / "share" / "deutsch").lexically_normal();
        if (fs::is_directory(installiert, fehler)) {
            return installiert.string();
        }
        if (fs::exists(ordner / TABELLENNAME, fehler)) {
            return ordner.string();
        }
    }
    return DEUTSCH_QUELLORDNER;
}

} // namespace deutsch::treiber

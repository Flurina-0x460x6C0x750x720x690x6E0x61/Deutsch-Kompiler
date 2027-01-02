/**
 * @file DiagnoseSammler.cpp
 * @brief Sammeln, Sortieren und Ausgeben der Meldungen (NFR-03, NFR-04).
 */
#include "deutsch/diagnose/DiagnoseSammler.hpp"

#include <algorithm>
#include <ostream>
#include <string>
#include <utility>

namespace deutsch::diagnose {
namespace {

constexpr std::string_view STELLE = "<Datei>:<Zeile>:<Spalte>";

} // namespace

/**
 * @brief Legt einen leeren Sammler an.
 * @param quellen Verwaltung, aus der die Dateinamen stammen; muss länger leben als der Sammler.
 */
DiagnoseSammler::DiagnoseSammler(const quelle::Quellverwaltung& quellen) : quellen_(&quellen) {}

/**
 * @brief Erzeugt eine Meldung mit Stelle, ohne sie aufzunehmen.
 * @param vorlage Makro aus Fehlermeldungen.hpp.
 * @param stelle Stelle in einer aufgenommenen Datei.
 * @param argumente Übrige Platzhalter.
 * @return Fertige Meldung.
 */
Diagnose DiagnoseSammler::erzeuge(std::string_view vorlage, quelle::Quellposition stelle,
                                  const Argumente& argumente) const {
    const std::string& dateiname = quellen_->datei(stelle.datei).dateiname;
    std::string text;
    const std::size_t anfang = vorlage.find(STELLE);
    if (anfang != std::string_view::npos) {
        // Nur die Stelle vor dem Text stammt aus "stelle"; gleichnamige
        // Platzhalter dahinter gehören zu den Argumenten.
        text = std::string(vorlage.substr(0, anfang)) + dateiname + ":" + std::to_string(stelle.zeile) + ":" +
               std::to_string(stelle.spalte) + setzeEin(vorlage.substr(anfang + STELLE.size()), argumente);
    } else {
        Argumente alle = argumente;
        alle.emplace_back("Datei", dateiname);
        text = setzeEin(vorlage, alle);
    }
    return {schwereVon(vorlage), vorlage, fehlercodeVon(vorlage), stelle, std::move(text)};
}

/**
 * @brief Meldet etwas an einer Stelle im Quelltext.
 * @param vorlage Makro aus Fehlermeldungen.hpp.
 * @param stelle Stelle der Meldung.
 * @param argumente Übrige Platzhalter.
 */
void DiagnoseSammler::melde(std::string_view vorlage, quelle::Quellposition stelle, const Argumente& argumente) {
    nimmAuf(erzeuge(vorlage, stelle, argumente));
}

/**
 * @brief Meldet etwas an einer Stelle im Quelltext, auch wenn es schon eine Meldung mit gleichem Text gibt.
 * @param vorlage Makro aus Fehlermeldungen.hpp.
 * @param stelle Stelle der Meldung.
 * @param argumente Übrige Platzhalter.
 */
void DiagnoseSammler::meldeAuchGleiche(std::string_view vorlage, quelle::Quellposition stelle,
                                       const Argumente& argumente) {
    Diagnose diagnose = erzeuge(vorlage, stelle, argumente);
    texte_.insert(diagnose.text);
    meldungen_.push_back(std::move(diagnose));
}

/**
 * @brief Meldet etwas ohne Stelle im Quelltext.
 * @param vorlage Makro aus Fehlermeldungen.hpp.
 * @param argumente Alle Platzhalter, auch <Datei>.
 */
void DiagnoseSammler::meldeOhneStelle(std::string_view vorlage, const Argumente& argumente) {

/**
 * @brief Nimmt eine fertige Meldung auf (z. B. vorgemerkte Meldungen des Lexers).
 * @param diagnose Meldung; ein schon vorhandener gleicher Text wird ignoriert.
 */
    nimmAuf({schwereVon(vorlage), vorlage, fehlercodeVon(vorlage), std::nullopt, setzeEin(vorlage, argumente)});
}

/**
 * @brief Nimmt eine fertige Meldung auf.
 * @param diagnose Meldung; ein schon vorhandener gleicher Text wird ignoriert.
 */
void DiagnoseSammler::nimmAuf(Diagnose diagnose) {
    if (texte_.insert(diagnose.text).second) {
        meldungen_.push_back(std::move(diagnose));
    }
}

/** @brief Gibt an, ob mindestens ein Fehler vorliegt. @return true bei mindestens einem Fehler. */
bool DiagnoseSammler::hatFehler() const {
    return std::ranges::any_of(meldungen_, [](const Diagnose& d) { return d.schwere == Schwere::FEHLER; });
}

/** @brief Liefert alle Meldungen in der Reihenfolge der Aufnahme. @return Meldungen. */
const std::vector<Diagnose>& DiagnoseSammler::alle() const { return meldungen_; }

/**
 * @brief Zählt die Meldungen zu einer Vorlage.
 * @param vorlage Makro aus Fehlermeldungen.hpp.
 * @return Anzahl.
 */
std::size_t DiagnoseSammler::anzahl(std::string_view vorlage) const {
    return static_cast<std::size_t>(std::ranges::count(meldungen_, vorlage, &Diagnose::vorlage));
}

/**
 * @brief Gibt alle Meldungen aus, je eine Zeile; Meldungen ohne Stelle zuerst, die übrigen nach Stelle sortiert.
 * @param standardausgabe Ziel der Hinweise.
 * @param fehlerausgabe Ziel der Fehler und Warnungen.
 */
void DiagnoseSammler::gibAus(std::ostream& standardausgabe, std::ostream& fehlerausgabe) const {
    std::vector<const Diagnose*> sortiert;
    for (const Diagnose& meldung : meldungen_) {
        sortiert.push_back(&meldung);
    }
    // Ein leeres optional ist kleiner als jede Stelle.
    std::ranges::stable_sort(sortiert, [](const Diagnose* a, const Diagnose* b) { return a->stelle < b->stelle; });
    for (const Diagnose* meldung : sortiert) {
        (meldung->schwere == Schwere::HINWEIS ? standardausgabe : fehlerausgabe) << meldung->text << '\n';
    }
    standardausgabe.flush();
    fehlerausgabe.flush();
}

/**
 * @brief Bestimmt den Exit-Code nach NFR-04.
 * @return 0 ohne Fehler, der Exit-Code der gemeinsamen Familie oder 1 bei Fehlern aus mehreren Familien.
 */
int DiagnoseSammler::exitCode() const {
    int ergebnis = EXITCODE_ERFOLG;
    for (const Diagnose& meldung : meldungen_) {
        if (meldung.schwere != Schwere::FEHLER) {
            continue;
        }
        const int code = exitCodeVon(meldung.fehlercode);
        if (ergebnis != EXITCODE_ERFOLG && ergebnis != code) {
            return EXITCODE_ALLGEMEINER_KOMPILIERFEHLER;
        }
        ergebnis = code;
    }
    return ergebnis;
}

} // namespace deutsch::diagnose

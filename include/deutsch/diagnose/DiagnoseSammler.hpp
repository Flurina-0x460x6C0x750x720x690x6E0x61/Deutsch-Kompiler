#ifndef DIAGNOSESAMMLER_HPP
#define DIAGNOSESAMMLER_HPP
/**
 * @file DiagnoseSammler.hpp
 * @brief Sammelt alle Meldungen eines Kompilerlaufs (NFR-03).
 */
#include <iosfwd>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

#include "deutsch/diagnose/Diagnose.hpp"
#include "deutsch/quelle/Quelldatei.hpp"

namespace deutsch::diagnose {

/** @brief Sammelt Meldungen und gibt sie am Ende gemeinsam aus. */
class DiagnoseSammler {
public:
    /**
     * @brief Legt einen leeren Sammler an.
     * @param quellen Verwaltung, aus der die Dateinamen für <Datei> stammen; muss länger leben als der Sammler.
     */
    explicit DiagnoseSammler(const quelle::Quellverwaltung& quellen);

    /**
     * @brief Meldet etwas an einer Stelle im Quelltext.
     *
     * <Datei>, <Zeile> und <Spalte> am Anfang der Vorlage werden aus der Stelle
     * gefüllt. Eine Meldung mit gleichem Text wird nur einmal aufgenommen.
     * @param vorlage Makro aus Fehlermeldungen.hpp.
     * @param stelle Stelle der Meldung.
     * @param argumente Übrige Platzhalter.
     */
    void melde(std::string_view vorlage, quelle::Quellposition stelle, const Argumente& argumente = {});

    /**
     * @brief Meldet etwas an einer Stelle im Quelltext, auch wenn es schon eine Meldung mit gleichem Text gibt.
     *
     * Für Meldungen, die die Spezifikation je Wert verlangt: Zwei gleiche Zahlen bei
     * "diese … Texte" ergeben zwei gleiche Meldungen (REQ-SYN-14).
     * @param vorlage Makro aus Fehlermeldungen.hpp.
     * @param stelle Stelle der Meldung.
     * @param argumente Übrige Platzhalter.
     */
    void meldeAuchGleiche(std::string_view vorlage, quelle::Quellposition stelle, const Argumente& argumente = {});

    /**
     * @brief Meldet etwas ohne Stelle im Quelltext; eine Meldung mit gleichem Text wird nur einmal aufgenommen.
     * @param vorlage Makro aus Fehlermeldungen.hpp.
     * @param argumente Alle Platzhalter, auch <Datei>.
     */
    void meldeOhneStelle(std::string_view vorlage, const Argumente& argumente = {});

    /**
     * @brief Nimmt eine fertige Meldung auf (z. B. vorgemerkte Meldungen des Lexers).
     * @param diagnose Meldung; ein schon vorhandener gleicher Text wird ignoriert.
     */
    void nimmAuf(Diagnose diagnose);

    /**
     * @brief Erzeugt eine Meldung mit Stelle, ohne sie aufzunehmen.
     * @param vorlage Makro aus Fehlermeldungen.hpp.
     * @param stelle Stelle der Meldung.
     * @param argumente Übrige Platzhalter.
     * @return Fertige Meldung.
     */
    Diagnose erzeuge(std::string_view vorlage, quelle::Quellposition stelle, const Argumente& argumente = {}) const;

    /** @brief Gibt an, ob mindestens ein Fehler vorliegt. @return true bei mindestens einem Fehler. */
    bool hatFehler() const;

    /** @brief Liefert alle Meldungen in der Reihenfolge der Aufnahme. @return Meldungen. */
    const std::vector<Diagnose>& alle() const;

    /**
     * @brief Zählt die Meldungen zu einer Vorlage.
     * @param vorlage Makro aus Fehlermeldungen.hpp.
     * @return Anzahl.
     */
    std::size_t anzahl(std::string_view vorlage) const;

    /**
     * @brief Gibt alle Meldungen aus, je eine Zeile.
     *
     * Meldungen mit Stelle werden nach Datei, Zeile und Spalte sortiert, Meldungen
     * ohne Stelle stehen in Aufnahmereihenfolge davor, Meldungen an derselben Stelle
     * ebenfalls in Aufnahmereihenfolge.
     * @param standardausgabe Ziel der Hinweise (NFR-03).
     * @param fehlerausgabe Ziel der Fehler und Warnungen (NFR-03).
     */
    void gibAus(std::ostream& standardausgabe, std::ostream& fehlerausgabe) const;

    /**
     * @brief Bestimmt den Exit-Code nach NFR-04.
     * @return 0 ohne Fehler; der Exit-Code der Familie, wenn alle Fehler aus einer
     *         Familie stammen; sonst 1.
     */
    int exitCode() const;

private:
    const quelle::Quellverwaltung* quellen_;
    std::vector<Diagnose> meldungen_;
    std::unordered_set<std::string> texte_;   ///< Texte aller Meldungen, um Wiederholungen schnell zu erkennen.
};

} // namespace deutsch::diagnose
#endif // DIAGNOSESAMMLER_HPP

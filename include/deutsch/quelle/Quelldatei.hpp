#ifndef QUELLDATEI_HPP
#define QUELLDATEI_HPP
/**
 * @file Quelldatei.hpp
 * @brief Geladene Quelldateien und ihre Verwaltung.
 */
#include <deque>
#include <string>
#include <string_view>
#include <vector>

#include "deutsch/quelle/Quellposition.hpp"

namespace deutsch::quelle {

/** @brief Grund, warum eine Datei nicht gelesen werden konnte (REQ-FILE-07). */
enum class Ladefehler {
    KEINER,            ///< Datei wurde gelesen.
    FEHLT,             ///< Datei existiert nicht oder ist ein Verzeichnis.
    KEINE_LESERECHTE   ///< Datei existiert, kann aber nicht gelesen werden.
};

/** @brief Ergebnis des Lesens einer Datei. */
struct Ladeergebnis {
    Ladefehler fehler = Ladefehler::KEINER;  ///< Grund eines Fehlschlags.
    std::string bytes;                       ///< Roher Inhalt, leer bei Fehler.
};

/**
 * @brief Liest eine Datei vollständig und unverändert ein.
 * @param pfad Pfad; relative Pfade gelten ab dem Arbeitsverzeichnis (REQ-CLI-01).
 * @return Inhalt oder Grund des Fehlschlags.
 */
Ladeergebnis ladeDatei(const std::string& pfad);

/**
 * @brief Liefert den Dateinamen ohne Verzeichnisse.
 * @param pfad Pfad mit oder ohne Verzeichnisse.
 * @return Teil hinter dem letzten Schrägstrich.
 */
std::string dateinameVon(std::string_view pfad);

/**
 * @brief Liefert den Bibliotheknamen einer Datei (REQ-MOD-01).
 * @param pfad Pfad der Datei.
 * @return Dateiname ohne Verzeichnisse und ohne letzte Endung.
 */
std::string bibliotheknameVon(std::string_view pfad);

/** @brief Eine übergebene Quelldatei; nach dem Anlegen unveränderlich. */
struct Quelldatei {
    DateiId id = 0;               ///< Nummer in der Quellverwaltung.
    std::string pfad;             ///< Pfad, wie er übergeben wurde.
    std::string dateiname;        ///< Dateiname ohne Verzeichnisse; steht in den Meldungen.
    std::string bibliothekname;   ///< Dateiname ohne Endung (REQ-MOD-01).
    std::string inhalt;           ///< UTF-8-Text ohne Byte Order Mark (REQ-FILE-06).
};

/** @brief Besitzt alle Quelldateien eines Kompilerlaufs. */
class Quellverwaltung {
public:
    /**
     * @brief Nimmt eine Datei auf.
     * @param pfad Pfad, wie er übergeben wurde.
     * @param inhalt Inhalt; ein führendes UTF-8-BOM wird entfernt (REQ-FILE-06).
     * @return Nummer der Datei, fortlaufend ab 0 in der Reihenfolge der Aufrufe.
     */
    DateiId fuegeHinzu(const std::string& pfad, std::string inhalt);

    /**
     * @brief Liefert eine aufgenommene Datei.
     * @param id Von fuegeHinzu gelieferte Nummer.
     * @return Datei; die Referenz bleibt gültig, solange die Verwaltung besteht.
     */
    const Quelldatei& datei(DateiId id) const;

    /**
     * @brief Liefert die Anzahl der aufgenommenen Dateien.
     * @return Anzahl.
     */
    std::size_t anzahl() const;

private:
    std::deque<Quelldatei> dateien_;
};

} // namespace deutsch::quelle
#endif // QUELLDATEI_HPP

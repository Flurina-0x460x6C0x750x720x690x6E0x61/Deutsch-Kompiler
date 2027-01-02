/**
 * @file Quelldatei.cpp
 * @brief Lesen und Verwalten der Quelldateien.
 */
#include "deutsch/quelle/Quelldatei.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>
#include <utility>

namespace deutsch::quelle {

/**
 * @brief Liest eine Datei vollständig und unverändert ein.
 * @param pfad Pfad; relative Pfade gelten ab dem Arbeitsverzeichnis.
 * @return Inhalt oder Grund des Fehlschlags; ein Verzeichnis gilt als fehlende Datei.
 */
Ladeergebnis ladeDatei(const std::string& pfad) {
    std::error_code fehler;
    const std::filesystem::file_status status = std::filesystem::status(pfad, fehler);
    if (status.type() == std::filesystem::file_type::not_found ||
        status.type() == std::filesystem::file_type::directory) {
        return {Ladefehler::FEHLT, {}};
    }
    // Jeder andere Grund (auch ein nicht betretbarer Ordner) gilt als fehlendes Leserecht.
    std::ifstream datei(pfad, std::ios::binary);
    if (!datei) {
        return {Ladefehler::KEINE_LESERECHTE, {}};
    }
    std::ostringstream bytes;
    bytes << datei.rdbuf();
    if (datei.bad()) {
        return {Ladefehler::KEINE_LESERECHTE, {}};
    }
    return {Ladefehler::KEINER, std::move(bytes).str()};
}

/**
 * @brief Liefert den Dateinamen ohne Verzeichnisse.
 * @param pfad Pfad mit oder ohne Verzeichnisse.
 * @return Teil hinter dem letzten Schrägstrich.
 */
std::string dateinameVon(std::string_view pfad) {
    const std::size_t stelle = pfad.rfind('/');
    return std::string(stelle == std::string_view::npos ? pfad : pfad.substr(stelle + 1));
}

/**
 * @brief Liefert den Bibliotheknamen einer Datei (REQ-MOD-01).
 * @param pfad Pfad der Datei.
 * @return Dateiname ohne Verzeichnisse und ohne letzte Endung; ein Punkt am Anfang leitet keine Endung ein.
 */
std::string bibliotheknameVon(std::string_view pfad) {
    std::string name = dateinameVon(pfad);
    const std::size_t punkt = name.rfind('.');
    if (punkt != std::string::npos && punkt > 0) {
        name.resize(punkt);
    }
    return name;
}

/**
 * @brief Nimmt eine Datei auf.
 * @param pfad Pfad, wie er übergeben wurde.
 * @param inhalt Inhalt; ein führendes UTF-8-BOM wird entfernt (REQ-FILE-06).
 * @return Fortlaufende Nummer ab 0.
 */
DateiId Quellverwaltung::fuegeHinzu(const std::string& pfad, std::string inhalt) {
    if (inhalt.starts_with("\xEF\xBB\xBF")) {
        inhalt.erase(0, 3);
    }
    const auto id = static_cast<DateiId>(dateien_.size());
    dateien_.push_back({id, pfad, dateinameVon(pfad), bibliotheknameVon(pfad), std::move(inhalt)});
    return id;
}

/**
 * @brief Liefert eine aufgenommene Datei.
 * @param id Von fuegeHinzu gelieferte Nummer; andere Nummern lösen std::out_of_range aus.
 * @return Datei.
 */
const Quelldatei& Quellverwaltung::datei(DateiId id) const { return dateien_.at(id); }

/** @brief Liefert die Anzahl der aufgenommenen Dateien. @return Anzahl. */
std::size_t Quellverwaltung::anzahl() const { return dateien_.size(); }

} // namespace deutsch::quelle

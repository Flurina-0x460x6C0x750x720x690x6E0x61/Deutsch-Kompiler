/**
 * @file Kommandozeile.cpp
 * @brief Auswertung der Kommandozeile (REQ-CLI-01 bis REQ-CLI-05).
 */
#include "deutsch/treiber/Kommandozeile.hpp"

#include "deutsch/quelle/Quelldatei.hpp"

namespace deutsch::treiber {
namespace {

constexpr std::string_view HILFETEXT = R"(Kompilierung:
deutsch <Hauptprogramm.deu> [<Bibliothek1.deu> ... <BibliothekN.deu>]
        [--Ziel, -z <Zielordner>]
        [--Name, -n <Name>]

Das Programm und die Bibliothek müssen eine in UTF-8 codierte Textdatei sein.

Hilfeabfrage:
deutsch --Hilfe

deutsch -h


Versionsabfrage:
deutsch --Version

deutsch -v
)";

/**
 * @brief Prüft einen mit --Name angegebenen Programmnamen.
 * @param name Name.
 * @return true, wenn er ein Dateiname ohne Verzeichnis ist.
 */
bool istProgrammname(std::string_view name) {
    return !name.empty() && name != "." && name != ".." && name.find('/') == std::string_view::npos;
}

} // namespace

/**
 * @brief Wertet die Argumente aus.
 * @param argumente Argumente ohne den Programmnamen.
 * @return Konfiguration oder nullopt bei falschen oder fehlenden Argumenten.
 */
std::optional<Aufrufkonfiguration> werteAus(const std::vector<std::string>& argumente) {
    // Annahme: Verlangte Hilfe oder Version hat Vorrang, auch neben Dateien
    // oder falschen Argumenten. Das erste der beiden gewinnt.
    Aufrufkonfiguration ergebnis;
    for (const std::string& argument : argumente) {
        if (argument == "--Hilfe" || argument == "-h") {
            ergebnis.aktion = Aktion::HILFE;
            return ergebnis;
        }
        if (argument == "--Version" || argument == "-v") {
            ergebnis.aktion = Aktion::VERSION;
            return ergebnis;
        }
    }

    std::optional<std::string> ziel;
    std::optional<std::string> name;
    for (std::size_t i = 0; i < argumente.size(); ++i) {
        const std::string& argument = argumente[i];
        const bool istZiel = argument == "--Ziel" || argument == "-z";
        if (istZiel || argument == "--Name" || argument == "-n") {
            std::optional<std::string>& wert = istZiel ? ziel : name;
            if (wert.has_value() || i + 1 == argumente.size()) {
                return std::nullopt;
            }
            ++i;
            wert = argumente[i];
        } else if (argument.empty() || argument.starts_with('-')) {
            // Annahme: Was mit "-" beginnt, ist eine unbekannte Option; eine
            // solche Datei kann als "./-Name.deu" übergeben werden.
            return std::nullopt;
        } else {
            ergebnis.dateien.push_back(argument);
        }
    }
    if (ergebnis.dateien.empty() || (ziel && ziel->empty()) || (name && !istProgrammname(*name))) {
        return std::nullopt;
    }
    if (ziel) {
        ergebnis.zielordner = *ziel;
    }
    ergebnis.programmname = name ? *name : quelle::bibliotheknameVon(ergebnis.dateien.front());
    return ergebnis;
}

/** @brief Liefert den Hilfetext aus REQ-CLI-03. @return Text mit Zeilenumbruch am Ende. */
std::string_view hilfetext() { return HILFETEXT; }

} // namespace deutsch::treiber

/**
 * @file KommandozeileTest.cpp
 * @brief Tests zu Kommandozeile.hpp und Version.hpp (REQ-CLI-01 bis REQ-CLI-05).
 */
#include <optional>
#include <regex>
#include <string>
#include <vector>

#include "TestRahmen.hpp"
#include "deutsch/treiber/Kommandozeile.hpp"
#include "deutsch/treiber/Version.hpp"

using namespace deutsch::treiber;

namespace {

using Liste = std::vector<std::string>;   ///< Argumente oder Dateien.

/** @brief Wertet gültige Argumente aus; bricht den Testfall bei nullopt ab. @param argumente Argumente. @return Konfiguration. */
Aufrufkonfiguration gueltig(const Liste& argumente) {
    const std::optional<Aufrufkonfiguration> ist = werteAus(argumente);
    VERLANGE(ist.has_value());
    return *ist;
}

/** @brief Prüft, dass Argumente abgelehnt werden. @param argumente Argumente. */
void pruefeFalsch(const Liste& argumente) {
    if (!werteAus(argumente).has_value()) return;
    std::string text = "nicht abgelehnt:";
    for (const std::string& argument : argumente) text += " \"" + argument + "\"";
    deutsch::test::fehlschlag(__FILE__, __LINE__, text);
}

} // namespace

TEST(WerteAus, EineDateiMitStandardwerten) {
    const Aufrufkonfiguration ist = gueltig({"Hauptprogramm.deu"});
    PRUEFE_GLEICH(Aktion::KOMPILIEREN, ist.aktion);
    PRUEFE(ist.dateien == Liste{"Hauptprogramm.deu"});
    PRUEFE_GLEICH(".", ist.zielordner);
    PRUEFE_GLEICH("Hauptprogramm", ist.programmname);
}

TEST(WerteAus, BehaeltReihenfolgeDerDateien) {
    const Aufrufkonfiguration ist = gueltig({"Z.deu", "ordner/A.deu", "M.deu"});
    PRUEFE(ist.dateien == Liste{"Z.deu", "ordner/A.deu", "M.deu"});
    PRUEFE_GLEICH("Z", ist.programmname);
}

TEST(WerteAus, StandardnameIstDateinameOhneEndung) {
    PRUEFE_GLEICH("Haupt", gueltig({"/weg/ordner.d/Haupt.deu"}).programmname);
    PRUEFE_GLEICH("Haupt", gueltig({"../Haupt.DEU"}).programmname);
    PRUEFE_GLEICH("Haupt", gueltig({"ordner.d/Haupt"}).programmname);
    PRUEFE_GLEICH("Größe", gueltig({"Größe.txt"}).programmname);
}

TEST(WerteAus, OptionenLangUndKurz) {
    for (const Liste& argumente : {Liste{"A.deu", "--Ziel", "aus", "--Name", "Programm"}, Liste{"A.deu", "-z", "aus", "-n", "Programm"},
                                   Liste{"A.deu", "-n", "Programm", "--Ziel", "aus"}}) {
        const Aufrufkonfiguration ist = gueltig(argumente);
        PRUEFE_GLEICH(Aktion::KOMPILIEREN, ist.aktion);
        PRUEFE(ist.dateien == Liste{"A.deu"});
        PRUEFE_GLEICH("aus", ist.zielordner);
        PRUEFE_GLEICH("Programm", ist.programmname);
    }
}

TEST(WerteAus, NurEineOptionLaesstDieAndereUnveraendert) {
    PRUEFE_GLEICH("A", gueltig({"A.deu", "--Ziel", "aus"}).programmname);
    PRUEFE_GLEICH(".", gueltig({"A.deu", "--Name", "Programm"}).zielordner);
}

TEST(WerteAus, NameDarfPunkteEnthalten) {
    PRUEFE_GLEICH("Programm.bin", gueltig({"A.deu", "-n", "Programm.bin"}).programmname);
    PRUEFE_GLEICH("...", gueltig({"A.deu", "-n", "..."}).programmname);
}

TEST(WerteAus, KeineQuelldatei) {
    pruefeFalsch({});
    pruefeFalsch({"--Ziel", "aus"});
    pruefeFalsch({"--Name", "Programm"});
    pruefeFalsch({"-z", "aus", "-n", "Programm"});
}

TEST(WerteAus, UnbekannteOptionen) {
    for (const char* option : {"--Unbekannt", "-x", "--hilfe", "--HILFE", "-H", "--version", "-V", "--ziel", "-Z", "--name", "-N",
                               "-Hilfe", "--h", "--Ziel=aus", "--Name=Programm"}) {
        pruefeFalsch({"A.deu", option});
        pruefeFalsch({option, "A.deu"});
    }
}

TEST(WerteAus, DoppelteOptionen) {
    pruefeFalsch({"A.deu", "--Ziel", "a", "--Ziel", "b"});
    pruefeFalsch({"A.deu", "--Ziel", "a", "-z", "b"});
    pruefeFalsch({"A.deu", "-z", "a", "-z", "a"});
    pruefeFalsch({"A.deu", "--Name", "a", "--Name", "b"});
    pruefeFalsch({"A.deu", "-n", "a", "--Name", "b"});
}

TEST(WerteAus, OptionOhneWert) {
    for (const char* option : {"--Ziel", "-z", "--Name", "-n"}) pruefeFalsch({"A.deu", option});
}

TEST(WerteAus, FalscherProgrammname) {
    for (const char* name : {"", ".", "..", "/", "a/b", "/a", "a/"}) {
        pruefeFalsch({"A.deu", "--Name", name});
        pruefeFalsch({"A.deu", "-n", name});
    }
}

TEST(WerteAus, HilfeAnJederStelle) {
    for (const Liste& argumente : {Liste{"--Hilfe"}, Liste{"-h"}, Liste{"A.deu", "--Hilfe"}, Liste{"-h", "A.deu"},
                                   Liste{"A.deu", "-h", "B.deu"}, Liste{"A.deu", "--Ziel", "aus", "-h"}}) {
        PRUEFE_GLEICH(Aktion::HILFE, gueltig(argumente).aktion);
    }
}

TEST(WerteAus, VersionAnJederStelle) {
    for (const Liste& argumente : {Liste{"--Version"}, Liste{"-v"}, Liste{"A.deu", "--Version"}, Liste{"-v", "A.deu"},
                                   Liste{"A.deu", "--Name", "B", "-v"}}) {
        PRUEFE_GLEICH(Aktion::VERSION, gueltig(argumente).aktion);
    }
}

TEST(WerteAus, ErsteVonHilfeUndVersionGewinnt) {
    PRUEFE_GLEICH(Aktion::HILFE, gueltig({"--Hilfe", "--Version"}).aktion);
    PRUEFE_GLEICH(Aktion::VERSION, gueltig({"--Version", "--Hilfe"}).aktion);
    PRUEFE_GLEICH(Aktion::HILFE, gueltig({"A.deu", "-h", "-v"}).aktion);
    PRUEFE_GLEICH(Aktion::VERSION, gueltig({"-v", "A.deu", "-h"}).aktion);
}

TEST(Hilfetext, WoertlichNachReqCli03) {
    const std::string erwartet = R"(Kompilierung:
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
    PRUEFE_GLEICH(erwartet, hilfetext());
}

TEST(Version, DreiZahlenMitPunkten) {
    PRUEFE(std::regex_match(std::string(version()), std::regex("[0-9]+\\.[0-9]+\\.[0-9]+")));
}

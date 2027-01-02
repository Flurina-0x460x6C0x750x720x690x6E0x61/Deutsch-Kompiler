/** @file TreiberVersionTest.cpp @brief Version und Ordner der Master-Tabellen (REQ-CLI-04, REQ-VER-01, REQ-SEM-03). */
#include <filesystem>
#include <regex>
#include <string>

#include "TestRahmen.hpp"
#include "deutsch/treiber/Treiber.hpp"
#include "deutsch/treiber/Version.hpp"

TEST(Version, FormMajorMinorBugfix) {
    const std::string v(deutsch::treiber::version());
    PRUEFE(std::regex_match(v, std::regex("(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)")));
}

TEST(Version, BleibtGleich) { PRUEFE(deutsch::treiber::version() == deutsch::treiber::version()); }

TEST(Tabellenordner, EnthaeltBeideTabellen) {
    const std::filesystem::path ordner = deutsch::treiber::findeTabellenordner();
    PRUEFE(std::filesystem::is_directory(ordner));
    PRUEFE(std::filesystem::is_regular_file(ordner / "Mastertabelle_Ganzzahl.txt"));
    PRUEFE(std::filesystem::is_regular_file(ordner / "Mastertabelle_Gleitkommazahl.txt"));
}

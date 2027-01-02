/**
 * @file ParameternamenTest.cpp
 * @brief Tests der automatischen Parameternamen (REQ-SYN-07).
 */
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <vector>

#include "Parameternamen.hpp"
#include "TestRahmen.hpp"

using deutsch::semantik::automatischerName;
using deutsch::semantik::istGesperrterName;

/** @brief Liefert die Anfangsbuchstaben in der dokumentierten Reihenfolge. @return A bis Z, Ä, Ö, Ü, ẞ. */
static std::vector<std::string> grosse() {
    std::vector<std::string> liste;
    for (char z = 'A'; z <= 'Z'; ++z) liste.emplace_back(1, z);
    for (const char* z : {"Ä", "Ö", "Ü", "ẞ"}) liste.emplace_back(z);
    return liste;
}

/** @brief Liefert die Folgebuchstaben in der dokumentierten Reihenfolge. @return a bis z, ä, ö, ü, ß. */
static std::vector<std::string> kleine() {
    std::vector<std::string> liste;
    for (char z = 'a'; z <= 'z'; ++z) liste.emplace_back(1, z);
    for (const char* z : {"ä", "ö", "ü", "ß"}) liste.emplace_back(z);
    return liste;
}

/** @brief Erzeugt die Folge ohne übersprungene Namen. @param laenge Größte Namenslänge in Buchstaben. @return Alle Namen bis zu dieser Länge. */
static std::vector<std::string> rohfolge(int laenge) {
    std::vector<std::string> alle;
    std::vector<std::string> stufe = grosse();
    for (int l = 1; l <= laenge; ++l) {
        alle.insert(alle.end(), stufe.begin(), stufe.end());
        std::vector<std::string> naechste;
        for (const std::string& anfang : stufe)
            for (const std::string& z : kleine()) naechste.push_back(anfang + z);
        stufe = naechste;
    }
    return alle;
}

/** @brief Sucht den Platz eines Namens in der Rohfolge. @param folge Rohfolge. @param name Name. @return Platz oder folge.size(), wenn er fehlt. */
static std::size_t platz(const std::vector<std::string>& folge, const std::string& name) {
    for (std::size_t i = 0; i < folge.size(); ++i)
        if (folge[i] == name) return i;
    return folge.size();
}

/** @brief Liest Blacklist.txt aus dem Projektordner. @return Alle nicht leeren Zeilen. */
static std::vector<std::string> blacklist() {
    const auto wurzel = std::filesystem::absolute(__FILE__).parent_path().parent_path().parent_path().parent_path();
    std::ifstream ein(wurzel / "Blacklist.txt");
    std::vector<std::string> zeilen;
    for (std::string zeile; std::getline(ein, zeile);)
        if (!zeile.empty()) zeilen.push_back(zeile);
    return zeilen;
}

TEST(GesperrterName, AlleNamenDerBlacklist) {
    const auto namen = blacklist();
    VERLANGE(!namen.empty());
    for (const std::string& name : namen)
        if (!istGesperrterName(name)) deutsch::test::fehlschlag(__FILE__, __LINE__, "nicht gesperrt: " + name);
}

TEST(GesperrterName, OhneBeachtungDerSchreibung) {
    for (const char* name : {"Ss", "SS", "ss", "sS", "KKK", "kgb", "HAKENKREUZ"}) PRUEFE(istGesperrterName(name));
}

TEST(GesperrterName, UmlauteOhneBeachtungDerSchreibung) {
    for (const char* name : {"Unterdrückung", "UNTERDRÜCKUNG", "unterdrückung", "GÖRING", "göring", "RÖHM",
                             "ACHSENMÄCHTE", "achsenmächte"})
        PRUEFE(istGesperrterName(name));
}

TEST(GesperrterName, ErlaubteNamen) {
    for (const char* name : {"", "A", "Anna", "Flurina", "Ä", "ẞ", "Aa"}) PRUEFE(!istGesperrterName(name));
}

TEST(GesperrterName, NurGanzeNamen) {
    PRUEFE(!istGesperrterName("Hakenkreu"));
    PRUEFE(!istGesperrterName("Hakenkreuzz"));
    PRUEFE(!istGesperrterName("Unterdruckung"));
}

TEST(AutomatischerName, EinBuchstabe) {
    const auto namen = grosse();
    PRUEFE_GLEICH(30, namen.size());
    for (std::size_t i = 0; i < namen.size(); ++i) PRUEFE_GLEICH(namen[i], automatischerName(i));
}

TEST(AutomatischerName, ZweiBuchstabenBeginnen) {
    PRUEFE_GLEICH(std::string("ẞ"), automatischerName(29));
    PRUEFE_GLEICH(std::string("Aa"), automatischerName(30));
    PRUEFE_GLEICH(std::string("Ab"), automatischerName(31));
}

TEST(AutomatischerName, FolgeUeberspringtGesperrteNamen) {
    const auto roh = rohfolge(3);
    std::set<std::string> vergeben;
    std::size_t letzter = 0;
    for (std::size_t i = 0; i < 2000; ++i) {
        const std::string name = automatischerName(i);
        const std::size_t stelle = platz(roh, name);
        VERLANGE(stelle < roh.size());
        PRUEFE(i == 0 || stelle > letzter);
        PRUEFE(!istGesperrterName(name));
        letzter = stelle;
        vergeben.insert(name);
    }
    for (const char* name : {"Ss", "Sa", "Ns", "Cp", "Kz", "Hj", "Is"}) PRUEFE(!vergeben.contains(name));
    // In REQ-SYN-07 ausdrücklich genannte verbotene Namen.
    for (const char* name : {"Er", "Es", "Im", "Am"}) PRUEFE(!vergeben.contains(name));
    // In REQ-SYN-07 ausdrücklich genannte Namen der Folge.
    for (const char* name : {"Aa", "Ab", "Az", "Aä", "Aö", "Aü", "Aß", "Ba", "Bb", "Aaa", "Aab", "Aaz", "Aaä", "Aaö",
                             "Aaü", "Aaß", "Aba"})
        if (!vergeben.contains(name)) deutsch::test::fehlschlag(__FILE__, __LINE__, std::string("fehlt: ") + name);
}

/** @brief Sucht die Nummer eines Namens durch Halbieren; die Folge ist nach der Rohfolge geordnet. @param roh Rohfolge. @param name Gesuchter Name. @return Kleinste Nummer, deren Name in der Rohfolge nicht vor dem gesuchten steht. */
static std::size_t nummerVon(const std::vector<std::string>& roh, const std::string& name) {
    const std::size_t ziel = platz(roh, name);
    std::size_t unten = 0;
    std::size_t oben = ziel;
    while (unten < oben) {
        const std::size_t mitte = unten + (oben - unten) / 2;
        const std::string aktuell = automatischerName(mitte);
        if (platz(roh, aktuell) < ziel) unten = mitte + 1;
        else oben = mitte;
    }
    return unten;
}

TEST(AutomatischerName, UebergangZuDreiUndVierBuchstaben) {
    const auto roh = rohfolge(3);
    const std::size_t drei = nummerVon(roh, "Aaa");
    PRUEFE_GLEICH(std::string("Aaa"), automatischerName(drei));
    PRUEFE_GLEICH(std::string("ẞß"), automatischerName(drei - 1));
    const std::size_t ende = nummerVon(roh, "ẞßß");
    PRUEFE_GLEICH(std::string("ẞßß"), automatischerName(ende));
    PRUEFE_GLEICH(std::string("Aaaa"), automatischerName(ende + 1));
}

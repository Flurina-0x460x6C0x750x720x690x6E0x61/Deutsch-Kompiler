/**
 * @file TestHauptprogramm.cpp
 * @brief Gemeinsame Hauptfunktion aller Unit-Tests.
 */
#include <exception>
#include <iostream>
#include <utility>
#include <vector>

#include "TestRahmen.hpp"

namespace deutsch::test {
namespace {

/** @brief Liefert die Liste aller Testfälle. @return Liste; unabhängig von der Initialisierungsreihenfolge gültig. */
std::vector<std::pair<std::string, std::function<void()>>>& faelle() {
    static std::vector<std::pair<std::string, std::function<void()>>> liste;
    return liste;
}

int fehlschlaegeImFall = 0;

} // namespace

/** @brief Meldet einen Testfall an. @param name Name des Falls. @param funktion Testfunktion. @return Immer true. */
bool registriere(std::string name, std::function<void()> funktion) {
    faelle().emplace_back(std::move(name), std::move(funktion));
    return true;
}

/** @brief Vermerkt einen Fehlschlag im laufenden Fall und gibt ihn aus. @param datei Quelldatei. @param zeile Zeile. @param text Beschreibung. */
void fehlschlag(const char* datei, int zeile, const std::string& text) {
    ++fehlschlaegeImFall;
    std::cout << "    " << datei << ":" << zeile << ": " << text << "\n";
}

} // namespace deutsch::test

/**
 * @brief Führt die Testfälle aus.
 * @param argc Anzahl der Argumente.
 * @param argv Optional: Namenspräfix der auszuführenden Fälle.
 * @return 0 ohne Fehlschläge, sonst 1.
 */
int main(int argc, char** argv) {
    using namespace deutsch::test;
    const std::string praefix = argc > 1 ? argv[1] : "";
    int bestanden = 0;
    int fehlgeschlagen = 0;
    for (const auto& [name, funktion] : faelle()) {
        if (!name.starts_with(praefix)) {
            continue;
        }
        fehlschlaegeImFall = 0;
        try {
            funktion();
        } catch (const Abbruch&) {
        } catch (const std::exception& e) {
            fehlschlag(name.c_str(), 0, std::string("Ausnahme: ") + e.what());
        }
        if (fehlschlaegeImFall == 0) {
            ++bestanden;
        } else {
            ++fehlgeschlagen;
            std::cout << "FEHLGESCHLAGEN: " << name << std::endl;
        }
    }
    std::cout << bestanden << " bestanden, " << fehlgeschlagen << " fehlgeschlagen" << std::endl;
    return fehlgeschlagen == 0 ? 0 : 1;
}

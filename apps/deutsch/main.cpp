/**
 * @file main.cpp
 * @brief Einstiegspunkt des Kommandozeilenprogramms `deutsch`.
 */
#include <iostream>
#include <string>
#include <vector>

#include "deutsch/treiber/Treiber.hpp"

/**
 * @brief Startet den Kompiler.
 * @param argc Anzahl der Argumente einschließlich des Programmnamens.
 * @param argv Argumente.
 * @return Exit-Code nach NFR-04.
 */
int main(int argc, char** argv) {
    std::vector<std::string> argumente;
    for (int i = 1; i < argc; ++i) {
        argumente.emplace_back(argv[i]);
    }
    return deutsch::treiber::fuehreAus(argumente, std::cout, std::cerr, deutsch::treiber::findeTabellenordner());
}

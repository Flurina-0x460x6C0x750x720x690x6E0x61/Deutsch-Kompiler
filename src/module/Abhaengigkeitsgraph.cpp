/**
 * @file Abhaengigkeitsgraph.cpp
 * @brief Reihenfolge der Dateien nach ihren Einbindungen (REQ-FILE-03, REQ-MOD-10).
 */
#include "deutsch/module/Abhaengigkeitsgraph.hpp"

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <utility>

namespace deutsch::module {
namespace {

constexpr std::size_t KEINE = std::numeric_limits<std::size_t>::max();

/**
 * @brief Ordnet jeden Knoten seinem Zyklus zu (Verfahren von Tarjan, ohne Rekursion).
 * @param kanten Kanten wie bei sortiereTopologisch.
 * @return Je Knoten die Nummer seiner Gruppe; Knoten ohne Zyklus bilden eine eigene Gruppe. Nummern beginnen bei 0 und sind lückenlos.
 */
std::vector<std::size_t> findeGruppen(const std::vector<std::vector<std::size_t>>& kanten) {
    const std::size_t n = kanten.size();
    std::vector<std::size_t> gruppe(n, KEINE);
    std::vector<std::size_t> nummer(n, KEINE);
    std::vector<std::size_t> tiefste(n, 0);
    std::vector<std::size_t> offen;
    std::vector<std::pair<std::size_t, std::size_t>> weg; // Knoten und nächste zu prüfende Kante
    std::size_t naechsteNummer = 0;
    std::size_t naechsteGruppe = 0;

    for (std::size_t start = 0; start < n; ++start) {
        if (nummer[start] != KEINE) {
            continue;
        }
        weg.emplace_back(start, 0);
        while (!weg.empty()) {
            const std::size_t knoten = weg.back().first;
            if (weg.back().second == 0) {
                nummer[knoten] = tiefste[knoten] = naechsteNummer++;
                offen.push_back(knoten);
            }
            bool abgestiegen = false;
            while (weg.back().second < kanten[knoten].size()) {
                const std::size_t ziel = kanten[knoten][weg.back().second++];
                if (nummer[ziel] == KEINE) {
                    weg.emplace_back(ziel, 0);
                    abgestiegen = true;
                    break;
                }
                if (gruppe[ziel] == KEINE) {
                    tiefste[knoten] = std::min(tiefste[knoten], nummer[ziel]);
                }
            }
            if (abgestiegen) {
                continue;
            }
            if (tiefste[knoten] == nummer[knoten]) {
                while (gruppe[knoten] == KEINE) {
                    gruppe[offen.back()] = naechsteGruppe;
                    offen.pop_back();
                }
                ++naechsteGruppe;
            }
            weg.pop_back();
            if (!weg.empty()) {
                const std::size_t eltern = weg.back().first;
                tiefste[eltern] = std::min(tiefste[eltern], tiefste[knoten]);
            }
        }
    }
    return gruppe;
}

} // namespace

/** @brief Sortiert Knoten so, dass Abhängigkeiten zuerst kommen. @param kanten Abhängigkeiten je Knoten; Zyklen und Selbstkanten sind erlaubt. @return Alle Knoten genau einmal. */
std::vector<std::size_t> sortiereTopologisch(const std::vector<std::vector<std::size_t>>& kanten) {
    const std::vector<std::size_t> gruppe = findeGruppen(kanten);
    std::size_t anzahl = 0;
    for (const std::size_t g : gruppe) {
        anzahl = std::max(anzahl, g + 1);
    }

    std::vector<std::vector<std::size_t>> mitglieder(anzahl); // je Gruppe aufsteigend
    std::vector<std::vector<std::size_t>> abhaengige(anzahl);
    std::vector<std::size_t> fehlende(anzahl, 0);
    for (std::size_t knoten = 0; knoten < kanten.size(); ++knoten) {
        mitglieder[gruppe[knoten]].push_back(knoten);
        for (const std::size_t ziel : kanten[knoten]) {
            if (gruppe[ziel] != gruppe[knoten]) {
                abhaengige[gruppe[ziel]].push_back(gruppe[knoten]);
                ++fehlende[gruppe[knoten]];
            }
        }
    }

    // Von den bereiten Gruppen kommt immer die mit der kleinsten Knotennummer zuerst.
    using Eintrag = std::pair<std::size_t, std::size_t>;
    std::priority_queue<Eintrag, std::vector<Eintrag>, std::greater<>> bereit;
    for (std::size_t g = 0; g < anzahl; ++g) {
        if (fehlende[g] == 0) {
            bereit.emplace(mitglieder[g].front(), g);
        }
    }
    std::vector<std::size_t> reihenfolge;
    reihenfolge.reserve(kanten.size());
    while (!bereit.empty()) {
        const std::size_t g = bereit.top().second;
        bereit.pop();
        reihenfolge.insert(reihenfolge.end(), mitglieder[g].begin(), mitglieder[g].end());
        for (const std::size_t naechste : abhaengige[g]) {
            if (--fehlende[naechste] == 0) {
                bereit.emplace(mitglieder[naechste].front(), naechste);
            }
        }
    }
    return reihenfolge;
}

} // namespace deutsch::module

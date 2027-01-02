/**
 * @file AbhaengigkeitsgraphTest.cpp
 * @brief Tests der topologischen Sortierung (REQ-FILE-03, REQ-MOD-10).
 */
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "TestRahmen.hpp"
#include "deutsch/module/Abhaengigkeitsgraph.hpp"

using Kanten = std::vector<std::vector<std::size_t>>;
using Folge = std::vector<std::size_t>;

/** @brief Stellt eine Reihenfolge als Text dar. @param folge Knoten. @return Nummern, durch Leerzeichen getrennt. */
static std::string alsText(const Folge& folge) {
    std::string text;
    for (std::size_t knoten : folge) text += (text.empty() ? "" : " ") + std::to_string(knoten);
    return text;
}

/** @brief Sortiert und liefert das Ergebnis als Text. @param kanten Abhängigkeiten je Knoten. @return Reihenfolge als Text. */
static std::string sortiert(const Kanten& kanten) { return alsText(deutsch::module::sortiereTopologisch(kanten)); }

/** @brief Bestimmt, welche Knoten von welchen aus erreichbar sind. @param kanten Abhängigkeiten. @return Matrix; [i][j] ist true, wenn i direkt oder indirekt von j abhängt oder i gleich j ist. */
static std::vector<std::vector<bool>> erreichbarkeit(const Kanten& kanten) {
    const std::size_t n = kanten.size();
    std::vector<std::vector<bool>> weg(n, std::vector<bool>(n, false));
    for (std::size_t i = 0; i < n; ++i) {
        weg[i][i] = true;
        for (std::size_t j : kanten[i]) weg[i][j] = true;
    }
    for (std::size_t k = 0; k < n; ++k)
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t j = 0; j < n; ++j)
                if (weg[i][k] && weg[k][j]) weg[i][j] = true;
    return weg;
}

/** @brief Prüft alle eindeutig dokumentierten Eigenschaften einer Sortierung. @param kanten Abhängigkeiten. @return true, wenn jeder Knoten genau einmal vorkommt, Abhängigkeiten vorher stehen und Zyklen zusammenhängend und aufsteigend sind. */
static bool eigenschaftenErfuellt(const Kanten& kanten) {
    const Folge folge = deutsch::module::sortiereTopologisch(kanten);
    const std::size_t n = kanten.size();
    Folge geordnet = folge;
    std::sort(geordnet.begin(), geordnet.end());
    if (geordnet.size() != n) return false;
    for (std::size_t i = 0; i < n; ++i)
        if (geordnet[i] != i) return false;
    const auto weg = erreichbarkeit(kanten);
    for (std::size_t p = 0; p < n; ++p) {
        for (std::size_t q = p + 1; q < n; ++q) {
            const std::size_t a = folge[p];
            const std::size_t b = folge[q];
            if (weg[a][b] && !weg[b][a]) return false;   // a hängt von b ab, steht aber davor.
            if (weg[a][b] && weg[b][a]) {
                if (a > b) return false;
                for (std::size_t m = p + 1; m < q; ++m)
                    if (!(weg[a][folge[m]] && weg[folge[m]][a])) return false;
            }
        }
    }
    return true;
}

TEST(Graph, LeererGraph) { PRUEFE(deutsch::module::sortiereTopologisch({}).empty()); }

TEST(Graph, EinzelnerKnoten) { PRUEFE_GLEICH(std::string("0"), sortiert({{}})); }

TEST(Graph, SelbstkanteIstErlaubt) {
    PRUEFE_GLEICH(std::string("0"), sortiert({{0}}));
    PRUEFE_GLEICH(std::string("1 0"), sortiert({{0, 1}, {1}}));
}

TEST(Graph, UnabhaengigeKnotenAufsteigend) { PRUEFE_GLEICH(std::string("0 1 2 3"), sortiert({{}, {}, {}, {}})); }

TEST(Graph, KetteAbhaengigkeitenZuerst) {
    PRUEFE_GLEICH(std::string("2 1 0"), sortiert({{1}, {2}, {}}));
    PRUEFE_GLEICH(std::string("0 1 2"), sortiert({{}, {0}, {1}}));
}

TEST(Graph, GemeinsameAbhaengigkeit) {
    // 0 braucht 1 und 2, beide brauchen 3; 1 und 2 sind unabhängig.
    PRUEFE_GLEICH(std::string("3 1 2 0"), sortiert({{1, 2}, {3}, {3}, {}}));
    PRUEFE_GLEICH(std::string("3 1 2 0"), sortiert({{2, 1}, {3}, {3}, {}}));
}

TEST(Graph, MehrfacheKanteZaehltEinmal) { PRUEFE_GLEICH(std::string("1 0"), sortiert({{1, 1, 1}, {}})); }

TEST(Graph, ZyklusAufsteigend) {
    PRUEFE_GLEICH(std::string("0 1"), sortiert({{1}, {0}}));
    PRUEFE_GLEICH(std::string("0 1 2"), sortiert({{2}, {0}, {1}}));
    PRUEFE_GLEICH(std::string("0 1 2"), sortiert({{1}, {2}, {0}}));
}

TEST(Graph, ZyklusMitAbhaengigkeitNachAussen) {
    // Zyklus 0-1 braucht 2.
    PRUEFE_GLEICH(std::string("2 0 1"), sortiert({{1}, {0, 2}, {}}));
}

TEST(Graph, ZyklusVorAbhaengigemKnoten) {
    // 0 braucht den Zyklus 1-2.
    PRUEFE_GLEICH(std::string("1 2 0"), sortiert({{2}, {2}, {1}}));
}

TEST(Graph, ZweiVerbundeneZyklen) {
    // Zyklus 0-2 braucht Zyklus 1-3; jeder bleibt zusammen.
    PRUEFE_GLEICH(std::string("1 3 0 2"), sortiert({{2, 1}, {3}, {0}, {1}}));
}

TEST(Graph, VerschachtelteZyklenSindEinZyklus) {
    PRUEFE_GLEICH(std::string("0 1 2"), sortiert({{1}, {0, 2}, {1}}));
}

TEST(Graph, EigenschaftenBeiVielenGraphen) {
    std::uint32_t zufall = 12345;
    for (int lauf = 0; lauf < 500; ++lauf) {
        const std::size_t n = 1 + static_cast<std::size_t>(lauf) % 9;
        Kanten kanten(n);
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = 0; j < n; ++j) {
                zufall = zufall * 1664525U + 1013904223U;
                if ((zufall >> 16) % 5 == 0) kanten[i].push_back(j);
            }
        }
        if (!eigenschaftenErfuellt(kanten)) {
            deutsch::test::fehlschlag(__FILE__, __LINE__, "Lauf " + std::to_string(lauf) + ": " + sortiert(kanten));
        }
    }
}

TEST(Graph, LangeKette) {
    const std::size_t n = 10000;
    Kanten kanten(n);
    for (std::size_t i = 0; i + 1 < n; ++i) kanten[i].push_back(i + 1);
    const Folge folge = deutsch::module::sortiereTopologisch(kanten);
    VERLANGE(folge.size() == n);
    bool richtig = true;
    for (std::size_t i = 0; i < n; ++i) richtig = richtig && folge[i] == n - 1 - i;
    PRUEFE(richtig);
}

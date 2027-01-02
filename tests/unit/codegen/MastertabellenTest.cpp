/**
 * @file MastertabellenTest.cpp
 * @brief Tests der Master-Tabellen (REQ-SEM-03).
 */
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unistd.h>
#include <vector>

#include "TestRahmen.hpp"
#include "deutsch/codegen/Mastertabellen.hpp"

using namespace deutsch;
namespace fs = std::filesystem;
using codegen::MASTERTABELLE_EINTRAEGE;
using codegen::WerteArrays;
using Vorlagen = std::vector<std::string_view>;

static constexpr std::size_t N = MASTERTABELLE_EINTRAEGE;
static const std::string GANZ = "Mastertabelle_Ganzzahl.txt";
static const std::string GLEIT = "Mastertabelle_Gleitkommazahl.txt";

/** @brief Ordner mit eigenen Tabellen; wird am Ende gelöscht. */
struct TempOrdner {
    fs::path pfad;   ///< Pfad.
    /** @brief Legt den Ordner an. */
    TempOrdner() {
        std::string muster = (fs::temp_directory_path() / "deutsch-tabellen-XXXXXX").string();
        if (mkdtemp(muster.data()) == nullptr) throw std::runtime_error("Temporärer Ordner nicht anlegbar");
        pfad = muster;
    }
    /** @brief Löscht den Ordner samt Inhalt. */
    ~TempOrdner() {
        std::error_code fehler;
        fs::remove_all(pfad, fehler);
    }
    TempOrdner(const TempOrdner&) = delete;
    TempOrdner& operator=(const TempOrdner&) = delete;
    /** @brief Schreibt eine Datei. @param name Dateiname. @param inhalt Inhalt. */
    void schreibe(const std::string& name, const std::string& inhalt) const {
        std::ofstream(pfad / name, std::ios::binary) << inhalt;
    }
};

/** @brief Ergebnis eines Aufrufs. */
struct Lauf {
    WerteArrays werte;                          ///< Werte-Arrays.
    std::vector<diagnose::Diagnose> meldungen;  ///< Alle Meldungen.
};

/** @brief Ruft erzeugeWerteArrays auf. @param ordner Ordner. @param startwert Startwert. @return Werte und Meldungen. */
static Lauf fuehreAus(const fs::path& ordner, std::uint64_t startwert = 0) {
    const quelle::Quellverwaltung quellen;
    diagnose::DiagnoseSammler sammler(quellen);
    Lauf lauf;
    lauf.werte = codegen::erzeugeWerteArrays(ordner.string(), startwert, sammler);
    lauf.meldungen = sammler.alle();
    return lauf;
}

/** @brief Liefert den Wert einer Zeile der eigenen Tabellen. @param gleit Gleitkomma-Tabelle. @param index Index. @return Wert als Text. */
static std::string wertText(bool gleit, std::size_t index) {
    if (!gleit) return std::to_string(index * 3);
    char puffer[32];
    std::snprintf(puffer, sizeof puffer, "0,%06zu", index + 1);
    return puffer;
}

/** @brief Erzeugt eine vollständige Tabelle mit dem Zyklus i → i + 2. @param gleit Gleitkomma-Tabelle. @param ersetzt Ersatzzeilen nach Index der Zeile ab 0. @return Zeilen ohne Umbruch. */
static std::vector<std::string> vollstaendig(bool gleit, const std::map<std::size_t, std::string>& ersetzt = {}) {
    std::vector<std::string> zeilen;
    zeilen.reserve(N);
    for (std::size_t i = 0; i < N; ++i)
        zeilen.push_back(std::to_string(i) + " " + std::to_string((i + 2) % N) + " " + wertText(gleit, i));
    for (const auto& [index, zeile] : ersetzt) zeilen.at(index) = zeile;
    return zeilen;
}

/** @brief Verbindet Zeilen. @param zeilen Zeilen. @return Text mit Umbruch nach jeder Zeile. */
static std::string verbinde(const std::vector<std::string>& zeilen) {
    std::string text;
    for (const std::string& zeile : zeilen) text += zeile + "\n";
    return text;
}

/** @brief Liefert die Vorlagen der Meldungen. @param lauf Ergebnis. @param datei Nur Meldungen, deren Text diesen Dateinamen nennt; leer = alle. @return Vorlagen in Reihenfolge. */
static Vorlagen vorlagen(const Lauf& lauf, const std::string& datei = "") {
    Vorlagen liste;
    for (const auto& meldung : lauf.meldungen)
        if (meldung.text.find(datei) != std::string::npos) liste.push_back(meldung.vorlage);
    return liste;
}

/** @brief Vergleicht Vorlagen und gibt bei einem Unterschied beide Listen aus. @param erwartet Erwartet. @param ist Erhalten. @param zeile Zeile des Aufrufs. @param zusatz Eingabe für die Ausgabe. */
static void vergleicheVorlagen(const Vorlagen& erwartet, const Vorlagen& ist, int zeile, const std::string& zusatz = "") {
    if (erwartet == ist) return;
    std::string text = zusatz + "\n erwartet:";
    for (std::string_view v : erwartet) text += "\n  " + std::string(v);
    text += "\n ist:";
    for (std::string_view v : ist) text += "\n  " + std::string(v);
    deutsch::test::fehlschlag(__FILE__, zeile, text);
}

/** @brief Prüft, dass beide Arrays leer sind. @param lauf Ergebnis. @return true, wenn beide leer sind. */
static bool beideLeer(const Lauf& lauf) { return lauf.werte.ganzzahlen.empty() && lauf.werte.brueche.empty(); }

/**
 * @brief Prüft kurze Tabellen; wegen der Anzahl steht immer zuerst FALSCHE_ANZAHL_EINTRAEGE.
 * @param gleit Geprüfte Tabelle; die andere enthält eine fehlerfreie Zeile.
 * @param zeilen Zeilen der geprüften Tabelle.
 * @param erwartet Erwartete Meldungen zu den Zeilen.
 * @param zeile Zeile des Aufrufs.
 * @return Ergebnis für weitere Prüfungen; enthält nur Meldungen zu Zeilen der geprüften Tabelle.
 */
static Lauf pruefeZeilen(bool gleit, const std::vector<std::string>& zeilen, const Vorlagen& erwartet, int zeile) {
    const TempOrdner ordner;
    ordner.schreibe(gleit ? GLEIT : GANZ, verbinde(zeilen));
    ordner.schreibe(gleit ? GANZ : GLEIT, gleit ? "0 1 7\n" : "0 1 0,5\n");
    Lauf lauf = fuehreAus(ordner.pfad);
    Vorlagen alle{FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_EINTRAEGE};
    alle.insert(alle.end(), erwartet.begin(), erwartet.end());
    vergleicheVorlagen(alle, vorlagen(lauf, gleit ? GLEIT : GANZ), zeile, verbinde(zeilen));
    vergleicheVorlagen({FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_EINTRAEGE}, vorlagen(lauf, gleit ? GANZ : GLEIT), zeile,
                       "andere Tabelle");
    PRUEFE(beideLeer(lauf));
    std::erase_if(lauf.meldungen, [&](const diagnose::Diagnose& d) {
        return d.vorlage == std::string_view(FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_EINTRAEGE);
    });
    return lauf;
}

/** @brief Liefert den Text der ersten Meldung. @param lauf Ergebnis. @return Text oder leer. */
static std::string ersterText(const Lauf& lauf) { return lauf.meldungen.empty() ? "" : lauf.meldungen[0].text; }

/** @brief Liest eine Ganzzahl. @param text Text. @return Zahl. */
static deu::Ganzzahl ganz(const std::string& text) {
    deu::Ganzzahl zahl{};
    PRUEFE(deu::liesGanzzahl(zahl, text.data(), text.size()) == deu::Zahlstatus::OK);
    return zahl;
}

/** @brief Liest eine Kommazahl. @param text Text mit Dezimalkomma oder -punkt. @return Zahl. */
static deu::Kommazahl komma(std::string text) {
    std::replace(text.begin(), text.end(), '.', ',');
    deu::Kommazahl zahl{};
    PRUEFE(deu::liesKommazahl(zahl, text.data(), text.size()) == deu::Zahlstatus::OK);
    return zahl;
}

/** @brief Liefert den Projektordner. @return Pfad. */
static fs::path projektordner() {
    return fs::absolute(__FILE__).parent_path().parent_path().parent_path().parent_path();
}

TEST(Tabellen, WerteInZyklusreihenfolge) {
    const TempOrdner ordner;
    ordner.schreibe(GANZ, verbinde(vollstaendig(false)));
    ordner.schreibe(GLEIT, verbinde(vollstaendig(true)));
    for (const std::uint64_t start : {std::uint64_t{250000}, std::uint64_t{250001}}) {
        const Lauf lauf = fuehreAus(ordner.pfad, start);
        PRUEFE(lauf.meldungen.empty());
        VERLANGE(lauf.werte.ganzzahlen.size() == N);
        VERLANGE(lauf.werte.brueche.size() == N);
        bool richtig = true;
        for (std::size_t k = 0; k < N; ++k) {
            const std::size_t index = (static_cast<std::size_t>(start % N) + 2 * k) % N;
            richtig = richtig &&
                      deu::vergleiche(lauf.werte.ganzzahlen[k], deu::ganzzahlAus(static_cast<std::int64_t>(index * 3))) == 0;
            if (k % 97 == 0 || k + 1 == N)
                richtig = richtig && deu::vergleiche(lauf.werte.brueche[k], komma(wertText(true, index))) == 0;
        }
        PRUEFE(richtig);
    }
}

TEST(Tabellen, EchteTabellen) {
    const fs::path ordner = projektordner();
    const std::uint64_t start = std::numeric_limits<std::uint64_t>::max();
    const Lauf lauf = fuehreAus(ordner, start);
    PRUEFE(lauf.meldungen.empty());
    VERLANGE(lauf.werte.ganzzahlen.size() == N);
    VERLANGE(lauf.werte.brueche.size() == N);
    for (const bool gleit : {false, true}) {
        std::vector<std::size_t> sprung(N);
        std::vector<std::string> wert(N);
        std::ifstream ein(ordner / (gleit ? GLEIT : GANZ));
        std::size_t index = 0;
        std::size_t ziel = 0;
        std::size_t zeilen = 0;
        for (std::string text; ein >> index >> ziel >> text; ++zeilen) {
            sprung.at(index) = ziel;
            wert.at(index) = text;
        }
        VERLANGE(zeilen == N);
        bool richtig = true;
        index = static_cast<std::size_t>(start % N);
        for (std::size_t k = 0; k < N; ++k) {
            if (k < 2000 || k + 1 == N)
                richtig = richtig && (gleit ? deu::vergleiche(lauf.werte.brueche[k], komma(wert[index])) == 0
                                            : deu::vergleiche(lauf.werte.ganzzahlen[k], ganz(wert[index])) == 0);
            index = sprung[index];
        }
        PRUEFE(richtig);
        PRUEFE_GLEICH(static_cast<std::size_t>(start % N), index);
    }
}

TEST(Tabellen, ErlaubteSchreibweisen) {
    const TempOrdner ordner;
    auto ganzzahlen = vollstaendig(false, {
        {0, "0\t2\t57896044618658097711785492504343953926634992332820282019728792003956564819967"},   // 2^255 - 1
        {2, "2   4 \t 0"},
        {4, "4 6 1,5e3"},
        {6, "6 8 1.5E3"},
        {8, "8 1e1 1e+3"},
        {1000, "1E3 1002 5"},
    });
    ganzzahlen.insert(ganzzahlen.begin() + 3, "");   // Leere Zeilen zählen nicht als Eintrag.
    ordner.schreibe(GANZ, verbinde(ganzzahlen));
    std::string brueche = verbinde(vollstaendig(true, {{0, "0 2 0.5"}, {2, "2 4 4.68e-06"}, {4, "4 6 4,68E-06"}, {6, "6 8 5e-1"}}));
    brueche.pop_back();   // Letzte Zeile ohne Umbruch.
    ordner.schreibe(GLEIT, brueche);
    const Lauf lauf = fuehreAus(ordner.pfad);
    vergleicheVorlagen({}, vorlagen(lauf), __LINE__);
    VERLANGE(lauf.werte.ganzzahlen.size() == N && lauf.werte.brueche.size() == N);
    const std::uint64_t voll = std::numeric_limits<std::uint64_t>::max();
    PRUEFE(lauf.werte.ganzzahlen[0].w[0] == voll && lauf.werte.ganzzahlen[0].w[1] == voll &&
           lauf.werte.ganzzahlen[0].w[2] == voll && lauf.werte.ganzzahlen[0].w[3] == voll >> 1);
    PRUEFE(deu::vergleiche(lauf.werte.ganzzahlen[1], deu::ganzzahlAus(0)) == 0);
    PRUEFE(deu::vergleiche(lauf.werte.ganzzahlen[2], deu::ganzzahlAus(1500)) == 0);
    PRUEFE(deu::vergleiche(lauf.werte.ganzzahlen[3], deu::ganzzahlAus(1500)) == 0);
    PRUEFE(deu::vergleiche(lauf.werte.ganzzahlen[4], deu::ganzzahlAus(1000)) == 0);
    PRUEFE(deu::vergleiche(lauf.werte.ganzzahlen[500], deu::ganzzahlAus(5)) == 0);
    PRUEFE(deu::vergleiche(lauf.werte.brueche[0], komma("0,5")) == 0);
    PRUEFE(deu::vergleiche(lauf.werte.brueche[1], komma("0,00000468")) == 0);
    PRUEFE(deu::vergleiche(lauf.werte.brueche[2], komma("0,00000468")) == 0);
    PRUEFE(deu::vergleiche(lauf.werte.brueche[3], komma("0,5")) == 0);
}

TEST(Tabellen, FehlendeTabellen) {
    const TempOrdner ordner;
    Lauf lauf = fuehreAus(ordner.pfad);
    vergleicheVorlagen({FEHLER_MASTERTABELLE_FEHLT, FEHLER_MASTERTABELLE_FEHLT}, vorlagen(lauf), __LINE__);
    VERLANGE(lauf.meldungen.size() == 2);
    PRUEFE_ENTHAELT(lauf.meldungen[0].text, GANZ);
    PRUEFE_ENTHAELT(lauf.meldungen[1].text, GLEIT);
    PRUEFE(!lauf.meldungen[0].stelle.has_value());
    PRUEFE_GLEICH(FEHLERCODE_ALLGEMEINER_KOMPILIERFEHLER, lauf.meldungen[0].fehlercode);
    PRUEFE(beideLeer(lauf));
    vergleicheVorlagen({FEHLER_MASTERTABELLE_FEHLT, FEHLER_MASTERTABELLE_FEHLT},
                       vorlagen(fuehreAus(ordner.pfad / "gibt-es-nicht")), __LINE__);
}

TEST(Tabellen, EineTabelleFehlt) {
    const TempOrdner ordner;
    ordner.schreibe(GANZ, verbinde(vollstaendig(false)));
    const Lauf lauf = fuehreAus(ordner.pfad);
    vergleicheVorlagen({FEHLER_MASTERTABELLE_FEHLT}, vorlagen(lauf), __LINE__);
    PRUEFE_ENTHAELT(ersterText(lauf), GLEIT);
    PRUEFE(beideLeer(lauf));
}

TEST(Tabellen, VerzeichnisGiltAlsFehlend) {
    const TempOrdner ordner;
    fs::create_directory(ordner.pfad / GANZ);
    fs::create_directory(ordner.pfad / GLEIT);
    vergleicheVorlagen({FEHLER_MASTERTABELLE_FEHLT, FEHLER_MASTERTABELLE_FEHLT}, vorlagen(fuehreAus(ordner.pfad)), __LINE__);
}

TEST(Tabellen, KeineLeserechte) {
    if (geteuid() == 0) return;   // root darf jede Datei lesen.
    const TempOrdner ordner;
    ordner.schreibe(GANZ, "abc\n");
    fs::permissions(ordner.pfad / GANZ, fs::perms::none);
    const Lauf lauf = fuehreAus(ordner.pfad);
    vergleicheVorlagen({FEHLER_MASTERTABELLE_KEINE_LESERECHTE, FEHLER_MASTERTABELLE_FEHLT}, vorlagen(lauf), __LINE__);
    PRUEFE(beideLeer(lauf));
}

TEST(Tabellen, LeereTabellen) {
    const TempOrdner ordner;
    ordner.schreibe(GANZ, "");
    ordner.schreibe(GLEIT, "");
    const Lauf beide = fuehreAus(ordner.pfad);
    vergleicheVorlagen({FEHLER_MASTERTABELLEN_BEIDE_LEER}, vorlagen(beide), __LINE__);
    PRUEFE(beideLeer(beide));
    ordner.schreibe(GLEIT, "0 1 0,5\n");
    vergleicheVorlagen({FEHLER_MASTERTABELLE_LEER, FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_EINTRAEGE},
                       vorlagen(fuehreAus(ordner.pfad)), __LINE__);
    fs::remove(ordner.pfad / GLEIT);
    vergleicheVorlagen({FEHLER_MASTERTABELLE_LEER, FEHLER_MASTERTABELLE_FEHLT}, vorlagen(fuehreAus(ordner.pfad)), __LINE__);
}

TEST(Tabellen, EinEintragZuWenig) {
    const TempOrdner ordner;
    auto zeilen = vollstaendig(false);
    zeilen.pop_back();
    zeilen.emplace_back("");   // Leere Zeile zählt nicht.
    ordner.schreibe(GANZ, verbinde(zeilen));
    const Lauf lauf = fuehreAus(ordner.pfad);   // Die Gleitkomma-Tabelle fehlt; das spart Laufzeit.
    vergleicheVorlagen({FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_EINTRAEGE}, vorlagen(lauf, GANZ), __LINE__);
    PRUEFE_ENTHAELT(ersterText(lauf), GANZ);
    PRUEFE_ENTHAELT(ersterText(lauf), "enthält 250000 Einträge");
    PRUEFE(beideLeer(lauf));
}

TEST(Tabellen, EinEintragZuViel) {
    const TempOrdner ordner;
    auto zeilen = vollstaendig(false);
    zeilen.emplace_back("7 9 5");
    ordner.schreibe(GANZ, verbinde(zeilen));
    const Lauf lauf = fuehreAus(ordner.pfad);   // Die Gleitkomma-Tabelle fehlt; das spart Laufzeit.
    vergleicheVorlagen({FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_EINTRAEGE, FEHLER_MASTERTABELLE_DOPPELTER_INDEX},
                       vorlagen(lauf, GANZ), __LINE__);
    VERLANGE(lauf.meldungen.size() >= 2);
    PRUEFE_ENTHAELT(lauf.meldungen[0].text, "enthält 250002 Einträge");
    PRUEFE_ENTHAELT(lauf.meldungen[1].text, "Zeile '250002'");
    PRUEFE_ENTHAELT(lauf.meldungen[1].text, "Index '7'");
    PRUEFE_ENTHAELT(lauf.meldungen[1].text, "Zeile '8'");
}

TEST(Tabellen, EineFehlerhafteZeileOhneWeitereMeldung) {
    // Anzahl stimmt: kein Fehler zur Anzahl; der Zyklus wird bei fehlerhaften Zeilen nicht geprüft.
    const TempOrdner ordner;
    ordner.schreibe(GANZ, verbinde(vollstaendig(false, {{9, "9 11 x"}, {20, "20 20 60"}})));
    const Lauf lauf = fuehreAus(ordner.pfad);   // Die Gleitkomma-Tabelle fehlt; das spart Laufzeit.
    vergleicheVorlagen({FEHLER_MASTERTABELLE_BUCHSTABE}, vorlagen(lauf, GANZ), __LINE__);
    PRUEFE_ENTHAELT(ersterText(lauf), "Zeile '10'");
    PRUEFE(beideLeer(lauf));
}

TEST(Tabellen, MehrereZyklen) {
    // Vertauschte Sprung-Indizes zweier Zeilen teilen den einen Zyklus in zwei.
    const TempOrdner ordner;
    ordner.schreibe(GANZ, verbinde(vollstaendig(false, {{0, "0 102 0"}, {100, "100 2 300"}})));
    ordner.schreibe(GLEIT, verbinde(vollstaendig(true, {{0, "0 0 0,5"}, {N - 2, std::to_string(N - 2) + " 2 0,5"}})));
    const Lauf lauf = fuehreAus(ordner.pfad);
    vergleicheVorlagen({FEHLER_MASTERTABELLE_MEHRERE_ZYKLEN, FEHLER_MASTERTABELLE_MEHRERE_ZYKLEN}, vorlagen(lauf), __LINE__);
    VERLANGE(lauf.meldungen.size() == 2);
    PRUEFE_ENTHAELT(lauf.meldungen[0].text, GANZ);
    PRUEFE_ENTHAELT(lauf.meldungen[1].text, GLEIT);
    PRUEFE(beideLeer(lauf));
}

TEST(Tabellen, NichtAlleIndizesErreicht) {
    // Zwei Zeilen springen zum selben Index: ein Index wird nie besucht, das muss als Fehler erkannt werden.
    const TempOrdner ordner;
    ordner.schreibe(GANZ, verbinde(vollstaendig(false, {{0, "0 102 0"}})));
    for (const std::uint64_t start : {std::uint64_t{2}, std::uint64_t{102}}) {
        const Lauf lauf = fuehreAus(ordner.pfad, start);
        PRUEFE(!vorlagen(lauf, GANZ).empty());   // Die Gleitkomma-Tabelle fehlt; das spart Laufzeit.
        PRUEFE(beideLeer(lauf));
    }
}

TEST(Zeilen, FehlerfreieKurzeTabelle) {
    for (const bool gleit : {false, true}) {
        const Lauf lauf = pruefeZeilen(gleit, {"0 1 " + wertText(gleit, 0), "250000 0 " + wertText(gleit, 1)}, {}, __LINE__);
        PRUEFE(lauf.meldungen.empty());
    }
}

TEST(Zeilen, AnzahlDerSpalten) {
    for (const bool gleit : {false, true}) {
        Lauf lauf = pruefeZeilen(gleit, {"0 1"}, {FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_SPALTEN}, __LINE__);
        PRUEFE_ENTHAELT(ersterText(lauf), "zu wenige Spalten");
        PRUEFE_ENTHAELT(ersterText(lauf), "vorhanden sind 2");
        lauf = pruefeZeilen(gleit, {"0 1 " + wertText(gleit, 1) + " 4"}, {FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_SPALTEN}, __LINE__);
        PRUEFE_ENTHAELT(ersterText(lauf), "zu viele Spalten");
        PRUEFE_ENTHAELT(ersterText(lauf), "vorhanden sind 4");
        pruefeZeilen(gleit, {"7"}, {FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_SPALTEN}, __LINE__);
    }
}

TEST(Zeilen, Buchstabe) {
    for (const bool gleit : {false, true}) {
        for (const char* spalte : {"x", "5a", "0x5", "a#", "1e", "e5", "ä"}) {
            const std::string s = spalte;
            pruefeZeilen(gleit, {s + " 1 " + wertText(gleit, 1)}, {FEHLER_MASTERTABELLE_BUCHSTABE}, __LINE__);
            pruefeZeilen(gleit, {"0 " + s + " " + wertText(gleit, 1)}, {FEHLER_MASTERTABELLE_BUCHSTABE}, __LINE__);
            pruefeZeilen(gleit, {"0 1 " + s}, {FEHLER_MASTERTABELLE_BUCHSTABE}, __LINE__);
        }
    }
}

TEST(Zeilen, Sonderzeichen) {
    for (const bool gleit : {false, true}) {
        for (const char* spalte : {"5#", "#", "+5", "--5", "-", "0,5,5", "0.5.5", "5,", ",5"}) {
            const std::string s = spalte;
            pruefeZeilen(gleit, {s + " 1 " + wertText(gleit, 1)}, {FEHLER_MASTERTABELLE_SONDERZEICHEN}, __LINE__);
            pruefeZeilen(gleit, {"0 1 " + s}, {FEHLER_MASTERTABELLE_SONDERZEICHEN}, __LINE__);
        }
    }
}

TEST(Zeilen, KommazahlAlsIndex) {
    for (const bool gleit : {false, true}) {
        for (const char* spalte : {"0,5", "0.5", "1,0", "1e-5", "1,55e1", "1.0e0"}) {
            const std::string s = spalte;
            Lauf lauf = pruefeZeilen(gleit, {s + " 1 " + wertText(gleit, 1)}, {FEHLER_MASTERTABELLE_KOMMAZAHL}, __LINE__);
            PRUEFE_ENTHAELT(ersterText(lauf), "als Index,");
            lauf = pruefeZeilen(gleit, {"0 " + s + " " + wertText(gleit, 1)}, {FEHLER_MASTERTABELLE_KOMMAZAHL}, __LINE__);
            PRUEFE_ENTHAELT(ersterText(lauf), "als Sprung-Index,");
        }
    }
}

TEST(Zeilen, KommazahlAlsWert) {
    for (const char* wert : {"0,5", "0.5", "1,0", "1e-5", "1,55e1"}) {
        const Lauf lauf = pruefeZeilen(false, {std::string("0 1 ") + wert}, {FEHLER_MASTERTABELLE_KOMMAZAHL}, __LINE__);
        PRUEFE_ENTHAELT(ersterText(lauf), "als Wert,");
    }
    const Lauf lauf = pruefeZeilen(false, {"0,5 0,5 0,5"}, {FEHLER_MASTERTABELLE_KOMMAZAHL}, __LINE__);
    PRUEFE_ENTHAELT(ersterText(lauf), "als Index,");   // Die erste betroffene Spalte.
}

TEST(Zeilen, IndexAusserhalb) {
    for (const bool gleit : {false, true}) {
        for (const char* spalte : {"250001", "-1", "1e6", "99999999999999999999999999", "1e999999999"}) {
            const std::string s = spalte;
            pruefeZeilen(gleit, {s + " 1 " + wertText(gleit, 1)}, {FEHLER_MASTERTABELLE_INDEX_AUSSERHALB}, __LINE__);
            pruefeZeilen(gleit, {"0 " + s + " " + wertText(gleit, 1)}, {FEHLER_MASTERTABELLE_INDEX_AUSSERHALB}, __LINE__);
        }
    }
}

TEST(Zeilen, GanzzahlWertbereich) {
    for (const char* wert : {"0", "1", "57896044618658097711785492504343953926634992332820282019728792003956564819967"})
        pruefeZeilen(false, {std::string("0 1 ") + wert}, {}, __LINE__);
    for (const char* wert : {"-1", "57896044618658097711785492504343953926634992332820282019728792003956564819968",
                             "115792089237316195423570985008687907853269984665640564039457584007913129639936", "1e100",
                             "1e999999999"})
        pruefeZeilen(false, {std::string("0 1 ") + wert}, {FEHLER_MASTERTABELLE_GANZZAHL_WERT_AUSSERHALB}, __LINE__);
}

TEST(Zeilen, GleitkommaWertbereich) {
    for (const char* wert : {"0,5", "0.5", "1e-5", "1e-70", "0,999999", "0.000001"})
        pruefeZeilen(true, {std::string("0 1 ") + wert}, {}, __LINE__);
    for (const char* wert : {"0", "0,0", "1", "1,0", "1.5", "-0,5", "1e3", "-1"})
        pruefeZeilen(true, {std::string("0 1 ") + wert}, {FEHLER_MASTERTABELLE_GLEITKOMMA_WERT_AUSSERHALB}, __LINE__);
}

TEST(Zeilen, DoppelterIndex) {
    for (const bool gleit : {false, true}) {
        const std::string w = " 1 " + wertText(gleit, 1);
        const Lauf lauf = pruefeZeilen(gleit, {"10" + w, "", "1e1" + w, "10" + w},
                                       {FEHLER_MASTERTABELLE_DOPPELTER_INDEX, FEHLER_MASTERTABELLE_DOPPELTER_INDEX}, __LINE__);
        VERLANGE(lauf.meldungen.size() == 2);
        PRUEFE_ENTHAELT(lauf.meldungen[0].text, "in der Zeile '3' den Index '1e1'");
        PRUEFE_ENTHAELT(lauf.meldungen[0].text, "schon in der Zeile '1'");
        PRUEFE_ENTHAELT(lauf.meldungen[1].text, "in der Zeile '4' den Index '10'");
        PRUEFE_ENTHAELT(lauf.meldungen[1].text, "schon in der Zeile '1'");
    }
}

TEST(Zeilen, ErstesVorkommenMitAnderemFehler) {
    const Lauf lauf = pruefeZeilen(false, {"3 x 1", "3 1 1"},
                                   {FEHLER_MASTERTABELLE_BUCHSTABE, FEHLER_MASTERTABELLE_DOPPELTER_INDEX}, __LINE__);
    VERLANGE(lauf.meldungen.size() == 2);
    PRUEFE_ENTHAELT(lauf.meldungen[1].text, "schon in der Zeile '1'");
    // Eine Zeile ohne drei Spalten zählt nicht als erstes Vorkommen.
    pruefeZeilen(false, {"3 1", "3 1 1"}, {FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_SPALTEN}, __LINE__);
}

TEST(Zeilen, NurDerErsteFehlerJeZeile) {
    pruefeZeilen(false, {"abc 5#"}, {FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_SPALTEN}, __LINE__);
    pruefeZeilen(false, {"5# abc 1"}, {FEHLER_MASTERTABELLE_BUCHSTABE}, __LINE__);
    pruefeZeilen(false, {"0,5 5# 1"}, {FEHLER_MASTERTABELLE_SONDERZEICHEN}, __LINE__);
    pruefeZeilen(false, {"999999 0,5 1"}, {FEHLER_MASTERTABELLE_KOMMAZAHL}, __LINE__);
    pruefeZeilen(false, {"0 999999 -1"}, {FEHLER_MASTERTABELLE_INDEX_AUSSERHALB}, __LINE__);
    pruefeZeilen(false, {"0 1 1", "0 1 -1"}, {FEHLER_MASTERTABELLE_GANZZAHL_WERT_AUSSERHALB}, __LINE__);
    pruefeZeilen(true, {"0 1 0,5", "0 1 2"}, {FEHLER_MASTERTABELLE_GLEITKOMMA_WERT_AUSSERHALB}, __LINE__);
}

TEST(Zeilen, MeldungenInZeilenreihenfolge) {
    const Lauf lauf = pruefeZeilen(false, {"0 999999 1", "", "x 1 1", "1 2", "2 3 -1"},
                                   {FEHLER_MASTERTABELLE_INDEX_AUSSERHALB, FEHLER_MASTERTABELLE_BUCHSTABE,
                                    FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_SPALTEN, FEHLER_MASTERTABELLE_GANZZAHL_WERT_AUSSERHALB},
                                   __LINE__);
    VERLANGE(lauf.meldungen.size() == 4);
    PRUEFE_ENTHAELT(lauf.meldungen[1].text, "Zeile '3'");
    PRUEFE_ENTHAELT(lauf.meldungen[3].text, "Zeile '5'");
}

TEST(Zeilen, ZuerstGanzzahlDannGleitkomma) {
    const TempOrdner ordner;
    ordner.schreibe(GANZ, "0 1 x\n");
    ordner.schreibe(GLEIT, "0 1 5#\n");
    const Lauf lauf = fuehreAus(ordner.pfad);
    vergleicheVorlagen({FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_EINTRAEGE, FEHLER_MASTERTABELLE_BUCHSTABE,
                        FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_EINTRAEGE, FEHLER_MASTERTABELLE_SONDERZEICHEN},
                       vorlagen(lauf), __LINE__);
    VERLANGE(lauf.meldungen.size() == 4);
    PRUEFE_ENTHAELT(lauf.meldungen[1].text, GANZ);
    PRUEFE_ENTHAELT(lauf.meldungen[2].text, GLEIT);
}

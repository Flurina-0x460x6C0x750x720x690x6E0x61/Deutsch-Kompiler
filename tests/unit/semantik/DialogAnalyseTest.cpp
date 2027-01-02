/**
 * @file DialogAnalyseTest.cpp
 * @brief Tests der erfragten Rechenoperation (REQ-SEM-01, Synonyme.md Abschnitt 9).
 */
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "DialogAnalyse.hpp"
#include "TestRahmen.hpp"

using namespace deutsch;
using ast::Rechenart;

/** @brief Baustein einer Frage. */
struct Baustein {
    std::string text;                   ///< Fester Text oder Variablenname.
    bool istName = false;               ///< text ist ein Platzhalter mit Variablenname.
    std::optional<Rechenart> rechnung;  ///< Platzhalter mit einer Rechnung.
};

/** @brief Erzeugt einen Namensknoten. @param name Variablenname. @return Knoten. */
static ast::AusdruckPtr nameKnoten(const std::string& name) {
    auto knoten = std::make_unique<ast::NameAusdruck>(quelle::Quellposition{});
    knoten->name.text = name;
    return knoten;
}

/** @brief Baut eine Frage und bestimmt die Operation. @param bausteine Teile der Frage. @return Erkannte Operation. */
static std::optional<Rechenart> erkenne(const std::vector<Baustein>& bausteine) {
    ast::TextAusdruck frage{quelle::Quellposition{}};
    for (const Baustein& baustein : bausteine) {
        ast::Textteil teil;
        if (baustein.rechnung) {
            auto rechnung = std::make_unique<ast::RechnungAusdruck>(quelle::Quellposition{}, *baustein.rechnung);
            rechnung->links = nameKnoten("Gelgia");
            rechnung->rechts = nameKnoten("Flurina");
            teil.ausdruck = std::move(rechnung);
        } else if (baustein.istName) {
            teil.ausdruck = nameKnoten(baustein.text);
        } else {
            teil.text = baustein.text;
        }
        frage.teile.push_back(std::move(teil));
    }
    return semantik::erfragteOperation(frage);
}

/** @brief Prüft die Operation einer Frage ohne Platzhalter. @param erwartet Erwartete Operation oder nullopt. @param frage Fragetext. */
static void pruefeFrage(std::optional<Rechenart> erwartet, const std::string& frage) {
    const auto ist = erkenne({{frage, false, std::nullopt}});
    if (ist != erwartet) {
        deutsch::test::fehlschlag(__FILE__, __LINE__,
                                  "\"" + frage + "\": erwartet " + (erwartet ? deutsch::test::zeige(*erwartet) : "keine") +
                                      ", ist " + (ist ? deutsch::test::zeige(*ist) : "keine"));
    }
}

TEST(Dialog, OhneOperation) {
    PRUEFE(!erkenne({}).has_value());
    pruefeFrage(std::nullopt, "");
    pruefeFrage(std::nullopt, "?");
    pruefeFrage(std::nullopt, "Wie alt bist du?");
}

TEST(Dialog, Summe) {
    pruefeFrage(Rechenart::SUMME, "Wie alt sind wir zusammen?");
    pruefeFrage(Rechenart::SUMME, "zusammen");
    pruefeFrage(Rechenart::SUMME, "Was ist die Summe?");
}

TEST(Dialog, Produkt) {
    pruefeFrage(Rechenart::PRODUKT, "Was ist das Produkt?");
    pruefeFrage(Rechenart::PRODUKT, "Was ist mein Alter mal deinem Alter?");
}

TEST(Dialog, Differenz) {
    for (const char* wort : {"mehr", "älter", "schwerer", "weniger", "jünger", "leichter", "größer", "kleiner", "höher",
                             "länger", "weiter", "stärker", "niedriger", "kürzer", "geringer", "schwächer"})
        pruefeFrage(Rechenart::DIFFERENZ, std::string("Wie viel ") + wort + " bin ich als du?");
    pruefeFrage(Rechenart::DIFFERENZ, "Was ist die Differenz?");
}

TEST(Dialog, Quotient) {
    pruefeFrage(Rechenart::QUOTIENT, "Was ist der Faktor?");
    pruefeFrage(Rechenart::QUOTIENT, "Was ist der Quotient?");
    pruefeFrage(Rechenart::QUOTIENT, "Was ist mein Alter geteilt durch dein Alter?");
    pruefeFrage(Rechenart::QUOTIENT, "Um wievielmal ist das so?");
}

TEST(Dialog, NurGanzeWoerterZaehlen) {
    pruefeFrage(std::nullopt, "Wo steht das Denkmal?");
    pruefeFrage(std::nullopt, "Wie heißt der Normalfall?");
}

TEST(Dialog, PunktVorStrich) {
    pruefeFrage(Rechenart::QUOTIENT, "Um welchen Faktor bin ich älter als du?");
    pruefeFrage(Rechenart::QUOTIENT, "Wie viel älter bin ich, und was ist der Faktor?");
    pruefeFrage(Rechenart::PRODUKT, "Was ist zusammen das Produkt?");
    pruefeFrage(Rechenart::PRODUKT, "Was ist mehr, das Produkt?");
    pruefeFrage(Rechenart::QUOTIENT, "Was ist zusammen der Quotient?");
}

TEST(Dialog, GleichrangigeZuerstGenannt) {
    pruefeFrage(Rechenart::SUMME, "Haben wir zusammen mehr?");
    pruefeFrage(Rechenart::DIFFERENZ, "Haben wir mehr zusammen?");
    pruefeFrage(Rechenart::PRODUKT, "Was ist das Produkt und der Quotient?");
    pruefeFrage(Rechenart::QUOTIENT, "Was ist der Quotient und das Produkt?");
}

TEST(Dialog, ReihenfolgeUeberTextteile) {
    PRUEFE(erkenne({{"Haben wir mehr als ", false, {}}, {"Paul", true, {}}, {" zusammen?", false, {}}}) ==
           Rechenart::DIFFERENZ);
    PRUEFE(erkenne({{"Bin ich älter als ", false, {}}, {"Paul", true, {}}, {", um welchen Faktor?", false, {}}}) ==
           Rechenart::QUOTIENT);
}

TEST(Dialog, RechnungImPlatzhalter) {
    for (Rechenart op : {Rechenart::SUMME, Rechenart::DIFFERENZ, Rechenart::PRODUKT, Rechenart::QUOTIENT})
        PRUEFE(erkenne({{"Wie viel ist ", false, {}}, {"", false, op}, {"?", false, {}}}) == op);
}

TEST(Dialog, RechnungGehtFragewoerternVor) {
    PRUEFE(erkenne({{"Um welchen Faktor ", false, {}}, {"", false, Rechenart::SUMME}, {"?", false, {}}}) ==
           Rechenart::SUMME);
    PRUEFE(erkenne({{"", false, Rechenart::DIFFERENZ}, {" mal das Produkt?", false, {}}}) == Rechenart::DIFFERENZ);
    PRUEFE(erkenne({{"Wie viel älter: ", false, {}}, {"", false, Rechenart::QUOTIENT}}) == Rechenart::QUOTIENT);
}

TEST(Dialog, VariablennameIstKeinFragewort) {
    PRUEFE(!erkenne({{"Kennst du ", false, {}}, {"Faktor", true, {}}, {"?", false, {}}}).has_value());
    PRUEFE(erkenne({{"Sind wir zusammen ", false, {}}, {"Produkt", true, {}}, {"?", false, {}}}) == Rechenart::SUMME);
}

/**
 * @file AstAusgabeTest.cpp
 * @brief Zugesicherte Eigenschaften von ast::alsText; das genaue Format ist nicht dokumentiert.
 */
#include <algorithm>

#include "ParserHilfen.hpp"
#include "deutsch/ast/AstAusgabe.hpp"

using namespace parsertest;

namespace {

/** @brief Parst einen Text und stellt ihn mit ast::alsText dar. @param text Programmtext. @return Textdarstellung. */
std::string ausgabe(const std::string& text) { return alsText(parse(text)->programm); }

} // namespace

TEST(AstAusgabe, LeeresProgramm) { PRUEFE_GLEICH(std::string(), alsText(Programm{})); }

TEST(AstAusgabe, EineZeileJeAnweisung) {
    const std::string text = ausgabe("Anna ist 5. Bus ist 7. Das Programm endet hier.");
    VERLANGE(!text.empty());
    PRUEFE_GLEICH('\n', text.back());
    PRUEFE_GLEICH(3, std::count(text.begin(), text.end(), '\n'));
    PRUEFE(text.find("\n ") == std::string::npos);
}

TEST(AstAusgabe, KinderEingerueckt) {
    const std::string text = ausgabe("Flurina merkt sich: 'Anna ist 5.'.");
    const auto umbruch = text.find('\n');
    VERLANGE(umbruch != std::string::npos && umbruch + 3 < text.size());
    PRUEFE(text[0] != ' ');
    PRUEFE_GLEICH(std::string("  "), text.substr(umbruch + 1, 2));
    PRUEFE(text[umbruch + 3] != ' ');
}

TEST(AstAusgabe, OhneStellen) {
    PRUEFE_GLEICH(ausgabe("Anna ist 5. Wenn Anna 5 ist, \"Bus ist 7.\"."), ausgabe("\n\nAnna ist 5.\nWenn Anna 5 ist, \"\n    Bus ist 7.\n\"."));
}

TEST(AstAusgabe, EnthaeltDaten) {
    PRUEFE(ausgabe("Anna ist 5.") != ausgabe("Anna ist 6."));
    PRUEFE(ausgabe("Anna ist 5.") != ausgabe("Bus ist 5."));
    PRUEFE(ausgabe("Anna ist 5.") != ausgabe("Anna hat den Wert 5."));
    PRUEFE(ausgabe("Anna ist 5.") != ausgabe("Anna ist 5 km."));
    PRUEFE(ausgabe("Paul sagt seinen Namen.") != ausgabe("Paul ruft seinen Namen."));
    PRUEFE(ausgabe("Anna schenkt Emma ihre Liste.") != ausgabe("Anna kopiert Emma ihre Liste."));
}

TEST(AstAusgabe, Ausdruck) {
    RechnungAusdruck rechnung({}, Rechenart::SUMME);
    auto name = std::make_unique<NameAusdruck>(Quellposition{});
    name->name.text = "Emma";
    auto zahl = std::make_unique<ZahlAusdruck>(Quellposition{});
    zahl->text = "2";
    zahl->original = "2";
    rechnung.links = std::move(name);
    rechnung.rechts = std::move(zahl);
    PRUEFE_GLEICH(std::string("(Emma + 2)"), alsText(rechnung));
}

TEST(AstAusgabe, Bedingung) {
    const auto lauf = parse("Wenn Anna größer als 5 ist, \"\".");
    VERLANGE(lauf->programm.anweisungen.size() == 1 && lauf->programm.anweisungen[0]->art == AnweisungsArt::WENN);
    const std::string text = alsText(*als<Wenn>(*lauf->programm.anweisungen[0]).zweige.at(0).bedingung);
    PRUEFE_ENTHAELT(text, "Anna");
    PRUEFE_ENTHAELT(text, "5");
    PRUEFE(text.find('\n') == std::string::npos);
}

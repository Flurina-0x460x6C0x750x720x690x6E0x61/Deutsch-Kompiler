/**
 * @file ParserZuweisungTest.cpp
 * @brief Zuweisungen, Deklarationen und Literale (EBNF assignment, type_declaration).
 */
#include "ParserHilfen.hpp"

using namespace parsertest;

TEST(Zuweisung, SynonymeIst) {
    for (const std::string v : {"ist", "lautet", "entspricht", "beträgt", "misst", "beläuft sich auf"}) {
        SATZ("Anna " + v + " 5.", "ZUWEISUNG Anna IST 5");
        SATZ("Anna " + v + " Paula.", "ZUWEISUNG Anna IST Paula");
        SATZ("Anna " + v + " \"22\".", "ZUWEISUNG Anna IST \"22\"");
    }
}

TEST(Zuweisung, SynonymeHeisst) {
    for (const std::string v : {"heißt", "ist benannt", "wird genannt", "trägt den Namen", "hat den Namen", "wird bezeichnet als",
                                "wird betitelt", "trägt die Bezeichnung", "nennt sich", "ist bezeichnet als", "hat den Text",
                                "enthält den Text", "beinhaltet den Text", "besteht aus dem Text"}) {
        SATZ("Paul " + v + " \"Paul\".", "ZUWEISUNG Paul HEISST \"Paul\"");
        SATZ("Paul " + v + " Emma.", "ZUWEISUNG Paul HEISST Emma");
    }
}

TEST(Zuweisung, SynonymeHatDenWert) {
    for (const std::string v : {"hat", "besitzt", "erhält", "bekommt", "führt"}) {
        SATZ("Anna " + v + " den Wert 55.", "ZUWEISUNG Anna WERT 55");
        SATZ("Anna " + v + " den Wert \"a\".", "ZUWEISUNG Anna WERT \"a\"");
        SATZ("Anna " + v + " den Wert von Emma.", "ZUWEISUNG Anna WERT Emma");
        SATZ("Anna " + v + " den Wert von <Emma + 2>.", "ZUWEISUNG Anna WERT (Emma + 2)");
    }
}

TEST(Zuweisung, SynonymeNeuzuweisung) {
    for (const std::string v : {"übergeben", "gegeben", "zugewiesen", "zugeteilt", "überreicht", "überlassen"}) {
        SATZ("Flurina wird nun der Wert \"Apfel\" " + v + ".", "ZUWEISUNG Flurina WERT \"Apfel\"");
        SATZ("Flurina wird nun der Wert Emma " + v + ".", "ZUWEISUNG Flurina WERT Emma");
    }
}

TEST(Zuweisung, Artikel) {
    SATZ("Das Auto ist 5.", "ZUWEISUNG Auto IST 5");
    SATZ("Der Bus heißt \"B\".", "ZUWEISUNG Bus HEISST \"B\"");
    SATZ("Die Tafel hat den Wert 5.", "ZUWEISUNG Tafel WERT 5");
}

TEST(Zuweisung, Zahlen) {
    SATZ("Anna ist -8.", "ZUWEISUNG Anna IST -8");
    SATZ("Anna ist 5,0.", "ZUWEISUNG Anna IST 5,0d");
    SATZ("Anna ist 1e5.", "ZUWEISUNG Anna IST 1e5");
    SATZ("Anna ist 1,5e3.", "ZUWEISUNG Anna IST 1,5e3");
    SATZ("Anna ist 1,0e1.", "ZUWEISUNG Anna IST 1,0e1");
    SATZ("Anna ist 1,00e1.", "ZUWEISUNG Anna IST 1,00e1d");
    SATZ("Anna ist 1,0e0.", "ZUWEISUNG Anna IST 1,0e0d");
    SATZ("Anna ist 1e-5.", "ZUWEISUNG Anna IST 1e-5d");
    SATZ("Anna ist minus 3.", "ZUWEISUNG Anna IST -3");
    SATZ("Anna ist minus -3.", "ZUWEISUNG Anna IST 3");
}

TEST(Zuweisung, Zahlwoerter) {
    int wert = 0;
    for (const std::string w : {"eins", "zwei", "drei", "vier", "fünf", "sechs", "sieben", "acht", "neun", "zehn", "elf", "zwölf"}) {
        SATZ("Anna ist " + w + ".", "ZUWEISUNG Anna IST " + std::to_string(++wert));
    }
}

TEST(Zuweisung, MehrereKommas) {
    const auto lauf = parse("Anna ist 1,2,4.");
    PRUEFE_GLEICH(std::string("ZUWEISUNG Anna IST 1,24d"), beschreibe(lauf->programm.anweisungen));
    PRUEFE_GLEICH(1, lauf->sammler.anzahl(WARNUNG_ZAHL_MIT_MEHREREN_KOMMAS));
    PRUEFE(!lauf->sammler.hatFehler());
    VERLANGE(lauf->programm.anweisungen.size() == 1 && lauf->programm.anweisungen[0]->art == AnweisungsArt::ZUWEISUNG);
    const auto& wert = als<Zuweisung>(*lauf->programm.anweisungen[0]).wert;
    VERLANGE(wert && wert->art == AusdrucksArt::ZAHL);
    PRUEFE_GLEICH(std::string("1,2,4"), als<ZahlAusdruck>(*wert).original);
}

TEST(Zuweisung, Einheiten) {
    for (const std::string e : {"km", "m", "g", "kilo", "Kilo", "Jahr", "Jahre", "€", "$", "CHF"}) {
        SATZ("Anna ist 5 " + e + ".", "ZUWEISUNG Anna IST 5 einheit=" + e);
        SATZ("Das Auto hat 100 " + e + " Reichweite.", "ZUWEISUNG Auto MENGE 100 einheit=" + e + " nomen=Reichweite");
    }
    SATZ("Anna ist 5km.", "ZUWEISUNG Anna IST 5 einheit=km");
    SATZ("Anna ist 5000€.", "ZUWEISUNG Anna IST 5000 einheit=€");
    SATZ("Anna ist 1e5m.", "ZUWEISUNG Anna IST 1e5 einheit=m");
    SATZ("Das Auto hat 100 Reichweite.", "ZUWEISUNG Auto MENGE 100 nomen=Reichweite");
}

TEST(Zuweisung, Alt) {
    SATZ("Anna ist 20 Jahre alt.", "ZUWEISUNG Anna IST 20 einheit=Jahre");
    SATZ("Anna ist 1 Jahr alt.", "ZUWEISUNG Anna IST 1 einheit=Jahr");
    SATZ("Anna ist 20 alt.", "ZUWEISUNG Anna IST 20");
}

TEST(Zuweisung, Negation) {
    SATZ("Anna ist das Negative von Paula.", "ZUWEISUNG Anna IST NEG(Paula)");
    SATZ("Anna ist das Negative von 5.", "ZUWEISUNG Anna IST NEG(5)");
    SATZ("Anna ist das Negative von Pauls Alter.", "ZUWEISUNG Anna IST NEG(GEN(Pauls,Alter))");
}

TEST(Zuweisung, Umbenennen) {
    SATZ("Paul hat sich in \"Emma\" umbenannt.", "ZUWEISUNG Paul HEISST \"Emma\"");
    SATZ("Paul hat sich in Emma umbenannt.", "ZUWEISUNG Paul HEISST Emma");
}

TEST(Zuweisung, TextAnhaengen) {
    SATZ("Paul heißt Emma + 2.", "ZUWEISUNG Paul HEISST Emma [+ 2]");
    SATZ("Paul heißt Emma plus 2.", "ZUWEISUNG Paul HEISST Emma [+ 2]");
    SATZ("Paul heißt \"a\" + \"b\" + Emma.", "ZUWEISUNG Paul HEISST \"a\" [+ \"b\"] [+ Emma]");
    SATZ("Paul heißt <Emma + 2>.", "ZUWEISUNG Paul HEISST (Emma + 2)");
    SATZ("Paul heißt \"a\" + <Emma + 2>.", "ZUWEISUNG Paul HEISST \"a\" [+ (Emma + 2)]");
}

TEST(Zuweisung, QualifizierterName) {
    SATZ("Anna ist Mathe.Paula.", "ZUWEISUNG Anna IST Mathe.Paula");
}

TEST(Zuweisung, Deklaration) {
    SATZ("Anna ist ein Text.", "DEKLARATION Anna TEXT");
    SATZ("Anna ist eine Zahl.", "DEKLARATION Anna ZAHL");
    SATZ("Anna ist eine Gleitkommazahl.", "DEKLARATION Anna GLEITKOMMAZAHL");
    SATZ("Anna und Paula sind ein Text.", "DEKLARATION Anna&Paula TEXT");
}

TEST(Zuweisung, PluralSubjekt) {
    SATZ("Anna und Paula sind 5.", "ZUWEISUNG Anna&Paula IST 5");
    SATZ("Anna und Paula sind \"5\".", "ZUWEISUNG Anna&Paula IST \"5\"");
    SATZ("Die zwei sind 5.", "ZUWEISUNG DIE_ZWEI IST 5");
    SATZ("Beide sind 5.", "ZUWEISUNG BEIDE IST 5");
    struct Fall { const char* verb; const char* gruppe; };
    for (const Fall f : {Fall{"lauten", "IST"}, {"entsprechen", "IST"}, {"betragen", "IST"}, {"messen", "IST"},
                         {"belaufen sich auf", "IST"}, {"heißen", "HEISST"}, {"sind benannt", "HEISST"}, {"werden genannt", "HEISST"},
                         {"tragen den Namen", "HEISST"}, {"haben den Namen", "HEISST"}, {"werden bezeichnet als", "HEISST"},
                         {"werden betitelt", "HEISST"}, {"tragen die Bezeichnung", "HEISST"}, {"nennen sich", "HEISST"},
                         {"sind bezeichnet als", "HEISST"}, {"haben den Text", "HEISST"}, {"enthalten den Text", "HEISST"},
                         {"beinhalten den Text", "HEISST"}, {"bestehen aus dem Text", "HEISST"}, {"haben den Wert", "WERT"},
                         {"besitzen den Wert", "WERT"}, {"erhalten den Wert", "WERT"}, {"bekommen den Wert", "WERT"},
                         {"führen den Wert", "WERT"}}) {
        SATZ("Anna und Paula " + std::string(f.verb) + " \"a\".", "ZUWEISUNG Anna&Paula " + std::string(f.gruppe) + " \"a\"");
    }
    SATZ("Anna und Paula werden nun der Wert 5 übergeben.", "ZUWEISUNG Anna&Paula WERT 5");
}

TEST(Zuweisung, MitUndVerbunden) {
    const auto lauf = parse("Anna hat den Wert 55 und Paula hat den Wert 26. Bus ist 3.");
    const auto& a = lauf->programm.anweisungen;
    PRUEFE_GLEICH(std::string("ZUWEISUNG Anna WERT 55 | ZUWEISUNG Paula WERT 26 | ZUWEISUNG Bus IST 3"), beschreibe(a) + meldungen(*lauf));
    VERLANGE(a.size() == 3);
    PRUEFE_GLEICH(a[0]->satz, a[1]->satz);
    PRUEFE(a[2]->satz != a[1]->satz);
    SATZ("Paul heißt Emma und Anna ist 2.", "ZUWEISUNG Paul HEISST Emma | ZUWEISUNG Anna IST 2");
    SATZ("Anna ist 5 und Paula und Bus sind 6.", "ZUWEISUNG Anna IST 5 | ZUWEISUNG Paula&Bus IST 6");
}

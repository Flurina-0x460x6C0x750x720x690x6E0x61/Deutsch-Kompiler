/**
 * @file LaufzeitZufallTest.cpp
 * @brief Tests für Zufallszahlen und die Zufallswahl aus Listen (REQ-SEM-03).
 *
 * Der erste Index je Werte-Array hängt von der Systemzeit ab. Die Tests füllen
 * die Arrays deshalb entweder mit einem festen Wert oder ermitteln den Index
 * zuerst und legen dann die nächsten Werte fest.
 */
#include "LaufzeitHilfen.hpp"

using namespace lz;

namespace {
constexpr int EINTRAEGE = 250001;
deu::Ganzzahl ganzzahlen[EINTRAEGE];
deu::Kommazahl brueche[EINTRAEGE];
} // namespace

/** @brief Leeres Hauptprogramm; die Laufzeit verlangt es beim Linken. */
void deu_hauptprogramm() {}
extern const DeuProgramm deu_programmbeschreibung = {nullptr, nullptr, ganzzahlen, brueche};

namespace {

/** @brief Füllt beide Werte-Arrays mit festen Werten. @param zahl Ganzzahl. @param bruch Bruchteil als Zahl-Literal. */
void fuelle(std::int64_t zahl, const std::string& bruch) {
    for (auto& g : ganzzahlen) g = deu::ganzzahlAus(zahl);
    const deu::Kommazahl b = kommazahl(bruch);
    for (auto& k : brueche) k = b;
}

/** @brief Zieht eine Ganzzahl. @param von Kleinster Wert. @param bis Größter Wert. @return Zahl als Text. */
std::string ziehe(const std::string& von, const std::string& bis) {
    const Slot a = ganzAus(von), b = ganzAus(bis);
    Slot ziel;
    deu_zufall_ganzzahl(&ziel, &a, &b);
    return zeigeWert(ziel, G);
}

/** @brief Zieht eine Kommazahl. @param unten Untergrenze. @param oben Obergrenze. @return Zahl. */
deu::Kommazahl zieheKomma(const std::string& unten, const std::string& oben) {
    const Slot a = text(unten), b = text(oben);
    deu::Kommazahl ziel{};
    deu_zufall_kommazahl(&ziel, &a, &b);
    return ziel;
}

/** @brief Ermittelt den nächsten Index des Ganzzahl-Arrays durch einmaliges Ziehen. @return Index des nächsten Werts. */
int naechsterGanzzahlIndex() {
    for (int i = 0; i < EINTRAEGE; ++i) ganzzahlen[i] = deu::ganzzahlAus(i);
    return (std::stoi(ziehe("0", "1000000")) + 1) % EINTRAEGE;
}

/** @brief Ermittelt den nächsten Index des Bruch-Arrays durch einmaliges Ziehen. @return Index des nächsten Werts. */
int naechsterBruchIndex() {
    const deu::Kommazahl teiler = kommazahl("262144");
    for (int i = 0; i < EINTRAEGE; ++i) {
        ganzzahlen[i] = deu::ganzzahlAus(0);
        deu::dividiere(brueche[i], deu::alsKommazahl(deu::ganzzahlAus(i + 1)), teiler);
    }
    deu::Kommazahl produkt{};
    deu::multipliziere(produkt, zieheKomma("0,0", "10,0"), teiler);
    deu::Ganzzahl index{};
    deu::rundeZurGeraden(index, produkt);
    std::int64_t i = 0;
    deu::alsMaschinenzahl(index, i);
    return static_cast<int>(i) % EINTRAEGE;
}

/** @brief Setzt Werte ab einem Index, mit Übergang zum Anfang. @param feld Werte-Array. @param index Erster Index. @param werte Werte. */
template <class Zahl> void setzeAb(Zahl* feld, int index, std::initializer_list<Zahl> werte) {
    for (const Zahl& w : werte) {
        feld[index] = w;
        index = (index + 1) % EINTRAEGE;
    }
}

/** @brief Meldet "richtig", wenn eine Zahl bis auf 3 * 10^-70 stimmt, sonst die Zahl. Ein Bruchteil wie 0,08 ist binär nicht exakt darstellbar; das Abschneiden unter 10^-70 kann ihn deshalb um eine Einheit verschieben. @param ist Zahl. @param erwartet Zahl-Literal. */
void meldeNahe(const deu::Kommazahl& ist, const std::string& erwartet) {
    deu::Kommazahl unterschied{};
    deu::subtrahiere(unterschied, ist, kommazahl(erwartet));
    const bool nahe = deu::vergleiche(unterschied, kommazahl("3e-70")) <= 0 && deu::vergleiche(unterschied, kommazahl("-3e-70")) >= 0;
    melde(nahe ? "richtig" : zeigeWert(alsSlot(ist), K));
}

/** @brief Hängt 10^-70 an eine Zahl mit wenigen Nachkommastellen an. @param zahl Zahl-Literal mit Komma. @return Zahl-Literal. */
std::string plusEpsilon(const std::string& zahl) {
    const std::size_t stellen = zahl.size() - zahl.find(',') - 1;
    return zahl + std::string(69 - stellen, '0') + "1";
}

} // namespace

TEST(ZufallGanzzahl, Bereichsabbildung) {
    struct Fall { const char* wert; const char* von; const char* bis; const char* erwartet; };
    const Fall faelle[] = {{"0", "1", "6", "1"}, {"5", "1", "6", "6"}, {"6", "1", "6", "1"}, {"13", "1", "6", "2"},
                           {"10", "-5", "5", "5"}, {"11", "-5", "5", "-5"}, {"12345", "7", "7", "7"}, {"3", "-9", "-8", "-8"},
                           {"0", KLEINSTE, GROESSTE, KLEINSTE}, {GROESSTE, "0", GROESSTE, GROESSTE}};
    for (const Fall& f : faelle) {
        const Ergebnis e = imKind([&] {
            const Slot wert = ganzAus(f.wert);
            for (auto& g : ganzzahlen) std::memcpy(&g, &wert, sizeof g);
            melde(ziehe(f.von, f.bis));
        });
        pruefeLauf(std::string(f.wert) + " in [" + f.von + ", " + f.bis + "]", e, f.erwartet);
    }
}

TEST(ZufallGanzzahl, GroessterTabellenwert) {
    const Ergebnis e = imKind([] {
        for (auto& g : ganzzahlen) g = deu::Ganzzahl{{~0ULL, ~0ULL, ~0ULL, ~0ULL >> 1}}; // 2^255 - 1
        // 2^255 - 1 mod 10 = 7; 2^255 - 1 mod 2^129 = 2^129 - 1
        melde(ziehe("0", "9") + " " + ziehe(KLEINSTE, GROESSTE));
    });
    pruefeLauf("2^255 - 1", e, "7 " + std::string(GROESSTE));
}

TEST(ZufallGanzzahl, ZaehlerLaeuftUm) {
    const Ergebnis e = imKind([] {
        int erwartet = naechsterGanzzahlIndex();
        const Slot a = ganz(0), b = ganz(1'000'000);
        for (int i = 0; i < 2 * EINTRAEGE; ++i) {
            Slot ziel;
            deu_zufall_ganzzahl(&ziel, &a, &b);
            const Slot soll = ganz(erwartet);
            if (std::memcmp(&soll, &ziel, sizeof soll) != 0) {
                melde("Zug " + std::to_string(i) + ": " + zeigeWert(ziel, G) + " statt " + std::to_string(erwartet));
                return;
            }
            erwartet = (erwartet + 1) % EINTRAEGE;
        }
        melde("richtig");
    });
    pruefeLauf("Zähler", e, "richtig");
}

TEST(ZufallGanzzahl, StartHaengtVonDerZeitAb) {
    std::string erster;
    bool verschieden = false;
    for (int i = 0; i < 3; ++i) {
        if (i > 0) ::usleep(1'100'000);
        const std::string wert = imKind([] { melde(std::to_string(naechsterGanzzahlIndex())); }).werte;
        if (i == 0) erster = wert;
        verschieden = verschieden || wert != erster;
    }
    PRUEFE(verschieden);
}

TEST(ZufallGanzzahl, ZielGleichtGrenze) {
    const Ergebnis e = imKind([] {
        fuelle(3, "0,5");
        Slot a = ganz(10), b = ganz(20);
        deu_zufall_ganzzahl(&a, &a, &b);
        melde(zeigeWert(a, G));
        a = ganz(10);
        deu_zufall_ganzzahl(&b, &a, &b);
        melde(" " + zeigeWert(b, G));
    });
    pruefeLauf("ziel gleicht Grenze", e, "13 13");
}

TEST(ZufallKommazahl, BerechneterWert) {
    struct Fall { std::int64_t zahl; const char* bruch; const char* unten; const char* oben; std::string erwartet; };
    const Fall faelle[] = {
        {0, "0,08", "5,1", "10,1", plusEpsilon("5,108")},     // angepasst wegen der Untergrenze
        {3, "0,75", "5,1", "10,1", "8,75"},                   // unverändert
        {3, "0,01", "5,1", "10,1", "8,01"},                   // kleiner Bruchteil, aber über der Untergrenze
        {5, "0,5", "5", "10,1", plusEpsilon("10,05")},        // gemischte Grenzen, angepasst wegen der Obergrenze
        {95, "0,5", "5,0", "100,0", "5,5"},                   // ganzzahlige Obergrenze zählt nicht mit
        {94, "0,5", "5,0", "100,0", "99,5"},
        {1, "0,7", "5,5", "6,0", "5,7"},
        {7, "0,2", "5,5", "6,0", plusEpsilon("5,52")},
        {0, "0,9", "5,0", "5,2", plusEpsilon("5,09")},        // kleinste Breite
        {0, "0,1", "5,0", "5,2", "5,1"},
        {0, "0,5", "0", "1", "0,5"},
    };
    for (const Fall& f : faelle) {
        const Ergebnis e = imKind([&] {
            fuelle(f.zahl, f.bruch);
            meldeNahe(zieheKomma(f.unten, f.oben), f.erwartet);
        });
        pruefeLauf(std::string("zwischen ") + f.unten + " und " + f.oben + ", Wert " + std::to_string(f.zahl) + ", Bruchteil " + f.bruch + ", erwartet " + f.erwartet, e, "richtig");
    }
}

TEST(ZufallKommazahl, NeueGanzzahl) {
    const Ergebnis e = imKind([] {
        const int index = naechsterGanzzahlIndex();
        fuelle(3, "0,75");
        setzeAb(ganzzahlen, index, {deu::ganzzahlAus(5), deu::ganzzahlAus(0)}); // 10, dann 5
        meldeNahe(zieheKomma("5,8", "10,2"), plusEpsilon("5,8875"));
    });
    pruefeLauf("zwischen 5,8 und 10,2", e, "richtig");
}

TEST(ZufallKommazahl, NeuerBruchteil) {
    const Ergebnis e = imKind([] {
        const int bruch = naechsterBruchIndex();
        fuelle(0, "0,3");
        // Der Zähler der Ganzzahlen steht nach dem Ermitteln des Bruch-Index fest, aber unbekannt; 1 ergibt immer 6.
        for (auto& g : ganzzahlen) g = deu::ganzzahlAus(1);
        setzeAb(brueche, bruch, {kommazahl("0,5"), kommazahl("0,04")});
        meldeNahe(zieheKomma("5,9", "6,1"), "6,04");
    });
    pruefeLauf("zwischen 5,9 und 6,1", e, "richtig");
}

TEST(ZufallKommazahl, BleibtInDenGrenzen) {
    const Ergebnis e = imKind([] {
        std::uint64_t z = 88172645463325252ULL;
        const deu::Kommazahl teiler = kommazahl("18446744073709551616");
        for (int i = 0; i < EINTRAEGE; ++i) {
            z ^= z << 13; z ^= z >> 7; z ^= z << 17;
            ganzzahlen[i] = deu::ganzzahlAus(static_cast<std::int64_t>(z >> 1));
            deu::dividiere(brueche[i], deu::alsKommazahl(deu::Ganzzahl{{z | 1, 0, 0, 0}}), teiler);
        }
        const std::pair<const char*, const char*> bereiche[] = {{"5,1", "10,1"}, {"5,9", "6,1"}, {"5,0", "5,2"}, {"0", "1"}, {"5,8", "10,2"}, {"0,85", "1,05"}, {"-1,5", "1,5"}, {"-5,7", "-5,2"}, {"-10,1", "-5,1"}, {"-0,1", "0,1"}, {"1000000,5", "1000000,7"}};
        for (const auto& [unten, oben] : bereiche)
            for (int i = 0; i < 2'000; ++i) {
                const deu::Kommazahl wert = zieheKomma(unten, oben);
                if (deu::vergleiche(wert, kommazahl(unten)) < 0 || deu::vergleiche(wert, kommazahl(oben)) > 0) {
                    melde(std::string("zwischen ") + unten + " und " + oben + ": " + zeigeWert(alsSlot(wert), K) + "; ");
                    break;
                }
            }
        melde("fertig");
    }, {.hoechstens = 200});
    pruefeLauf("Grenzen", e, "fertig");
}

TEST(ListeWaehle, WertModuloLaenge) {
    const Ergebnis e = imKind([] {
        Slot l, ziel;
        fuelleListe(l, T, {text("a"), text("b"), text("c")});
        for (const int wert : {0, 1, 2, 3, 250}) {
            fuelle(wert, "0,5");
            deu_liste_waehle(&ziel, &l);
            melde(inhalt(ziel));
        }
        melde(" " + listentext(l));
        fuelleListe(l, G, {ganz(42)});
        deu_liste_waehle(&l, &l);
        melde(" " + zeigeWert(l, G));
    });
    pruefeLauf("wähle", e, "abcab a, b und c 42");
}

TEST(ListeWaehle, TeiltDenZaehlerMitGanzzahlen) {
    const Ergebnis e = imKind([] {
        const int index = naechsterGanzzahlIndex();
        fuelle(0, "0,5");
        setzeAb(ganzzahlen, index, {deu::ganzzahlAus(1), deu::ganzzahlAus(4), deu::ganzzahlAus(2)});
        Slot l, ziel;
        fuelleListe(l, G, {ganz(10), ganz(20), ganz(30)});
        deu_liste_waehle(&ziel, &l);
        melde(zeigeWert(ziel, G) + " " + ziehe("0", "9"));
        deu_liste_waehle(&ziel, &l);
        melde(" " + zeigeWert(ziel, G));
    });
    pruefeLauf("gemeinsamer Zähler", e, "20 4 30");
}

TEST(ListeWaehle, LeereListe) {
    const Ergebnis e = imKind([] {
        Slot l, ziel;
        deu_liste_neu(&l, G);
        deu_liste_waehle(&ziel, &l);
        melde("gewählt");
    });
    pruefeFehler("leere Liste", e, EXITCODE_LAUFZEITFEHLER, LAUFZEITFEHLER_LEERE_LISTE_WERT_AUSWAEHLEN);
}

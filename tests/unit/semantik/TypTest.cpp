/**
 * @file TypTest.cpp
 * @brief Tests der Typen (REQ-SYN-01).
 */
#include <string>

#include "TestRahmen.hpp"
#include "deutsch/semantik/Typ.hpp"

using namespace deutsch::semantik;

/** @brief Erzeugt einen Typ ohne weitere Angaben. @param art Art. @return Typ. */
static Typ nurArt(TypArt art) {
    Typ typ;
    typ.art = art;
    return typ;
}

/** @brief Erzeugt einen Arraytyp. @param element Elementart. @param zeilen Zeilen. @param felder Felder. @return Typ. */
static Typ arrayVon(Wertart element, std::int64_t zeilen, std::int64_t felder) {
    Typ typ = nurArt(TypArt::ARRAY);
    typ.element = element;
    typ.zeilen = zeilen;
    typ.felder = felder;
    return typ;
}

/** @brief Erzeugt den Typ einer Strukturvariable. @param struktur Strukturtyp. @return Typ. */
static Typ strukturVon(const Strukturtyp& struktur) {
    Typ typ = nurArt(TypArt::STRUKTUR);
    typ.struktur = &struktur;
    return typ;
}

TEST(Typ, Standardwerte) {
    const Typ typ;
    PRUEFE(typ.art == TypArt::UNBEKANNT);
    PRUEFE_GLEICH(0, typ.zeilen);
    PRUEFE_GLEICH(0, typ.felder);
    PRUEFE(typ.struktur == nullptr);
}

TEST(Typ, Einzelwert) {
    for (Wertart art : {Wertart::GANZZAHL, Wertart::KOMMAZAHL, Wertart::TEXT}) {
        const Typ typ = einzelwert(art);
        PRUEFE(typ.art == TypArt::EINZELWERT);
        PRUEFE(typ.element == art);
        PRUEFE(typ.struktur == nullptr);
    }
}

TEST(Typ, ListeVon) {
    for (Wertart art : {Wertart::GANZZAHL, Wertart::KOMMAZAHL, Wertart::TEXT}) {
        const Typ typ = listeVon(art);
        PRUEFE(typ.art == TypArt::LISTE);
        PRUEFE(typ.element == art);
    }
}

TEST(Typ, Vergleich) {
    PRUEFE(einzelwert(Wertart::GANZZAHL) == einzelwert(Wertart::GANZZAHL));
    PRUEFE(!(einzelwert(Wertart::GANZZAHL) == einzelwert(Wertart::KOMMAZAHL)));
    PRUEFE(!(einzelwert(Wertart::GANZZAHL) == listeVon(Wertart::GANZZAHL)));
    PRUEFE(arrayVon(Wertart::TEXT, 3, 3) == arrayVon(Wertart::TEXT, 3, 3));
    PRUEFE(!(arrayVon(Wertart::TEXT, 3, 3) == arrayVon(Wertart::TEXT, 2, 3)));
    PRUEFE(!(arrayVon(Wertart::TEXT, 3, 3) == arrayVon(Wertart::TEXT, 3, 2)));
    const Strukturtyp person{"Person", 0, {}};
    const Strukturtyp auto_{"Auto", 0, {}};
    PRUEFE(strukturVon(person) == strukturVon(person));
    PRUEFE(!(strukturVon(person) == strukturVon(auto_)));
}

TEST(Typ, IstZahl) {
    PRUEFE(istZahl(einzelwert(Wertart::GANZZAHL)));
    PRUEFE(istZahl(einzelwert(Wertart::KOMMAZAHL)));
    PRUEFE(!istZahl(einzelwert(Wertart::TEXT)));
}

TEST(Typ, IstText) {
    PRUEFE(istText(einzelwert(Wertart::TEXT)));
    PRUEFE(!istText(einzelwert(Wertart::GANZZAHL)));
    PRUEFE(!istText(einzelwert(Wertart::KOMMAZAHL)));
}

TEST(Typ, AndereArtenSindWederZahlNochText) {
    const Strukturtyp person{"Person", 0, {{"Alter", Wertart::GANZZAHL}}};
    for (Wertart art : {Wertart::GANZZAHL, Wertart::KOMMAZAHL, Wertart::TEXT}) {
        PRUEFE(!istZahl(listeVon(art)));
        PRUEFE(!istText(listeVon(art)));
        PRUEFE(!istZahl(arrayVon(art, 0, 3)));
        PRUEFE(!istText(arrayVon(art, 0, 3)));
    }
    PRUEFE(!istZahl(strukturVon(person)));
    PRUEFE(!istText(strukturVon(person)));
    for (TypArt art : {TypArt::WAHRHEIT, TypArt::KEIN, TypArt::UNBEKANNT, TypArt::FEHLER}) {
        PRUEFE(!istZahl(nurArt(art)));
        PRUEFE(!istText(nurArt(art)));
    }
}

TEST(Typ, TypnameEinzelwerte) {
    PRUEFE_GLEICH(std::string("int"), typname(einzelwert(Wertart::GANZZAHL)));
    PRUEFE_GLEICH(std::string("double"), typname(einzelwert(Wertart::KOMMAZAHL)));
    PRUEFE_GLEICH(std::string("str"), typname(einzelwert(Wertart::TEXT)));
}

TEST(Typ, TypnameListen) {
    PRUEFE_GLEICH(std::string("list<int>"), typname(listeVon(Wertart::GANZZAHL)));
    PRUEFE_GLEICH(std::string("list<double>"), typname(listeVon(Wertart::KOMMAZAHL)));
    PRUEFE_GLEICH(std::string("list<str>"), typname(listeVon(Wertart::TEXT)));
}

TEST(Typ, TypnameUebrige) {
    PRUEFE_GLEICH(std::string("array"), typname(arrayVon(Wertart::GANZZAHL, 0, 1)));
    PRUEFE_GLEICH(std::string("array"), typname(arrayVon(Wertart::TEXT, 3, 3)));
    const Strukturtyp gebaeude{"Gebäude", 0, {}};
    PRUEFE_GLEICH(std::string("Gebäude"), typname(strukturVon(gebaeude)));
    PRUEFE_GLEICH(std::string("void"), typname(nurArt(TypArt::KEIN)));
}

TEST(Typ, GemeinsameArt) {
    const Wertart g = Wertart::GANZZAHL;
    const Wertart k = Wertart::KOMMAZAHL;
    const Wertart t = Wertart::TEXT;
    PRUEFE_GLEICH(g, gemeinsameArt(g, g));
    PRUEFE_GLEICH(k, gemeinsameArt(k, k));
    PRUEFE_GLEICH(t, gemeinsameArt(t, t));
    PRUEFE_GLEICH(k, gemeinsameArt(g, k));
    PRUEFE_GLEICH(k, gemeinsameArt(k, g));
    PRUEFE_GLEICH(t, gemeinsameArt(g, t));
    PRUEFE_GLEICH(t, gemeinsameArt(t, g));
    PRUEFE_GLEICH(t, gemeinsameArt(k, t));
    PRUEFE_GLEICH(t, gemeinsameArt(t, k));
}

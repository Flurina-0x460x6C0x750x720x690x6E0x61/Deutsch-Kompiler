/**
 * @file LaufzeitListeTest.cpp
 * @brief Tests für Listen außer der Zufallswahl (REQ-SYN-03, REQ-SYN-13).
 */
#include "LaufzeitHilfen.hpp"

using namespace lz;

/** @brief Leeres Hauptprogramm; die Laufzeit verlangt es beim Linken. */
void deu_hauptprogramm() {}
extern const DeuProgramm deu_programmbeschreibung = {nullptr, nullptr, nullptr, nullptr};

namespace {

/** @brief Baut die Meldung zum Listenindex. @param index Index. @param laenge Länge der Liste. @return Meldung. */
std::string indexMeldung(const std::string& index, const std::string& laenge) {
    return setzeEin(LAUFZEITFEHLER_LISTENINDEX_AUSSERHALB, {{"<Index>", index}, {"<Länge der Liste>", laenge}});
}

/** @brief Prüft eine Listenfunktion mit ungültigen Positionen bei leerer und gefüllter Liste. @param funktion Aufruf mit Liste und Position. @param zeile Zeile des Aufrufs. */
void pruefeGrenzen(const std::function<void(Slot&, const Slot&)>& funktion, int zeile = __builtin_LINE()) {
    for (const std::string index : {"0", "4", "-1", "18446744073709551617", KLEINSTE, GROESSTE}) {
        const Slot position = ganzAus(index);
        const Ergebnis e = imKind([&] {
            Slot liste;
            fuelleListe(liste, G, {ganz(1), ganz(2), ganz(3)});
            funktion(liste, position);
            melde("kein Fehler");
        });
        pruefeFehler("Position " + index, e, EXITCODE_LAUFZEITFEHLER, indexMeldung(index, "3"), zeile, __FILE__);
    }
    const Ergebnis e = imKind([&] {
        Slot liste;
        const Slot eins = ganz(1);
        deu_liste_neu(&liste, G);
        funktion(liste, eins);
        melde("kein Fehler");
    });
    pruefeFehler("Position 1, leere Liste", e, EXITCODE_LAUFZEITFEHLER, indexMeldung("1", "0"), zeile, __FILE__);
}

} // namespace

TEST(Liste, AlsText) {
    const Ergebnis e = imKind([] {
        Slot l;
        fuelleListe(l, G, {});
        melde("[" + listentext(l) + "]");
        fuelleListe(l, G, {ganz(1)});
        melde("[" + listentext(l) + "]");
        fuelleListe(l, G, {ganz(1), ganz(-2)});
        melde("[" + listentext(l) + "]");
        fuelleListe(l, G, {ganz(1), ganz(2), ganz(3)});
        melde("[" + listentext(l) + "]");
        fuelleListe(l, K, {komma("1,25"), komma("5"), komma("0")});
        melde("[" + listentext(l) + "]");
        fuelleListe(l, T, {text("Anna"), text("Jörg"), text("Eva"), text("Max")});
        melde("[" + listentext(l) + "]");
        deu_liste_als_text(&l, &l);
        melde("[" + inhalt(l) + "]");
    });
    pruefeLauf("als Text", e, "[][1][1 und -2][1, 2 und 3][1,25, 5,0 und 0,0][Anna, Jörg, Eva und Max][Anna, Jörg, Eva und Max]");
}

TEST(Liste, LaengeAnhaengenLeeren) {
    const Ergebnis e = imKind([] {
        Slot l;
        deu_liste_neu(&l, G);
        melde(std::to_string(deu_liste_laenge(&l)));
        for (int i = 1; i <= 10'000; ++i) {
            const Slot s = ganz(i);
            deu_liste_anhaengen(&l, &s);
        }
        melde(" " + std::to_string(deu_liste_laenge(&l)));
        bool richtig = true;
        for (int i = 1; i <= 10'000; ++i) {
            Slot wert;
            const Slot position = ganz(i);
            deu_liste_lies(&wert, &l, &position);
            richtig = richtig && zeigeWert(wert, G) == std::to_string(i);
        }
        melde(richtig ? " richtig" : " falsch");
        deu_liste_leeren(&l);
        melde(" " + std::to_string(deu_liste_laenge(&l)) + "[" + listentext(l) + "]");
        deu_liste_leeren(&l);
        const Slot s = ganz(7);
        deu_liste_anhaengen(&l, &s);
        melde(" " + listentext(l));
    });
    pruefeLauf("anhängen und leeren", e, "0 10000 richtig 0[] 7");
}

TEST(Liste, Lies) {
    const Ergebnis e = imKind([] {
        Slot l, ziel;
        fuelleListe(l, T, {text("a"), text(""), text("ö")});
        for (int i = 1; i <= 3; ++i) {
            Slot position = ganz(i);
            deu_liste_lies(&ziel, &l, &position);
            deu_liste_lies(&position, &l, &position);
            melde("[" + inhalt(ziel) + inhalt(position) + "]");
        }
        melde(listentext(l));
        const Slot eins = ganz(1);
        deu_liste_lies(&l, &l, &eins);
        melde(" " + inhalt(l));
    });
    pruefeLauf("lies", e, "[aa][][öö]a,  und ö a");
}

TEST(Liste, LiesAusserhalb) {
    pruefeGrenzen([](Slot& l, const Slot& p) { Slot ziel; deu_liste_lies(&ziel, &l, &p); });
}

TEST(Liste, Setze) {
    const Ergebnis e = imKind([] {
        Slot l;
        fuelleListe(l, G, {ganz(1), ganz(2), ganz(3)});
        const Slot eins = ganz(1), drei = ganz(3), neu = ganz(9);
        deu_liste_setze(&l, &drei, &neu);
        melde(listentext(l));
        deu_liste_setze(&l, &eins, &eins);
        deu_liste_setze(&l, &eins, &drei);
        melde("|" + listentext(l) + "|" + std::to_string(deu_liste_laenge(&l)));
    });
    pruefeLauf("setze", e, "1, 2 und 9|3, 2 und 9|3");
}

TEST(Liste, SetzeAusserhalb) {
    pruefeGrenzen([](Slot& l, const Slot& p) { const Slot wert = ganz(5); deu_liste_setze(&l, &p, &wert); });
}

TEST(Liste, Suche) {
    const Ergebnis e = imKind([] {
        Slot l, ziel;
        fuelleListe(l, G, {ganz(1), ganz(55), ganz(55)});
        Slot wert = ganz(55);
        const Slot anzeige = text("x");
        deu_liste_suche(&ziel, &l, &wert, &anzeige);
        deu_liste_suche(&wert, &l, &wert, &anzeige);
        melde(zeigeWert(ziel, G) + " " + zeigeWert(wert, G) + " " + listentext(l));
        fuelleListe(l, K, {komma("1,5"), komma("0,0")});
        wert = komma("0,0");
        deu_liste_suche(&ziel, &l, &wert, &anzeige);
        melde(" " + zeigeWert(ziel, K));
        fuelleListe(l, T, {text(" 22 "), text("+22"), text(""), text("22")});
        wert = text("22");
        deu_liste_suche(&ziel, &l, &wert, &anzeige);
        melde(" [" + inhalt(ziel) + "]");
        wert = text("");
        deu_liste_suche(&ziel, &l, &wert, &anzeige);
        melde(" [" + inhalt(ziel) + "]");
    });
    pruefeLauf("suche", e, "55 55 1, 55 und 55 0,0 [22] []");
}

TEST(Liste, SucheFehlenderWert) {
    const auto suche = [](std::int64_t art, std::initializer_list<Slot> werte, const Wert& gesucht, const std::string& anzeige) {
        const Slot anzeigeSlot = text(anzeige);
        const Ergebnis e = imKind([&] {
            Slot l, ziel;
            fuelleListe(l, art, werte);
            deu_liste_suche(&ziel, &l, &gesucht.slot, &anzeigeSlot);
            melde("gefunden");
        });
        pruefeFehler("suche " + gesucht.name, e, EXITCODE_LAUFZEITFEHLER, setzeEin(LAUFZEITFEHLER_WERT_NICHT_IN_LISTE, {{"<Wert>", anzeige}}));
    };
    suche(G, {ganz(1), ganz(2)}, g("3"), "3");
    suche(G, {}, g("3"), "3");
    suche(K, {komma("1,25")}, k("1,5"), "1,5");
    suche(T, {text(" 22 "), text("+22"), text("22,0")}, t("22"), "22");
    suche(T, {text("anna")}, t("Anna"), "Anna");
    suche(G, {ganz(1)}, g("382"), "Anna");
}

TEST(Liste, EntferneWert) {
    const Ergebnis e = imKind([] {
        Slot l;
        const Slot anzeige = text("x");
        fuelleListe(l, G, {ganz(5), ganz(1), ganz(5), ganz(2)});
        const Slot fuenf = ganz(5), zwei = ganz(2), eins = ganz(1);
        deu_liste_entferne_wert(&l, &fuenf, &anzeige);
        melde(listentext(l));
        deu_liste_entferne_wert(&l, &zwei, &anzeige);
        melde("|" + listentext(l));
        deu_liste_entferne_wert(&l, &eins, &anzeige);
        deu_liste_entferne_wert(&l, &fuenf, &anzeige);
        melde("|" + listentext(l) + "|" + std::to_string(deu_liste_laenge(&l)));
        fuelleListe(l, T, {text("a "), text("a"), text("b")});
        const Slot a = text("a");
        deu_liste_entferne_wert(&l, &a, &anzeige);
        melde("|" + listentext(l));
    });
    pruefeLauf("entferne Wert", e, "1, 5 und 2|1 und 5||0|a  und b");
}

TEST(Liste, EntferneFehlendenWert) {
    const Slot anzeige = text("55"), wert = ganz(55);
    const Ergebnis gefuellt = imKind([&] {
        Slot l;
        fuelleListe(l, G, {ganz(1)});
        deu_liste_entferne_wert(&l, &wert, &anzeige);
        melde("entfernt");
    });
    pruefeFehler("gefüllte Liste", gefuellt, EXITCODE_LAUFZEITFEHLER, setzeEin(LAUFZEITFEHLER_WERT_NICHT_IN_LISTE_HERAUSNEHMEN, {{"<Wert>", "55"}}));
    const Ergebnis leer = imKind([&] {
        Slot l;
        deu_liste_neu(&l, G);
        deu_liste_entferne_wert(&l, &wert, &anzeige);
        melde("entfernt");
    });
    pruefeFehler("leere Liste", leer, EXITCODE_LAUFZEITFEHLER, setzeEin(LAUFZEITFEHLER_LEERE_LISTE_WERT_HERAUSNEHMEN, {{"<Wert>", "55"}}));
}

TEST(Liste, EntfernePosition) {
    const Ergebnis e = imKind([] {
        Slot l;
        fuelleListe(l, G, {ganz(1), ganz(2), ganz(3), ganz(4)});
        const Slot eins = ganz(1), zwei = ganz(2), drei = ganz(3);
        deu_liste_entferne_position(&l, &zwei);
        melde(listentext(l));
        deu_liste_entferne_position(&l, &drei);
        melde("|" + listentext(l));
        deu_liste_entferne_position(&l, &eins);
        melde("|" + listentext(l));
        deu_liste_entferne_position(&l, &eins);
        melde("|" + std::to_string(deu_liste_laenge(&l)));
    });
    pruefeLauf("entferne Position", e, "1, 3 und 4|1 und 3|3|0");
}

TEST(Liste, EntfernePositionAusserhalb) {
    pruefeGrenzen([](Slot& l, const Slot& p) { deu_liste_entferne_position(&l, &p); });
}

TEST(Liste, EntferneLetztes) {
    const Ergebnis e = imKind([] {
        Slot l;
        fuelleListe(l, T, {text("a"), text("b")});
        deu_liste_entferne_letztes(&l);
        melde(listentext(l));
        deu_liste_entferne_letztes(&l);
        melde("|" + std::to_string(deu_liste_laenge(&l)));
    });
    pruefeLauf("entferne letztes", e, "a|0");
    const Ergebnis leer = imKind([] {
        Slot l;
        deu_liste_neu(&l, T);
        deu_liste_entferne_letztes(&l);
        melde("entfernt");
    });
    pruefeFehler("leere Liste", leer, EXITCODE_LAUFZEITFEHLER, LAUFZEITFEHLER_LEERE_LISTE_LETZTEN_WERT_HERAUSNEHMEN);
}

TEST(Liste, UebernimmKopiertTief) {
    const Ergebnis e = imKind([] {
        Slot a, b, leer;
        fuelleListe(a, G, {ganz(1), ganz(2)});
        fuelleListe(b, G, {ganz(7), ganz(8), ganz(9)});
        deu_liste_neu(&leer, G);
        Slot referenz = b;
        const char* vorher = objekt(b);
        deu_liste_uebernimm(&b, &a);
        melde(listentext(b) + "|" + listentext(referenz) + (objekt(b) == vorher ? "|selbes Objekt" : "|anderes Objekt"));
        const Slot eins = ganz(1), neu = ganz(5);
        deu_liste_setze(&a, &eins, &neu);
        deu_liste_anhaengen(&b, &neu);
        melde("|" + listentext(a) + "|" + listentext(b) + "|" + listentext(referenz));
        deu_liste_uebernimm(&a, &a);
        melde("|" + listentext(a));
        deu_liste_uebernimm(&a, &leer);
        melde("|" + listentext(a) + "|");
        deu_liste_uebernimm(&leer, &b);
        melde(listentext(leer));
    });
    pruefeLauf("übernimm", e, "1 und 2|1 und 2|selbes Objekt|5 und 2|1, 2 und 5|1, 2 und 5|5 und 2||1, 2 und 5");
}

TEST(Liste, ReferenzSiehtAenderungen) {
    const Ergebnis e = imKind([] {
        Slot a;
        fuelleListe(a, T, {text("x")});
        Slot referenz;
        deu_kopiere_slot(&referenz, &a);
        for (int i = 0; i < 100; ++i) {
            const Slot s = text("y");
            deu_liste_anhaengen(&a, &s);
        }
        melde(std::to_string(deu_liste_laenge(&referenz)));
        deu_liste_leeren(&referenz);
        melde(" " + std::to_string(deu_liste_laenge(&a)));
    });
    pruefeLauf("Referenz", e, "101 0");
}

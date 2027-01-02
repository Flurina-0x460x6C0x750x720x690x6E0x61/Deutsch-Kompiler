/**
 * @file LaufzeitArrayTest.cpp
 * @brief Tests für Arrays und Strukturen (REQ-SYN-11, REQ-SYN-12).
 */
#include "LaufzeitHilfen.hpp"

using namespace lz;

/** @brief Leeres Hauptprogramm; die Laufzeit verlangt es beim Linken. */
void deu_hauptprogramm() {}
extern const DeuProgramm deu_programmbeschreibung = {nullptr, nullptr, nullptr, nullptr};

namespace {

/** @brief Schreibt ein Feld. @param array Array. @param zeile Zeile, 0 bei eindimensionalen Arrays. @param feld Feld. @param wert Wert. */
void setze(Slot& array, int zeile, int feld, const Slot& wert) {
    const Slot z = ganz(zeile), f = ganz(feld);
    deu_array_setze(&array, zeile == 0 ? nullptr : &z, &f, &wert);
}

/** @brief Liest ein Feld. @param array Array. @param zeile Zeile, 0 bei eindimensionalen Arrays. @param feld Feld. @param art Elementart. @return Wert als Text. */
std::string lies(const Slot& array, int zeile, int feld, std::int64_t art) {
    const Slot z = ganz(zeile), f = ganz(feld);
    Slot ziel;
    deu_array_lies(&ziel, &array, zeile == 0 ? nullptr : &z, &f);
    return zeigeWert(ziel, art);
}

/** @brief Prüft Lesen und Schreiben außerhalb der Grenzen. @param zeilen Zeilen. @param felder Felder je Zeile. @param zeile Zeile oder "" bei eindimensionalen Arrays. @param feld Feld. @param index Erwarteter Index der Meldung. @param grenze Erwartete Grenze der Meldung. */
void pruefeGrenze(int zeilen, int felder, const std::string& zeile, const std::string& feld, const std::string& index, const std::string& grenze) {
    const Slot z = ganzAus(zeile.empty() ? "0" : zeile), f = ganzAus(feld);
    const void* zeilenzeiger = zeile.empty() ? nullptr : &z;
    const std::string meldung = setzeEin(LAUFZEITFEHLER_ARRAYINDEX_AUSSERHALB, {{"<Index>", index}, {"<Länge des Arrays>", grenze}});
    for (const bool schreiben : {false, true}) {
        const Ergebnis e = imKind([&] {
            Slot a, wert;
            deu_array_neu(&a, zeilen, felder, G);
            if (schreiben) deu_array_setze(&a, zeilenzeiger, &f, &wert);
            else deu_array_lies(&wert, &a, zeilenzeiger, &f);
            melde("kein Fehler");
        });
        pruefeFehler((schreiben ? "setze [" : "lies [") + zeile + "][" + feld + "]", e, EXITCODE_LAUFZEITFEHLER, meldung);
    }
}

} // namespace

TEST(Array, Standardwerte) {
    const Ergebnis e = imKind([] {
        Slot a;
        deu_array_neu(&a, 1, 3, G);
        melde("[" + arraytext(a) + "]");
        deu_array_neu(&a, 2, 2, K);
        melde("[" + arraytext(a) + "]" + lies(a, 2, 2, K));
        deu_array_neu(&a, 1, 2, T);
        melde("[" + arraytext(a) + "][" + lies(a, 0, 2, T) + "]");
        deu_array_neu(&a, 1, 1, G);
        melde("[" + arraytext(a) + "]");
    });
    pruefeLauf("Standardwerte", e, "[0, 0 und 0][0,0, 0,0, 0,0 und 0,0]0,0[ und ][][0]");
}

TEST(Array, Eindimensional) {
    const Ergebnis e = imKind([] {
        Slot a;
        deu_array_neu(&a, 1, 3, T);
        setze(a, 0, 1, text("ä"));
        setze(a, 0, 3, text("c"));
        melde(lies(a, 0, 1, T) + lies(a, 0, 2, T) + lies(a, 0, 3, T) + "|" + arraytext(a));
    });
    pruefeLauf("eindimensional", e, "äc|ä,  und c");
}

TEST(Array, ZweidimensionalZeileFuerZeile) {
    const Ergebnis e = imKind([] {
        Slot a;
        deu_array_neu(&a, 2, 3, G);
        for (int z = 1; z <= 2; ++z)
            for (int f = 1; f <= 3; ++f) setze(a, z, f, ganz(10 * z + f));
        melde(lies(a, 1, 3, G) + " " + lies(a, 2, 1, G) + "|" + arraytext(a));
        deu_array_als_text(&a, &a);
        melde("|" + inhalt(a));
    });
    pruefeLauf("zweidimensional", e, "13 21|11, 12, 13, 21, 22 und 23|11, 12, 13, 21, 22 und 23");
}

TEST(Array, GrossesArray) {
    const Ergebnis e = imKind([] {
        Slot a;
        deu_array_neu(&a, 200, 300, G);
        for (int z = 1; z <= 200; ++z)
            for (int f = 1; f <= 300; ++f) setze(a, z, f, ganz(1000 * z + f));
        bool richtig = true;
        for (int z = 1; z <= 200; ++z)
            for (int f = 1; f <= 300; ++f) richtig = richtig && lies(a, z, f, G) == std::to_string(1000 * z + f);
        melde(richtig ? "richtig" : "falsch");
    });
    pruefeLauf("200 * 300", e, "richtig");
}

TEST(Array, ZielGleichtOperand) {
    const Ergebnis e = imKind([] {
        Slot a;
        deu_array_neu(&a, 2, 2, G);
        setze(a, 2, 1, ganz(7));
        Slot z = ganz(2), f = ganz(1);
        deu_array_lies(&z, &a, &z, &f);
        melde(zeigeWert(z, G));
        z = ganz(2);
        deu_array_lies(&f, &a, &z, &f);
        melde(zeigeWert(f, G));
        Slot wert = ganz(7);
        const Slot anzeige = text("7");
        deu_array_suche(&wert, &a, &wert, &anzeige);
        melde(zeigeWert(wert, G));
        f = ganz(1);
        deu_array_lies(&a, &a, &z, &f);
        melde(zeigeWert(a, G));
    });
    pruefeLauf("ziel gleicht Operand", e, "7777");
}

TEST(Array, AusserhalbDerGrenzen) {
    for (const std::string index : {"0", "4", "-1", "18446744073709551617", GROESSTE}) pruefeGrenze(1, 3, "", index, index, "3");
    for (const std::string index : {"0", "4", "-2"}) pruefeGrenze(2, 3, "2", index, index, "3");
    for (const std::string index : {"0", "3", "18446744073709551617"}) pruefeGrenze(2, 3, index, "1", index, "2");
}

TEST(Array, Suche) {
    const Ergebnis e = imKind([] {
        Slot a, ziel;
        const Slot anzeige = text("x");
        deu_array_neu(&a, 2, 2, T);
        setze(a, 1, 1, text(" 55"));
        setze(a, 2, 2, text("55"));
        const Slot wert = text("55"), leer = text("");
        deu_array_suche(&ziel, &a, &wert, &anzeige);
        melde("[" + inhalt(ziel) + "]");
        deu_array_suche(&ziel, &a, &leer, &anzeige);
        melde("[" + inhalt(ziel) + "]" + arraytext(a));
        deu_array_neu(&a, 1, 2, K);
        setze(a, 0, 2, komma("1,25"));
        const Slot zahl = komma("1,25");
        deu_array_suche(&ziel, &a, &zahl, &anzeige);
        melde("[" + zeigeWert(ziel, K) + "]");
    });
    pruefeLauf("suche", e, "[55][] 55, ,  und 55[1,25]");
    const Ergebnis fehlt = imKind([] {
        Slot a, ziel;
        const Slot anzeige = text("55"), wert = ganz(55);
        deu_array_neu(&a, 2, 2, G);
        deu_array_suche(&ziel, &a, &wert, &anzeige);
        melde("gefunden");
    });
    pruefeFehler("fehlender Wert", fehlt, EXITCODE_LAUFZEITFEHLER, setzeEin(LAUFZEITFEHLER_WERT_NICHT_IM_ARRAY, {{"<Wert>", "55"}}));
}

TEST(Array, UebernimmErsetztDenInhalt) {
    const Ergebnis e = imKind([] {
        Slot a, b;
        deu_array_neu(&a, 2, 2, G);
        deu_array_neu(&b, 2, 2, G);
        const Slot referenz = b;
        setze(a, 1, 1, ganz(1));
        setze(a, 2, 2, ganz(4));
        setze(b, 1, 2, ganz(9));
        deu_array_uebernimm(&b, &a);
        setze(a, 1, 1, ganz(5));
        melde(arraytext(a) + "|" + arraytext(b) + "|" + arraytext(referenz));
        deu_array_uebernimm(&a, &a);
        melde("|" + arraytext(a));
    });
    pruefeLauf("übernimm", e, "5, 0, 0 und 4|1, 0, 0 und 4|1, 0, 0 und 4|5, 0, 0 und 4");
}

TEST(Struktur, NeuIstMitNullGefuellt) {
    for (const int felder : {1, 2, 500}) {
        const Ergebnis e = imKind([&] {
            Slot s;
            // Vorher Speicher benutzen, damit wiederverwendeter Speicher auffällt.
            for (int i = 0; i < 2'000; ++i) {
                deu_struktur_neu(&s, felder);
                std::memset(const_cast<char*>(objekt(s)), 0xFF, sizeof(Slot) * static_cast<std::size_t>(felder));
            }
            bool null = true;
            for (int i = 0; i < 2'000; ++i) {
                deu_struktur_neu(&s, felder);
                for (std::size_t b = 0; b < sizeof(Slot) * static_cast<std::size_t>(felder); ++b) null = null && objekt(s)[b] == 0;
            }
            melde(null ? "null" : "nicht null");
        });
        pruefeLauf("Struktur mit " + std::to_string(felder) + " Feldern", e, "null");
    }
}

TEST(Struktur, UebernimmKopiertAlleFelder) {
    const Ergebnis e = imKind([] {
        Slot a, b;
        deu_struktur_neu(&a, 2);
        deu_struktur_neu(&b, 2);
        const Slot referenz = b;
        const auto feld = [](const Slot& s, std::size_t i) { return const_cast<char*>(objekt(s)) + i * sizeof(Slot); };
        const auto wert = [&](const Slot& s, std::size_t i, std::int64_t art) {
            Slot w;
            std::memcpy(&w, feld(s, i), sizeof w);
            return zeigeWert(w, art);
        };
        const Slot name = text("Paul"), alter = ganz(52), neu = ganz(53);
        deu_kopiere_slot(feld(a, 0), &name);
        deu_kopiere_slot(feld(a, 1), &alter);
        deu_struktur_uebernimm(&b, &a);
        deu_kopiere_slot(feld(a, 1), &neu);
        melde(wert(b, 0, T) + wert(b, 1, G) + " " + wert(referenz, 1, G) + " " + wert(a, 1, G));
        deu_struktur_uebernimm(&a, &a);
        melde(" " + wert(a, 0, T) + wert(a, 1, G));
    });
    pruefeLauf("übernimm", e, "Paul52 52 53 Paul53");
}

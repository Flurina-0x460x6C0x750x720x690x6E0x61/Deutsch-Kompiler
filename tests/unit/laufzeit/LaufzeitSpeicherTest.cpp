/**
 * @file LaufzeitSpeicherTest.cpp
 * @brief Tests für den Garbage Collector unter Last (REQ-SYN-03).
 */
#include <sys/resource.h>

#include "LaufzeitHilfen.hpp"

using namespace lz;

namespace {
Slot globale[8];
} // namespace

/** @brief Leeres Hauptprogramm; die Laufzeit verlangt es beim Linken. */
void deu_hauptprogramm() {}
extern const DeuProgramm deu_programmbeschreibung = {globale, globale + 8, nullptr, nullptr};

namespace {

/** @brief Grenze für den zusätzlichen Arbeitsspeicher; die erzeugte Datenmenge liegt weit darüber. */
constexpr long GRENZE_KIB = 400 * 1024;

/** @brief Liefert den bisher höchsten Speicherbedarf des Prozesses. @return KiB. */
long hoechststand() {
    rusage nutzung{};
    ::getrusage(RUSAGE_SELF, &nutzung);
    return nutzung.ru_maxrss;
}

/** @brief Erzeugt einen neuen Text im Speicher der Laufzeit. @param ziel Zielslot. @param zahl Zahl, aus der der Text entsteht. */
void neuerText(Slot& ziel, std::int64_t zahl) {
    const Slot z = ganz(zahl);
    deu_wandle_um(&ziel, T, &z, G, 0);
}

/** @brief Erzeugt viele Objekte, die sofort unerreichbar werden. @param runden Anzahl der Runden. */
[[gnu::noinline]] void erzeugeMuell(int runden) {
    for (int i = 0; i < runden; ++i) {
        Slot s, l, a;
        neuerText(s, i);
        deu_text_verkette(&s, &s, &s);
        fuelleListe(l, T, {s, s, s});
        deu_array_neu(&a, 4, 8, G);
        deu_struktur_neu(&s, 5);
    }
}

/** @brief Führt einen Fall aus und prüft Ergebnis und Speicherbedarf. @param fall Beschreibung. @param funktion Liefert "richtig" oder eine Beschreibung des Fehlers. @param zeile Zeile des Aufrufs. */
void pruefeSpeicher(const std::string& fall, const std::function<std::string()>& funktion, int zeile = __builtin_LINE()) {
    const Ergebnis e = imKind([&] {
        const long vorher = hoechststand();
        const std::string ergebnis = funktion();
        const long zuwachs = hoechststand() - vorher;
        melde(ergebnis + (zuwachs < GRENZE_KIB ? "" : ", Zuwachs " + std::to_string(zuwachs / 1024) + " MiB"));
    }, {.hoechstens = 250});
    pruefeLauf(fall, e, "richtig", "", zeile, __FILE__);
}

} // namespace

TEST(Speicher, VieleKleineObjekte) {
    // etwa 2 Mio. Runden zu je mehr als 1 KiB
    pruefeSpeicher("kleine Objekte", [] { erzeugeMuell(2'000'000); return std::string("richtig"); });
}

TEST(Speicher, VieleGrosseTexte) {
    const Slot baustein = text(std::string(1'000'000, 'm'));
    pruefeSpeicher("große Texte", [&] {
        Slot s;
        for (int i = 0; i < 4'000; ++i) {
            deu_text_verkette(&s, &baustein, &baustein);
            if (inhalt(s).size() != 2'000'000) return std::string("falsche Länge");
        }
        return std::string("richtig");
    });
}

TEST(Speicher, WachsenderTextInEinerSchleife) {
    pruefeSpeicher("wachsender Text", [] {
        Slot s = text("");
        const Slot x = text("x");
        for (int i = 0; i < 60'000; ++i) deu_text_verkette(&s, &s, &x);
        return inhalt(s) == std::string(60'000, 'x') ? std::string("richtig") : std::string("falsch");
    });
}

TEST(Speicher, ListeWirdImmerWiederGefuellt) {
    pruefeSpeicher("füllen und leeren", [] {
        Slot l, kopie;
        deu_liste_neu(&l, T);
        deu_liste_neu(&kopie, T);
        for (int runde = 0; runde < 1'000; ++runde) {
            for (int i = 0; i < 2'000; ++i) {
                Slot s;
                neuerText(s, runde + i);
                deu_liste_anhaengen(&l, &s);
            }
            deu_liste_uebernimm(&kopie, &l);
            deu_liste_leeren(&l);
        }
        const Slot letzte = ganz(2'000);
        Slot s;
        deu_liste_lies(&s, &kopie, &letzte);
        return inhalt(s) == "2998" ? std::string("richtig") : inhalt(s);
    });
}

TEST(Speicher, ErreichbareTexteInEinerListeBleiben) {
    pruefeSpeicher("Liste auf dem Stapel", [] {
        Slot l;
        deu_liste_neu(&l, T);
        for (int i = 1; i <= 20'000; ++i) {
            Slot s;
            neuerText(s, i);
            deu_liste_anhaengen(&l, &s);
            if (i % 100 == 0) erzeugeMuell(200);
        }
        erzeugeMuell(200'000);
        for (int i = 1; i <= 20'000; ++i) {
            const Slot position = ganz(i);
            Slot s;
            deu_liste_lies(&s, &l, &position);
            if (inhalt(s) != std::to_string(i)) return "Element " + std::to_string(i) + ": " + inhalt(s);
        }
        return std::string("richtig");
    });
}

TEST(Speicher, GlobaleVariablenSindWurzeln) {
    pruefeSpeicher("globale Variablen", [] {
        [] [[gnu::noinline]] () {
            deu_array_neu(&globale[0], 10, 10, T);
            for (int i = 0; i < 100; ++i) {
                const Slot z = ganz(i / 10 + 1), f = ganz(i % 10 + 1);
                Slot s;
                neuerText(s, 1000 + i);
                deu_array_setze(&globale[0], &z, &f, &s);
            }
            deu_struktur_neu(&globale[7], 3);
            for (std::size_t i = 0; i < 3; ++i) neuerText(*reinterpret_cast<Slot*>(const_cast<char*>(objekt(globale[7])) + i * sizeof(Slot)), 77 + static_cast<int>(i));
            neuerText(globale[3], 123456);
        }();
        erzeugeMuell(300'000);
        for (int i = 0; i < 100; ++i) {
            const Slot z = ganz(i / 10 + 1), f = ganz(i % 10 + 1);
            Slot s;
            deu_array_lies(&s, &globale[0], &z, &f);
            if (inhalt(s) != std::to_string(1000 + i)) return "Feld " + std::to_string(i) + ": " + inhalt(s);
        }
        for (std::size_t i = 0; i < 3; ++i) {
            Slot s;
            std::memcpy(&s, objekt(globale[7]) + i * sizeof(Slot), sizeof s);
            if (inhalt(s) != std::to_string(77 + i)) return "Strukturfeld: " + inhalt(s);
        }
        return inhalt(globale[3]) == "123456" ? std::string("richtig") : "globaler Text: " + inhalt(globale[3]);
    });
}

TEST(Speicher, ReferenzAufListeBleibtNachUebernahme) {
    pruefeSpeicher("Referenz", [] {
        Slot a, b;
        deu_liste_neu(&a, T);
        const Slot referenz = a;
        for (int runde = 0; runde < 300; ++runde) {
            deu_liste_neu(&b, T);
            for (int i = 0; i < 50; ++i) {
                Slot s;
                neuerText(s, runde * 100 + i);
                deu_liste_anhaengen(&b, &s);
            }
            deu_liste_uebernimm(&a, &b);
            b = Slot{};
            erzeugeMuell(500);
            for (int i = 0; i < 50; ++i) {
                const Slot position = ganz(i + 1);
                Slot s;
                deu_liste_lies(&s, &referenz, &position);
                if (inhalt(s) != std::to_string(runde * 100 + i)) return "Runde " + std::to_string(runde) + ": " + inhalt(s);
            }
        }
        return std::string("richtig");
    });
}

TEST(Speicher, TiefeAufrufeHaltenIhreObjekte) {
    pruefeSpeicher("tiefe Aufrufe", [] {
        const std::function<bool(int)> tief = [&](int n) {
            Slot s;
            neuerText(s, n);
            if (n % 10 == 0) erzeugeMuell(300);
            if (n > 0 && !tief(n - 1)) return false;
            return inhalt(s) == std::to_string(n);
        };
        return tief(2'000) ? std::string("richtig") : std::string("Text verloren");
    });
}

TEST(Speicher, GrosseDatenmengeBleibtErhalten) {
    pruefeSpeicher("große Liste", [] {
        Slot l;
        deu_liste_neu(&l, G);
        for (int i = 1; i <= 1'000'000; ++i) {
            const Slot s = ganz(i);
            deu_liste_anhaengen(&l, &s);
        }
        erzeugeMuell(100'000);
        for (int i = 1; i <= 1'000'000; i += 997) {
            const Slot position = ganz(i);
            Slot s;
            deu_liste_lies(&s, &l, &position);
            if (std::memcmp(&s, &position, sizeof s) != 0) return "Element " + std::to_string(i);
        }
        return std::string("richtig");
    });
}

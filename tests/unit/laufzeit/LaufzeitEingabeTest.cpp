/**
 * @file LaufzeitEingabeTest.cpp
 * @brief Tests für deu_eingabe (REQ-SYN-18).
 */
#include <poll.h>
#include <termios.h>

#include "LaufzeitHilfen.hpp"

using namespace lz;

/** @brief Leeres Hauptprogramm; die Laufzeit verlangt es beim Linken. */
void deu_hauptprogramm() {}
extern const DeuProgramm deu_programmbeschreibung = {nullptr, nullptr, nullptr, nullptr};

namespace {

/** @brief Baut den Hinweis auf eine Eingabe, die keine Zahl ist. @param eingabe Eingabe. @param wert Zahl. @return Meldung mit Zeilenumbruch. */
std::string keineZahl(const std::string& eingabe, const std::string& wert) {
    return setzeEin(HINWEIS_EINGABE_KEINE_ZAHL, {{"<Eingabe>", eingabe}, {"<Wert>", wert}}) + "\n";
}

const std::string LEER = std::string(HINWEIS_EINGABE_LEER) + "\n";

/** @brief Liest eine Eingabe über eine Pipe. @param eingabe Inhalt von stdin. @param art Art der Variable. @param zahl Zahlenabfrage. @return Ergebnis. */
Ergebnis frage(const std::string& eingabe, std::int64_t art, std::int64_t zahl) {
    return imKind([&] {
        Slot ziel;
        deu_eingabe(&ziel, art, zahl);
        melde(zeigeWert(ziel, art));
    }, {.eingabe = eingabe});
}

/** @brief Prüft Wert und Hinweis einer Eingabe. @param eingabe Zeile ohne Zeilenumbruch. @param art Art. @param zahl Zahlenabfrage. @param wert Erwarteter Wert. @param hinweis Erwarteter Inhalt von stdout. @param zeile Zeile des Aufrufs. */
void pruefeEingabe(const std::string& eingabe, std::int64_t art, std::int64_t zahl, const std::string& wert,
                   const std::string& hinweis = "", int zeile = __builtin_LINE()) {
    const Ergebnis e = frage(eingabe + "\n", art, zahl);
    const std::string fall = "Eingabe \"" + eingabe + "\", Art " + std::to_string(art) + ", Zahlenabfrage " + std::to_string(zahl);
    pruefeFall(fall + " (Exit-Code)", "0", std::to_string(e.code), zeile, __FILE__);
    pruefeFall(fall + " (Wert)", wert, e.werte, zeile, __FILE__);
    pruefeFall(fall + " (stdout)", hinweis, e.aus, zeile, __FILE__);
}

/** @brief Wartet auf Daten und liest sie. @param fd Dateideskriptor. @return Gelesene Bytes, "" nach zehn Sekunden ohne Daten. */
std::string warteAufDaten(int fd) {
    pollfd p{fd, POLLIN, 0};
    if (::poll(&p, 1, 10'000) <= 0) return "";
    char puffer[4096];
    const ssize_t n = ::read(fd, puffer, sizeof puffer);
    return n > 0 ? std::string(puffer, static_cast<std::size_t>(n)) : "";
}

} // namespace

TEST(Eingabe, GueltigeZahlen) {
    for (const auto& [eingabe, wert] : std::initializer_list<std::pair<const char*, const char*>>{
             {"5", "5"}, {"-3", "-3"}, {"+5", "5"}, {"   5", "5"}, {"5   ", "5"}, {"\t5 \t", "5"}, {"1e5", "100000"}, {"1E5", "100000"}, {"1e+5", "100000"}, {"1,5e3", "1500"}, {GROESSTE, GROESSTE}, {KLEINSTE, KLEINSTE}})
        pruefeEingabe(eingabe, G, 1, wert);
    for (const auto& [eingabe, wert] : std::initializer_list<std::pair<const char*, const char*>>{
             {"12,5", "12,5"}, {"5", "5,0"}, {"1e5", "100000,0"}, {"1e-5", "0,00001"}, {" +1,5 ", "1,5"}, {"0", "0,0"}})
        pruefeEingabe(eingabe, K, 1, wert);
}

TEST(Eingabe, KommazahlInGanzzahl) {
    for (const auto& [eingabe, vorher, wert] : std::initializer_list<std::tuple<const char*, const char*, const char*>>{
             {"12,5", "12,5", "12"}, {"1e-5", "0,00001", "0"}, {"3,5", "3,5", "4"}, {"-2,5", "-2,5", "-2"}}) {
        pruefeEingabe(eingabe, G, 1, wert);
        PRUEFE_ENTHAELT(frage(std::string(eingabe) + "\n", G, 1).err,
                        setzeEin(WARNUNG_LAUFZEIT_GLEITKOMMAZAHL_ALS_GANZZAHL, {{"<Gleitkommazahl>", vorher}, {"<Ganzzahlwert nach der Rundung>", wert}}) + "\n");
    }
}

TEST(Eingabe, KeineZahl) {
    for (const auto& [eingabe, wert] : std::initializer_list<std::pair<const char*, const char*>>{
             {"e5", "154"}, {"5e", "154"}, {"5.5", "152"}, {"1s4", "216"}, {" e5 ", "218"}, {"Anna", "382"}, {"ä", "359"}}) {
        pruefeEingabe(eingabe, G, 1, wert, keineZahl(eingabe, wert));
        pruefeEingabe(eingabe, T, 1, eingabe, keineZahl(eingabe, wert));
    }
    const Ergebnis e = frage("Anna\n", K, 1);
    PRUEFE_GLEICH(std::string("382,0"), e.werte);
    PRUEFE(e.aus.starts_with("[HINWEIS]: Die Eingabe \"Anna\" ist keine Zahl und wird in die Zahl 382"));
}

TEST(Eingabe, LeereEingabe) {
    pruefeEingabe("", G, 1, "0", LEER);
    pruefeEingabe("", K, 1, "0,0", LEER);
    pruefeEingabe("", T, 1, "", LEER);
    pruefeEingabe("", T, 0, "");
}

TEST(Eingabe, NurLeerraum) {
    for (const std::string leer : {" ", "   ", "\t", " \t "}) {
        pruefeEingabe(leer, G, 1, "0", keineZahl(leer, "0"));
        pruefeEingabe(leer, K, 1, "0,0", keineZahl(leer, "0,0"));
        pruefeEingabe(leer, T, 1, leer, keineZahl(leer, "0"));
        pruefeEingabe(leer, T, 0, leer);
    }
}

TEST(Eingabe, TextBleibtUnveraendert) {
    for (const std::string eingabe : {"Anna", " Anna ", "<Paul>", "[x] \\n \"y\"", "äß€😀", "5", "+5", "1e80"}) pruefeEingabe(eingabe, T, 0, eingabe);
    pruefeEingabe("1e80", T, 1, "1e80");
    pruefeEingabe(" +5 ", T, 1, " +5 ");
    pruefeEingabe("<Paul>", T, 1, "<Paul>", keineZahl("<Paul>", "524"));
}

TEST(Eingabe, AusserhalbDesWertebereichs) {
    PRUEFE(frage("1e80\n", K, 1).werte.starts_with("1000"));
    for (const std::string zahl : {"1e80", "340282366920938463463374607431768211456", "-340282366920938463463374607431768211457"})
        pruefeFehlerOffen(zahl, frage(zahl + "\n", G, 1), EXITCODE_TYPEN_UND_SEMANTIK, LAUFZEITFEHLER_GANZZAHL_AUSSERHALB_WERTEBEREICH, "<Literal>");
    for (const std::string zahl : {"1e99999", "-1e99999"})
        pruefeFehlerOffen(zahl, frage(zahl + "\n", K, 1), EXITCODE_TYPEN_UND_SEMANTIK, LAUFZEITFEHLER_GLEITKOMMAZAHL_AUSSERHALB_WERTEBEREICH, "<Literal>");
}

TEST(Eingabe, DateiendeInDerPipe) {
    for (const std::int64_t zahl : {0, 1})
        for (const auto& [art, wert] : std::initializer_list<std::pair<std::int64_t, const char*>>{{G, "0"}, {K, "0,0"}, {T, ""}}) {
            const Ergebnis e = frage("", art, zahl);
            pruefeFall("Dateiende (Exit-Code)", "0", std::to_string(e.code));
            pruefeFall("Dateiende (Wert)", wert, e.werte);
            pruefeFall("Dateiende (stdout)", LEER, e.aus);
        }
}

TEST(Eingabe, DateiendeInEinerDatei) {
    const Ordner o;
    const std::string pfad = o / "daten ä.txt";
    const auto lies = [](int fd) {
        return imKind([] {
            Slot ziel;
            for (int i = 0; i < 2; ++i) {
                deu_eingabe(&ziel, T, 0);
                melde("[" + inhalt(ziel) + "]");
            }
        }, {.eingabeFd = fd});
    };
    const std::string hinweis = setzeEin(HINWEIS_EINGABEDATEI_LEER, {{"<Dateiname>", "daten ä.txt"}}) + "\n";
    legeDateiAn(pfad, "");
    int fd = ::open(pfad.c_str(), O_RDONLY);
    Ergebnis e = lies(fd);
    ::close(fd);
    pruefeLauf("leere Datei", e, "[][]");
    pruefeFall("leere Datei (stdout)", hinweis + hinweis, e.aus);

    legeDateiAn(pfad, "eins\n");
    fd = ::open(pfad.c_str(), O_RDONLY);
    e = lies(fd);
    ::close(fd);
    pruefeLauf("eine Zeile", e, "[eins][]");
    pruefeFall("eine Zeile (stdout)", hinweis, e.aus);

    legeDateiAn(pfad, "");
    fd = ::open(pfad.c_str(), O_RDONLY);
    std::filesystem::remove(pfad);
    e = lies(fd);
    ::close(fd);
    pruefeLauf("gelöschte Datei", e, "[][]");
    const std::string unbekannt = std::string(HINWEIS_EINGABEDATEI_NAME_NICHT_ERMITTELBAR) + "\n";
    pruefeFall("gelöschte Datei (stdout)", unbekannt + unbekannt, e.aus);
}

TEST(Eingabe, RestWirdVerworfen) {
    const auto zweimal = [] {
        Slot ziel;
        for (int i = 0; i < 2; ++i) {
            deu_eingabe(&ziel, T, 0);
            melde("[" + inhalt(ziel) + "]");
        }
    };
    const Ergebnis pipe = imKind(zweimal, {.eingabe = "eins\nzwei\ndrei\n"});
    pruefeLauf("Pipe", pipe, "[eins][]");
    pruefeFall("Pipe (stdout)", LEER, pipe.aus);

    const Ordner o;
    std::string gross = "eins\n";
    for (int i = 0; i < 100'000; ++i) gross += "weitere Zeile\n";
    for (const std::string& daten : {std::string("eins\nzwei\n"), gross}) {
        legeDateiAn(o / "viele.txt", daten);
        const int fd = ::open((o / "viele.txt").c_str(), O_RDONLY);
        const Ergebnis datei = imKind(zweimal, {.eingabeFd = fd});
        ::close(fd);
        pruefeLauf("Datei", datei, "[eins][]");
        pruefeFall("Datei (stdout)", setzeEin(HINWEIS_EINGABEDATEI_LEER, {{"<Dateiname>", "viele.txt"}}) + "\n", datei.aus);
    }
}

TEST(Eingabe, LangeZeile) {
    const Ordner o;
    const std::string lang(1'000'000, 'z');
    legeDateiAn(o / "lang.txt", lang + "\n");
    const int fd = ::open((o / "lang.txt").c_str(), O_RDONLY);
    const Ergebnis e = imKind([] {
        Slot ziel;
        deu_eingabe(&ziel, T, 0);
        melde(inhalt(ziel));
    }, {.eingabeFd = fd});
    ::close(fd);
    PRUEFE_GLEICH(0, e.code);
    PRUEFE(e.werte == lang);
}

TEST(Eingabe, AusgabeErscheintVorDerEingabe) {
    int hin[2], her[2];
    VERLANGE(::pipe(hin) == 0 && ::pipe(her) == 0);
    const Slot frageText = text("Wie heißt du?");
    std::fflush(nullptr);
    const pid_t kind = ::fork();
    VERLANGE(kind >= 0);
    if (kind == 0) {
        ::alarm(30);
        ::dup2(hin[0], 0);
        ::dup2(her[1], 1);
        ::close(hin[1]);
        fuehreKindAus([&] {
            Slot ziel;
            deu_ausgabe(&frageText, T, 0);
            deu_eingabe(&ziel, T, 0);
            deu_ausgabe(&ziel, T, 0);
        });
    }
    ::close(hin[0]);
    ::close(her[1]);
    PRUEFE_GLEICH(std::string("Wie heißt du?\n"), warteAufDaten(her[0]));
    schreibeAlles(hin[1], "Anna\n");
    PRUEFE_GLEICH(std::string("Anna\n"), warteAufDaten(her[0]));
    ::close(hin[1]);
    ::close(her[0]);
    PRUEFE_GLEICH(0, warteAuf(kind));
}

TEST(Eingabe, EingefuegterMehrzeiligerText) {
    const int haupt = ::posix_openpt(O_RDWR | O_NOCTTY);
    VERLANGE(haupt >= 0 && ::grantpt(haupt) == 0 && ::unlockpt(haupt) == 0);
    const int neben = ::open(::ptsname(haupt), O_RDWR | O_NOCTTY);
    VERLANGE(neben >= 0);
    termios einstellung{};
    ::tcgetattr(neben, &einstellung);
    einstellung.c_lflag &= ~static_cast<tcflag_t>(ECHO);
    ::tcsetattr(neben, TCSANOW, &einstellung);
    int her[2];
    VERLANGE(::pipe(her) == 0);
    schreibeAlles(haupt, "eins\nzwei\ndrei\n");
    std::fflush(nullptr);
    const pid_t kind = ::fork();
    VERLANGE(kind >= 0);
    if (kind == 0) {
        ::alarm(30);
        ::dup2(neben, 0);
        meldekanal() = her[1];
        fuehreKindAus([] {
            Slot ziel;
            for (int i = 0; i < 2; ++i) {
                deu_eingabe(&ziel, T, 0);
                melde("[" + inhalt(ziel) + "]");
            }
        });
    }
    ::close(her[1]);
    PRUEFE_GLEICH(std::string("[eins]"), warteAufDaten(her[0]));
    schreibeAlles(haupt, "vier\n");
    PRUEFE_GLEICH(std::string("[vier]"), warteAufDaten(her[0]));
    PRUEFE_GLEICH(0, warteAuf(kind));
    ::close(her[0]);
    ::close(neben);
    ::close(haupt);
}

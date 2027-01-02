/**
 * @file LaufzeitDateiTest.cpp
 * @brief Tests für deu_datei_schreiben und deu_datei_lesen (REQ-SYN-06).
 *
 * Meldungen nennen Dateien so, wie sie angegeben wurden (Laufzeit.hpp).
 */
#include <sys/stat.h>

#include "LaufzeitHilfen.hpp"

using namespace lz;

/** @brief Leeres Hauptprogramm; die Laufzeit verlangt es beim Linken. */
void deu_hauptprogramm() {}
extern const DeuProgramm deu_programmbeschreibung = {nullptr, nullptr, nullptr, nullptr};

namespace {

/** @brief Liefert den Testordner und legt das Programm gedanklich in dessen Unterordner "bin". @return Ordner. */
const Ordner& ordner() {
    static const Ordner o;
    if (programmpfad() != o / "bin/programm") {
        std::filesystem::create_directories(o / "bin");
        programmpfad() = o / "bin/programm";
    }
    return o;
}

/** @brief Schreibt in einem Kindprozess. @param name Pfad im Programm. @param inhalte Nacheinander geschriebene Texte. @param anhaengen 1 oder 0. @return Ergebnis. */
Ergebnis schreibe(const std::string& name, const std::vector<std::string>& inhalte, std::int64_t anhaengen) {
    const Slot n = text(name);
    return imKind([&] {
        for (const std::string& i : inhalte) {
            const Slot s = text(i);
            deu_datei_schreiben(&n, &s, anhaengen);
        }
    });
}

/** @brief Liest in einem Kindprozess. @param name Pfad im Programm. @return Ergebnis mit dem Inhalt als Wert. */
Ergebnis lies(const std::string& name) {
    const Slot n = text(name);
    return imKind([&] {
        Slot ziel;
        deu_datei_lesen(&ziel, &n);
        melde(inhalt(ziel));
    });
}

/** @brief Setzt den Dateinamen in eine Meldung ein. @param meldung Meldungstext. @param name Name, wie er angegeben wurde. @return Fertiger Text. */
std::string mitName(const std::string& meldung, const std::string& name) { return setzeEin(meldung, {{"<Dateiname>", name}}); }

} // namespace

TEST(DateiSchreiben, UeberschreibenUndAnhaengen) {
    const Ordner& o = ordner();
    const std::string pfad = o / "bin/notiz.txt";
    pruefeLauf("überschreiben", schreibe("notiz.txt", {"alt und lang", "neu"}, 0), "");
    pruefeFall("überschreiben", "neu\n", dateiinhalt(pfad));
    pruefeLauf("anhängen", schreibe("notiz.txt", {"Grüße", ""}, 1), "");
    pruefeFall("anhängen", "neu\nGrüße\n\n", dateiinhalt(pfad));
    pruefeLauf("überschreiben mit leerem Text", schreibe("notiz.txt", {""}, 0), "");
    pruefeFall("überschreiben mit leerem Text", "\n", dateiinhalt(pfad));
}

TEST(DateiSchreiben, LegtDateiUndVerzeichnisseAn) {
    const Ordner& o = ordner();
    pruefeLauf("anhängen an neue Datei", schreibe("neu.txt", {"a\nb"}, 1), "");
    pruefeFall("anhängen an neue Datei", "a\nb\n", dateiinhalt(o / "bin/neu.txt"));
    pruefeLauf("neue Verzeichnisse", schreibe("x/y/z/datei.txt", {"tief"}, 0), "");
    pruefeFall("neue Verzeichnisse", "tief\n", dateiinhalt(o / "bin/x/y/z/datei.txt"));
    pruefeLauf("neue Verzeichnisse, anhängen", schreibe("../daten/Übersicht.txt", {"ü"}, 1), "");
    pruefeFall("neue Verzeichnisse, anhängen", "ü\n", dateiinhalt(o / "daten/Übersicht.txt"));
}

TEST(DateiSchreiben, PfadeGeltenAbDemProgrammordner) {
    const Ordner& o = ordner();
    std::filesystem::create_directories(o / "anderswo");
    const Slot relativ = text("ort.txt"), hoch = text("../oben.txt"), absolut = text(o / "absolut.txt"), s = text("hier");
    const Ergebnis e = imKind([&] {
        if (::chdir((o / "anderswo").c_str()) != 0) std::abort();
        for (const Slot* name : {&relativ, &hoch, &absolut}) {
            deu_datei_schreiben(name, &s, 0);
            Slot ziel;
            deu_datei_lesen(&ziel, name);
            melde(inhalt(ziel));
        }
    });
    pruefeLauf("Pfade", e, "hier\nhier\nhier\n");
    PRUEFE_GLEICH(std::string("hier\n"), dateiinhalt(o / "bin/ort.txt"));
    PRUEFE_GLEICH(std::string("hier\n"), dateiinhalt(o / "oben.txt"));
    PRUEFE_GLEICH(std::string("hier\n"), dateiinhalt(o / "absolut.txt"));
    PRUEFE_GLEICH(std::string("<fehlt>"), dateiinhalt(o / "anderswo/ort.txt"));
}

TEST(DateiSchreiben, GrosserInhalt) {
    const Ordner& o = ordner();
    const std::string gross(5'000'000, 'g');
    PRUEFE_GLEICH(0, schreibe("gross.txt", {gross}, 0).code);
    PRUEFE(dateiinhalt(o / "bin/gross.txt") == gross + "\n");
}

TEST(DateiSchreiben, NichtAngelegt) {
    const Ordner& o = ordner();
    legeDateiAn(o / "bin/keinOrdner", "x");
    for (const std::int64_t anhaengen : {0, 1})
        pruefeFehler("Datei als Verzeichnis", schreibe("keinOrdner/a.txt", {"x"}, anhaengen), EXITCODE_DATEIFEHLER,
                          mitName(LAUFZEITFEHLER_DATEI_NICHT_ANGELEGT, "keinOrdner/a.txt"));
    if (::geteuid() == 0) return; // root darf überall schreiben
    std::filesystem::create_directories(o / "bin/gesperrt");
    ::chmod((o / "bin/gesperrt").c_str(), 0555);
    pruefeFehler("gesperrtes Verzeichnis", schreibe("gesperrt/b.txt", {"x"}, 0), EXITCODE_DATEIFEHLER,
                      mitName(LAUFZEITFEHLER_DATEI_NICHT_ANGELEGT, "gesperrt/b.txt"));
    ::chmod((o / "bin/gesperrt").c_str(), 0755);
}

TEST(DateiSchreiben, KeineSchreibrechte) {
    const Ordner& o = ordner();
    if (::geteuid() == 0) return; // root darf überall schreiben
    legeDateiAn(o / "bin/nurlesen.txt", "alt\n");
    ::chmod((o / "bin/nurlesen.txt").c_str(), 0444);
    for (const std::int64_t anhaengen : {0, 1})
        pruefeFehler("nur lesbar", schreibe("nurlesen.txt", {"x"}, anhaengen), EXITCODE_DATEIFEHLER,
                          mitName(LAUFZEITFEHLER_DATEI_KEINE_SCHREIBRECHTE, "nurlesen.txt"));
    PRUEFE_GLEICH(std::string("alt\n"), dateiinhalt(o / "bin/nurlesen.txt"));
}

TEST(DateiLesen, GesamterInhalt) {
    const Ordner& o = ordner();
    std::string gross;
    for (int i = 0; i < 300'000; ++i) gross += "Zeile ä€😀\n";
    const std::string faelle[] = {"", "x", "x\n", "a\n\nb\n", "äöüß€😀", std::string("a\0b", 3), "\xF4\x8F\xBF\xBF\xED\x9F\xBF\xEE\x80\x80", gross};
    for (const std::string& fall : faelle) {
        legeDateiAn(o / "bin/lesen.txt", fall);
        pruefeLauf("lesen", lies("lesen.txt"), fall);
    }
}

TEST(DateiLesen, ZielGleichtName) {
    const Ordner& o = ordner();
    legeDateiAn(o / "bin/alias.txt", "Inhalt");
    const Ergebnis e = imKind([] {
        Slot s = text("alias.txt");
        deu_datei_lesen(&s, &s);
        melde(inhalt(s));
    });
    pruefeLauf("ziel gleicht name", e, "Inhalt");
}

TEST(DateiLesen, NichtVorhanden) {
    const Ordner& o = ordner();
    pruefeFehler("fehlt", lies("fehlt.txt"), EXITCODE_DATEIFEHLER, mitName(LAUFZEITFEHLER_DATEI_NICHT_VORHANDEN, "fehlt.txt"));
    PRUEFE_GLEICH(std::string("<fehlt>"), dateiinhalt(o / "bin/fehlt.txt"));
    pruefeFehler("Verzeichnis fehlt", lies("nirgends/c.txt"), EXITCODE_DATEIFEHLER, mitName(LAUFZEITFEHLER_DATEI_NICHT_VORHANDEN, "nirgends/c.txt"));
    PRUEFE(!std::filesystem::exists(o / "bin/nirgends"));
}

TEST(DateiLesen, MeldungNenntDenPfadWieAngegeben) {
    const Ordner& o = ordner();
    for (const std::string name : {std::string("../weg/fehlt.txt"), o / "weg/fehlt.txt"})
        pruefeFehler(name, lies(name), EXITCODE_DATEIFEHLER, mitName(LAUFZEITFEHLER_DATEI_NICHT_VORHANDEN, name));
}

TEST(DateiLesen, KeineLeserechte) {
    const Ordner& o = ordner();
    if (::geteuid() == 0) return; // root darf alles lesen
    legeDateiAn(o / "bin/geheim.txt", "x");
    ::chmod((o / "bin/geheim.txt").c_str(), 0200);
    pruefeFehler("geheim", lies("geheim.txt"), EXITCODE_DATEIFEHLER, mitName(LAUFZEITFEHLER_DATEI_KEINE_LESERECHTE, "geheim.txt"));
}

TEST(DateiLesen, KeinUtf8) {
    const Ordner& o = ordner();
    const std::string faelle[] = {"\xFF", "abc\x80", "\xC3", "\xC0\x80", "\xC1\xBF", "\xE0\x80\x80", "\xE2\x82", "\xED\xA0\x80",
                                  "\xF0\x80\x80\x80", "\xF4\x90\x80\x80", "\xF5\x80\x80\x80", "\xC3x", std::string(70'000, 'a') + "\xFF"};
    for (const std::string& fall : faelle) {
        legeDateiAn(o / "bin/kaputt.txt", fall);
        pruefeFehler("kein UTF-8", lies("kaputt.txt"), EXITCODE_DATEIFEHLER, mitName(LAUFZEITFEHLER_DATEI_NICHT_UTF8, "kaputt.txt"));
    }
}

TEST(DateiLesen, VerzeichnisStattDatei) {
    const Ordner& o = ordner();
    std::filesystem::create_directories(o / "bin/verzeichnis");
    PRUEFE_GLEICH(EXITCODE_DATEIFEHLER, lies("verzeichnis").code);
    PRUEFE_GLEICH(EXITCODE_DATEIFEHLER, schreibe("verzeichnis", {"x"}, 0).code);
}

TEST(Datei, AusgabeErscheintVorDerMeldung) {
    ordner();
    const Slot name = text("fehlt.txt"), vorher = text("vorher");
    const Ergebnis e = imKind([&] {
        Slot ziel;
        deu_ausgabe(&vorher, T, 0);
        deu_datei_lesen(&ziel, &name);
    }, {.zusammen = true});
    PRUEFE(e.aus.starts_with("vorher\n[LAUFZEITFEHLER]: "));
}

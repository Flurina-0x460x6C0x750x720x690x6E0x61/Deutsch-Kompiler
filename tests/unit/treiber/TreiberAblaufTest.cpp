/** @file TreiberAblaufTest.cpp @brief Ganzer Kompilerlauf: Exit-Codes, Ausgabekanäle, Meldungen und erzeugte Datei (REQ-CLI, NFR-01, 03, 04). */
#include <unistd.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "TestRahmen.hpp"
#include "deutsch/diagnose/Fehlercodes.hpp"
#include "deutsch/treiber/Kommandozeile.hpp"
#include "deutsch/treiber/Treiber.hpp"
#include "deutsch/treiber/Version.hpp"

namespace fs = std::filesystem;
using deutsch::treiber::fuehreAus;

namespace {
const std::string GUT = "Anna ist 5.\nAnna sagt ihren Wert.\nDas Programm endet hier.\n";

/** @brief Ergebnis eines Kompilerlaufs. */
struct Lauf {
    int code = -1;        ///< Exit-Code.
    std::string aus;      ///< Standardausgabe.
    std::string fehler;   ///< Fehlerausgabe.
};

/** @brief Eigener temporärer Ordner; ist während des Tests das Arbeitsverzeichnis und wird am Ende gelöscht. */
class Ordner {
public:
    /** @brief Legt den Ordner an und wechselt hinein. */
    Ordner() : alt_(fs::current_path()) {
        static int nummer = 0;
        pfad_ = fs::temp_directory_path() / ("deutsch_treiber_" + std::to_string(::getpid()) + "_" + std::to_string(nummer++));
        fs::create_directories(pfad_);
        fs::current_path(pfad_);
    }
    /** @brief Wechselt zurück und löscht den Ordner. */
    ~Ordner() {
        std::error_code ec;
        fs::current_path(alt_, ec);
        fs::remove_all(pfad_, ec);
    }
    Ordner(const Ordner&) = delete;
    Ordner& operator=(const Ordner&) = delete;
    /** @brief Liefert den Pfad. @return Absoluter Pfad. */
    const fs::path& pfad() const { return pfad_; }

private:
    fs::path alt_;
    fs::path pfad_;
};

/** @brief Schreibt eine Datei. @param pfad Pfad. @param inhalt Bytes. */
void schreibe(const fs::path& pfad, std::string_view inhalt) {
    std::ofstream(pfad, std::ios::binary).write(inhalt.data(), static_cast<std::streamsize>(inhalt.size()));
}
/** @brief Liest eine Datei. @param pfad Pfad. @return Bytes. */
std::string lies(const fs::path& pfad) {
    std::ifstream ein(pfad, std::ios::binary);
    return {std::istreambuf_iterator<char>(ein), std::istreambuf_iterator<char>()};
}
/** @brief Führt den Kompiler aus. @param argumente Argumente. @param tabellen Ordner der Master-Tabellen; fehlt in den meisten Tests absichtlich. @return Ergebnis. */
Lauf starte(const std::vector<std::string>& argumente, const std::string& tabellen = "ohne_tabellen") {
    std::ostringstream aus;
    std::ostringstream fehler;
    Lauf l;
    l.code = fuehreAus(argumente, aus, fehler, tabellen);
    l.aus = aus.str();
    l.fehler = fehler.str();
    return l;
}
/** @brief Prüft auf ein ausführbares ELF-Programm. @param pfad Pfad. @return true, wenn die Datei passt. */
bool istProgramm(const fs::path& pfad) {
    return fs::is_regular_file(pfad) && lies(pfad).starts_with("\x7f" "ELF") && ::access(pfad.c_str(), X_OK) == 0;
}
/** @brief Listet die Namen in einem Ordner. @param pfad Ordner. @return Sortierte Namen, durch Leerzeichen getrennt. */
std::string inhalt(const fs::path& pfad) {
    std::vector<std::string> namen;
    for (const auto& e : fs::directory_iterator(pfad)) namen.push_back(e.path().filename().string());
    std::sort(namen.begin(), namen.end());
    std::string t;
    for (const auto& n : namen) t += (t.empty() ? "" : " ") + n;
    return t;
}
/** @brief Kompiliert einen Quelltext als Haupt.deu. @param text Quelltext. @return Ergebnis. */
Lauf kompiliere(std::string_view text) {
    schreibe("Haupt.deu", text);
    return starte({"Haupt.deu"});
}
/** @brief Zählt Vorkommen. @param text Text. @param teil Gesuchter Teil. @return Anzahl. */
std::size_t zaehle(const std::string& text, const std::string& teil) {
    std::size_t n = 0;
    for (auto p = text.find(teil); p != std::string::npos; p = text.find(teil, p + teil.size())) ++n;
    return n;
}
} // namespace

TEST(Treiber, Hilfe) {
    for (const char* option : {"--Hilfe", "-h"}) {
        const Lauf l = starte({option});
        PRUEFE_GLEICH(EXITCODE_ERFOLG, l.code);
        PRUEFE_GLEICH(std::string(deutsch::treiber::hilfetext()), l.aus);
        PRUEFE_GLEICH(std::string(), l.fehler);
    }
}

TEST(Treiber, FalscheArgumente) {
    const std::vector<std::vector<std::string>> faelle = {{}, {"--Unbekannt"}, {"--hilfe"}, {"A.deu", "-n"}, {"-z", "Ziel"}};
    for (const auto& f : faelle) {
        const Lauf l = starte(f);
        PRUEFE_GLEICH(EXITCODE_CLI_UND_AUFRUFFEHLER, l.code);
        PRUEFE_GLEICH(std::string(), l.aus);
        PRUEFE_GLEICH(std::string(deutsch::treiber::hilfetext()), l.fehler);
    }
}

TEST(Treiber, Versionsausgabe) {
    for (const char* option : {"--Version", "-v"}) {
        const Lauf l = starte({option});
        PRUEFE_GLEICH(EXITCODE_ERFOLG, l.code);
        PRUEFE_GLEICH(std::string(deutsch::treiber::version()) + "\n", l.aus);
        PRUEFE_GLEICH(std::string(), l.fehler);
    }
}

TEST(Treiber, ErzeugtProgrammImArbeitsverzeichnis) {
    const Ordner o;
    const Lauf l = kompiliere(GUT);
    PRUEFE_GLEICH(EXITCODE_ERFOLG, l.code);
    PRUEFE_GLEICH(std::string(), l.aus);
    PRUEFE_GLEICH(std::string(), l.fehler);
    PRUEFE(istProgramm("Haupt"));
    PRUEFE_GLEICH(std::string("Haupt Haupt.deu"), inhalt("."));
    PRUEFE_GLEICH(GUT, lies("Haupt.deu"));
}

TEST(Treiber, NameUndZielordner) {
    const Ordner o;
    schreibe("Haupt.deu", GUT);
    PRUEFE_GLEICH(EXITCODE_ERFOLG, starte({"Haupt.deu", "--Ziel", "neu/tief", "--Name", "Programm"}).code);
    PRUEFE(istProgramm("neu/tief/Programm"));
    PRUEFE_GLEICH(std::string("Programm"), inhalt("neu/tief"));
    PRUEFE(!fs::exists("Haupt"));
    PRUEFE_GLEICH(EXITCODE_ERFOLG, starte({"-n", "Zwei", "-z", (o.pfad() / "abs").string(), (o.pfad() / "Haupt.deu").string()}).code);
    PRUEFE(istProgramm("abs/Zwei"));
}

TEST(Treiber, VorhandenesProgrammWirdErsetzt) {
    const Ordner o;
    schreibe("Haupt", "alt");
    PRUEFE_GLEICH(EXITCODE_ERFOLG, kompiliere(GUT).code);
    PRUEFE(istProgramm("Haupt"));
}

TEST(Treiber, WarnungVerhindertNichts) {
    const Ordner o;
    const Lauf l = kompiliere("Paul heißt 22.\nDas Programm endet hier.\n");
    PRUEFE_GLEICH(EXITCODE_ERFOLG, l.code);
    PRUEFE_GLEICH(std::string(), l.aus);
    PRUEFE_ENTHAELT(l.fehler, "[WARNUNG]: Haupt.deu:1:");
    PRUEFE_GLEICH(1, zaehle(l.fehler, "\n"));
    PRUEFE(istProgramm("Haupt"));
}

TEST(Treiber, FremdeEndungNurWarnung) {
    const Ordner o;
    schreibe("Haupt.txt", GUT);
    const Lauf l = starte({"Haupt.txt"});
    PRUEFE_GLEICH(EXITCODE_ERFOLG, l.code);
    PRUEFE_GLEICH(std::string("[WARNUNG]: Die Datei Haupt.txt besitzt nicht die Endung '.deu'.\n"), l.fehler);
    PRUEFE(istProgramm("Haupt"));
}

TEST(Treiber, HinweisAufStandardausgabe) {
    const Ordner o;
    schreibe("Haupt.deu", GUT);
    schreibe("Rest.deu", "Rad merkt sich: ''.\n");
    const Lauf l = starte({"Haupt.deu", "Rest.deu"});
    PRUEFE_GLEICH(EXITCODE_ERFOLG, l.code);
    PRUEFE_GLEICH(std::string("[HINWEIS]: Rest.deu: Die Bibliothek 'Rest' wurde übergeben, aber nirgends eingebunden und wird nicht verwendet.\n"), l.aus);
    PRUEFE_GLEICH(std::string(), l.fehler);
    PRUEFE(istProgramm("Haupt"));
    PRUEFE(!fs::exists("Rest"));
}

TEST(Treiber, MehrereDateienEinProgramm) {
    const Ordner o;
    fs::create_directory("bib");
    schreibe("bib/Rest.deu", "Rad merkt sich: 'Paul sagt: \"a\".\n'.\n");
    schreibe("Haupt.deu", "Das Modul Rest wird eingebunden.\nRest.Rad wird ausgeführt.\nDas Programm endet hier.\n");
    const Lauf l = starte({"Haupt.deu", "bib/Rest.deu"});
    PRUEFE_GLEICH(EXITCODE_ERFOLG, l.code);
    PRUEFE_GLEICH(std::string(), l.aus + l.fehler);
    PRUEFE_GLEICH(std::string("Haupt Haupt.deu bib"), inhalt("."));
    PRUEFE_GLEICH(std::string("Rest.deu"), inhalt("bib"));
}

TEST(Treiber, ExitCodeJeFamilie) {
    const struct {
        std::string text;
        int code;
    } faelle[] = {
        {"Anna ist\t5.\nDas Programm endet hier.\n", EXITCODE_LEXIK_UND_FORMATIERUNG},
        {"Anna ist 5.\n", EXITCODE_SYNTAX_UND_GRAMMATIK},
        {"", EXITCODE_SYNTAX_UND_GRAMMATIK},
        {"Anna dividiert 5 durch 0.\nDas Programm endet hier.\n", EXITCODE_TYPEN_UND_SEMANTIK},
        {"Das Modul Fehlt wird eingebunden.\nDas Programm endet hier.\n", EXITCODE_BIBLIOTHEKEN},
        {std::string("\x89PNG\r\n\x1a\n", 8), EXITCODE_DATEIFEHLER},
        {"Anna hei\xDFt 5.\n", EXITCODE_DATEIFEHLER},
        {"Anna ist\t5.\nPaul dividiert 5 durch 0.\nDas Programm endet hier.\n", EXITCODE_ALLGEMEINER_KOMPILIERFEHLER},
    };
    for (const auto& f : faelle) {
        const Ordner o;
        const Lauf l = kompiliere(f.text);
        PRUEFE_GLEICH(f.code, l.code);
        PRUEFE_ENTHAELT(l.fehler, "[FEHLER]: ");
        PRUEFE_GLEICH(std::string(), l.aus);
        PRUEFE_GLEICH(std::string("Haupt.deu"), inhalt("."));
    }
}

TEST(Treiber, FehlendeDateien) {
    const Ordner o;
    fs::create_directory("Verzeichnis.deu");
    const Lauf l = starte({"Haupt.deu", "Weg.deu", "Verzeichnis.deu"});
    PRUEFE_GLEICH(EXITCODE_DATEIFEHLER, l.code);
    PRUEFE_ENTHAELT(l.fehler, "[FEHLER]: Haupt.deu: Die Datei fehlt.\n");
    PRUEFE_ENTHAELT(l.fehler, "[FEHLER]: Weg.deu: Die Datei fehlt.\n");
    PRUEFE_ENTHAELT(l.fehler, "[FEHLER]: Verzeichnis.deu: Die Datei fehlt.\n");
    PRUEFE(!fs::exists("Haupt"));
}

TEST(Treiber, KeineLeserechte) {
    if (::geteuid() == 0) return;
    const Ordner o;
    schreibe("Haupt.deu", GUT);
    fs::permissions("Haupt.deu", fs::perms::none);
    const Lauf l = starte({"Haupt.deu"});
    PRUEFE_GLEICH(EXITCODE_DATEIFEHLER, l.code);
    PRUEFE_GLEICH(std::string("[FEHLER]: Haupt.deu: Die Datei kann durch fehlende Leserechte nicht gelesen werden.\n"), l.fehler);
}

TEST(Treiber, HauptprogrammMehrfach) {
    const Ordner o;
    schreibe("Haupt.deu", GUT);
    const Lauf l = starte({"Haupt.deu", "./Haupt.deu"});
    PRUEFE_GLEICH(EXITCODE_BIBLIOTHEKEN, l.code);
    PRUEFE_GLEICH(1, zaehle(l.fehler, "[FEHLER]"));
    PRUEFE_ENTHAELT(l.fehler, "da es dem Kompiler zwei mal übergeben wurde.");
    PRUEFE(!fs::exists("Haupt"));
}

TEST(Treiber, MeldungenNachStelleSortiert) {
    const Ordner o;
    schreibe("Haupt.deu", "Das Modul Rest wird eingebunden.\nAnna dividiert 5 durch 0.\nPaul sagt: \"<Bert>\".\nDas Programm endet hier.\n");
    schreibe("Rest.deu", "Rad merkt sich: 'Max dividiert 5 durch 0.\n'.\n");
    const Lauf l = starte({"Haupt.deu", "Rest.deu"});
    PRUEFE_GLEICH(EXITCODE_TYPEN_UND_SEMANTIK, l.code);
    PRUEFE_GLEICH(3, zaehle(l.fehler, "[FEHLER]: "));
    const auto zwei = l.fehler.find("[FEHLER]: Haupt.deu:2:");
    const auto drei = l.fehler.find("[FEHLER]: Haupt.deu:3:");
    const auto rest = l.fehler.find("[FEHLER]: Rest.deu:1:");
    PRUEFE(rest != std::string::npos);
    PRUEFE(zwei < drei && drei < rest);
}

TEST(Treiber, DateifehlerVerhindertParserfehlerNicht) {
    const Ordner o;
    schreibe("Haupt.deu", "Anna ist\t5.\nDas Programm endet hier.\n");
    const Lauf l = starte({"Haupt.deu", "Weg.deu"});
    PRUEFE_GLEICH(EXITCODE_ALLGEMEINER_KOMPILIERFEHLER, l.code);
    PRUEFE_ENTHAELT(l.fehler, "[FEHLER]: Weg.deu: Die Datei fehlt.");
    PRUEFE_ENTHAELT(l.fehler, "[FEHLER]: Haupt.deu:1:9: Hier steht ein Tabulator.");
}

TEST(Treiber, MeldungenAllerDateienGemeinsam) {
    const Ordner o;
    schreibe("Haupt.deu", "Das Modul Rest wird eingebunden.\nAnna dividiert 5 durch 0.\nPaul sagt: \"<Bert>\".\nDas Programm endet hier.\n");
    schreibe("Rest.deu", "Rad merkt sich: 'Max dividiert 5 durch 0.\n'.\n");
    const Lauf l = starte({"Haupt.deu", "Rest.deu", "Weg.deu"});
    PRUEFE_GLEICH(EXITCODE_ALLGEMEINER_KOMPILIERFEHLER, l.code);
    const auto weg = l.fehler.find("[FEHLER]: Weg.deu: Die Datei fehlt.");
    const auto zwei = l.fehler.find("[FEHLER]: Haupt.deu:2:");
    const auto drei = l.fehler.find("[FEHLER]: Haupt.deu:3:");
    const auto rest = l.fehler.find("[FEHLER]: Rest.deu:1:");
    PRUEFE(weg != std::string::npos);
    PRUEFE(zwei != std::string::npos);
    PRUEFE(drei != std::string::npos);
    PRUEFE(rest != std::string::npos);
    PRUEFE(weg < zwei && zwei < drei && drei < rest);
    PRUEFE(!fs::exists("Haupt"));
}

TEST(Treiber, QuelldateiWirdNichtUeberschrieben) {
    const Ordner o;
    schreibe("Haupt", GUT);
    const Lauf l = starte({"Haupt"});
    PRUEFE_GLEICH(EXITCODE_DATEIFEHLER, l.code);
    PRUEFE_ENTHAELT(l.fehler, "kann nicht unter dem Namen einer übergebenen Quelldatei gespeichert werden.");
    PRUEFE_GLEICH(GUT, lies("Haupt"));
    schreibe("Start.deu", GUT);
    PRUEFE_GLEICH(EXITCODE_DATEIFEHLER, starte({"Start.deu", "--Ziel", ".", "--Name", "Start.deu"}).code);
    PRUEFE_GLEICH(GUT, lies("Start.deu"));
}

TEST(Treiber, ZielNichtBeschreibbar) {
    const Ordner o;
    schreibe("Haupt.deu", GUT);
    schreibe("Datei", "x");
    const Lauf l = starte({"Haupt.deu", "--Ziel", "Datei"});
    PRUEFE_GLEICH(EXITCODE_DATEIFEHLER, l.code);
    PRUEFE_ENTHAELT(l.fehler, "Das Programm konnte nicht gespeichert werden.");
    PRUEFE_GLEICH(std::string("x"), lies("Datei"));
    fs::create_directories("ziel/Haupt/voll");
    PRUEFE_GLEICH(EXITCODE_DATEIFEHLER, starte({"Haupt.deu", "--Ziel", "ziel"}).code);
    PRUEFE_GLEICH(std::string("Haupt"), inhalt("ziel"));
}

TEST(Treiber, ZufallBrauchtMastertabellen) {
    const Ordner o;
    const std::string text = "Anna sagt eine zufällige Zahl zwischen 5 und 100.\nDas Programm endet hier.\n";
    const Lauf l = kompiliere(text);
    PRUEFE_GLEICH(EXITCODE_ALLGEMEINER_KOMPILIERFEHLER, l.code);
    PRUEFE_GLEICH(std::string("[FEHLER]: Die Mastertabelle 'Mastertabelle_Ganzzahl.txt' fehlt. Es konnte kein Array für die Zufallszahlen erzeugt werden.\n"
                              "[FEHLER]: Die Mastertabelle 'Mastertabelle_Gleitkommazahl.txt' fehlt. Es konnte kein Array für die Zufallszahlen erzeugt werden.\n"),
                  l.fehler);
    PRUEFE(!fs::exists("Haupt"));
    const Lauf m = starte({"Haupt.deu"}, deutsch::treiber::findeTabellenordner());
    PRUEFE_GLEICH(EXITCODE_ERFOLG, m.code);
    PRUEFE_GLEICH(std::string(), m.fehler);
    PRUEFE(istProgramm("Haupt"));
}

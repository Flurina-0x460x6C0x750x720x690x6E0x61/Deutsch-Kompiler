/**
 * @file Testlauf.cpp
 * @brief Führt einen Integrationstest aus (Aufbau der Testfälle: README.md).
 *
 * Aufruf: Testlauf <Kompiler> <Fehlermeldungen.hpp> <Testfall> <Arbeitsordner>
 * <Testfall> ist der Pfad ohne Endung oder der Ordner eines Mehrdateien-Tests.
 */
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <regex>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

namespace {

namespace fs = std::filesystem;

constexpr std::chrono::seconds ZEITGRENZE{60};

int fehlschlaege = 0;

/** @brief Vermerkt einen Fehlschlag und gibt ihn aus. @param text Beschreibung. */
void fehlschlag(const std::string& text) {
    ++fehlschlaege;
    std::cout << "FEHLSCHLAG: " << text << "\n";
}

/** @brief Liest eine Datei. @param pfad Pfad. @return Inhalt oder nullopt, wenn sie nicht lesbar ist. */
std::optional<std::string> lies(const fs::path& pfad) {
    std::ifstream datei(pfad, std::ios::binary);
    if (!datei || fs::is_directory(pfad)) {
        return std::nullopt;
    }
    std::ostringstream inhalt;
    inhalt << datei.rdbuf();
    return std::move(inhalt).str();
}

/** @brief Zerlegt einen Text in Zeilen. @param text Text. @return Nicht leere Zeilen, die nicht mit "#" beginnen. */
std::vector<std::string> zeilen(const std::string& text) {
    std::vector<std::string> ergebnis;
    std::istringstream strom(text);
    for (std::string zeile; std::getline(strom, zeile);) {
        if (!zeile.empty() && zeile.front() != '#') {
            ergebnis.push_back(zeile);
        }
    }
    return ergebnis;
}

/** @brief Entfernt Leerzeichen am Rand und liest eine Zahl. @param text Text wie "8\n". @return Zahl. */
int alsZahl(const std::string& text) { return std::atoi(text.c_str()); }

/** @brief Ergebnis eines Prozesses. */
struct Prozessergebnis {
    int exitCode = -1;       ///< Exit-Code; 1000 + Signalnummer bei einem Signal, -1 bei Zeitüberschreitung.
    std::string ausgabe;     ///< stdout.
    std::string fehler;      ///< stderr.
};

/**
 * @brief Führt ein Programm aus.
 * @param befehl Programm und Argumente.
 * @param ordner Arbeitsverzeichnis.
 * @param eingabe Datei für stdin.
 * @param protokoll Ordner für die umgeleiteten Ausgaben.
 * @return Exit-Code und Ausgaben.
 */
Prozessergebnis fuehreAus(const std::vector<std::string>& befehl, const fs::path& ordner, const fs::path& eingabe,
                          const fs::path& protokoll) {
    const fs::path ausgabedatei = protokoll / "stdout";
    const fs::path fehlerdatei = protokoll / "stderr";
    const pid_t kind = fork();
    if (kind == 0) {
        const int ein = open(eingabe.c_str(), O_RDONLY);
        const int aus = open(ausgabedatei.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
        const int err = open(fehlerdatei.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (ein < 0 || aus < 0 || err < 0 || chdir(ordner.c_str()) != 0) {
            _exit(126);
        }
        dup2(ein, 0);
        dup2(aus, 1);
        dup2(err, 2);
        close(ein);
        close(aus);
        close(err);
        std::vector<char*> argumente;
        for (const std::string& argument : befehl) {
            argumente.push_back(const_cast<char*>(argument.c_str()));
        }
        argumente.push_back(nullptr);
        execv(argumente.front(), argumente.data());
        _exit(127);
    }

    Prozessergebnis ergebnis;
    const auto ende = std::chrono::steady_clock::now() + ZEITGRENZE;
    int status = 0;
    while (waitpid(kind, &status, WNOHANG) == 0) {
        if (std::chrono::steady_clock::now() > ende) {
            kill(kind, SIGKILL);
            waitpid(kind, &status, 0);
            fehlschlag("Zeitüberschreitung: " + befehl.front());
            return ergebnis;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    ergebnis.exitCode = WIFEXITED(status) ? WEXITSTATUS(status) : 1000 + WTERMSIG(status);
    ergebnis.ausgabe = lies(ausgabedatei).value_or("");
    ergebnis.fehler = lies(fehlerdatei).value_or("");
    return ergebnis;
}

/** @brief Meldungsname mit der Vorlage als regulärem Ausdruck. */
struct Vorlage {
    std::string name;      ///< Name des Makros.
    std::regex muster;     ///< Passt auf die ganze Meldung.
};

/**
 * @brief Liest alle Kompilermeldungen aus Fehlermeldungen.hpp.
 * @param pfad Pfad der Datei.
 * @return Vorlagen; jeder Platzhalter passt auf beliebigen Text.
 */
std::vector<Vorlage> liesVorlagen(const fs::path& pfad) {
    std::vector<Vorlage> ergebnis;
    const std::regex definition(R"re(#define (\w+) "(.*)")re");
    std::istringstream strom(lies(pfad).value_or(""));
    for (std::string zeile; std::getline(strom, zeile);) {
        std::smatch teile;
        if (!std::regex_match(zeile, teile, definition)) {
            continue;
        }
        const std::string text = teile[2];
        std::string muster;
        for (std::size_t i = 0; i < text.size(); ++i) {
            const std::size_t zu = text[i] == '<' ? text.find('>', i) : std::string::npos;
            if (zu != std::string::npos) {
                muster += "[^]*";
                i = zu;
            } else if (text[i] == '\\' && i + 1 < text.size()) {
                ++i;
                muster += text[i] == '\\' ? "\\\\" : std::string(1, text[i]);
            } else if (std::string_view("^$.*+?()[]{}|").find(text[i]) != std::string_view::npos) {
                muster += '\\';
                muster += text[i];
            } else {
                muster += text[i];
            }
        }
        ergebnis.push_back({teile[1], std::regex(muster)});
    }
    return ergebnis;
}

/** @brief Vergleicht mit einem Muster, in dem "*" für beliebigen Text steht. @param muster Muster. @param text Text. @return true bei Übereinstimmung. */
bool passt(std::string_view muster, std::string_view text) {
    if (muster.empty()) {
        return text.empty();
    }
    if (muster.front() == '*') {
        return passt(muster.substr(1), text) || (!text.empty() && passt(muster, text.substr(1)));
    }
    return !text.empty() && muster.front() == text.front() && passt(muster.substr(1), text.substr(1));
}

/**
 * @brief Prüft eine Kompilermeldung gegen eine erwartete Zeile.
 * @param erwartet "<Datei>:<Zeile>:<Spalte>: <NAME>" oder "<NAME>"; "*" ist erlaubt.
 * @param meldung Ausgegebene Zeile.
 * @param vorlagen Alle Vorlagen.
 * @return true bei Übereinstimmung.
 */
bool entspricht(const std::string& erwartet, const std::string& meldung, const std::vector<Vorlage>& vorlagen) {
    const std::size_t trenner = erwartet.rfind(": ");
    const std::string name = trenner == std::string::npos ? erwartet : erwartet.substr(trenner + 2);
    if (trenner != std::string::npos) {
        const std::size_t anfang = meldung.find("]: ");
        if (anfang == std::string::npos) {
            return false;
        }
        const std::size_t ende = meldung.find(": ", anfang + 3);
        if (ende == std::string::npos ||
            !passt(erwartet.substr(0, trenner), meldung.substr(anfang + 3, ende - anfang - 3))) {
            return false;
        }
    }
    for (const Vorlage& vorlage : vorlagen) {
        if (passt(name, vorlage.name) && std::regex_match(meldung, vorlage.muster)) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Vergleicht alle Kompilermeldungen ohne Beachtung der Reihenfolge.
 * @param erwartet Erwartete Zeilen.
 * @param meldungen Ausgegebene Zeilen.
 * @param vorlagen Alle Vorlagen.
 */
void vergleicheMeldungen(std::vector<std::string> erwartet, const std::vector<std::string>& meldungen,
                         const std::vector<Vorlage>& vorlagen) {
    for (const std::string& meldung : meldungen) {
        bool gefunden = false;
        for (auto it = erwartet.begin(); it != erwartet.end(); ++it) {
            if (entspricht(*it, meldung, vorlagen)) {
                erwartet.erase(it);
                gefunden = true;
                break;
            }
        }
        if (!gefunden) {
            fehlschlag("unerwartete Meldung: " + meldung);
        }
    }
    for (const std::string& rest : erwartet) {
        fehlschlag("fehlende Meldung: " + rest);
    }
}

/** @brief Vergleicht zwei Texte byte-genau. @param was Bezeichnung. @param erwartet Erwarteter Text. @param ist Tatsächlicher Text. */
void vergleicheText(const std::string& was, const std::string& erwartet, const std::string& ist) {
    if (erwartet != ist) {
        fehlschlag(was + "\n--- erwartet ---\n" + erwartet + "--- ist ---\n" + ist + "---");
    }
}

/** @brief Ein Testfall mit seinen Begleitdateien. */
class Testfall {
public:
    /** @brief Legt den Testfall an. @param pfad Pfad ohne Endung oder Ordner. */
    explicit Testfall(fs::path pfad)
        : istOrdner_(fs::is_directory(pfad)), pfad_(std::move(pfad)),
          basis_(istOrdner_ ? (pfad_ / "erwartet").string() : pfad_.string()) {}

    /** @brief Liest eine Begleitdatei. @param endung Endung ohne Punkt. @return Inhalt oder nullopt. */
    std::optional<std::string> begleitdatei(const std::string& endung) const { return lies(basis_ + "." + endung); }

    /** @brief Liefert alle Begleitdateien "datei.<Name>". @return Name und erwarteter Inhalt. */
    std::map<std::string, std::string> erwarteteDateien() const {
        std::map<std::string, std::string> ergebnis;
        const std::string anfang = fs::path(basis_).filename().string() + ".datei.";
        for (const auto& eintrag : fs::directory_iterator(fs::path(basis_).parent_path())) {
            const std::string name = eintrag.path().filename().string();
            if (name.starts_with(anfang)) {
                ergebnis[name.substr(anfang.size())] = lies(eintrag.path()).value_or("");
            }
        }
        return ergebnis;
    }

    /**
     * @brief Kopiert die Quelldateien in den Arbeitsordner.
     * @param ziel Arbeitsordner.
     * @return Argumente für den Kompiler: Inhalt von "erwartet.aufruf" oder der Name des Hauptprogramms.
     */
    std::vector<std::string> bereiteVor(const fs::path& ziel) const {
        if (!istOrdner_) {
            const std::string name = pfad_.filename().string() + ".deu";
            fs::copy_file(pfad_.string() + ".deu", ziel / name);
            return {name};
        }
        fs::copy(pfad_, ziel, fs::copy_options::recursive);
        std::vector<std::string> argumente;
        std::istringstream aufruf(begleitdatei("aufruf").value_or("Hauptprogramm.deu"));
        for (std::string argument; aufruf >> argument;) {
            argumente.push_back(argument);
        }
        return argumente;
    }

private:
    bool istOrdner_;
    fs::path pfad_;
    std::string basis_;
};

/**
 * @brief Führt das erzeugte Programm aus und prüft alles, was es hinterlässt.
 * @param fall Testfall.
 * @param programm Erzeugtes Programm.
 * @param arbeit Arbeitsordner.
 */
void pruefeProgramm(const Testfall& fall, const fs::path& programm, const fs::path& arbeit) {
    fs::path eingabe = "/dev/null";
    if (const auto inhalt = fall.begleitdatei("eingabe")) {
        eingabe = arbeit / "eingabe.txt";
        std::ofstream(eingabe, std::ios::binary) << *inhalt;
    }
    // Anderes Arbeitsverzeichnis: Dateien müssen im Ordner des Programms liegen (REQ-SYN-06).
    const fs::path anderswo = arbeit / "anderswo";
    fs::create_directory(anderswo);
    const Prozessergebnis lauf = fuehreAus({programm.string()}, anderswo, eingabe, arbeit);

    const int exitCode = alsZahl(fall.begleitdatei("exitcode").value_or("0"));
    if (lauf.exitCode != exitCode) {
        fehlschlag("Exit-Code des Programms: erwartet " + std::to_string(exitCode) + ", ist " +
                   std::to_string(lauf.exitCode));
    }
    if (const auto muster = fall.begleitdatei("muster")) {
        const std::string ausdruck = muster->substr(0, muster->find('\n'));
        if (!std::regex_match(lauf.ausgabe, std::regex(ausdruck))) {
            fehlschlag("stdout passt nicht zu " + ausdruck + ":\n" + lauf.ausgabe);
        }
    } else {
        vergleicheText("stdout des Programms", fall.begleitdatei("ausgabe").value_or(""), lauf.ausgabe);
    }
    vergleicheText("stderr des Programms", fall.begleitdatei("fehlerausgabe").value_or(""), lauf.fehler);
    for (const auto& [name, inhalt] : fall.erwarteteDateien()) {
        vergleicheText("Datei " + name, inhalt, lies(arbeit / name).value_or("(fehlt)\n"));
    }
    if (!fs::is_empty(anderswo)) {
        fehlschlag("Das Programm hat Dateien im Arbeitsverzeichnis statt in seinem Ordner angelegt.");
    }
}

} // namespace

/**
 * @brief Führt einen Testfall aus.
 * @param argc 5.
 * @param argv Kompiler, Fehlermeldungen.hpp, Testfall, Arbeitsordner (wird neu angelegt).
 * @return 0 bei Erfolg, sonst 1.
 */
int main(int argc, char** argv) {
    if (argc != 5) {
        std::cerr << "Aufruf: Testlauf <Kompiler> <Fehlermeldungen.hpp> <Testfall> <Arbeitsordner>\n";
        return 1;
    }
    const std::vector<Vorlage> vorlagen = liesVorlagen(argv[2]);
    const Testfall fall{fs::path(argv[3])};
    const fs::path arbeit = fs::absolute(argv[4]);
    fs::remove_all(arbeit);
    fs::create_directories(arbeit);

    const std::vector<std::string> argumente = fall.bereiteVor(arbeit);
    std::vector<std::string> befehl{fs::absolute(argv[1]).string()};
    befehl.insert(befehl.end(), argumente.begin(), argumente.end());
    befehl.insert(befehl.end(), {"--Name", "Testprogramm", "--Ziel", "."});
    const Prozessergebnis kompiler = fuehreAus(befehl, arbeit, "/dev/null", arbeit);

    const std::vector<std::string> erwartet = zeilen(fall.begleitdatei("fehler").value_or(""));
    vergleicheMeldungen(erwartet, zeilen(kompiler.ausgabe + kompiler.fehler), vorlagen);

    const fs::path programm = arbeit / "Testprogramm";
    const int exitCode = alsZahl(fall.begleitdatei("kompilercode").value_or("0"));
    if (kompiler.exitCode != exitCode) {
        fehlschlag("Exit-Code des Kompilers: erwartet " + std::to_string(exitCode) + ", ist " +
                   std::to_string(kompiler.exitCode));
    }
    if (exitCode != 0) {
        if (fs::exists(programm)) {
            fehlschlag("Trotz Fehler wurde ein Programm erzeugt.");
        }
    } else if (!fs::exists(programm)) {
        fehlschlag("Es wurde kein Programm erzeugt.");
    } else if (!fall.begleitdatei("nurbau")) {
        pruefeProgramm(fall, programm, arbeit);
    }

    if (fehlschlaege == 0) {
        fs::remove_all(arbeit);
        std::cout << "bestanden\n";
        return 0;
    }
    std::cout << "Arbeitsordner: " << arbeit.string() << "\n";
    return 1;
}

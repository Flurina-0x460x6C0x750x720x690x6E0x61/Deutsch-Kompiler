#ifndef LAUFZEITHILFEN_HPP
#define LAUFZEITHILFEN_HPP
/**
 * @file LaufzeitHilfen.hpp
 * @brief Gemeinsame Hilfen der Unit-Tests für die Laufzeitbibliothek.
 *
 * Jeder Fall läuft in einem eigenen Kindprozess mit umgeleiteten Kanälen.
 * Ein Laufzeitfehler oder Absturz beendet so nur diesen Fall. Ergebnisse
 * schickt das Kind mit melde() an den Testfall, der sie prüft.
 *
 * Slots stehen in den Tests immer auf dem Stapel oder in globalen Variablen,
 * weil der Garbage Collector nur dort nach Objektzeigern sucht (Laufzeit.hpp).
 */
#include <signal.h>
#include <sys/mman.h>
#include <sys/auxv.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <unistd.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

#include "TestRahmen.hpp"
#include "../../../include/deutsch/diagnose/Fehlercodes.hpp"
#include "../../../include/deutsch/diagnose/Fehlermeldungen.hpp"
#include "deutsch_laufzeit/Laufzeit.hpp"

namespace lz {

/** @brief Ein Slot der Laufzeit: 32 Bytes, Ausrichtung 8. */
struct alignas(8) Slot { std::uint64_t w[4] = {0, 0, 0, 0}; };
static_assert(sizeof(Slot) == 32);

inline constexpr std::int64_t G = static_cast<std::int64_t>(deu::Wertart::GANZZAHL);
inline constexpr std::int64_t K = static_cast<std::int64_t>(deu::Wertart::KOMMAZAHL);
inline constexpr std::int64_t T = static_cast<std::int64_t>(deu::Wertart::TEXT);
inline constexpr std::int64_t PLUS = static_cast<std::int64_t>(deu::Rechenart::SUMME);
inline constexpr std::int64_t MINUS = static_cast<std::int64_t>(deu::Rechenart::DIFFERENZ);
inline constexpr std::int64_t MAL = static_cast<std::int64_t>(deu::Rechenart::PRODUKT);
inline constexpr std::int64_t DURCH = static_cast<std::int64_t>(deu::Rechenart::QUOTIENT);
inline constexpr std::int64_t ALLE_WARNUNGEN = DEU_WARNE_LINKS | DEU_WARNE_RECHTS | DEU_WARNE_RUNDUNG;

/** @brief Größte Ganzzahl (2^128 - 1). */
inline constexpr const char* GROESSTE = "340282366920938463463374607431768211455";
/** @brief Kleinste Ganzzahl (-2^128). */
inline constexpr const char* KLEINSTE = "-340282366920938463463374607431768211456";

/** @brief Legt eine Zahl in einen Slot. @param zahl Ganzzahl oder Kommazahl. @return Slot. */
template <class Zahl> Slot alsSlot(const Zahl& zahl) {
    static_assert(sizeof(Zahl) == sizeof(Slot));
    Slot s;
    std::memcpy(&s, &zahl, sizeof s);
    return s;
}

/** @brief Erzeugt eine Ganzzahl. @param wert Wert. @return Slot. */
inline Slot ganz(std::int64_t wert) { return alsSlot(deu::ganzzahlAus(wert)); }

/** @brief Erzeugt eine beliebig große Ganzzahl. @param ziffern Zahl-Literal. @return Slot. */
inline Slot ganzAus(const std::string& ziffern) {
    deu::Ganzzahl zahl{};
    if (deu::liesGanzzahl(zahl, ziffern.data(), ziffern.size()) != deu::Zahlstatus::OK) {
        std::fprintf(stderr, "Testfehler: keine Ganzzahl: %s\n", ziffern.c_str());
        std::abort();
    }
    return alsSlot(zahl);
}

/** @brief Liest eine Kommazahl. @param ziffern Zahl-Literal. @return Kommazahl. */
inline deu::Kommazahl kommazahl(const std::string& ziffern) {
    deu::Kommazahl zahl{};
    if (deu::liesKommazahl(zahl, ziffern.data(), ziffern.size()) != deu::Zahlstatus::OK) {
        std::fprintf(stderr, "Testfehler: keine Kommazahl: %s\n", ziffern.c_str());
        std::abort();
    }
    return zahl;
}

/** @brief Erzeugt eine Kommazahl. @param ziffern Zahl-Literal. @return Slot. */
inline Slot komma(const std::string& ziffern) { return alsSlot(kommazahl(ziffern)); }

/** @brief Erzeugt ein Textobjekt wie ein Literal des Kompilers, außerhalb des Garbage Collectors. @param inhalt Bytes. @return Slot. */
inline Slot text(const std::string& inhalt) {
    static std::deque<std::vector<std::int64_t>> texte;
    auto& speicher = texte.emplace_back(2 + inhalt.size() / 8 + 1);
    speicher[0] = static_cast<std::int64_t>(inhalt.size());
    std::memcpy(speicher.data() + 1, inhalt.data(), inhalt.size());
    Slot s;
    const void* zeiger = speicher.data();
    std::memcpy(&s, &zeiger, sizeof zeiger);
    return s;
}

/** @brief Liefert den Objektzeiger eines Slots. @param s Slot mit Text, Liste, Array oder Struktur. @return Objektzeiger. */
inline const char* objekt(const Slot& s) {
    const char* zeiger = nullptr;
    std::memcpy(&zeiger, &s, sizeof zeiger);
    return zeiger;
}

/** @brief Liest den Inhalt eines Texts. @param s Slot mit einem Text. @return Bytes. */
inline std::string inhalt(const Slot& s) {
    const char* zeiger = objekt(s);
    std::int64_t laenge = 0;
    std::memcpy(&laenge, zeiger, sizeof laenge);
    return std::string(zeiger + offsetof(DeuText, bytes), static_cast<std::size_t>(laenge));
}

/** @brief Stellt einen Wert als Text dar. @param s Slot. @param art Art. @return Dezimaldarstellung bzw. Textinhalt. */
inline std::string zeigeWert(const Slot& s, std::int64_t art) {
    if (art == T) return inhalt(s);
    if (art == G) {
        deu::Ganzzahl zahl{};
        std::memcpy(&zahl, &s, sizeof zahl);
        char puffer[deu::GANZZAHL_TEXT_MAX];
        return std::string(puffer, deu::schreibe(puffer, zahl));
    }
    deu::Kommazahl zahl{};
    std::memcpy(&zahl, &s, sizeof zahl);
    std::string puffer(deu::KOMMAZAHL_TEXT_MAX, '\0');
    puffer.resize(deu::schreibe(puffer.data(), zahl));
    return puffer;
}

/** @brief Ein Wert mit seiner Art. */
struct Wert {
    Slot slot;            ///< Inhalt.
    std::int64_t art;     ///< Art.
    std::string name;     ///< Darstellung in Fehlschlägen.
};

/** @brief Erzeugt einen Ganzzahlwert. @param z Zahl-Literal. @return Wert. */
inline Wert g(const std::string& z) { return {ganzAus(z), G, z}; }
/** @brief Erzeugt einen Kommazahlwert. @param z Zahl-Literal. @return Wert. */
inline Wert k(const std::string& z) { return {komma(z), K, z + "(Kommazahl)"}; }
/** @brief Erzeugt einen Textwert. @param t Inhalt. @return Wert. */
inline Wert t(const std::string& t) { return {text(t), T, "\"" + t + "\""}; }

/** @brief Ersetzt Platzhalter eines Meldungstexts. @param meldung Text. @param werte Paare aus Platzhalter und Wert. @return Fertiger Text. */
inline std::string setzeEin(std::string meldung, std::initializer_list<std::pair<std::string, std::string>> werte) {
    for (const auto& [platzhalter, wert] : werte) {
        const auto stelle = meldung.find(platzhalter);
        if (stelle != std::string::npos) meldung.replace(stelle, platzhalter.size(), wert);
    }
    return meldung;
}

/** @brief Was ein Kindprozess hinterlassen hat. */
struct Ergebnis {
    int code = -1;        ///< Exit-Code; bei einem Signal 1000 + Signalnummer.
    std::string aus;      ///< stdout.
    std::string err;      ///< stderr.
    std::string werte;    ///< Mit melde() geschickte Werte.
};

/** @brief Liefert den Kanal für melde(). @return Dateideskriptor (veränderbar). */
inline int& meldekanal() { static int fd = -1; return fd; }

/** @brief Liefert den Pfad, der als Programmpfad gilt. @return Pfad (veränderbar). */
inline std::string& programmpfad() { static std::string pfad = "/tmp/programm"; return pfad; }

/** @brief Schreibt alle Bytes. @param fd Dateideskriptor. @param bytes Inhalt. */
inline void schreibeAlles(int fd, const std::string& bytes) {
    std::size_t fertig = 0;
    while (fertig < bytes.size()) {
        const ssize_t n = ::write(fd, bytes.data() + fertig, bytes.size() - fertig);
        if (n <= 0) std::abort();
        fertig += static_cast<std::size_t>(n);
    }
}

/** @brief Schickt im Kindprozess einen Wert an den Testfall. @param wert Wert. */
inline void melde(const std::string& wert) { schreibeAlles(meldekanal(), wert); }

/** @brief Liest eine anonyme Datei ab dem Anfang und schließt sie. @param fd Dateideskriptor. @return Inhalt. */
inline std::string holeUndSchliesse(int fd) {
    std::string alles;
    char puffer[65536];
    ::lseek(fd, 0, SEEK_SET);
    for (ssize_t n; (n = ::read(fd, puffer, sizeof puffer)) > 0;) alles.append(puffer, static_cast<std::size_t>(n));
    ::close(fd);
    return alles;
}

/** @brief Adresse oberhalb aller Stapelrahmen; der Kernel legt dort die Zufallsbytes für AT_RANDOM ab. @return Adresse, nie nullptr. */
inline const void* stapelanfang() {
    return reinterpret_cast<const void*>(::getauxval(AT_RANDOM));
}

/** @brief Hauptteil des Kindprozesses: bereitet die Laufzeit vor, führt den Fall aus und beendet das Programm. @param funktion Fall. */
[[noreturn]] inline void fuehreKindAus(const std::function<void()>& funktion) {
    deu_initialisiere(stapelanfang(), programmpfad().c_str());
    funktion();
    deu_programmende();
}

/** @brief Wartet auf einen Kindprozess. @param kind Prozessnummer. @return Exit-Code oder 1000 + Signalnummer. */
inline int warteAuf(pid_t kind) {
    int status = 0;
    ::waitpid(kind, &status, 0);
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1000 + WTERMSIG(status);
}

/** @brief Einstellungen für einen Kindprozess. */
struct Kanaele {
    std::string eingabe{};         ///< Inhalt von stdin über eine Pipe (höchstens 64 KiB), danach Dateiende.
    int eingabeFd = -1;            ///< Falls gesetzt: Deskriptor für stdin statt der Pipe.
    bool zusammen = false;         ///< stdout und stderr in dieselbe Datei (Ergebnis in aus).
    unsigned hoechstens = 60;      ///< Zeitgrenze in Sekunden.
};

/** @brief Führt einen Fall in einem Kindprozess aus. @param funktion Fall. @param kanaele Einstellungen. @return Ergebnis. */
inline Ergebnis imKind(const std::function<void()>& funktion, const Kanaele& kanaele = {}) {
    std::fflush(nullptr);
    const int aus = ::memfd_create("aus", 0);
    const int err = ::memfd_create("err", 0);
    const int werte = ::memfd_create("werte", 0);
    int rohr[2] = {-1, -1};
    if (aus < 0 || err < 0 || werte < 0 || ::pipe(rohr) != 0) std::abort();
    schreibeAlles(rohr[1], kanaele.eingabe);
    ::close(rohr[1]);
    const pid_t kind = ::fork();
    if (kind < 0) std::abort();
    if (kind == 0) {
        ::alarm(kanaele.hoechstens);
        ::dup2(kanaele.eingabeFd >= 0 ? kanaele.eingabeFd : rohr[0], 0);
        ::dup2(aus, 1);
        ::dup2(kanaele.zusammen ? aus : err, 2);
        meldekanal() = werte;
        fuehreKindAus(funktion);
    }
    ::close(rohr[0]);
    Ergebnis e;
    e.code = warteAuf(kind);
    e.aus = holeUndSchliesse(aus);
    e.err = holeUndSchliesse(err);
    e.werte = holeUndSchliesse(werte);
    return e;
}

/** @brief Kürzt lange Texte für die Anzeige. @param s Text. @return Höchstens 1500 Bytes. */
inline std::string kurz(const std::string& s) { return s.size() <= 1500 ? s : s.substr(0, 1500) + "…"; }

/** @brief Vergleicht mit Angabe des Falls. @param fall Beschreibung. @param erwartet Erwartet. @param ist Erhalten. @param zeile Zeile des Aufrufs. @param datei Datei des Aufrufs. */
inline void pruefeFall(const std::string& fall, const std::string& erwartet, const std::string& ist,
                       int zeile = __builtin_LINE(), const char* datei = __builtin_FILE()) {
    if (erwartet != ist)
        deutsch::test::fehlschlag(datei, zeile, fall + "\n      erwartet: [" + kurz(erwartet) + "]\n      ist:      [" + kurz(ist) + "]");
}

/** @brief Prüft einen fehlerfreien Lauf: Exit-Code 0, gemeldete Werte und stderr. @param fall Beschreibung. @param e Ergebnis. @param werte Erwartete Werte. @param err Erwartete Warnung ohne Zeilenumbruch. @param zeile Zeile des Aufrufs. @param datei Datei des Aufrufs. */
inline void pruefeLauf(const std::string& fall, const Ergebnis& e, const std::string& werte, const std::string& err = "",
                       int zeile = __builtin_LINE(), const char* datei = __builtin_FILE()) {
    pruefeFall(fall + " (Exit-Code)", "0", std::to_string(e.code), zeile, datei);
    pruefeFall(fall + " (Wert)", werte, e.werte, zeile, datei);
    pruefeFall(fall + " (stderr)", err.empty() ? "" : err + "\n", e.err, zeile, datei);
}

/** @brief Prüft einen Lauf, der mit einem Laufzeitfehler endet. @param fall Beschreibung. @param e Ergebnis. @param code Exit-Code. @param meldung Meldung ohne Zeilenumbruch. @param zeile Zeile des Aufrufs. @param datei Datei des Aufrufs. */
inline void pruefeFehler(const std::string& fall, const Ergebnis& e, int code, const std::string& meldung,
                         int zeile = __builtin_LINE(), const char* datei = __builtin_FILE()) {
    pruefeFall(fall + " (Exit-Code)", std::to_string(code), std::to_string(e.code), zeile, datei);
    pruefeFall(fall + " (stderr)", meldung + "\n", e.err, zeile, datei);
    pruefeFall(fall + " (nach dem Fehler)", "", e.werte, zeile, datei);
}

/** @brief Prüft eine Meldung, deren Platzhalterwert die Dokumentation offen lässt. @param fall Beschreibung. @param e Ergebnis. @param code Exit-Code. @param meldung Meldung mit genau einem Platzhalter. @param platzhalter Platzhalter. @param ende Text, mit dem der eingesetzte Wert endet. @param zeile Zeile des Aufrufs. @param datei Datei des Aufrufs. */
inline void pruefeFehlerOffen(const std::string& fall, const Ergebnis& e, int code, const std::string& meldung,
                              const std::string& platzhalter, const std::string& ende = "",
                              int zeile = __builtin_LINE(), const char* datei = __builtin_FILE()) {
    const auto stelle = meldung.find(platzhalter);
    const std::string vorne = meldung.substr(0, stelle);
    const std::string hinten = ende + meldung.substr(stelle + platzhalter.size()) + "\n";
    pruefeFall(fall + " (Exit-Code)", std::to_string(code), std::to_string(e.code), zeile, datei);
    if (!e.err.starts_with(vorne) || !e.err.ends_with(hinten))
        pruefeFall(fall + " (stderr)", vorne + "…" + hinten, e.err, zeile, datei);
    pruefeFall(fall + " (nach dem Fehler)", "", e.werte, zeile, datei);
}

/** @brief Legt eine Liste an. @param ziel Slot der Liste (auf dem Stapel oder global). @param art Elementart. @param werte Elemente. */
inline void fuelleListe(Slot& ziel, std::int64_t art, std::initializer_list<Slot> werte) {
    deu_liste_neu(&ziel, art);
    for (const Slot& wert : werte) deu_liste_anhaengen(&ziel, &wert);
}

/** @brief Liefert eine Liste als Text. @param liste Slot der Liste. @return Darstellung nach REQ-SYN-13. */
inline std::string listentext(const Slot& liste) {
    Slot ziel;
    deu_liste_als_text(&ziel, &liste);
    return inhalt(ziel);
}

/** @brief Liefert ein Array als Text. @param array Slot des Arrays. @return Darstellung wie bei einer Liste. */
inline std::string arraytext(const Slot& array) {
    Slot ziel;
    deu_array_als_text(&ziel, &array);
    return inhalt(ziel);
}

/** @brief Eigener Ordner für Testdateien, der am Ende des Testprogramms gelöscht wird. */
class Ordner {
public:
    /** @brief Legt den Ordner an. */
    Ordner() {
        std::string muster = (std::filesystem::temp_directory_path() / "deu_laufzeit_XXXXXX").string();
        if (::mkdtemp(muster.data()) == nullptr) std::abort();
        pfad_ = muster;
    }
    Ordner(const Ordner&) = delete;
    Ordner& operator=(const Ordner&) = delete;
    /** @brief Löscht den Ordner. */
    ~Ordner() {
        std::error_code fehler;
        std::filesystem::remove_all(pfad_, fehler);
    }
    /** @brief Liefert einen Pfad im Ordner. @param name Relativer Name. @return Absoluter Pfad. */
    std::string operator/(const std::string& name) const { return (pfad_ / name).string(); }

private:
    std::filesystem::path pfad_;    ///< Absoluter Pfad.
};

/** @brief Schreibt eine Testdatei. @param pfad Pfad. @param bytes Inhalt. */
inline void legeDateiAn(const std::string& pfad, const std::string& bytes) {
    std::ofstream aus(pfad, std::ios::binary | std::ios::trunc);
    aus.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

/** @brief Liest eine Testdatei. @param pfad Pfad. @return Inhalt oder "<fehlt>". */
inline std::string dateiinhalt(const std::string& pfad) {
    std::ifstream ein(pfad, std::ios::binary);
    if (!ein) return "<fehlt>";
    return std::string(std::istreambuf_iterator<char>(ein), {});
}

} // namespace lz
#endif // LAUFZEITHILFEN_HPP

/**
 * @file ElfLinker.cpp
 * @brief Archiv und Objektdateien lesen, Symbole auflösen, ELF-Programm schreiben.
 */
#include "ElfLinker.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <map>
#include <optional>
#include <stdexcept>

namespace deutsch::codegen {
namespace {

constexpr std::uint64_t LADEADRESSE = 0x400000;
constexpr std::uint64_t SEITENGROESSE = 4096;
constexpr std::uint64_t KOPFGROESSE = 64;
constexpr std::uint64_t PROGRAMMKOPFGROESSE = 56;

// Benötigte Werte der ELF-Spezifikation.
constexpr std::uint16_t ET_REL_WERT = 1;
constexpr std::uint16_t ET_EXEC_WERT = 2;
constexpr std::uint16_t EM_X86_64_WERT = 62;
constexpr std::uint32_t SHT_PROGBITS_WERT = 1;
constexpr std::uint32_t SHT_SYMTAB_WERT = 2;
constexpr std::uint32_t SHT_RELA_WERT = 4;
constexpr std::uint32_t SHT_NOTE_WERT = 7;
constexpr std::uint32_t SHT_NOBITS_WERT = 8;
constexpr std::uint32_t SHT_REL_WERT = 9;
constexpr std::uint32_t SHT_INIT_ARRAY_WERT = 14;
constexpr std::uint32_t SHT_FINI_ARRAY_WERT = 15;
constexpr std::uint32_t SHT_X86_64_UNWIND_WERT = 0x70000001;
constexpr std::uint64_t SHF_WRITE_WERT = 1;
constexpr std::uint64_t SHF_ALLOC_WERT = 2;
constexpr std::uint64_t SHF_EXECINSTR_WERT = 4;
constexpr std::uint64_t SHF_TLS_WERT = 0x400;
constexpr std::uint16_t SHN_ABS_WERT = 0xFFF1;
constexpr std::uint16_t SHN_COMMON_WERT = 0xFFF2;
constexpr std::uint16_t SHN_LORESERVE_WERT = 0xFF00;
constexpr std::uint32_t PT_LOAD_WERT = 1;
constexpr std::uint32_t PT_GNU_STACK_WERT = 0x6474E551;
constexpr std::uint32_t PF_X_WERT = 1;
constexpr std::uint32_t PF_W_WERT = 2;
constexpr std::uint32_t PF_R_WERT = 4;

/** @brief Meldet einen Fehler beim Linken. @param text Beschreibung. */
[[noreturn]] void abbruch(const std::string& text) { throw std::runtime_error("Linker: " + text); }

/** @brief Liefert einen Teil einer Datei. @param bytes Datei. @param anfang Versatz. @param laenge Länge. @return Teil. @throws std::runtime_error außerhalb der Datei. */
std::string_view teil(std::string_view bytes, std::uint64_t anfang, std::uint64_t laenge) {
    if (anfang > bytes.size() || laenge > bytes.size() - anfang) abbruch("Datei ist beschädigt");
    return bytes.substr(anfang, laenge);
}

/** @brief Liest eine vorzeichenlose Zahl (Little-Endian). @tparam T Zahltyp. @param bytes Datei. @param stelle Versatz. @return Zahl. */
template <class T> T lies(std::string_view bytes, std::uint64_t stelle) {
    T wert{};
    std::memcpy(&wert, teil(bytes, stelle, sizeof(T)).data(), sizeof(T));
    return wert;
}

/** @brief Liest einen mit Nullbyte beendeten Namen. @param tabelle Namenstabelle. @param stelle Versatz. @return Name. */
std::string liesName(std::string_view tabelle, std::uint64_t stelle) {
    if (stelle >= tabelle.size()) abbruch("Datei ist beschädigt");
    const std::string_view rest = tabelle.substr(stelle);
    return std::string(rest.substr(0, rest.find('\0')));
}

/** @brief Rundet auf ein Vielfaches auf. @param wert Zahl. @param ausrichtung Zweierpotenz. @return Aufgerundete Zahl. */
std::uint64_t aufrunden(std::uint64_t wert, std::uint64_t ausrichtung) { return (wert + ausrichtung - 1) & ~(ausrichtung - 1); }

/** @brief Schreibt eine Zahl an eine Stelle. @tparam T Zahltyp. @param ziel Bytes. @param stelle Versatz. @param wert Zahl. */
template <class T> void setze(std::string& ziel, std::uint64_t stelle, T wert) {
    if (stelle > ziel.size() || sizeof(T) > ziel.size() - stelle) abbruch("Relokation außerhalb des Abschnitts");
    std::memcpy(ziel.data() + stelle, &wert, sizeof(T));
}

/** @brief Abschnittskopf einer ELF-Datei. */
struct Kopf {
    std::uint32_t name;          ///< Versatz in der Namenstabelle.
    std::uint32_t art;           ///< sh_type.
    std::uint64_t merkmale;      ///< sh_flags.
    std::uint64_t versatz;       ///< sh_offset.
    std::uint64_t groesse;       ///< sh_size.
    std::uint32_t verweis;       ///< sh_link.
    std::uint32_t info;          ///< sh_info.
    std::uint64_t ausrichtung;   ///< sh_addralign.
};

/** @brief Liest einen Abschnittskopf. @param bytes Datei. @param stelle Versatz. @return Kopf. */
Kopf liesKopf(std::string_view bytes, std::uint64_t stelle) {
    return {lies<std::uint32_t>(bytes, stelle),      lies<std::uint32_t>(bytes, stelle + 4),
            lies<std::uint64_t>(bytes, stelle + 8),  lies<std::uint64_t>(bytes, stelle + 24),
            lies<std::uint64_t>(bytes, stelle + 32), lies<std::uint32_t>(bytes, stelle + 40),
            lies<std::uint32_t>(bytes, stelle + 44), lies<std::uint64_t>(bytes, stelle + 48)};
}

/** @brief Übernimmt einen geladenen Abschnitt. @param bytes Datei. @param kopf Abschnittskopf. @param name Name für Fehlertexte. @return Abschnitt oder nullopt, wenn er nicht ins Programm gehört. */
std::optional<Abschnitt> liesAbschnitt(std::string_view bytes, const Kopf& kopf, const std::string& name) {
    if ((kopf.merkmale & SHF_ALLOC_WERT) == 0) return std::nullopt;
    // Hinweise und Entwindungstabellen werden zur Laufzeit nicht gebraucht.
    if (kopf.art == SHT_NOTE_WERT || kopf.art == SHT_X86_64_UNWIND_WERT || name == ".eh_frame") return std::nullopt;
    if ((kopf.merkmale & SHF_TLS_WERT) != 0 || kopf.art == SHT_INIT_ARRAY_WERT || kopf.art == SHT_FINI_ARRAY_WERT ||
        (kopf.art != SHT_PROGBITS_WERT && kopf.art != SHT_NOBITS_WERT) || name.starts_with(".ctors") || name.starts_with(".dtors")) {
        abbruch("Abschnitt " + name + " wird nicht unterstützt");
    }
    const bool schreiben = (kopf.merkmale & SHF_WRITE_WERT) != 0;
    const bool ausfuehren = (kopf.merkmale & SHF_EXECINSTR_WERT) != 0;
    if (schreiben && ausfuehren) abbruch("Abschnitt " + name + " ist schreibbar und ausführbar");
    Abschnitt a;
    a.ausrichtung = std::max<std::uint64_t>(kopf.ausrichtung, 1);
    if ((a.ausrichtung & (a.ausrichtung - 1)) != 0 || a.ausrichtung > SEITENGROESSE) abbruch("Ausrichtung von " + name);
    a.groesse = kopf.groesse;
    if (kopf.art == SHT_NOBITS_WERT) {
        a.segment = Segmentart::NULLDATEN;
    } else {
        a.segment = ausfuehren ? Segmentart::AUSFUEHREN : schreiben ? Segmentart::SCHREIBEN : Segmentart::LESEN;
        a.inhalt = std::string(teil(bytes, kopf.versatz, kopf.groesse));
    }
    return a;
}

/** @brief Verbindet Module zu einem Programm. */
class Linker {
public:
    /** @brief Nimmt ein Modul auf und trägt seine Definitionen ein. @param modul Modul. */
    void nimmAuf(Objektmodul modul) {
        const std::size_t nummer = module_.size();
        module_.push_back(std::move(modul));
        const Objektmodul& m = module_.back();
        for (std::uint32_t i = 0; i < m.symbole.size(); ++i) {
            const Symbol& s = m.symbole[i];
            if (!s.istGlobal) continue;
            if (s.ort == Symbolort::UNDEFINIERT) {
                if (!s.istSchwach && !definitionen_.contains(s.name)) offen_.push_back(s.name);
                continue;
            }
            trageEin(s, {nummer, i});
        }
    }

    /** @brief Liefert ein noch nicht definiertes, benötigtes Symbol. @return Name oder nullopt, wenn alle definiert sind. */
    std::optional<std::string> offenesSymbol() {
        while (!offen_.empty() && definitionen_.contains(offen_.back())) offen_.pop_back();
        if (offen_.empty()) return std::nullopt;
        return offen_.back();
    }

    /** @brief Legt Adressen fest, setzt Relokationen ein und schreibt die Datei. @param einsprung Name des Einsprungsymbols. @return Bytes der ELF-Datei. */
    std::string schreibe(const std::string& einsprung) {
        legeGemeinsameAn();
        ordneAn();
        std::string datei(dateigroesse_, '\0');
        for (std::size_t m = 0; m < module_.size(); ++m) {
            for (std::size_t a = 0; a < module_[m].abschnitte.size(); ++a) {
                Abschnitt& abschnitt = module_[m].abschnitte[a];
                for (const Relokation& r : abschnitt.relokationen) relociere(m, a, r);
                if (abschnitt.segment == Segmentart::NULLDATEN) continue;
                const Segment& s = segmente_[static_cast<std::size_t>(abschnitt.segment)];
                std::copy(abschnitt.inhalt.begin(), abschnitt.inhalt.end(),
                          datei.begin() + static_cast<std::ptrdiff_t>(adressen_[m][a] - s.adresse + s.versatz));
            }
        }
        const auto start = definitionen_.find(einsprung);
        if (start == definitionen_.end()) abbruch("Symbol " + einsprung + " fehlt");
        schreibeKoepfe(datei, adresseVon(start->second));
        return datei;
    }

private:
    /** @brief Verweis auf ein Symbol. */
    struct Verweis {
        std::size_t modul;       ///< Modul.
        std::uint32_t symbol;    ///< Symbol im Modul.
    };

    /** @brief Zusammenhängender Bereich der Datei. */
    struct Segment {
        std::uint64_t versatz = 0;           ///< Versatz in der Datei.
        std::uint64_t adresse = 0;           ///< Adresse im Speicher.
        std::uint64_t dateigroesse = 0;      ///< Bytes in der Datei.
        std::uint64_t speichergroesse = 0;   ///< Bytes im Speicher.
    };

    /** @brief Liefert ein Symbol. @param v Verweis. @return Symbol. */
    const Symbol& symbol(const Verweis& v) const { return module_[v.modul].symbole[v.symbol]; }

    /** @brief Trägt eine Definition ein: stark vor gemeinsam vor schwach. @param neu Symbol. @param verweis Verweis darauf. */
    void trageEin(const Symbol& neu, const Verweis& verweis) {
        const auto [stelle, eingefuegt] = definitionen_.emplace(neu.name, verweis);
        if (eingefuegt) return;
        const Symbol& alt = symbol(stelle->second);
        const int rangNeu = rang(neu);
        const int rangAlt = rang(alt);
        if (rangNeu == 2 && rangAlt == 2) abbruch("Symbol " + neu.name + " ist doppelt definiert");
        if (rangNeu > rangAlt || (rangNeu == 1 && rangAlt == 1 && neu.groesse > alt.groesse)) stelle->second = verweis;
    }

    /** @brief Bestimmt den Vorrang einer Definition. @param s Symbol. @return 2 stark, 1 gemeinsam, 0 schwach. */
    static int rang(const Symbol& s) { return s.istSchwach ? 0 : s.ort == Symbolort::GEMEINSAM ? 1 : 2; }

    /** @brief Legt für gemeinsame Symbole (COMMON) Nulldaten an. */
    void legeGemeinsameAn() {
        for (const auto& [name, v] : definitionen_) {
            Objektmodul& m = module_[v.modul];
            Symbol& s = m.symbole[v.symbol];
            if (s.ort != Symbolort::GEMEINSAM) continue;
            const std::uint64_t ausrichtung = std::max<std::uint64_t>(s.wert, 1);
            if ((ausrichtung & (ausrichtung - 1)) != 0 || ausrichtung > SEITENGROESSE) abbruch("Ausrichtung von " + name);
            m.abschnitte.push_back({Segmentart::NULLDATEN, ausrichtung, {}, s.groesse, {}});
            s.ort = Symbolort::ABSCHNITT;
            s.abschnitt = static_cast<std::uint32_t>(m.abschnitte.size() - 1);
            s.wert = 0;
        }
    }

    /** @brief Bestimmt die Adressen aller Abschnitte und die Größe der Datei. */
    void ordneAn() {
        for (const Objektmodul& m : module_) adressen_.emplace_back(m.abschnitte.size(), 0);
        std::uint64_t versatz = KOPFGROESSE + PROGRAMMKOEPFE * PROGRAMMKOPFGROESSE;
        std::uint64_t adresse = LADEADRESSE + versatz;
        for (const Segmentart art : {Segmentart::LESEN, Segmentart::AUSFUEHREN, Segmentart::SCHREIBEN}) {
            Segment& s = segmente_[static_cast<std::size_t>(art)];
            if (art == Segmentart::LESEN) {
                s = {0, LADEADRESSE, 0, 0};   // enthält auch die Köpfe der Datei
            } else {
                versatz = aufrunden(versatz, SEITENGROESSE);
                adresse = aufrunden(adresse, SEITENGROESSE);
                s = {versatz, adresse, 0, 0};
            }
            adresse = platziere(art, adresse);
            s.dateigroesse = adresse - s.adresse;
            versatz = s.versatz + s.dateigroesse;
            if (art == Segmentart::SCHREIBEN) adresse = platziere(Segmentart::NULLDATEN, adresse);
            s.speichergroesse = adresse - s.adresse;
        }
        dateigroesse_ = versatz;
    }

    /** @brief Vergibt Adressen an alle Abschnitte einer Art. @param art Segmentart. @param adresse Erste freie Adresse. @return Erste freie Adresse dahinter. */
    std::uint64_t platziere(Segmentart art, std::uint64_t adresse) {
        for (std::size_t m = 0; m < module_.size(); ++m) {
            for (std::size_t a = 0; a < module_[m].abschnitte.size(); ++a) {
                const Abschnitt& abschnitt = module_[m].abschnitte[a];
                if (abschnitt.segment != art) continue;
                adresse = aufrunden(adresse, abschnitt.ausrichtung);
                adressen_[m][a] = adresse;
                adresse += abschnitt.groesse;
            }
        }
        return adresse;
    }

    /** @brief Bestimmt die Adresse eines Symbols. @param v Verweis. @return Adresse; 0 bei undefinierten schwachen Symbolen. */
    std::uint64_t adresseVon(Verweis v) const {
        if (symbol(v).istGlobal) {
            const auto stelle = definitionen_.find(symbol(v).name);
            if (stelle != definitionen_.end()) v = stelle->second;
        }
        const Symbol& s = symbol(v);
        switch (s.ort) {
        case Symbolort::ABSCHNITT: return adressen_[v.modul][s.abschnitt] + s.wert;
        case Symbolort::ABSOLUT: return s.wert;
        case Symbolort::UNDEFINIERT:
            if (s.istSchwach) return 0;
            break;
        case Symbolort::GEMEINSAM: break;
        }
        abbruch("Symbol " + s.name + " fehlt");
    }

    /** @brief Setzt eine Relokation ein. @param m Modul. @param a Abschnitt. @param r Relokation. */
    void relociere(std::size_t m, std::size_t a, const Relokation& r) {
        if (r.symbol >= module_[m].symbole.size()) abbruch("Relokation ohne Symbol");
        std::string& inhalt = module_[m].abschnitte[a].inhalt;
        // Gerechnet wird modulo 2^64; die Bereiche werden danach geprüft.
        const std::uint64_t absolut = adresseVon({m, r.symbol}) + static_cast<std::uint64_t>(r.summand);
        const std::uint64_t relativ = absolut - (adressen_[m][a] + r.versatz);
        switch (static_cast<Relokationsart>(r.art)) {
        case Relokationsart::ABSOLUT64: setze(inhalt, r.versatz, absolut); return;
        case Relokationsart::PC64: setze(inhalt, r.versatz, relativ); return;
        case Relokationsart::PC32:
        case Relokationsart::PLT32: setze(inhalt, r.versatz, mitVorzeichen(relativ)); return;
        case Relokationsart::ABSOLUT32S: setze(inhalt, r.versatz, mitVorzeichen(absolut)); return;
        case Relokationsart::ABSOLUT32:
            if (absolut > std::numeric_limits<std::uint32_t>::max()) abbruch("Adresse passt nicht in 32 Bit");
            setze(inhalt, r.versatz, static_cast<std::uint32_t>(absolut));
            return;
        }
        abbruch("Relokation der Art " + std::to_string(r.art) + " wird nicht unterstützt");
    }

    /** @brief Kürzt eine Zahl auf 32 Bit mit Vorzeichen. @param wert Zahl im Zweierkomplement. @return Zahl. @throws std::runtime_error, wenn sie nicht passt. */
    static std::int32_t mitVorzeichen(std::uint64_t wert) {
        const std::int64_t zahl = static_cast<std::int64_t>(wert);
        if (zahl < std::numeric_limits<std::int32_t>::min() || zahl > std::numeric_limits<std::int32_t>::max()) {
            abbruch("Abstand passt nicht in 32 Bit");
        }
        return static_cast<std::int32_t>(zahl);
    }

    /** @brief Schreibt einen Programmkopf. @param datei Datei. @param nummer Nummer des Kopfs. @param art p_type. @param rechte p_flags. @param s Bereich. @param ausrichtung p_align. */
    static void schreibeProgrammkopf(std::string& datei, std::uint64_t nummer, std::uint32_t art, std::uint32_t rechte,
                                     const Segment& s, std::uint64_t ausrichtung) {
        const std::uint64_t p = KOPFGROESSE + nummer * PROGRAMMKOPFGROESSE;
        setze(datei, p, art);
        setze(datei, p + 4, rechte);
        setze(datei, p + 8, s.versatz);
        setze(datei, p + 16, s.adresse);
        setze(datei, p + 24, s.adresse);
        setze(datei, p + 32, s.dateigroesse);
        setze(datei, p + 40, s.speichergroesse);
        setze(datei, p + 48, ausrichtung);
    }

    /** @brief Schreibt den ELF-Kopf und die Programmköpfe. @param datei Datei. @param einsprung Adresse des ersten Befehls. */
    void schreibeKoepfe(std::string& datei, std::uint64_t einsprung) const {
        constexpr std::array<unsigned char, 7> KENNUNG{0x7F, 'E', 'L', 'F', 2, 1, 1};   // 64 Bit, Little-Endian, Version 1
        for (std::size_t i = 0; i < KENNUNG.size(); ++i) datei[i] = static_cast<char>(KENNUNG[i]);
        setze(datei, 16, ET_EXEC_WERT);
        setze(datei, 18, EM_X86_64_WERT);
        setze(datei, 20, std::uint32_t{1});
        setze(datei, 24, einsprung);
        setze(datei, 32, KOPFGROESSE);
        setze(datei, 52, static_cast<std::uint16_t>(KOPFGROESSE));
        setze(datei, 54, static_cast<std::uint16_t>(PROGRAMMKOPFGROESSE));
        setze(datei, 56, static_cast<std::uint16_t>(PROGRAMMKOEPFE));
        setze(datei, 58, std::uint16_t{64});   // Größe eines Abschnittskopfs; es gibt keine
        schreibeProgrammkopf(datei, 0, PT_LOAD_WERT, PF_R_WERT, segmente_[0], SEITENGROESSE);
        schreibeProgrammkopf(datei, 1, PT_LOAD_WERT, PF_R_WERT | PF_X_WERT, segmente_[1], SEITENGROESSE);
        schreibeProgrammkopf(datei, 2, PT_LOAD_WERT, PF_R_WERT | PF_W_WERT, segmente_[2], SEITENGROESSE);
        schreibeProgrammkopf(datei, 3, PT_GNU_STACK_WERT, PF_R_WERT | PF_W_WERT, {}, 16);
    }

    static constexpr std::uint64_t PROGRAMMKOEPFE = 4;

    std::vector<Objektmodul> module_;
    std::map<std::string, Verweis> definitionen_;
    std::vector<std::string> offen_;
    std::vector<std::vector<std::uint64_t>> adressen_;
    std::array<Segment, 3> segmente_{};
    std::uint64_t dateigroesse_ = 0;
};

/** @brief Liest eine mit Leerzeichen aufgefüllte Dezimalzahl eines Archivkopfs. @param text Feld. @return Zahl. */
std::uint64_t archivzahl(std::string_view text) {
    std::uint64_t wert = 0;
    bool ziffer = false;
    for (const char z : text) {
        if (z < '0' || z > '9') break;
        wert = wert * 10 + static_cast<std::uint64_t>(z - '0');
        ziffer = true;
    }
    if (!ziffer) abbruch("Archiv ist beschädigt");
    return wert;
}

} // namespace

/**
 * @brief Zerlegt ein ar-Archiv (GNU-Format, auch mit langen Namen).
 * @param archiv Bytes des Archivs; müssen länger leben als das Ergebnis.
 * @return Enthaltene Dateien ohne Symbol- und Namenstabelle.
 * @throws std::runtime_error bei einem beschädigten Archiv.
 */
std::vector<Archivteil> leseArchiv(std::string_view archiv) {
    constexpr std::string_view KENNUNG = "!<arch>\n";
    constexpr std::uint64_t TEILKOPF = 60;
    if (!archiv.starts_with(KENNUNG)) abbruch("Laufzeitbibliothek ist kein Archiv");
    std::vector<Archivteil> teile;
    std::string_view langeNamen;
    for (std::uint64_t stelle = KENNUNG.size(); stelle < archiv.size();) {
        const std::string_view kopf = teil(archiv, stelle, TEILKOPF);
        if (kopf.substr(58, 2) != "`\n") abbruch("Archiv ist beschädigt");
        const std::uint64_t groesse = archivzahl(kopf.substr(48, 10));
        const std::string_view inhalt = teil(archiv, stelle + TEILKOPF, groesse);
        stelle += TEILKOPF + groesse + groesse % 2;
        std::string name(kopf.substr(0, 16));
        name.erase(name.find_last_not_of(' ') + 1);
        if (name == "/" || name == "/SYM64/") continue;   // Symboltabelle
        if (name == "//") {
            langeNamen = inhalt;
            continue;
        }
        if (name.size() > 1 && name[0] == '/') {
            const std::uint64_t anfang = archivzahl(std::string_view(name).substr(1));
            if (anfang >= langeNamen.size()) abbruch("Archiv ist beschädigt");
            const std::string_view rest = langeNamen.substr(anfang);
            name = std::string(rest.substr(0, rest.find('\n')));
        }
        if (!name.empty() && name.back() == '/') name.pop_back();
        teile.push_back({name, inhalt});
    }
    return teile;
}

/**
 * @brief Liest eine relozierbare ELF-Datei (ET_REL, x86-64).
 * @param bytes Inhalt der Datei.
 * @return Objektmodul; nicht geladene Abschnitte, Hinweise und Entwindungstabellen fehlen.
 * @throws std::runtime_error bei einer beschädigten Datei oder nicht unterstütztem Inhalt (Thread-lokale Daten,
 *         Konstruktoren).
 */
Objektmodul leseObjektdatei(std::string_view bytes) {
    constexpr std::uint64_t ABSCHNITTSKOPF = 64;
    constexpr std::uint64_t SYMBOLEINTRAG = 24;
    constexpr std::uint64_t RELOKATIONSEINTRAG = 24;
    constexpr std::uint32_t FEHLT = std::numeric_limits<std::uint32_t>::max();
    if (bytes.size() < 64 || bytes.substr(0, 6) != std::string_view("\x7F" "ELF\x02\x01", 6) ||
        lies<std::uint16_t>(bytes, 16) != ET_REL_WERT || lies<std::uint16_t>(bytes, 18) != EM_X86_64_WERT) {
        abbruch("keine Objektdatei für x86-64");
    }
    const std::uint64_t tabelle = lies<std::uint64_t>(bytes, 40);
    std::uint64_t anzahl = lies<std::uint16_t>(bytes, 60);
    std::uint64_t namen = lies<std::uint16_t>(bytes, 62);
    if (anzahl == 0 || namen == 0xFFFF) abbruch("zu viele Abschnitte");
    teil(bytes, tabelle, anzahl * ABSCHNITTSKOPF);
    std::vector<Kopf> koepfe;
    for (std::uint64_t i = 0; i < anzahl; ++i) koepfe.push_back(liesKopf(bytes, tabelle + i * ABSCHNITTSKOPF));
    if (namen >= anzahl) abbruch("Datei ist beschädigt");
    const std::string_view abschnittsnamen = teil(bytes, koepfe[namen].versatz, koepfe[namen].groesse);

    Objektmodul modul;
    std::vector<std::uint32_t> nummern(anzahl, FEHLT);   // Abschnitt der Datei → Abschnitt des Moduls
    for (std::uint64_t i = 0; i < anzahl; ++i) {
        auto abschnitt = liesAbschnitt(bytes, koepfe[i], liesName(abschnittsnamen, koepfe[i].name));
        if (!abschnitt) continue;
        nummern[i] = static_cast<std::uint32_t>(modul.abschnitte.size());
        modul.abschnitte.push_back(std::move(*abschnitt));
    }
    for (const Kopf& k : koepfe) {
        if (k.art != SHT_SYMTAB_WERT) continue;
        const std::string_view symbole = teil(bytes, k.versatz, k.groesse);
        if (k.verweis >= anzahl) abbruch("Datei ist beschädigt");
        const std::string_view symbolnamen = teil(bytes, koepfe[k.verweis].versatz, koepfe[k.verweis].groesse);
        for (std::uint64_t s = 0; s + SYMBOLEINTRAG <= symbole.size(); s += SYMBOLEINTRAG) {
            const unsigned info = lies<std::uint8_t>(symbole, s + 4);
            const std::uint16_t abschnitt = lies<std::uint16_t>(symbole, s + 6);
            Symbol neu;
            neu.name = liesName(symbolnamen, lies<std::uint32_t>(symbole, s));
            neu.wert = lies<std::uint64_t>(symbole, s + 8);
            neu.groesse = lies<std::uint64_t>(symbole, s + 16);
            const unsigned bindung = info >> 4U;
            if (bindung > 2) abbruch("Symbol " + neu.name + " wird nicht unterstützt");
            neu.istGlobal = bindung != 0;
            neu.istSchwach = bindung == 2;
            if (abschnitt == SHN_ABS_WERT) {
                neu.ort = Symbolort::ABSOLUT;
            } else if (abschnitt == SHN_COMMON_WERT) {
                neu.ort = Symbolort::GEMEINSAM;
            } else if (abschnitt >= SHN_LORESERVE_WERT || (abschnitt != 0 && abschnitt >= anzahl)) {
                abbruch("Symbol " + neu.name + " wird nicht unterstützt");
            } else if (abschnitt != 0 && nummern[abschnitt] != FEHLT) {
                neu.ort = Symbolort::ABSCHNITT;
                neu.abschnitt = nummern[abschnitt];
            } else if (abschnitt != 0) {
                // Nicht übernommener Abschnitt; ein Verweis darauf ist ein Fehler.
                neu.istGlobal = false;
                neu.istSchwach = false;
            }
            modul.symbole.push_back(std::move(neu));
        }
        break;
    }
    for (const Kopf& k : koepfe) {
        if (k.art != SHT_RELA_WERT && k.art != SHT_REL_WERT) continue;
        if (k.info >= anzahl) abbruch("Datei ist beschädigt");
        if (nummern[k.info] == FEHLT) continue;
        if (k.art == SHT_REL_WERT) abbruch("Relokationen ohne Summand werden nicht unterstützt");
        const std::string_view eintraege = teil(bytes, k.versatz, k.groesse);
        for (std::uint64_t r = 0; r + RELOKATIONSEINTRAG <= eintraege.size(); r += RELOKATIONSEINTRAG) {
            const std::uint64_t info = lies<std::uint64_t>(eintraege, r + 8);
            modul.abschnitte[nummern[k.info]].relokationen.push_back(
                {lies<std::uint64_t>(eintraege, r), static_cast<std::uint32_t>(info >> 32U),
                 static_cast<std::uint32_t>(info & 0xFFFFFFFFU), static_cast<std::int64_t>(lies<std::uint64_t>(eintraege, r + 16))});
        }
    }
    return modul;
}

/**
 * @brief Verbindet das Programm mit den benötigten Teilen der Laufzeitbibliothek.
 *
 * Das Ergebnis ist eine statische ELF-Datei mit fester Ladeadresse, getrennten
 * Segmenten (lesen, ausführen, schreiben) und nicht ausführbarem Stapel, ohne
 * Abschnittstabelle, Symbole und Namen (REQ-MOD-05, REQ-SEM-06).
 * @param programm Erzeugtes Programm.
 * @param laufzeit ar-Archiv der Laufzeitbibliothek; muss _start definieren.
 * @return Bytes der ausführbaren Datei.
 * @throws std::runtime_error bei fehlenden oder doppelten Symbolen und nicht unterstützten Relokationen.
 */
std::string linke(Objektmodul programm, std::string_view laufzeit) {
    const std::string einsprung = "_start";
    Linker linker;
    linker.nimmAuf(std::move(programm));
    linker.nimmAuf({{}, {{einsprung, Symbolort::UNDEFINIERT, 0, 0, 0, true, false}}});

    // Nur Teile der Bibliothek, die ein benötigtes Symbol definieren, kommen ins Programm.
    std::vector<Objektmodul> teile;
    std::map<std::string, std::size_t> anbieter;
    for (const Archivteil& t : leseArchiv(laufzeit)) {
        teile.push_back(leseObjektdatei(t.inhalt));
        for (const Symbol& s : teile.back().symbole) {
            if (s.istGlobal && s.ort != Symbolort::UNDEFINIERT) anbieter.emplace(s.name, teile.size() - 1);
        }
    }
    std::vector<bool> verwendet(teile.size(), false);
    while (const auto name = linker.offenesSymbol()) {
        const auto stelle = anbieter.find(*name);
        if (stelle == anbieter.end() || verwendet[stelle->second]) abbruch("Symbol " + *name + " fehlt");
        verwendet[stelle->second] = true;
        linker.nimmAuf(std::move(teile[stelle->second]));
    }
    return linker.schreibe(einsprung);
}

} // namespace deutsch::codegen

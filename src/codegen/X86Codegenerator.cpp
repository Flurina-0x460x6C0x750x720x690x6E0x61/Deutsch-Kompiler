/**
 * @file X86Codegenerator.cpp
 * @brief Zwischencode → Maschinencode für x86-64.
 *
 * Ohne Registerzuteilung: Alle Werte liegen auf dem Stapel oder in globalen
 * Slots. Benutzt werden nur Register, die ein Aufrufer sichern muss, und rbp.
 *
 * Stapelrahmen (rbp nach dem Eintritt, auf 16 Bytes ausgerichtet):
 *   rbp+16+8k   Argumente ab dem siebten
 *   rbp-32(n+1) lokaler Slot n
 *   rsp+8k      Argumente ab dem siebten für eigene Aufrufe
 */
#include "X86Codegenerator.hpp"

#include <algorithm>
#include <cstring>
#include <limits>
#include <map>
#include <stdexcept>

namespace deutsch::codegen {
namespace {

/** @brief Nummern der verwendeten Register. */
enum Register : unsigned { RAX = 0, RCX = 1, RDX = 2, RSI = 6, RDI = 7, R8 = 8, R9 = 9 };

/** @brief Register der ersten sechs Argumente. */
constexpr Register ARGUMENTE[] = {RDI, RSI, RDX, RCX, R8, R9};
/** @brief Anzahl der Argumente in Registern. */
constexpr std::size_t REGISTERARGUMENTE = 6;
/** @brief Abstand, in dem große Stapelrahmen berührt werden, damit der Stapel geordnet wächst bzw. der Überlauf erkannt wird. */
constexpr std::int64_t SEITE = 4096;

/** @brief Hängt eine Zahl in Little-Endian an. @param ziel Bytes. @param wert Zahl. @param bytes Anzahl der Bytes. */
void haengeAn(std::string& ziel, std::uint64_t wert, unsigned bytes) {
    for (unsigned i = 0; i < bytes; ++i) ziel.push_back(static_cast<char>((wert >> (8 * i)) & 0xFFU));
}

/** @brief Füllt Bytes bis zu einer Ausrichtung auf. @param ziel Bytes. @param ausrichtung Zweierpotenz. @param fuellbyte Füllwert. */
void richteAus(std::string& ziel, std::size_t ausrichtung, char fuellbyte = 0) {
    while (ziel.size() % ausrichtung != 0) ziel.push_back(fuellbyte);
}

/** @brief Erzeugt das Objektmodul. */
class Erzeuger {
public:
    /** @brief Bereitet die Erzeugung vor. @param modul Zwischencode. @param werte Werte-Arrays. */
    Erzeuger(const ZcModul& modul, const WerteArrays& werte) : modul_(modul), werte_(werte) {}

    /** @brief Erzeugt alle Abschnitte. @return Objektmodul. */
    Objektmodul erzeuge() {
        objekt_.abschnitte.resize(3);
        objekt_.abschnitte[CODE] = {Segmentart::AUSFUEHREN, 16, {}, 0, {}};
        objekt_.abschnitte[DATEN] = {Segmentart::LESEN, 16, {}, 0, {}};
        objekt_.abschnitte[GLOBALE] = {Segmentart::NULLDATEN, 16, {}, static_cast<std::uint64_t>(modul_.globale) * 32U, {}};
        datensymbol_ = symbol("", DATEN, 0);
        globalsymbol_ = symbol("", GLOBALE, 0);
        konstanten();
        beschreibung();
        for (std::size_t i = 0; i < modul_.funktionen.size(); ++i) {
            funktionssymbole_.push_back(symbol(i == 0 ? "deu_hauptprogramm" : "", CODE, 0));
        }
        for (std::size_t i = 0; i < modul_.funktionen.size(); ++i) {
            richteAus(code(), 16, static_cast<char>(0xCC));
            objekt_.symbole[funktionssymbole_[i]].wert = code().size();
            funktion(modul_.funktionen[i]);
        }
        for (const std::uint32_t a : {CODE, DATEN}) objekt_.abschnitte[a].groesse = objekt_.abschnitte[a].inhalt.size();
        return std::move(objekt_);
    }

private:
    static constexpr std::uint32_t CODE = 0;
    static constexpr std::uint32_t DATEN = 1;
    static constexpr std::uint32_t GLOBALE = 2;

    /** @brief Liefert die Bytes des Codeabschnitts. @return Bytes. */
    std::string& code() { return objekt_.abschnitte[CODE].inhalt; }
    /** @brief Liefert die Bytes des Datenabschnitts. @return Bytes. */
    std::string& daten() { return objekt_.abschnitte[DATEN].inhalt; }

    /** @brief Legt ein Symbol in einem Abschnitt an. @param name Name oder leer. @param abschnitt Abschnitt. @param wert Versatz. @return Index. */
    std::uint32_t symbol(const std::string& name, std::uint32_t abschnitt, std::uint64_t wert) {
        objekt_.symbole.push_back({name, Symbolort::ABSCHNITT, abschnitt, wert, 0, !name.empty(), false});
        return static_cast<std::uint32_t>(objekt_.symbole.size() - 1);
    }

    /** @brief Liefert das undefinierte Symbol einer Laufzeitfunktion. @param name Name. @return Index. */
    std::uint32_t laufzeitsymbol(const std::string& name) {
        const auto [stelle, neu] = laufzeit_.emplace(name, static_cast<std::uint32_t>(objekt_.symbole.size()));
        if (neu) objekt_.symbole.push_back({name, Symbolort::UNDEFINIERT, 0, 0, 0, true, false});
        return stelle->second;
    }

    // --- Daten ---------------------------------------------------------------

    /** @brief Hängt eine absolute Adresse an die Daten an. @param ziel Symbol. @param versatz Versatz zum Symbol. */
    void adresse(std::uint32_t ziel, std::uint64_t versatz) {
        objekt_.abschnitte[DATEN].relokationen.push_back(
            {daten().size(), ziel, static_cast<std::uint32_t>(Relokationsart::ABSOLUT64), static_cast<std::int64_t>(versatz)});
        haengeAn(daten(), 0, 8);
    }

    /** @brief Legt alle Konstanten ab: zuerst die Textobjekte (DeuText), dann je Konstante einen Slot. */
    void konstanten() {
        std::vector<std::uint64_t> texte;
        for (const ZcKonstante& k : modul_.konstanten) {
            texte.push_back(daten().size());
            if (!k.istText) continue;
            haengeAn(daten(), k.text.size(), 8);
            daten() += k.text;
            daten().push_back('\0');   // DeuText besitzt mindestens ein Byte
            richteAus(daten(), 8);
        }
        richteAus(daten(), 16);
        konstantenanfang_ = daten().size();
        for (std::size_t i = 0; i < modul_.konstanten.size(); ++i) {
            const ZcKonstante& k = modul_.konstanten[i];
            if (k.istText) {
                adresse(datensymbol_, texte[i]);
                haengeAn(daten(), 0, 8);
                haengeAn(daten(), 0, 8);
                haengeAn(daten(), 0, 8);
            } else {
                for (const std::uint64_t w : k.worte) haengeAn(daten(), w, 8);
            }
        }
    }

    /** @brief Legt ein Werte-Array ab. @param zahlen Zahlen. @return Versatz in den Daten. */
    template <class Z> std::uint64_t wertearray(const std::vector<Z>& zahlen) {
        richteAus(daten(), 16);
        const std::uint64_t anfang = daten().size();
        daten().reserve(daten().size() + zahlen.size() * 32);
        for (const Z& z : zahlen) {
            for (const std::uint64_t w : z.w) haengeAn(daten(), w, 8);
        }
        return anfang;
    }

    /** @brief Legt die Programmbeschreibung ab (DeuProgramm). */
    void beschreibung() {
        const std::uint64_t ganze = wertearray(werte_.ganzzahlen);
        const std::uint64_t brueche = wertearray(werte_.brueche);
        symbol("deu_programmbeschreibung", DATEN, daten().size());
        adresse(globalsymbol_, 0);
        adresse(globalsymbol_, static_cast<std::uint64_t>(modul_.globale) * 32U);
        for (const auto& [leer, versatz] : {std::pair{werte_.ganzzahlen.empty(), ganze}, std::pair{werte_.brueche.empty(), brueche}}) {
            if (leer) {
                haengeAn(daten(), 0, 8);
            } else {
                adresse(datensymbol_, versatz);
            }
        }
    }

    // --- Befehle -------------------------------------------------------------

    /** @brief Hängt Codebytes an. @param bytes Bytes. */
    void gib(std::initializer_list<unsigned> bytes) {
        for (const unsigned b : bytes) code().push_back(static_cast<char>(b));
    }

    /** @brief Hängt eine 32-Bit-Zahl mit Vorzeichen an. @param wert Zahl. @throws std::runtime_error bei Überlauf. */
    void gib32(std::int64_t wert) {
        if (wert < std::numeric_limits<std::int32_t>::min() || wert > std::numeric_limits<std::int32_t>::max()) {
            throw std::runtime_error("Die Funktion ist zu groß");
        }
        haengeAn(code(), static_cast<std::uint64_t>(wert), 4);
    }

    /** @brief Hängt eine befehlszeigerrelative Adresse an. @param ziel Symbol. @param versatz Versatz zum Symbol. @param art Relokationsart. */
    void relativ(std::uint32_t ziel, std::uint64_t versatz, Relokationsart art = Relokationsart::PC32) {
        objekt_.abschnitte[CODE].relokationen.push_back(
            {code().size(), ziel, static_cast<std::uint32_t>(art), static_cast<std::int64_t>(versatz) - 4});
        haengeAn(code(), 0, 4);
    }

    /** @brief Liefert den Versatz eines lokalen Slots zu rbp. @param slot Nummer. @return Versatz. */
    static std::int64_t slotversatz(std::uint32_t slot) { return -SLOTGROESSE * (static_cast<std::int64_t>(slot) + 1); }

    /** @brief Präfix REX.W mit dem Zielregister im Feld "reg". @param r Register. @return Byte. */
    static unsigned rexReg(Register r) { return r >= R8 ? 0x4CU : 0x48U; }

    /** @brief Kodiert "op r, [rbp+versatz]". @param op 0x8B (mov) oder 0x8D (lea). @param r Zielregister. @param versatz Versatz. */
    void ausRahmen(unsigned op, Register r, std::int64_t versatz) {
        gib({rexReg(r), op, 0x85U | ((r & 7U) << 3U)});
        gib32(versatz);
    }

    /** @brief Kodiert "op r, [rip+symbol]". @param op 0x8B (mov) oder 0x8D (lea). @param r Zielregister. @param ziel Symbol. @param versatz Versatz. */
    void ausDaten(unsigned op, Register r, std::uint32_t ziel, std::uint64_t versatz) {
        gib({rexReg(r), op, 0x05U | ((r & 7U) << 3U)});
        relativ(ziel, versatz);
    }

    /** @brief Kodiert "mov r, [r]". @param r Register. */
    void folge(Register r) { gib({r >= R8 ? 0x4DU : 0x48U, 0x8BU, ((r & 7U) << 3U) | (r & 7U)}); }

    /** @brief Lädt eine Maschinenzahl. @param r Zielregister. @param wert Zahl. */
    void ladeZahl(Register r, std::int64_t wert) {
        const unsigned rex = r >= R8 ? 0x49U : 0x48U;
        if (wert == 0) {
            gib({r >= R8 ? 0x4DU : 0x48U, 0x31U, 0xC0U | ((r & 7U) << 3U) | (r & 7U)});   // xor r, r
        } else if (wert >= std::numeric_limits<std::int32_t>::min() && wert <= std::numeric_limits<std::int32_t>::max()) {
            gib({rex, 0xC7U, 0xC0U | (r & 7U)});   // mov r, imm32
            gib32(wert);
        } else {
            gib({rex, 0xB8U | (r & 7U)});   // mov r, imm64
            haengeAn(code(), static_cast<std::uint64_t>(wert), 8);
        }
    }

    /** @brief Lädt den Wert eines Operanden; andere Register bleiben unverändert. @param r Zielregister. @param o Operand. */
    void lade(Register r, const Operand& o) {
        // Bei einem Feld wird statt der Slotadresse gleich der Objektzeiger aus dem Slot geladen.
        const unsigned op = o.istFeld ? 0x8BU : 0x8DU;
        switch (o.ort) {
        case Ort::NULLZEIGER: ladeZahl(r, 0); return;
        case Ort::ZAHL: ladeZahl(r, o.zahl); return;
        case Ort::LOKAL: ausRahmen(op, r, slotversatz(o.index)); break;
        case Ort::INDIREKT:
            ausRahmen(0x8BU, r, slotversatz(o.index));
            if (o.istFeld) folge(r);
            break;
        case Ort::GLOBAL: ausDaten(op, r, globalsymbol_, static_cast<std::uint64_t>(o.index) * 32U); break;
        case Ort::KONSTANTE:
            ausDaten(op, r, datensymbol_, konstantenanfang_ + static_cast<std::uint64_t>(o.index) * 32U);
            break;
        }
        if (o.istFeld && o.feld != 0) {
            gib({r >= R8 ? 0x49U : 0x48U, 0x81U, 0xC0U | (r & 7U)});   // add r, imm32
            gib32(static_cast<std::int64_t>(o.feld) * SLOTGROESSE);
        }
    }

    /** @brief Kopiert 32 Bytes von [rax] nach [rcx]. */
    void kopiereSlot() {
        gib({0x0FU, 0x10U, 0x00U});          // movups xmm0, [rax]
        gib({0x0FU, 0x10U, 0x48U, 0x10U});   // movups xmm1, [rax+16]
        gib({0x0FU, 0x11U, 0x01U});          // movups [rcx], xmm0
        gib({0x0FU, 0x11U, 0x49U, 0x10U});   // movups [rcx+16], xmm1
    }

    /** @brief Übergibt Argumente nach der System-V-ABI und ruft ein Symbol auf. @param ziel Symbol. @param operanden Argumente. */
    void aufruf(std::uint32_t ziel, const std::vector<Operand>& operanden) {
        for (std::size_t i = REGISTERARGUMENTE; i < operanden.size(); ++i) {
            lade(RAX, operanden[i]);
            gib({0x48U, 0x89U, 0x84U, 0x24U});   // mov [rsp+disp32], rax
            gib32(static_cast<std::int64_t>(8 * (i - REGISTERARGUMENTE)));
        }
        for (std::size_t i = 0; i < std::min(operanden.size(), REGISTERARGUMENTE); ++i) lade(ARGUMENTE[i], operanden[i]);
        gib({0xE8U});
        relativ(ziel, 0, Relokationsart::PLT32);
    }

    /** @brief Legt den Stapelrahmen an und übernimmt die Parameter. @param f Funktion. */
    void eintritt(const ZcFunktion& f) {
        std::size_t stapelargumente = 0;
        for (const Befehl& b : f.befehle) {
            if (b.art != Befehlsart::LAUFZEITAUFRUF && b.art != Befehlsart::FUNKTIONSAUFRUF) continue;
            if (b.operanden.size() > REGISTERARGUMENTE) {
                stapelargumente = std::max(stapelargumente, b.operanden.size() - REGISTERARGUMENTE);
            }
        }
        // Nach "push rbp" ist rsp durch 16 teilbar; die Rahmengröße erhält das.
        std::int64_t groesse = SLOTGROESSE * static_cast<std::int64_t>(f.slots) +
                               static_cast<std::int64_t>((stapelargumente + 1) / 2 * 16);
        gib({0x55U, 0x48U, 0x89U, 0xE5U});   // push rbp; mov rbp, rsp
        for (; groesse > SEITE; groesse -= SEITE) {
            gib({0x48U, 0x81U, 0xECU});   // sub rsp, 4096
            gib32(SEITE);
            gib({0x48U, 0x83U, 0x0CU, 0x24U, 0x00U});   // or qword [rsp], 0
        }
        gib({0x48U, 0x81U, 0xECU});
        gib32(groesse);
        for (std::size_t i = 0; i < f.parameter.size(); ++i) {
            const ZcParameter& p = f.parameter[i];
            if (i < REGISTERARGUMENTE) {
                const Register r = ARGUMENTE[i];
                gib({rexReg(r), 0x89U, 0xC0U | ((r & 7U) << 3U)});   // mov rax, r
            } else {
                ausRahmen(0x8BU, RAX, 16 + 8 * static_cast<std::int64_t>(i - REGISTERARGUMENTE));
            }
            if (p.alsAdresse) {
                gib({0x48U, 0x89U, 0x85U});   // mov [rbp+disp32], rax
                gib32(slotversatz(p.slot));
            } else {
                // Nur über xmm-Register, damit die übrigen Argumente erhalten bleiben.
                gib({0x0FU, 0x10U, 0x00U, 0x0FU, 0x10U, 0x48U, 0x10U});   // movups xmm0, [rax]; movups xmm1, [rax+16]
                gib({0x0FU, 0x11U, 0x85U});                              // movups [rbp+disp32], xmm0
                gib32(slotversatz(p.slot));
                gib({0x0FU, 0x11U, 0x8DU});                              // movups [rbp+disp32], xmm1
                gib32(slotversatz(p.slot) + 16);
            }
        }
    }

    /** @brief Hängt einen Sprungabstand an, der am Funktionsende eingesetzt wird. @param marke Ziel. */
    void sprungziel(std::uint32_t marke) {
        spruenge_.push_back({code().size(), marke});
        haengeAn(code(), 0, 4);
    }

    /** @brief Liefert den Bedingungscode für "jcc" nach "test rax, rax". @param b Bedingung. @return Zweites Opcodebyte. */
    static unsigned bedingungscode(Bedingung b) {
        switch (b) {
        case Bedingung::GROESSER: return 0x8FU;
        case Bedingung::KLEINER: return 0x8CU;
        case Bedingung::GROESSER_GLEICH: return 0x8DU;
        case Bedingung::KLEINER_GLEICH: return 0x8EU;
        case Bedingung::GLEICH: return 0x84U;
        case Bedingung::UNGLEICH: return 0x85U;
        }
        return 0x84U;
    }

    /** @brief Übersetzt eine Funktion. @param f Funktion. */
    void funktion(const ZcFunktion& f) {
        std::vector<std::size_t> marken(f.marken, 0);
        spruenge_.clear();
        eintritt(f);
        for (std::size_t i = 0; i < f.befehle.size(); ++i) {
            const Befehl& b = f.befehle[i];
            switch (b.art) {
            case Befehlsart::LAUFZEITAUFRUF: aufruf(laufzeitsymbol(b.name), b.operanden); break;
            case Befehlsart::FUNKTIONSAUFRUF: aufruf(funktionssymbole_[b.marke], b.operanden); break;
            case Befehlsart::KOPIERE:
                lade(RAX, b.operanden[1]);
                lade(RCX, b.operanden[0]);
                kopiereSlot();
                break;
            case Befehlsart::NULLE:
                lade(RCX, b.operanden[0]);
                gib({0x0FU, 0x57U, 0xC0U});          // xorps xmm0, xmm0
                gib({0x0FU, 0x11U, 0x01U});          // movups [rcx], xmm0
                gib({0x0FU, 0x11U, 0x41U, 0x10U});   // movups [rcx+16], xmm0
                break;
            case Befehlsart::MARKE: marken[b.marke] = code().size(); break;
            case Befehlsart::SPRUNG:
                if (f.befehle[i + 1].art == Befehlsart::MARKE && f.befehle[i + 1].marke == b.marke) break;
                gib({0xE9U});
                sprungziel(b.marke);
                break;
            case Befehlsart::SPRUNG_WENN:
                gib({0x48U, 0x85U, 0xC0U, 0x0FU, bedingungscode(b.bedingung)});   // test rax, rax; jcc
                sprungziel(b.marke);
                break;
            case Befehlsart::RUECKGABE: gib({0xC9U, 0xC3U}); break;   // leave; ret
            }
        }
        for (const Sprung& s : spruenge_) {
            const std::int64_t abstand = static_cast<std::int64_t>(marken[s.marke]) - static_cast<std::int64_t>(s.stelle) - 4;
            if (abstand != static_cast<std::int32_t>(abstand)) throw std::runtime_error("Die Funktion ist zu groß");
            const std::int32_t kurz = static_cast<std::int32_t>(abstand);
            std::memcpy(code().data() + s.stelle, &kurz, sizeof kurz);
        }
    }

    /** @brief Sprungabstand, der noch eingesetzt werden muss. */
    struct Sprung {
        std::size_t stelle;    ///< Stelle des Abstands im Code.
        std::uint32_t marke;   ///< Ziel.
    };

    const ZcModul& modul_;
    const WerteArrays& werte_;
    Objektmodul objekt_;
    std::uint32_t datensymbol_ = 0;
    std::uint32_t globalsymbol_ = 0;
    std::uint64_t konstantenanfang_ = 0;
    std::vector<std::uint32_t> funktionssymbole_;
    std::map<std::string, std::uint32_t> laufzeit_;
    std::vector<Sprung> spruenge_;
};

} // namespace

/**
 * @brief Erzeugt Maschinencode nach der System-V-ABI.
 *
 * Das Ergebnis definiert nur die beiden globalen Symbole deu_hauptprogramm und
 * deu_programmbeschreibung; alle anderen Symbole sind namenlos.
 * @param modul Geprüfter Zwischencode.
 * @param werte Werte-Arrays; leere Arrays ergeben Nullzeiger in der Programmbeschreibung.
 * @return Objektmodul.
 */
Objektmodul erzeugeMaschinencode(const ZcModul& modul, const WerteArrays& werte) { return Erzeuger(modul, werte).erzeuge(); }

} // namespace deutsch::codegen

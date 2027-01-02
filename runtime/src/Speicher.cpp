/**
 * @file Speicher.cpp
 * @brief Garbage Collector (REQ-SYN-03): konservatives Markieren und Aufräumen.
 *
 * Der Heap besteht aus Blöcken, die an 64 KiB ausgerichtet sind. Ein kleiner
 * Block enthält gleich große Objekte einer Größenklasse, ein großer genau ein
 * Objekt. Eine zweistufige Tabelle ordnet jeder 64-KiB-Seite ihren Block zu;
 * damit lässt sich jede Zahl schnell prüfen, ob sie auf ein Objekt zeigt.
 *
 * Auch Zeiger in das Innere eines Objekts halten es am Leben: Der Compiler der
 * Laufzeit darf den Zeiger auf den Objektanfang wegoptimieren.
 *
 * Gesammelt wird nur beim Belegen. Wurzeln sind Register, Stapel und die
 * globalen Variablen des Programms. Zyklen werden erkannt, da nur die
 * Erreichbarkeit zählt.
 */
#include "Intern.hpp"
#include "Systemaufrufe.hpp"
#include "deutsch/diagnose/Fehlercodes.hpp"
#include "deutsch/diagnose/Fehlermeldungen.hpp"

#ifdef __SANITIZE_ADDRESS__
extern "C" const char* __asan_default_options();
/**
 * @brief Stellt AddressSanitizer in der Testfassung passend zum Collector ein.
 *
 * Sonst lägen lokale Variablen auf einem getrennten Ersatzstapel, den der
 * Collector nicht durchsucht, und ihre Objekte würden zu früh freigegeben.
 * @return Einstellungen für AddressSanitizer.
 */
const char* __asan_default_options() { return "detect_stack_use_after_return=0"; }
#endif

namespace deu::laufzeit {
namespace {

constexpr std::size_t SEITE = 65536;
constexpr std::size_t GROSS_AB = 8192;               // Größere Objekte erhalten einen eigenen Block.
constexpr std::size_t HOECHSTGROESSE = 1ULL << 46;   // Größer ist der Adressraum nicht sinnvoll nutzbar.
constexpr std::size_t MINDESTSCHWELLE = 32ULL << 20; // Erst nach so vielen neuen Bytes wird gesammelt.
constexpr std::size_t NACHSCHUB = 16;                // So viele kleine Blöcke werden auf einmal angefordert.

constexpr std::uint32_t KLASSEN[] = {32,  48,  64,  96,   128,  192,  256,  384,  512,
                                     768, 1024, 1536, 2048, 3072, 4096, 6144, 8192};
constexpr std::size_t KLASSENZAHL = sizeof(KLASSEN) / sizeof(KLASSEN[0]);

enum Zustand : std::uint8_t { FREI = 0, BELEGT = 1, MARKIERT = 2 };

/** @brief Verwaltungsdaten am Anfang jedes Blocks. */
struct Block {
    Block* naechster;        // Nächster Block derselben Kette.
    std::size_t groesse;     // Bytes je Objekt.
    std::size_t anzahl;      // Anzahl der Objekte.
    std::size_t suche;       // Erster Index, der frei sein kann.
    std::size_t abgebildet;  // Bytes des ganzen Blocks.
    std::uint8_t* zustand;   // Ein Zustand je Objekt.
    char* objekte;           // Erstes Objekt.
    Objektart art;
    std::uint8_t einzelzustand;   // Zustand des Objekts in einem großen Block.
};

constexpr std::size_t KOPF = (sizeof(Block) + 15) / 16 * 16;

/** @brief Blöcke einer Größenklasse. */
struct Kette {
    Block* erster = nullptr;
    Block* aktuell = nullptr;   // Ab hier kann noch etwas frei sein.
};

/** @brief Noch zu durchsuchender Speicherbereich. */
struct Bereich {
    const std::uint64_t* anfang;
    std::size_t worte;
};

Kette ketten[2][KLASSENZAHL];
Block* grosse = nullptr;
Block* vorrat = nullptr;
Block*** seitentabelle = nullptr;
std::size_t neueBytes = 0;
std::size_t schwelle = MINDESTSCHWELLE;
const void* stapelende = nullptr;
Bereich* markierstapel = nullptr;
std::size_t markierplatz = 0;
std::size_t markiertiefe = 0;

/** @brief Bricht ab, weil kein Speicher mehr vorhanden ist. */
[[noreturn]] void keinSpeicher() { brichAb(EXITCODE_LAUFZEITFEHLER, LAUFZEITFEHLER_KEIN_SPEICHER); }

/** @brief Gibt Speicher an den Kernel zurück. @param anfang Anfang, an 4 KiB ausgerichtet. @param bytes Größe, auch 0. */
void gibSeitenFrei(void* anfang, std::size_t bytes) {
    if (bytes != 0) {
        rufeSystem(Aufruf::MUNMAP, alsArgument(anfang), static_cast<long>(bytes));
    }
}

/** @brief Fordert an 64 KiB ausgerichteten Speicher an. @param bytes Vielfaches von 64 KiB. @return Speicher oder nullptr. */
char* belegeAusgerichtet(std::size_t bytes) {
    auto* roh = static_cast<char*>(belegeSeiten(bytes + SEITE));
    if (roh == nullptr) {
        return nullptr;
    }
    const std::size_t vorne = (SEITE - reinterpret_cast<std::uintptr_t>(roh) % SEITE) % SEITE;
    gibSeitenFrei(roh, vorne);
    gibSeitenFrei(roh + vorne + bytes, SEITE - vorne);
    return roh + vorne;
}

/** @brief Trägt alle Seiten eines Blocks in die Seitentabelle ein. @param anfang Anfang des Blocks. @param bytes Größe. @param block Block oder nullptr zum Austragen. @return false, wenn kein Speicher für die Tabelle da ist. */
bool trageEin(const void* anfang, std::size_t bytes, Block* block) {
    if (seitentabelle == nullptr) {
        seitentabelle = static_cast<Block***>(belegeSeiten(65536 * sizeof(Block**)));
        if (seitentabelle == nullptr) {
            return false;
        }
    }
    std::uintptr_t nummer = reinterpret_cast<std::uintptr_t>(anfang) / SEITE;
    for (const std::uintptr_t ende = nummer + bytes / SEITE; nummer < ende; ++nummer) {
        Block**& stufe = seitentabelle[nummer >> 16 & 0xFFFF];
        if (stufe == nullptr) {
            stufe = static_cast<Block**>(belegeSeiten(65536 * sizeof(Block*)));
            if (stufe == nullptr) {
                return false;
            }
        }
        stufe[nummer & 0xFFFF] = block;
    }
    return true;
}

/** @brief Markiert das Objekt, auf das eine Zahl zeigt, falls es eines gibt. @param wort Beliebige Zahl. */
void markiere(std::uint64_t wort) {
    if (wort >> 47 != 0 || seitentabelle == nullptr) {
        return;
    }
    Block* const* stufe = seitentabelle[wort >> 32];
    Block* block = stufe == nullptr ? nullptr : stufe[wort >> 16 & 0xFFFF];
    if (block == nullptr) {
        return;
    }
    const std::uint64_t objekte = reinterpret_cast<std::uintptr_t>(block->objekte);
    if (wort < objekte) {
        return;
    }
    const std::uint64_t index = (wort - objekte) / block->groesse;
    if (index >= block->anzahl || block->zustand[index] != BELEGT) {
        return;
    }
    block->zustand[index] = MARKIERT;
    if (block->art == Objektart::OHNE_ZEIGER) {
        return;
    }
    if (markiertiefe == markierplatz) {
        const std::size_t neu = markierplatz == 0 ? SEITE : markierplatz * sizeof(Bereich) * 2;
        void* platz = nullptr;
        if (markierstapel == nullptr) {
            platz = belegeSeiten(neu);
        } else {
            const long ort = rufeSystem(Aufruf::MREMAP, alsArgument(markierstapel),
                                        static_cast<long>(markierplatz * sizeof(Bereich)), static_cast<long>(neu), 1);
            platz = ort < 0 ? nullptr : reinterpret_cast<void*>(ort);
        }
        if (platz == nullptr) {
            keinSpeicher();
        }
        markierstapel = static_cast<Bereich*>(platz);
        markierplatz = neu / sizeof(Bereich);
    }
    markierstapel[markiertiefe++] = {reinterpret_cast<const std::uint64_t*>(block->objekte + index * block->groesse),
                                     block->groesse / 8};
}

/**
 * @brief Markiert alles, worauf die Worte eines Bereichs zeigen.
 *
 * Der Stapel enthält in der Testfassung auch von AddressSanitizer gesperrte
 * Stellen; sie werden hier absichtlich gelesen.
 * @param anfang Erstes Wort. @param ende Ende (ausschließlich).
 */
__attribute__((no_sanitize_address, noinline)) void durchsuche(const std::uint64_t* anfang, const std::uint64_t* ende) {
    for (const std::uint64_t* p = anfang; p < ende; ++p) {
        markiere(*p);
    }
}

/** @brief Räumt einen Block auf. @param block Block nach dem Markieren. @return Anzahl der noch belegten Objekte. */
std::size_t raeumeAuf(Block* block) {
    std::size_t lebend = 0;
    for (std::size_t i = 0; i < block->anzahl; ++i) {
        if (block->zustand[i] == MARKIERT) {
            block->zustand[i] = BELEGT;
            ++lebend;
        } else {
            block->zustand[i] = FREI;
        }
    }
    block->suche = 0;
    return lebend;
}

/** @brief Gibt alle nicht erreichbaren Objekte frei. */
__attribute__((noinline)) void sammle() {
    if (stapelende == nullptr) {
        return;
    }
    // Aufrufererhaltene Register können den einzigen Zeiger auf ein Objekt enthalten.
    alignas(16) std::uint64_t register_[6];
    __asm__ volatile("movq %%rbx, 0(%0)\n\tmovq %%rbp, 8(%0)\n\tmovq %%r12, 16(%0)\n\t"
                     "movq %%r13, 24(%0)\n\tmovq %%r14, 32(%0)\n\tmovq %%r15, 40(%0)"
                     :
                     : "r"(register_)
                     : "memory");
    durchsuche(register_, register_ + 6);
    // Ab dem Stapelzeiger, damit auch die vom Funktionsanfang gesicherten Register erfasst sind.
    const std::uint64_t* stapelzeiger = nullptr;
    __asm__ volatile("movq %%rsp, %0" : "=r"(stapelzeiger));
    durchsuche(stapelzeiger, static_cast<const std::uint64_t*>(stapelende));
    durchsuche(static_cast<const std::uint64_t*>(deu_programmbeschreibung.globaleAnfang),
               static_cast<const std::uint64_t*>(deu_programmbeschreibung.globaleEnde));
    while (markiertiefe > 0) {
        const Bereich bereich = markierstapel[--markiertiefe];
        durchsuche(bereich.anfang, bereich.anfang + bereich.worte);
    }

    std::size_t lebendeBytes = 0;
    for (auto& jeArt : ketten) {
        for (Kette& kette : jeArt) {
            Block** ort = &kette.erster;
            while (*ort != nullptr) {
                Block* block = *ort;
                const std::size_t lebend = raeumeAuf(block);
                lebendeBytes += lebend * block->groesse;
                if (lebend == 0) {
                    *ort = block->naechster;
                    trageEin(block, SEITE, nullptr);
                    block->naechster = vorrat;
                    vorrat = block;
                } else {
                    ort = &block->naechster;
                }
            }
            kette.aktuell = kette.erster;
        }
    }
    Block** ort = &grosse;
    while (*ort != nullptr) {
        Block* block = *ort;
        if (raeumeAuf(block) == 0) {
            *ort = block->naechster;
            trageEin(block, block->abgebildet, nullptr);
            gibSeitenFrei(block, block->abgebildet);
        } else {
            lebendeBytes += block->groesse;
            ort = &block->naechster;
        }
    }
    neueBytes = 0;
    schwelle = lebendeBytes > MINDESTSCHWELLE ? lebendeBytes : MINDESTSCHWELLE;
}

/** @brief Legt einen großen Block mit einem Objekt an. @param bytes Größe des Objekts. @param art Inhalt. @return Objekt oder nullptr. */
void* belegeGross(std::size_t bytes, Objektart art) {
    const std::size_t gesamt = (bytes + KOPF + SEITE - 1) / SEITE * SEITE;
    char* ort = belegeAusgerichtet(gesamt);
    if (ort == nullptr) {
        return nullptr;
    }
    auto* block = reinterpret_cast<Block*>(ort);
    if (!trageEin(ort, gesamt, block)) {
        return nullptr;
    }
    *block = {grosse, bytes, 1, 0, gesamt, &block->einzelzustand, ort + KOPF, art, BELEGT};
    grosse = block;
    return block->objekte;
}

/** @brief Hängt einen leeren Block an eine Kette. @param kette Kette. @param groesse Objektgröße. @param art Inhalt. @return false ohne Speicher. */
bool erweitere(Kette& kette, std::size_t groesse, Objektart art) {
    if (vorrat == nullptr) {
        char* ort = belegeAusgerichtet(NACHSCHUB * SEITE);
        if (ort == nullptr) {
            return false;
        }
        for (std::size_t i = 0; i < NACHSCHUB; ++i) {
            auto* block = reinterpret_cast<Block*>(ort + i * SEITE);
            block->naechster = vorrat;
            vorrat = block;
        }
    }
    Block* block = vorrat;
    if (!trageEin(block, SEITE, block)) {
        return false;
    }
    vorrat = block->naechster;
    auto* ort = reinterpret_cast<char*>(block);
    const std::size_t anzahl = (SEITE - KOPF - 16) / (groesse + 1);
    *block = {kette.erster, groesse, anzahl, 0, SEITE, reinterpret_cast<std::uint8_t*>(ort + KOPF),
              ort + (KOPF + anzahl + 15) / 16 * 16, art, FREI};
    __builtin_memset(block->zustand, FREI, anzahl);
    kette.erster = block;
    kette.aktuell = block;
    return true;
}

/** @brief Sucht ein freies Objekt ab dem aktuellen Block. @param kette Kette. @return Objekt mit altem Inhalt oder nullptr. */
void* nimmFreies(Kette& kette) {
    for (; kette.aktuell != nullptr; kette.aktuell = kette.aktuell->naechster) {
        Block& block = *kette.aktuell;
        for (; block.suche < block.anzahl; ++block.suche) {
            if (block.zustand[block.suche] == FREI) {
                block.zustand[block.suche] = BELEGT;
                return block.objekte + block.suche++ * block.groesse;
            }
        }
    }
    return nullptr;
}

} // namespace

/** @brief Fordert Speicher vom Kernel an, den der Collector nicht verwaltet. @param bytes Größe. @return Mit 0 gefüllter Speicher oder nullptr. */
void* belegeSeiten(std::size_t bytes) {
    // Lesen und Schreiben; privat, ohne Datei, erst bei Benutzung belegt. Ohne MAP_NORESERVE, damit der Kernel
    // offensichtlich zu große Mengen ablehnt, statt das Programm später beim Beschreiben abzubrechen.
    const long ort = rufeSystem(Aufruf::MMAP, 0, static_cast<long>(bytes), 3, 0x22, -1, 0);
    return ort < 0 && ort > -4096 ? nullptr : reinterpret_cast<void*>(ort);
}

/** @brief Merkt die höchste Stapeladresse und erlaubt damit das Sammeln. @param stapelanfang Adresse. */
void setzeStapelanfang(const void* stapelanfang) {
    stapelende = reinterpret_cast<const void*>(reinterpret_cast<std::uintptr_t>(stapelanfang) / 8 * 8);
}

/** @brief Belegt ein mit 0 gefülltes Objekt; kann vorher nicht erreichbare Objekte freigeben. Kein Speicher: Laufzeitfehler. @param bytes Größe. @param art Inhalt. @return Objekt mit Ausrichtung 16, nie nullptr. */
void* belege(std::size_t bytes, Objektart art) {
    if (bytes > HOECHSTGROESSE) {
        keinSpeicher();
    }
    if (neueBytes >= schwelle || bytes >= schwelle - neueBytes) {
        sammle();
    }
    if (bytes > GROSS_AB) {
        const std::size_t groesse = (bytes + 15) / 16 * 16;
        void* objekt = belegeGross(groesse, art);
        if (objekt == nullptr) {
            sammle();
            objekt = belegeGross(groesse, art);
        }
        if (objekt == nullptr) {
            keinSpeicher();
        }
        neueBytes += groesse;
        return objekt;
    }
    std::size_t klasse = 0;
    while (KLASSEN[klasse] < bytes) {
        ++klasse;
    }
    const std::size_t groesse = KLASSEN[klasse];
    Kette& kette = ketten[static_cast<std::size_t>(art)][klasse];
    void* objekt = nimmFreies(kette);
    if (objekt == nullptr) {
        if (!erweitere(kette, groesse, art)) {
            sammle();
        }
        objekt = nimmFreies(kette);
        if (objekt == nullptr && erweitere(kette, groesse, art)) {
            objekt = nimmFreies(kette);   // sammle hat Blöcke für andere Größen frei gemacht.
        }
        if (objekt == nullptr) {
            keinSpeicher();
        }
    }
    neueBytes += groesse;
    __builtin_memset(objekt, 0, groesse);
    return objekt;
}

} // namespace deu::laufzeit

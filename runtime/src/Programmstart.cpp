/**
 * @file Programmstart.cpp
 * @brief Einsprungpunkt des erzeugten Programms, ohne libc (NFR-01).
 */
#include "Intern.hpp"
#include "Systemaufrufe.hpp"
#include "deutsch/diagnose/Fehlercodes.hpp"
#include "deutsch/diagnose/Fehlermeldungen.hpp"

// Der Kernel übergibt den Stapelzeiger auf argc; er wird zum ersten Argument.
__asm__(".text\n"
        ".globl _start\n"
        ".type _start, @function\n"
        "_start:\n"
        "\txorl %ebp, %ebp\n"
        "\tmovq %rsp, %rdi\n"
        "\tandq $-16, %rsp\n"
        "\tcall deu_programmstart\n"
        "\thlt\n"
        ".size _start, .-_start\n");

extern "C" [[noreturn]] void deu_programmstart(const std::uint64_t* stapel);

namespace deu::laufzeit {
namespace {

constexpr long SEGMENTFEHLER = 11;
constexpr std::size_t SIGNALSTAPEL = 65536;
alignas(16) char signalstapel[SIGNALSTAPEL];
char programmpfad[4097];

/** @brief Aufbau von struct sigaction für den Kernel. */
struct Signalregel {
    void (*funktion)(int, const char*, const char*);
    std::uint64_t optionen;
    void (*rueckkehr)();
    std::uint64_t maske;
};

/** @brief Aufbau von stack_t für den Kernel. */
struct Signalstapel {
    void* anfang;
    std::int32_t optionen;
    std::uint64_t groesse;
};

/** @brief Wird nie erreicht; der Kernel verlangt eine Adresse. */
void keineRueckkehr() { beende(EXITCODE_LAUFZEITFEHLER); }

/**
 * @brief Meldet einen Stapelüberlauf als Laufzeitfehler.
 * @param signal Nummer des Signals. @param angaben siginfo_t; die Adresse steht bei Versatz 16.
 * @param umgebung ucontext_t; der Stapelzeiger steht bei Versatz 160.
 */
void behandleSpeicherfehler(int signal, const char* angaben, const char* umgebung) {
    std::uint64_t adresse = 0;
    std::uint64_t stapelzeiger = 0;
    kopiere(&adresse, angaben + 16, sizeof(adresse));
    kopiere(&stapelzeiger, umgebung + 160, sizeof(stapelzeiger));
    constexpr std::uint64_t UMKREIS = 1U << 20;
    if (adresse + UMKREIS >= stapelzeiger && adresse <= stapelzeiger + UMKREIS) {
        brichAb(EXITCODE_LAUFZEITFEHLER, LAUFZEITFEHLER_STAPEL_VOLL);
    }
    // Ein anderer Speicherfehler ist ein Fehler des Kompilers: wie üblich mit dem Signal enden.
    const Signalregel standard{nullptr, 0x04000000, keineRueckkehr, 0};
    rufeSystem(Aufruf::SIGACTION, signal, alsArgument(&standard), 0, 8);
    rufeSystem(Aufruf::KILL, rufeSystem(Aufruf::GETPID), signal);
}

/** @brief Richtet die Behandlung eines Stapelüberlaufs auf einem eigenen Stapel ein. */
void ueberwacheStapel() {
    const Signalstapel stapel{signalstapel, 0, SIGNALSTAPEL};
    if (rufeSystem(Aufruf::SIGALTSTACK, alsArgument(&stapel), 0) != 0) {
        return;
    }
    // SA_SIGINFO | SA_ONSTACK | SA_RESTORER | SA_NODEFER
    const Signalregel regel{behandleSpeicherfehler, 0x4 | 0x08000000 | 0x04000000 | 0x40000000, keineRueckkehr, 0};
    rufeSystem(Aufruf::SIGACTION, SEGMENTFEHLER, alsArgument(&regel), 0, 8);
}

/** @brief Ermittelt den Pfad des Programms. @param stapel Anfangszustand des Stapels: argc, argv, Umgebung, Hilfsvektor. @return Pfad mit Nullbyte am Ende; leer, wenn er unbekannt ist. */
const char* ermittleProgrammpfad(const std::uint64_t* stapel) {
    if (rufeSystem(Aufruf::READLINK, alsArgument("/proc/self/exe"), alsArgument(programmpfad),
                   sizeof(programmpfad) - 1) > 0) {
        return programmpfad;
    }
    // Ohne /proc: Aufrufpfad aus dem Hilfsvektor (AT_EXECFN); er gilt ab dem Arbeitsverzeichnis.
    const std::uint64_t* p = stapel + 1 + stapel[0] + 1;
    while (*p != 0) {
        ++p;
    }
    for (++p; *p != 0; p += 2) {
        if (*p == 31) {
            return reinterpret_cast<const char*>(static_cast<std::uintptr_t>(p[1]));
        }
    }
    return "";
}

} // namespace
} // namespace deu::laufzeit

/**
 * @brief Bereitet die Laufzeit vor und führt das Hauptprogramm aus.
 * @param stapel Stapelzeiger beim Programmstart.
 */
void deu_programmstart(const std::uint64_t* stapel) {
    deu::laufzeit::ueberwacheStapel();
    deu_initialisiere(stapel, deu::laufzeit::ermittleProgrammpfad(stapel));
    deu_hauptprogramm();
    deu_programmende();
}

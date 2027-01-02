#ifndef INTERN_HPP
#define INTERN_HPP
/**
 * @file Intern.hpp
 * @brief Gemeinsame interne Funktionen der Laufzeitbibliothek.
 */
#include <cstddef>
#include <cstdint>

#include "deutsch_laufzeit/Laufzeit.hpp"

namespace deu::laufzeit {

// Jeder Slot wird als vier 64-Bit-Worte angesprochen; ein Objektzeiger steht im ersten Wort.
using Slot = Ganzzahl;

/** @brief Text als Bytefolge ohne Besitz. */
struct Textsicht {
    const char* text = nullptr;   ///< Bytes ohne Nullbyte.
    std::size_t laenge = 0;       ///< Anzahl der Bytes.
};

/** @brief Ersetzt einen Platzhalter einer Meldungsvorlage. */
struct Einsatz {
    const char* name;   ///< Name ohne spitze Klammern, mit Nullbyte am Ende.
    Textsicht wert;     ///< Einzusetzender Text.
};

/** @brief Liste; alle Elemente stehen in Slots hintereinander. */
struct Liste {
    std::int64_t laenge;       ///< Anzahl der Elemente.
    std::int64_t kapazitaet;   ///< Anzahl der Slots in daten.
    Slot* daten;               ///< Slots; nullptr bei Kapazität 0.
    Wertart art;               ///< Elementart.
};

/** @brief Ein- oder zweidimensionales Array; Felder stehen Zeile für Zeile. */
struct Array {
    std::int64_t zeilen;   ///< Zeilen, 1 bei eindimensionalen Arrays.
    std::int64_t felder;   ///< Felder je Zeile.
    Slot* daten;           ///< zeilen * felder Slots.
    Wertart art;           ///< Elementart.
};

// --- Speicher.cpp --------------------------------------------------------------

/** @brief Inhalt eines Objekts aus Sicht des Garbage Collectors. */
enum class Objektart : std::uint8_t {
    OHNE_ZEIGER,   ///< Wird nicht nach Zeigern durchsucht (Texte, Zahlen).
    MIT_ZEIGERN    ///< Jedes 64-Bit-Wort kann ein Zeiger sein.
};
/** @brief Belegt ein mit 0 gefülltes Objekt; kann vorher nicht erreichbare Objekte freigeben. Kein Speicher: Laufzeitfehler. @param bytes Größe. @param art Inhalt. @return Objekt mit Ausrichtung 16, nie nullptr. */
void* belege(std::size_t bytes, Objektart art);
/** @brief Merkt die höchste Stapeladresse und erlaubt damit das Sammeln. @param stapelanfang Adresse. */
void setzeStapelanfang(const void* stapelanfang);
/** @brief Fordert Speicher vom Kernel an, den der Collector nicht verwaltet. @param bytes Größe. @return Mit 0 gefüllter Speicher oder nullptr. */
void* belegeSeiten(std::size_t bytes);

// --- Fehler.cpp ----------------------------------------------------------------

/** @brief Gibt eine Meldung mit Zeilenumbruch aus, vorher alle gepufferten Ausgaben. @param kanal 1 (stdout) oder 2 (stderr). @param vorlage Makro aus Fehlermeldungen.hpp. @param einsaetze Werte der Platzhalter. @param anzahl Anzahl der Werte. */
void melde(int kanal, const char* vorlage, const Einsatz* einsaetze = nullptr, std::size_t anzahl = 0);
/** @brief Gibt einen Laufzeitfehler auf stderr aus und beendet das Programm. @param exitcode Exit-Code. @param vorlage Makro. @param einsaetze Werte der Platzhalter. @param anzahl Anzahl der Werte. */
[[noreturn]] void brichAb(int exitcode, const char* vorlage, const Einsatz* einsaetze = nullptr, std::size_t anzahl = 0);
/** @brief Gibt den zu einem Rechenfehler gehörenden Laufzeitfehler aus. @param fehler Fehler, nicht KEINER. */
[[noreturn]] void brichRechnungAb(Rechenfehler fehler);
/** @brief Beendet den Prozess ohne weitere Ausgabe. @param exitcode Exit-Code. */
[[noreturn]] void beende(int exitcode);

// --- Ausgabe.cpp ---------------------------------------------------------------

/** @brief Schreibt alle Bytes sofort in einen Dateideskriptor. @param kanal Dateideskriptor. @param bytes Bytes. @param anzahl Anzahl. @return false bei einem Schreibfehler. */
bool schreibeAlles(int kanal, const char* bytes, std::size_t anzahl);
/** @brief Gibt alle gepufferten Ausgaben auf stdout aus. */
void leereAusgabe();

// --- Zeichenkette.cpp ----------------------------------------------------------

/** @brief Legt ein Textobjekt ohne Inhalt an. @param laenge Anzahl der Bytes. @return Objekt mit gesetzter Länge und Nullbytes als Inhalt. */
DeuText* neuerText(std::size_t laenge);
/** @brief Legt ein Textobjekt mit einer Kopie an. @param sicht Bytes. @return Textobjekt; beim leeren Text immer dasselbe unveränderliche Objekt. */
const DeuText* textAus(Textsicht sicht);
/** @brief Liefert den Inhalt eines Textslots. @param slot Slot mit einem Text. @return Bytes. */
Textsicht textIn(const void* slot);
/** @brief Speichert einen Objektzeiger in einem Slot; die übrigen Worte werden 0. @param slot Zielslot. @param objekt Objekt. */
void setzeObjekt(void* slot, const void* objekt);
/** @brief Liest einen Objektzeiger aus einem Slot. @tparam T Objekttyp. @param slot Slot. @return Objekt. */
template <class T> T* objektIn(const void* slot) {
    return reinterpret_cast<T*>(static_cast<const Slot*>(slot)->w[0]);
}
/** @brief Liest einen Slot als Wert für Rechnung.hpp. @param slot Slot. @param art Art. @return Wert; ein Text verweist auf das Objekt im Slot. */
Wert wertIn(const void* slot, Wertart art);
/** @brief Speichert einen Wert in einem Slot. @param slot Zielslot. @param wert Wert; Texte werden nur kopiert, wenn sie nicht schon ein eigenes Objekt sind. */
void speichere(void* slot, const Wert& wert);
/** @brief Setzt einen Slot auf den Standardwert seiner Art ("", 0 oder 0,0). @param slot Zielslot. @param art Art. */
void setzeStandardwert(void* slot, Wertart art);
/** @brief Liefert einen Speichergeber, der Textobjekte anlegt. @return Speichergeber für rechne, wandleUm und alsZahl. */
Speichergeber textspeicher();
/** @brief Stellt einen Wert wie bei einer Ausgabe als Text dar. @param wert Wert. @return Text; bei Zahlen in einem gemeinsamen Puffer, gültig bis zum nächsten Aufruf. */
Textsicht darstellung(const Wert& wert);
/** @brief Prüft zwei Slots gleicher Art auf Gleichheit. @param a Slot. @param b Slot. @param art Art. @return true bei gleichem Wert. */
bool slotsGleich(const void* a, const void* b, Wertart art);
/** @brief Liefert n Slots als Text "1, 2 und 3". @param ziel Zielslot. @param daten Erster Slot. @param anzahl Anzahl. @param art Elementart. */
void slotsAlsText(void* ziel, const Slot* daten, std::int64_t anzahl, Wertart art);
/** @brief Prüft eine Position und bricht außerhalb von 1 bis laenge ab. @param position Slot mit einer Ganzzahl. @param laenge Anzahl der Elemente. @param istListe true für Listenindex, false für Arrayindex. @return Index ab 0. */
std::int64_t pruefePosition(const void* position, std::int64_t laenge, bool istListe);
/** @brief Gibt die Laufzeitwarnung zu einer Textumwandlung aus (REQ-SYN-02). @param umwandlung Art; bei KEINE geschieht nichts. */
void warneText(Textumwandlung umwandlung);
/** @brief Gibt die Laufzeitwarnung zum Runden in eine Ganzzahl aus (REQ-SYN-02). @param vorher Kommazahl. @param nachher Gespeicherter Wert. */
void warneRundung(const Kommazahl& vorher, const Ganzzahl& nachher);

// --- Datei.cpp -----------------------------------------------------------------

/** @brief Merkt den Ordner des Programms für relative Pfade. @param programmpfad Absoluter Pfad des Programms mit Nullbyte am Ende. */
void setzeProgrammpfad(const char* programmpfad);

// --- Zufall.cpp ----------------------------------------------------------------

/** @brief Wählt einen zufälligen Index (Wert mod Länge, REQ-SEM-03). @param laenge Anzahl, größer als 0. @return Index von 0 bis laenge - 1. */
std::int64_t zufallsindex(std::int64_t laenge);

// --- Hilfen --------------------------------------------------------------------

/** @brief Kopiert Bytes zwischen nicht überlappenden Bereichen. @param ziel Ziel. @param quelle Quelle. @param anzahl Anzahl, auch 0. */
inline void kopiere(void* ziel, const void* quelle, std::size_t anzahl) {
    if (anzahl != 0) {
        __builtin_memcpy(ziel, quelle, anzahl);
    }
}
/** @brief Bestimmt die Länge eines Texts mit Nullbyte am Ende. @param text Text. @return Anzahl der Bytes davor. */
inline std::size_t laengeVon(const char* text) {
    std::size_t n = 0;
    while (text[n] != '\0') {
        ++n;
    }
    return n;
}

} // namespace deu::laufzeit
#endif // INTERN_HPP

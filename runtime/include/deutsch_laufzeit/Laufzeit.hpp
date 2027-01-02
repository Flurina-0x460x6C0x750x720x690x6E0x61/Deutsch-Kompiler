#ifndef LAUFZEIT_HPP
#define LAUFZEIT_HPP
/**
 * @file Laufzeit.hpp
 * @brief C-Schnittstelle der Laufzeitbibliothek für erzeugte Programme (NFR-01).
 *
 * Slots: Jeder Wert der Sprache liegt in einem Slot von 32 Bytes mit
 * Ausrichtung 8. Eine Ganzzahl bzw. Kommazahl füllt den Slot; bei Text, Liste,
 * Array und Struktur stehen in den ersten 8 Bytes der Objektzeiger. Alle
 * Funktionen erhalten Werte als Zeiger auf Slots; "ziel" darf mit einem
 * Operanden übereinstimmen. Objektzeiger eines gültigen Werts sind nie null.
 *
 * Arten: Wertart, Rechenart und Zielart aus Rechnung.hpp als std::int64_t.
 *
 * Warnungen: Der Parameter "warnen" ist eine Bitmaske aus DEU_WARNE_*. Ist ein
 * Bit gesetzt, gibt die Laufzeit die Warnung auf stderr aus; sonst hat der
 * Kompiler sie schon ausgegeben (REQ-SYN-02).
 *
 * Laufzeitfehler: Die Meldung geht auf stderr, gepufferte Ausgaben erscheinen
 * davor. Exit-Code 8, außer bei Überlauf (7) und Dateifehlern (3). Meldungen
 * nennen Dateien so, wie sie angegeben wurden.
 *
 * Speicher: Garbage Collector (REQ-SYN-03), der den Stapel, die globalen
 * Variablen und alle Objekte konservativ nach Zeigern auf den Objektanfang
 * durchsucht. Der erzeugte Code muss dafür nichts tun, außer Objektzeiger
 * in Slots auf dem Stapel oder in globalen Variablen zu halten.
 *
 * Die Laufzeit erwartet vom erzeugten Programm die Symbole
 * deu_hauptprogramm und deu_programmbeschreibung.
 */
#include <cstdint>

#include "deutsch_laufzeit/Rechnung.hpp"

/** @brief Warne, wenn der linke bzw. einzige Operand umgewandelt wird. */
inline constexpr std::int64_t DEU_WARNE_LINKS = 1;
/** @brief Warne, wenn der rechte Operand umgewandelt wird. */
inline constexpr std::int64_t DEU_WARNE_RECHTS = 2;
/** @brief Warne, wenn eine Kommazahl als Ganzzahl gespeichert oder als Anzahl gerundet wird. */
inline constexpr std::int64_t DEU_WARNE_RUNDUNG = 4;

/** @brief Ausgabemodus (REQ-SYN-04). */
enum class DeuModus : std::int64_t { NORMAL = 0, GROSS = 1, KLEIN = 2 };

/** @brief Laufzeitfehler, die der erzeugte Code selbst auslöst. */
enum class DeuFehler : std::int64_t {
    RUECKGABE_OHNE_ERGEBNIS = 0,    ///< REQ-SYN-14, Exit-Code 8.
    WERT_NICHT_IN_STRUKTUR = 1      ///< REQ-SYN-11, Exit-Code 8; die Anzeige ersetzt <Wert>.
};

/** @brief Unveränderliches Textobjekt; Literale legt der Kompiler in derselben Form als Konstante an. */
struct DeuText {
    std::int64_t laenge;   ///< Anzahl der Bytes.
    char bytes[1];         ///< UTF-8-Bytes ohne Nullbyte, tatsächlich "laenge" Stück.
};

/** @brief Strukturobjekt: je Feld ein Slot in der Reihenfolge der Definition, ab Versatz 0. */
struct DeuStruktur { std::uint64_t felder[1][4]; };

/** @brief Beschreibung des erzeugten Programms. */
struct DeuProgramm {
    void* globaleAnfang;                     ///< Anfang der Slots aller globalen Variablen (Wurzeln des Garbage Collectors).
    void* globaleEnde;                       ///< Ende dieses Bereichs (ausschließlich).
    const deu::Ganzzahl* zufallGanzzahlen;   ///< Werte-Array mit 250001 Einträgen oder nullptr (REQ-SEM-03).
    const deu::Kommazahl* zufallBrueche;     ///< Werte-Array mit 250001 Einträgen oder nullptr (REQ-SEM-03).
};

extern "C" {

/** @brief Top-Level-Code des Hauptprogramms; vom Kompiler erzeugt. Kehrt er zurück, endet das Programm mit 0. */
void deu_hauptprogramm();
/** @brief Beschreibung des Programms; vom Kompiler erzeugt. */
extern const DeuProgramm deu_programmbeschreibung;

/**
 * @brief Bereitet die Laufzeit vor; ruft der Programmstart auf, in Unit-Tests der Test selbst.
 * @param stapelanfang Höchste Stapeladresse, ab der abwärts nach Objektzeigern gesucht wird.
 * @param programmpfad Absoluter Pfad des laufenden Programms, endet mit Nullbyte; relative Dateipfade gelten ab seinem Ordner.
 */
void deu_initialisiere(const void* stapelanfang, const char* programmpfad);

/** @brief Beendet das Programm mit Exit-Code 0 und gibt vorher gepufferte Ausgaben aus. */
[[noreturn]] void deu_programmende();
/**
 * @brief Löst einen Laufzeitfehler aus (REQ-SEM-06).
 * @param fehler Wert aus DeuFehler. @param anzeige Slot mit einem Text für <Wert> oder nullptr.
 */
[[noreturn]] void deu_laufzeitfehler(std::int64_t fehler, const void* anzeige);

/** @brief Kopiert einen Slot. @param ziel Zielslot. @param quelle Quellslot. */
void deu_kopiere_slot(void* ziel, const void* quelle);
/**
 * @brief Rechnet nach REQ-SYN-14 und speichert das Ergebnis in der Zielart.
 * @param ziel Zielslot. @param zielart GANZZAHL, KOMMAZAHL oder TEXT. @param rechenart Operation.
 * @param links Linker Slot. @param linksart Art links. @param rechts Rechter Slot. @param rechtsart Art rechts.
 * @param warnen Bitmaske; RUNDUNG gilt für das Speichern in GANZZAHL und für die Anzahl einer Textwiederholung.
 * Laufzeitfehler: Division durch 0 und negative Wiederholung (Exit-Code 8), Überlauf (Exit-Code 7).
 */
void deu_rechne(void* ziel, std::int64_t zielart, std::int64_t rechenart, const void* links, std::int64_t linksart,
                const void* rechts, std::int64_t rechtsart, std::int64_t warnen);
/** @brief Negiert eine Zahl. @param ziel Zielslot. @param a Zahl. @param art GANZZAHL oder KOMMAZAHL. Überlauf: Exit-Code 7. */
void deu_negiere(void* ziel, const void* a, std::int64_t art);
/**
 * @brief Wandelt einen Wert um (REQ-SYN-02).
 * @param ziel Zielslot. @param zielart Gewünschte Art. @param quelle Quellslot. @param quellart Art der Quelle.
 * @param warnen DEU_WARNE_LINKS für Text → Zahl, DEU_WARNE_RUNDUNG für Kommazahl → Ganzzahl.
 * Außerhalb des Wertebereichs: Meldung wie beim Ergebnis einer Rechnung (Exit-Code 7); der Text mit der
 * Zahl gilt nur für eingegebene Zahlen (REQ-SYN-01).
 */
void deu_wandle_um(void* ziel, std::int64_t zielart, const void* quelle, std::int64_t quellart, std::int64_t warnen);
/**
 * @brief Vergleicht zwei Werte als Zahlen; Texte werden umgewandelt (REQ-SYN-15).
 * @param a Links. @param arta Art links. @param b Rechts. @param artb Art rechts. @param warnen Bitmaske.
 * @return -1, 0 oder 1.
 */
std::int64_t deu_vergleiche(const void* a, std::int64_t arta, const void* b, std::int64_t artb, std::int64_t warnen);
/** @brief Prüft zwei Texte auf Zeichen für Zeichen gleichen Inhalt. @param a Text. @param b Text. @return 1 bei Gleichheit, sonst 0. */
std::int64_t deu_text_gleich(const void* a, const void* b);
/** @brief Vergleicht die Längen zweier Texte in Zeichen (Codepoints) ("länger"/"kürzer"). @param a Text. @param b Text. @return -1, 0 oder 1. */
std::int64_t deu_text_vergleiche_laenge(const void* a, const void* b);
/** @brief Hängt zwei Texte aneinander. @param ziel Zielslot. @param a Text. @param b Text. */
void deu_text_verkette(void* ziel, const void* a, const void* b);

/** @brief Gibt einen Wert mit Zeilenumbruch auf stdout aus (REQ-SYN-18). @param wert Slot. @param art Art. @param modus Wert aus DeuModus. */
void deu_ausgabe(const void* wert, std::int64_t art, std::int64_t modus);
/**
 * @brief Liest genau eine Zeile von stdin (REQ-SYN-18) samt aller dort geforderten Hinweise, Warnungen und Fehler.
 *
 * Alles hinter dieser Zeile, was schon im Eingabepuffer steht, wird verworfen,
 * auch bei Pipes und umgeleiteten Dateien (bei einer Datei also der ganze
 * Rest). Hinweise erscheinen auf stdout, Warnungen und Fehler auf stderr.
 * @param ziel Zielslot. @param art Typ der Variable. @param zahlenabfrage 1, wenn nach einer Zahl gefragt wurde, sonst 0.
 */
void deu_eingabe(void* ziel, std::int64_t art, std::int64_t zahlenabfrage);

/** @brief Legt eine leere Liste an. @param ziel Zielslot. @param art Elementart. */
void deu_liste_neu(void* ziel, std::int64_t art);
/** @brief Ersetzt den Inhalt einer bestehenden Liste durch eine tiefe Kopie; das Listenobjekt bleibt dasselbe, Referenzen sehen den neuen Inhalt. @param ziel Slot der Zielliste. @param quelle Slot einer Liste gleicher Elementart. */
void deu_liste_uebernimm(void* ziel, const void* quelle);
/** @brief Leert eine Liste. @param liste Slot der Liste. */
void deu_liste_leeren(void* liste);
/** @brief Hängt einen Wert an. @param liste Slot der Liste. @param wert Slot in der Elementart. */
void deu_liste_anhaengen(void* liste, const void* wert);
/**
 * @brief Hängt alle Elemente einer Liste an eine andere an und wandelt sie in deren Elementart um (REQ-SYN-02).
 *
 * Liegt ein umgewandeltes Element außerhalb des Wertebereichs, endet das Programm mit dem Laufzeitfehler der Umwandlung.
 * @param liste Slot der Zielliste. @param quelle Slot der Quelle; bleibt unverändert und darf dieselbe Liste sein.
 * @param warnen Bitmaske wie bei deu_wandle_um; gilt für jedes Element einzeln.
 */
void deu_liste_anhaengen_liste(void* liste, const void* quelle, std::int64_t warnen);
/** @brief Liefert die Länge. @param liste Slot der Liste. @return Anzahl der Elemente. */
std::int64_t deu_liste_laenge(const void* liste);
/** @brief Liest ein Element; außerhalb: Laufzeitfehler Listenindex (Exit-Code 8). @param ziel Zielslot. @param liste Liste. @param position Ganzzahl ab 1. */
void deu_liste_lies(void* ziel, const void* liste, const void* position);
/** @brief Ersetzt ein Element; außerhalb: Laufzeitfehler Listenindex. @param liste Liste. @param position Ganzzahl ab 1. @param wert Slot in der Elementart. */
void deu_liste_setze(void* liste, const void* position, const void* wert);
/** @brief Liest das erste Vorkommen eines Werts; fehlt er: Laufzeitfehler (Exit-Code 8). @param ziel Zielslot (Elementart). @param liste Liste. @param wert Gesuchter Wert in der Elementart. @param anzeige Text für <Wert>. */
void deu_liste_suche(void* ziel, const void* liste, const void* wert, const void* anzeige);
/** @brief Entfernt das erste Vorkommen; fehlt der Wert oder ist die Liste leer: Laufzeitfehler (REQ-SYN-13). @param liste Liste. @param wert Wert in der Elementart. @param anzeige Text für <Wert>. */
void deu_liste_entferne_wert(void* liste, const void* wert, const void* anzeige);
/** @brief Entfernt das Element an einer Position; außerhalb: Laufzeitfehler Listenindex. @param liste Liste. @param position Ganzzahl ab 1. */
void deu_liste_entferne_position(void* liste, const void* position);
/** @brief Entfernt das letzte Element; leere Liste: Laufzeitfehler (REQ-SYN-13). @param liste Liste. */
void deu_liste_entferne_letztes(void* liste);
/** @brief Wählt ein zufälliges Element (REQ-SEM-03); leere Liste: Laufzeitfehler. @param ziel Zielslot. @param liste Liste. */
void deu_liste_waehle(void* ziel, const void* liste);
/** @brief Liefert die Elemente als Text "1, 2 und 3" (REQ-SYN-13); leere Liste: "". @param ziel Zielslot. @param liste Liste. */
void deu_liste_als_text(void* ziel, const void* liste);

/** @brief Legt ein Array mit Standardwerten an. @param ziel Zielslot. @param zeilen Anzahl der Zeilen (1 bei eindimensionalen). @param felder Felder je Zeile. @param art Elementart. */
void deu_array_neu(void* ziel, std::int64_t zeilen, std::int64_t felder, std::int64_t art);
/** @brief Ersetzt den Inhalt eines Arrays durch den eines gleich großen Arrays gleicher Art. @param ziel Zielarray. @param quelle Quellarray. */
void deu_array_uebernimm(void* ziel, const void* quelle);
/** @brief Liest ein Feld; außerhalb: Laufzeitfehler Arrayindex mit der betroffenen Grenze. @param ziel Zielslot. @param array Array. @param zeile Ganzzahl ab 1 oder nullptr bei eindimensionalen. @param feld Ganzzahl ab 1. */
void deu_array_lies(void* ziel, const void* array, const void* zeile, const void* feld);
/** @brief Schreibt ein Feld; Grenzen wie beim Lesen. @param array Array. @param zeile Ganzzahl ab 1 oder nullptr. @param feld Ganzzahl ab 1. @param wert Slot in der Elementart. */
void deu_array_setze(void* array, const void* zeile, const void* feld, const void* wert);
/** @brief Liest das erste Vorkommen, Zeile für Zeile; fehlt es: Laufzeitfehler (REQ-SYN-12). @param ziel Zielslot. @param array Array. @param wert Wert in der Elementart. @param anzeige Text für <Wert>. */
void deu_array_suche(void* ziel, const void* array, const void* wert, const void* anzeige);
/** @brief Liefert alle Felder wie bei einer Liste als Text, Zeile für Zeile. @param ziel Zielslot. @param array Array. */
void deu_array_als_text(void* ziel, const void* array);

/** @brief Legt ein Strukturobjekt an; alle Slots sind mit 0 gefüllt (Textfelder setzt der erzeugte Code). @param ziel Zielslot. @param felder Anzahl der Felder. */
void deu_struktur_neu(void* ziel, std::int64_t felder);
/** @brief Kopiert alle Felder in ein bestehendes Strukturobjekt gleicher Form. @param ziel Zielstruktur. @param quelle Quellstruktur. */
void deu_struktur_uebernimm(void* ziel, const void* quelle);

/** @brief Schreibt einen Text mit abschließendem Zeilenumbruch in eine Datei (REQ-SYN-06); fehlende Dateien und Ordner werden angelegt. @param name Text mit dem Pfad; relative Pfade gelten ab dem Ordner des Programms. @param inhalt Text. @param anhaengen 1 anhängen, 0 überschreiben. Fehler: Exit-Code 3. */
void deu_datei_schreiben(const void* name, const void* inhalt, std::int64_t anhaengen);
/** @brief Liest eine Datei vollständig (REQ-SYN-06); Fehler: Exit-Code 3. @param ziel Zielslot (Text). @param name Text mit dem Pfad. */
void deu_datei_lesen(void* ziel, const void* name);

/** @brief Liefert eine Zufallszahl im geschlossenen Bereich (REQ-SEM-03). @param ziel Zielslot. @param von Kleinster Wert. @param bis Größter Wert. */
void deu_zufall_ganzzahl(void* ziel, const void* von, const void* bis);
/** @brief Liefert eine zufällige Kommazahl zwischen zwei Grenzen nach dem Verfahren aus REQ-SEM-03. @param ziel Zielslot. @param untergrenze Text mit dem Zahl-Literal. @param obergrenze Text mit dem Zahl-Literal. */
void deu_zufall_kommazahl(void* ziel, const void* untergrenze, const void* obergrenze);

} // extern "C"
#endif // LAUFZEIT_HPP

/**
 * @file Zeichenkette.cpp
 * @brief Texte, Umwandlungen, Rechnungen und Vergleiche (REQ-SYN-02, REQ-SYN-14, REQ-SYN-15).
 */
#include "Intern.hpp"
#include "deutsch/diagnose/Fehlercodes.hpp"
#include "deutsch/diagnose/Fehlermeldungen.hpp"

namespace deu::laufzeit {
namespace {

// Texte sind unveränderlich; deshalb genügt für den leeren Text ein Objekt.
constexpr DeuText LEERER_TEXT{0, {'\0'}};
constexpr std::size_t TEXTKOPF = sizeof(std::int64_t);

// Zuletzt vom Speichergeber angelegter Text; kein Objektzeiger für den
// Collector, sondern nur zum Wiedererkennen in speichere().
const char* zuletztAngelegt = nullptr;

char zahlpuffer[KOMMAZAHL_TEXT_MAX];

/** @brief Legt Platz für einen entstehenden Text an. @param bytes Anzahl. @return Bytes eines neuen Textobjekts. */
char* holeText(void* /*kontext*/, std::size_t bytes) {
    DeuText* text = neuerText(bytes);
    zuletztAngelegt = text->bytes;
    return text->bytes;
}

/** @brief Wandelt einen Operanden für einen Vergleich in eine Zahl um. @param slot Slot. @param art Art. @param warnen true, wenn eine Warnung erscheinen soll. @return Zahl. */
Wert alsVergleichszahl(const void* slot, Wertart art, bool warnen) {
    const Wert wert = wertIn(slot, art);
    if (art != Wertart::TEXT) {
        return wert;
    }
    const Umwandlungsergebnis ergebnis = alsZahl(wert, textspeicher());
    if (warnen) {
        warneText(ergebnis.text);
    }
    if (ergebnis.fehler != Rechenfehler::KEINER) {
        brichRechnungAb(ergebnis.fehler);
    }
    return ergebnis.wert;
}

/** @brief Zählt die Zeichen (Codepoints) eines Texts. @param sicht Gültiges UTF-8; ungültige Folgebytes zählen nicht. @return Anzahl. */
std::size_t zaehleZeichen(Textsicht sicht) {
    std::size_t anzahl = 0;
    for (std::size_t i = 0; i < sicht.laenge; ++i) {
        anzahl += (static_cast<unsigned char>(sicht.text[i]) & 0xC0U) != 0x80 ? 1 : 0;
    }
    return anzahl;
}

} // namespace

/** @brief Legt ein Textobjekt ohne Inhalt an. @param laenge Anzahl der Bytes. @return Objekt mit gesetzter Länge und Nullbytes als Inhalt. */
DeuText* neuerText(std::size_t laenge) {
    // Ein Byte mehr, damit auch ein Zeiger hinter den Text im Objekt liegt.
    auto* text = static_cast<DeuText*>(belege(TEXTKOPF + laenge + 1, Objektart::OHNE_ZEIGER));
    text->laenge = static_cast<std::int64_t>(laenge);
    return text;
}

/** @brief Legt ein Textobjekt mit einer Kopie an. @param sicht Bytes. @return Textobjekt; beim leeren Text immer dasselbe unveränderliche Objekt. */
const DeuText* textAus(Textsicht sicht) {
    if (sicht.laenge == 0) {
        return &LEERER_TEXT;
    }
    DeuText* text = neuerText(sicht.laenge);
    kopiere(&text->bytes[0], sicht.text, sicht.laenge);
    return text;
}

/** @brief Liefert den Inhalt eines Textslots. @param slot Slot mit einem Text. @return Bytes. */
Textsicht textIn(const void* slot) {
    const auto* text = objektIn<const DeuText>(slot);
    return {reinterpret_cast<const char*>(text) + TEXTKOPF, static_cast<std::size_t>(text->laenge)};
}

/** @brief Speichert einen Objektzeiger in einem Slot; die übrigen Worte werden 0. @param slot Zielslot. @param objekt Objekt. */
void setzeObjekt(void* slot, const void* objekt) {
    *static_cast<Slot*>(slot) = {{reinterpret_cast<std::uintptr_t>(objekt), 0, 0, 0}};
}

/** @brief Liest einen Slot als Wert für Rechnung.hpp. @param slot Slot. @param art Art. @return Wert; ein Text verweist auf das Objekt im Slot. */
Wert wertIn(const void* slot, Wertart art) {
    Wert wert;
    wert.art = art;
    switch (art) {
    case Wertart::GANZZAHL:
        wert.ganz = *static_cast<const Ganzzahl*>(slot);
        break;
    case Wertart::KOMMAZAHL:
        kopiere(&wert.komma, slot, sizeof(wert.komma));
        break;
    case Wertart::TEXT: {
        const Textsicht sicht = textIn(slot);
        wert.text = sicht.text;
        wert.laenge = sicht.laenge;
        break;
    }
    }
    return wert;
}

/** @brief Speichert einen Wert in einem Slot. @param slot Zielslot. @param wert Wert; Texte werden nur kopiert, wenn sie nicht schon ein eigenes Objekt sind. */
void speichere(void* slot, const Wert& wert) {
    switch (wert.art) {
    case Wertart::GANZZAHL:
        *static_cast<Ganzzahl*>(slot) = wert.ganz;
        return;
    case Wertart::KOMMAZAHL:
        kopiere(slot, &wert.komma, sizeof(wert.komma));
        return;
    case Wertart::TEXT:
        break;
    }
    if (wert.text != nullptr && wert.text == zuletztAngelegt) {
        // Der Text füllt ein eben angelegtes Objekt; er kann kürzer sein als verlangt.
        auto* text = reinterpret_cast<DeuText*>(const_cast<char*>(wert.text) - TEXTKOPF);
        text->laenge = static_cast<std::int64_t>(wert.laenge);
        zuletztAngelegt = nullptr;
        setzeObjekt(slot, text);
        return;
    }

/** @brief Speichert einen Objektzeiger in einem Slot; die übrigen Worte werden 0. @param slot Zielslot. @param objekt Objekt. */
    setzeObjekt(slot, textAus({wert.text, wert.laenge}));
}

/** @brief Setzt einen Slot auf den Standardwert seiner Art ("", 0 oder 0,0). @param slot Zielslot. @param art Art. */
void setzeStandardwert(void* slot, Wertart art) {
    // Alle Bits 0 bedeuten 0 und 0,0.
    *static_cast<Slot*>(slot) = {};
    if (art == Wertart::TEXT) {
        setzeObjekt(slot, &LEERER_TEXT);
    }
}

/** @brief Liefert einen Speichergeber, der Textobjekte anlegt. @return Speichergeber für rechne, wandleUm und alsZahl. */
Speichergeber textspeicher() {
    zuletztAngelegt = nullptr;   // Die alte Adresse kann inzwischen einem anderen Text gehören.
    return {holeText, nullptr};
}

/** @brief Stellt einen Wert wie bei einer Ausgabe als Text dar. @param wert Wert. @return Text; bei Zahlen in einem gemeinsamen Puffer, gültig bis zum nächsten Aufruf. */
Textsicht darstellung(const Wert& wert) {
    switch (wert.art) {
    case Wertart::GANZZAHL:
        return {zahlpuffer, schreibe(zahlpuffer, wert.ganz)};
    case Wertart::KOMMAZAHL:
        return {zahlpuffer, schreibe(zahlpuffer, wert.komma)};
    case Wertart::TEXT:
        break;
    }
    return {wert.text, wert.laenge};
}

/** @brief Prüft zwei Slots gleicher Art auf Gleichheit. @param a Slot. @param b Slot. @param art Art. @return true bei gleichem Wert. */
bool slotsGleich(const void* a, const void* b, Wertart art) {
    const Wert x = wertIn(a, art);
    const Wert y = wertIn(b, art);
    switch (art) {
    case Wertart::GANZZAHL:
        return vergleiche(x.ganz, y.ganz) == 0;
    case Wertart::KOMMAZAHL:
        return vergleiche(x.komma, y.komma) == 0;
    case Wertart::TEXT:
        break;
    }
    return x.laenge == y.laenge && (x.laenge == 0 || __builtin_memcmp(x.text, y.text, x.laenge) == 0);
}

/** @brief Liefert n Slots als Text "1, 2 und 3". @param ziel Zielslot. @param daten Erster Slot. @param anzahl Anzahl. @param art Elementart. */
void slotsAlsText(void* ziel, const Slot* daten, std::int64_t anzahl, Wertart art) {
    std::size_t laenge = 0;
    for (std::int64_t i = 0; i < anzahl; ++i) {
        laenge += darstellung(wertIn(daten + i, art)).laenge;
        laenge += i + 1 == anzahl ? 0 : i + 2 == anzahl ? 5 : 2;
    }
    if (laenge == 0) {
        setzeStandardwert(ziel, Wertart::TEXT);
        return;
    }
    DeuText* text = neuerText(laenge);
    char* ort = &text->bytes[0];
    for (std::int64_t i = 0; i < anzahl; ++i) {
        const Textsicht teil = darstellung(wertIn(daten + i, art));
        kopiere(ort, teil.text, teil.laenge);
        ort += teil.laenge;
        if (i + 1 != anzahl) {
            const bool vorletztes = i + 2 == anzahl;
            kopiere(ort, vorletztes ? " und " : ", ", vorletztes ? 5 : 2);
            ort += vorletztes ? 5 : 2;
        }
    }
    setzeObjekt(ziel, text);
}

/** @brief Prüft eine Position und bricht außerhalb von 1 bis laenge ab. @param position Slot mit einer Ganzzahl. @param laenge Anzahl der Elemente. @param istListe true für Listenindex, false für Arrayindex. @return Index ab 0. */
std::int64_t pruefePosition(const void* position, std::int64_t laenge, bool istListe) {
    const Ganzzahl& zahl = *static_cast<const Ganzzahl*>(position);
    std::int64_t wert = 0;
    if (alsMaschinenzahl(zahl, wert) && wert >= 1 && wert <= laenge) {
        return wert - 1;
    }
    char index[GANZZAHL_TEXT_MAX];
    char grenze[GANZZAHL_TEXT_MAX];
    const Textsicht indextext{index, schreibe(index, zahl)};
    const Textsicht grenztext{grenze, schreibe(grenze, ganzzahlAus(laenge))};
    const Einsatz einsaetze[] = {{"Index", indextext}, {istListe ? "Länge der Liste" : "Länge des Arrays", grenztext}};
    brichAb(EXITCODE_LAUFZEITFEHLER,
            istListe ? LAUFZEITFEHLER_LISTENINDEX_AUSSERHALB : LAUFZEITFEHLER_ARRAYINDEX_AUSSERHALB, einsaetze, 2);
}

/** @brief Gibt die Laufzeitwarnung zu einer Textumwandlung aus (REQ-SYN-02). @param umwandlung Art; bei KEINE geschieht nichts. */
void warneText(Textumwandlung umwandlung) {
    if (umwandlung == Textumwandlung::ALS_ZAHL) {
        melde(2, WARNUNG_LAUFZEIT_STRING_IN_ZAHL);
    } else if (umwandlung == Textumwandlung::BYTE_SUMME) {
        melde(2, WARNUNG_LAUFZEIT_STRING_IN_ZAHL_BYTE_SUMME);
    }
}

/** @brief Gibt die Laufzeitwarnung zum Runden in eine Ganzzahl aus (REQ-SYN-02). @param vorher Kommazahl. @param nachher Gespeicherter Wert. */
void warneRundung(const Kommazahl& vorher, const Ganzzahl& nachher) {
    char ganz[GANZZAHL_TEXT_MAX];
    Wert wert;
    wert.art = Wertart::KOMMAZAHL;
    wert.komma = vorher;
    const Einsatz einsaetze[] = {{"Gleitkommazahl", darstellung(wert)},
                                 {"Ganzzahlwert nach der Rundung", {ganz, schreibe(ganz, nachher)}}};
    melde(2, WARNUNG_LAUFZEIT_GLEITKOMMAZAHL_ALS_GANZZAHL, einsaetze, 2);
}

} // namespace deu::laufzeit

using namespace deu::laufzeit;

/** @brief Kopiert einen Slot. @param ziel Zielslot. @param quelle Quellslot. */
void deu_kopiere_slot(void* ziel, const void* quelle) { *static_cast<Slot*>(ziel) = *static_cast<const Slot*>(quelle); }

/**
 * @brief Rechnet nach REQ-SYN-14 und speichert das Ergebnis in der Zielart.
 * @param ziel Zielslot. @param zielart GANZZAHL, KOMMAZAHL oder TEXT. @param rechenart Operation.
 * @param links Linker Slot. @param linksart Art links. @param rechts Rechter Slot. @param rechtsart Art rechts.
 * @param warnen Bitmaske; RUNDUNG gilt für das Speichern in GANZZAHL und für die Anzahl einer Textwiederholung.
 * Laufzeitfehler: Division durch 0 und negative Wiederholung (Exit-Code 8), Überlauf (Exit-Code 7).
 */
void deu_rechne(void* ziel, std::int64_t zielart, std::int64_t rechenart, const void* links, std::int64_t linksart,
                const void* rechts, std::int64_t rechtsart, std::int64_t warnen) {
    const deu::Wert a = wertIn(links, static_cast<deu::Wertart>(linksart));
    const deu::Wert b = wertIn(rechts, static_cast<deu::Wertart>(rechtsart));
    const deu::Rechenergebnis ergebnis = deu::rechne(static_cast<deu::Rechenart>(rechenart), a, b,
                                                     static_cast<deu::Zielart>(zielart), textspeicher());
    if ((warnen & DEU_WARNE_LINKS) != 0) {
        warneText(ergebnis.links);
    }
    if ((warnen & DEU_WARNE_RECHTS) != 0) {
        warneText(ergebnis.rechts);
    }
    if (ergebnis.fehler != deu::Rechenfehler::KEINER) {
        brichRechnungAb(ergebnis.fehler);
    }
    if ((warnen & DEU_WARNE_RUNDUNG) != 0 && ergebnis.wiederholungGerundet) {
        const deu::Wert& text = ergebnis.textIstRechts ? b : a;
        char anzahl[deu::GANZZAHL_TEXT_MAX];
        deu::Wert vorher;
        vorher.art = deu::Wertart::KOMMAZAHL;
        vorher.komma = ergebnis.anzahlVorher;
        const Einsatz einsaetze[] = {{"Text", {text.text, text.laenge}},
                                     {"Gleitkommazahl", darstellung(vorher)},
                                     {"Wert nach der Rundung", {anzahl, deu::schreibe(anzahl, ergebnis.anzahlNachher)}}};
        melde(2, WARNUNG_LAUFZEIT_TEXT_GLEITKOMMAZAHL_MAL_WIEDERHOLT, einsaetze, 3);
    }
    // Annahme: Wird ein Textergebnis in einer Zahl gespeichert, gilt die Warnung
    // der Umwandlung, sobald der Kompiler für einen Operanden Warnungen verlangt.
    std::int64_t warnenErgebnis = warnen & DEU_WARNE_RUNDUNG;
    if ((warnen & (DEU_WARNE_LINKS | DEU_WARNE_RECHTS)) != 0) {
        warnenErgebnis |= DEU_WARNE_LINKS;
    }
    if (static_cast<std::int64_t>(ergebnis.wert.art) == zielart) {
        speichere(ziel, ergebnis.wert);
        return;
    }
    Slot zwischen;
    speichere(&zwischen, ergebnis.wert);
    deu_wandle_um(ziel, zielart, &zwischen, static_cast<std::int64_t>(ergebnis.wert.art), warnenErgebnis);
}

/** @brief Negiert eine Zahl. @param ziel Zielslot. @param a Zahl. @param art GANZZAHL oder KOMMAZAHL. Überlauf: Exit-Code 7. */
void deu_negiere(void* ziel, const void* a, std::int64_t art) {
    deu::Wert wert = wertIn(a, static_cast<deu::Wertart>(art));
    if (wert.art == deu::Wertart::GANZZAHL) {
        if (deu::negiere(wert.ganz, wert.ganz) != deu::Zahlstatus::OK) {
            brichRechnungAb(deu::Rechenfehler::GANZZAHL_AUSSERHALB);
        }
    } else {
        deu::negiere(wert.komma, wert.komma);
    }
    speichere(ziel, wert);
}

/**
 * @brief Wandelt einen Wert um (REQ-SYN-02).
 * @param ziel Zielslot. @param zielart Gewünschte Art. @param quelle Quellslot. @param quellart Art der Quelle.
 * @param warnen DEU_WARNE_LINKS für Text → Zahl, DEU_WARNE_RUNDUNG für Kommazahl → Ganzzahl.
 * Außerhalb des Wertebereichs: Meldung wie beim Ergebnis einer Rechnung (Exit-Code 7); der Text mit der
 * Zahl gilt nur für eingegebene Zahlen (REQ-SYN-01).
 */
void deu_wandle_um(void* ziel, std::int64_t zielart, const void* quelle, std::int64_t quellart, std::int64_t warnen) {
    if (zielart == quellart) {
        deu_kopiere_slot(ziel, quelle);
        return;
    }
    const deu::Umwandlungsergebnis ergebnis = deu::wandleUm(wertIn(quelle, static_cast<deu::Wertart>(quellart)),
                                                            static_cast<deu::Wertart>(zielart), textspeicher());
    if ((warnen & DEU_WARNE_LINKS) != 0) {
        warneText(ergebnis.text);
    }
    if (ergebnis.fehler != deu::Rechenfehler::KEINER) {
        brichRechnungAb(ergebnis.fehler);
    }
    if ((warnen & DEU_WARNE_RUNDUNG) != 0 && ergebnis.gerundet) {
        warneRundung(ergebnis.vorher, ergebnis.wert.ganz);
    }
    speichere(ziel, ergebnis.wert);
}

/**
 * @brief Vergleicht zwei Werte als Zahlen; Texte werden umgewandelt (REQ-SYN-15).
 * @param a Links. @param arta Art links. @param b Rechts. @param artb Art rechts. @param warnen Bitmaske.
 * @return -1, 0 oder 1.
 */
std::int64_t deu_vergleiche(const void* a, std::int64_t arta, const void* b, std::int64_t artb, std::int64_t warnen) {
    const deu::Wert x = alsVergleichszahl(a, static_cast<deu::Wertart>(arta), (warnen & DEU_WARNE_LINKS) != 0);
    const deu::Wert y = alsVergleichszahl(b, static_cast<deu::Wertart>(artb), (warnen & DEU_WARNE_RECHTS) != 0);
    if (x.art == deu::Wertart::GANZZAHL && y.art == deu::Wertart::GANZZAHL) {
        return deu::vergleiche(x.ganz, y.ganz);
    }
    return deu::vergleiche(x.art == deu::Wertart::GANZZAHL ? deu::alsKommazahl(x.ganz) : x.komma,
                           y.art == deu::Wertart::GANZZAHL ? deu::alsKommazahl(y.ganz) : y.komma);
}

/** @brief Prüft zwei Texte auf Zeichen für Zeichen gleichen Inhalt. @param a Text. @param b Text. @return 1 bei Gleichheit, sonst 0. */
std::int64_t deu_text_gleich(const void* a, const void* b) { return slotsGleich(a, b, deu::Wertart::TEXT) ? 1 : 0; }

/** @brief Vergleicht die Längen zweier Texte in Zeichen (Codepoints) ("länger"/"kürzer"). @param a Text. @param b Text. @return -1, 0 oder 1. */
std::int64_t deu_text_vergleiche_laenge(const void* a, const void* b) {
    const std::size_t x = zaehleZeichen(textIn(a));
    const std::size_t y = zaehleZeichen(textIn(b));
    return x < y ? -1 : x > y ? 1 : 0;
}

/** @brief Hängt zwei Texte aneinander. @param ziel Zielslot. @param a Text. @param b Text. */
void deu_text_verkette(void* ziel, const void* a, const void* b) {
    const Textsicht x = textIn(a);
    const Textsicht y = textIn(b);
    if (x.laenge == 0 || y.laenge == 0) {
        deu_kopiere_slot(ziel, x.laenge == 0 ? b : a);
        return;
    }
    DeuText* text = neuerText(x.laenge + y.laenge);
    kopiere(&text->bytes[0], x.text, x.laenge);
    kopiere(&text->bytes[0] + x.laenge, y.text, y.laenge);
    setzeObjekt(ziel, text);
}

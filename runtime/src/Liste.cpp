/**
 * @file Liste.cpp
 * @brief Listen (REQ-SYN-13).
 *
 * Texte sind unveränderlich. Das Kopieren der Slots ist deshalb schon eine
 * tiefe Kopie (REQ-SYN-03).
 */
#include "Intern.hpp"
#include "deutsch/diagnose/Fehlercodes.hpp"
#include "deutsch/diagnose/Fehlermeldungen.hpp"

namespace deu::laufzeit {
namespace {

/** @brief Sorgt für genug Platz. @param liste Liste. @param anzahl Benötigte Anzahl von Slots. */
void sichereKapazitaet(Liste& liste, std::int64_t anzahl) {
    if (anzahl <= liste.kapazitaet) {
        return;
    }
    std::int64_t neu = liste.kapazitaet < 4 ? 4 : liste.kapazitaet * 2;
    if (neu < anzahl) {
        neu = anzahl;
    }
    auto* daten = static_cast<Slot*>(belege(static_cast<std::size_t>(neu) * sizeof(Slot),
                                            liste.art == Wertart::TEXT ? Objektart::MIT_ZEIGERN : Objektart::OHNE_ZEIGER));
    kopiere(daten, liste.daten, static_cast<std::size_t>(liste.laenge) * sizeof(Slot));
    liste.daten = daten;
    liste.kapazitaet = neu;
}

/** @brief Sucht das erste Vorkommen eines Werts. @param liste Liste. @param wert Slot in der Elementart. @return Index ab 0 oder -1. */
std::int64_t finde(const Liste& liste, const void* wert) {
    for (std::int64_t i = 0; i < liste.laenge; ++i) {
        if (slotsGleich(liste.daten + i, wert, liste.art)) {
            return i;
        }
    }
    return -1;
}

/** @brief Entfernt ein Element und schließt die Lücke. @param liste Liste. @param index Gültiger Index ab 0. */
void entferne(Liste& liste, std::int64_t index) {
    for (std::int64_t i = index; i + 1 < liste.laenge; ++i) {
        liste.daten[i] = liste.daten[i + 1];
    }
    --liste.laenge;
    liste.daten[liste.laenge] = {};   // Alter Zeiger soll nichts am Leben halten.
}

} // namespace
} // namespace deu::laufzeit

using namespace deu::laufzeit;

void deu_liste_neu(void* ziel, std::int64_t art) {
    auto* liste = static_cast<Liste*>(belege(sizeof(Liste), Objektart::MIT_ZEIGERN));
    liste->art = static_cast<deu::Wertart>(art);
    setzeObjekt(ziel, liste);
}

void deu_liste_uebernimm(void* ziel, const void* quelle) {
    auto* z = objektIn<Liste>(ziel);
    const auto* q = objektIn<const Liste>(quelle);
    if (z == q) {
        return;
    }
    deu_liste_leeren(ziel);
    sichereKapazitaet(*z, q->laenge);
    kopiere(z->daten, q->daten, static_cast<std::size_t>(q->laenge) * sizeof(Slot));
    z->laenge = q->laenge;
}

void deu_liste_leeren(void* liste) {
    auto* l = objektIn<Liste>(liste);
    l->laenge = 0;
    l->kapazitaet = 0;
    l->daten = nullptr;
}

void deu_liste_anhaengen(void* liste, const void* wert) {
    auto* l = objektIn<Liste>(liste);
    const Slot kopie = *static_cast<const Slot*>(wert);
    sichereKapazitaet(*l, l->laenge + 1);
    l->daten[l->laenge++] = kopie;
}

void deu_liste_anhaengen_liste(void* liste, const void* quelle, std::int64_t warnen) {
    auto* l = objektIn<Liste>(liste);
    const auto* q = objektIn<const Liste>(quelle);
    const std::int64_t anzahl = q->laenge;   // Bei derselben Liste wächst die Länge in der Schleife.
    sichereKapazitaet(*l, l->laenge + anzahl);
    for (std::int64_t i = 0; i < anzahl; ++i) {
        deu_wandle_um(l->daten + l->laenge, static_cast<std::int64_t>(l->art), q->daten + i,
                      static_cast<std::int64_t>(q->art), warnen);
        ++l->laenge;
    }
}

std::int64_t deu_liste_laenge(const void* liste) { return objektIn<const Liste>(liste)->laenge; }

void deu_liste_lies(void* ziel, const void* liste, const void* position) {
    const auto* l = objektIn<const Liste>(liste);
    deu_kopiere_slot(ziel, l->daten + pruefePosition(position, l->laenge, true));
}

void deu_liste_setze(void* liste, const void* position, const void* wert) {
    auto* l = objektIn<Liste>(liste);
    deu_kopiere_slot(l->daten + pruefePosition(position, l->laenge, true), wert);
}

void deu_liste_suche(void* ziel, const void* liste, const void* wert, const void* anzeige) {
    const auto* l = objektIn<const Liste>(liste);
    const std::int64_t index = finde(*l, wert);
    if (index < 0) {
        const Einsatz einsatz{"Wert", textIn(anzeige)};
        brichAb(EXITCODE_LAUFZEITFEHLER, LAUFZEITFEHLER_WERT_NICHT_IN_LISTE, &einsatz, 1);
    }
    deu_kopiere_slot(ziel, l->daten + index);
}

void deu_liste_entferne_wert(void* liste, const void* wert, const void* anzeige) {
    auto* l = objektIn<Liste>(liste);
    const std::int64_t index = finde(*l, wert);
    if (index < 0) {
        const Einsatz einsatz{"Wert", textIn(anzeige)};
        brichAb(EXITCODE_LAUFZEITFEHLER,
                l->laenge == 0 ? LAUFZEITFEHLER_LEERE_LISTE_WERT_HERAUSNEHMEN
                               : LAUFZEITFEHLER_WERT_NICHT_IN_LISTE_HERAUSNEHMEN,
                &einsatz, 1);
    }
    entferne(*l, index);
}

void deu_liste_entferne_position(void* liste, const void* position) {
    auto* l = objektIn<Liste>(liste);
    entferne(*l, pruefePosition(position, l->laenge, true));
}

void deu_liste_entferne_letztes(void* liste) {
    auto* l = objektIn<Liste>(liste);
    if (l->laenge == 0) {
        brichAb(EXITCODE_LAUFZEITFEHLER, LAUFZEITFEHLER_LEERE_LISTE_LETZTEN_WERT_HERAUSNEHMEN);
    }
    entferne(*l, l->laenge - 1);
}

void deu_liste_waehle(void* ziel, const void* liste) {
    const auto* l = objektIn<const Liste>(liste);
    if (l->laenge == 0) {
        brichAb(EXITCODE_LAUFZEITFEHLER, LAUFZEITFEHLER_LEERE_LISTE_WERT_AUSWAEHLEN);
    }
    deu_kopiere_slot(ziel, l->daten + zufallsindex(l->laenge));
}

void deu_liste_als_text(void* ziel, const void* liste) {
    const auto* l = objektIn<const Liste>(liste);
    slotsAlsText(ziel, l->daten, l->laenge, l->art);
}

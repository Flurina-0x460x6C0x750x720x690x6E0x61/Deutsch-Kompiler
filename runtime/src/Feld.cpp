/**
 * @file Feld.cpp
 * @brief Arrays (REQ-SYN-12) und Strukturen (REQ-SYN-11).
 */
#include "Intern.hpp"
#include "deutsch/diagnose/Fehlercodes.hpp"
#include "deutsch/diagnose/Fehlermeldungen.hpp"

namespace deu::laufzeit {
namespace {

// Vor den Feldern steht ihre Anzahl. Der Objektzeiger zeigt auf das erste Feld;
// der Collector erkennt auch Zeiger in das Innere eines Objekts.
constexpr std::size_t STRUKTURKOPF = 16;

/** @brief Liefert die Anzahl der Felder. @param slot Slot mit einer Struktur. @return Anzahl. */
std::int64_t& feldanzahl(const void* slot) {
    return *reinterpret_cast<std::int64_t*>(objektIn<char>(slot) - STRUKTURKOPF);
}

/** @brief Liefert ein Feld und prüft beide Grenzen, zuerst die Zeile. @param array Array. @param zeile Position der Zeile oder nullptr. @param feld Position des Felds. @return Slot des Felds. */
Slot* feldIn(const Array& array, const void* zeile, const void* feld) {
    const std::int64_t z = zeile == nullptr ? 0 : pruefePosition(zeile, array.zeilen, false);
    return array.daten + z * array.felder + pruefePosition(feld, array.felder, false);
}

} // namespace
} // namespace deu::laufzeit

using namespace deu::laufzeit;

void deu_array_neu(void* ziel, std::int64_t zeilen, std::int64_t felder, std::int64_t art) {
    std::int64_t anzahl = 0;
    std::int64_t bytes = 0;
    if (__builtin_mul_overflow(zeilen, felder, &anzahl) ||
        __builtin_mul_overflow(anzahl, static_cast<std::int64_t>(sizeof(Slot)), &bytes)) {
        brichAb(EXITCODE_LAUFZEITFEHLER, LAUFZEITFEHLER_KEIN_SPEICHER);
    }
    const auto elementart = static_cast<deu::Wertart>(art);
    const bool istText = elementart == deu::Wertart::TEXT;
    auto* daten = static_cast<Slot*>(
        belege(static_cast<std::size_t>(bytes), istText ? Objektart::MIT_ZEIGERN : Objektart::OHNE_ZEIGER));
    if (istText) {
        for (std::int64_t i = 0; i < anzahl; ++i) {
            setzeStandardwert(daten + i, elementart);
        }
    }
    auto* array = static_cast<Array*>(belege(sizeof(Array), Objektart::MIT_ZEIGERN));
    *array = {zeilen, felder, daten, elementart};
    setzeObjekt(ziel, array);
}

void deu_array_uebernimm(void* ziel, const void* quelle) {
    auto* z = objektIn<Array>(ziel);
    const auto* q = objektIn<const Array>(quelle);
    if (z != q) {
        kopiere(z->daten, q->daten, static_cast<std::size_t>(q->zeilen * q->felder) * sizeof(Slot));
    }
}

void deu_array_lies(void* ziel, const void* array, const void* zeile, const void* feld) {
    deu_kopiere_slot(ziel, feldIn(*objektIn<const Array>(array), zeile, feld));
}

void deu_array_setze(void* array, const void* zeile, const void* feld, const void* wert) {
    deu_kopiere_slot(feldIn(*objektIn<Array>(array), zeile, feld), wert);
}

void deu_array_suche(void* ziel, const void* array, const void* wert, const void* anzeige) {
    const auto* a = objektIn<const Array>(array);
    for (std::int64_t i = 0; i < a->zeilen * a->felder; ++i) {
        if (slotsGleich(a->daten + i, wert, a->art)) {
            deu_kopiere_slot(ziel, a->daten + i);
            return;
        }
    }
    const Einsatz einsatz{"Wert", textIn(anzeige)};
    brichAb(EXITCODE_LAUFZEITFEHLER, LAUFZEITFEHLER_WERT_NICHT_IM_ARRAY, &einsatz, 1);
}

void deu_array_als_text(void* ziel, const void* array) {
    const auto* a = objektIn<const Array>(array);
    slotsAlsText(ziel, a->daten, a->zeilen * a->felder, a->art);
}

void deu_struktur_neu(void* ziel, std::int64_t felder) {
    auto* ort = static_cast<char*>(
        belege(STRUKTURKOPF + static_cast<std::size_t>(felder) * sizeof(Slot), Objektart::MIT_ZEIGERN));
    setzeObjekt(ziel, ort + STRUKTURKOPF);
    feldanzahl(ziel) = felder;
}

void deu_struktur_uebernimm(void* ziel, const void* quelle) {
    auto* z = objektIn<Slot>(ziel);
    const auto* q = objektIn<const Slot>(quelle);
    if (z != q) {
        kopiere(z, q, static_cast<std::size_t>(feldanzahl(quelle)) * sizeof(Slot));
    }
}

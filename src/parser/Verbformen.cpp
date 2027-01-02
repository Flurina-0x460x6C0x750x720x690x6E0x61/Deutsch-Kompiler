/**
 * @file Verbformen.cpp
 * @brief Tabelle der Pluralformen. Viele Formen sind unregelmäßig, deshalb gibt es keine Bildungsregel.
 */
#include "Verbformen.hpp"

#include <algorithm>
#include <iterator>

namespace deutsch::parser {
namespace {

/** @brief Verb in beiden Formen. */
struct Verb {
    std::string_view singular;   ///< 3. Person Singular.
    std::string_view plural;     ///< 3. Person Plural.
};

constexpr Verb VERBEN[] = {
    // Zuweisung und Eingabe
    {"ist", "sind"}, {"lautet", "lauten"}, {"entspricht", "entsprechen"}, {"beträgt", "betragen"}, {"misst", "messen"},
    {"beläuft", "belaufen"}, {"heißt", "heißen"}, {"wird", "werden"}, {"trägt", "tragen"}, {"hat", "haben"},
    {"nennt", "nennen"}, {"enthält", "enthalten"}, {"beinhaltet", "beinhalten"}, {"besteht", "bestehen"},
    {"besitzt", "besitzen"}, {"erhält", "erhalten"}, {"bekommt", "bekommen"}, {"führt", "führen"}, {"fragt", "fragen"},
    {"bittet", "bitten"}, {"verlangt", "verlangen"}, {"erfragt", "erfragen"}, {"fordert", "fordern"},
    {"erbittet", "erbitten"},
    // Ausgabe und Dialog
    {"sagt", "sagen"}, {"gibt", "geben"}, {"erzählt", "erzählen"}, {"meldet", "melden"}, {"verkündet", "verkünden"},
    {"äußert", "äußern"}, {"ruft", "rufen"}, {"schreit", "schreien"}, {"brüllt", "brüllen"}, {"grölt", "grölen"},
    {"kreischt", "kreischen"}, {"johlt", "johlen"}, {"poltert", "poltern"}, {"donnert", "donnern"},
    {"flüstert", "flüstern"}, {"tuschelt", "tuscheln"}, {"spricht", "sprechen"}, {"wispert", "wispern"},
    {"murmelt", "murmeln"}, {"raunt", "raunen"}, {"haucht", "hauchen"}, {"nuschelt", "nuscheln"},
    {"antwortet", "antworten"}, {"entgegnet", "entgegnen"}, {"erwidert", "erwidern"}, {"kontert", "kontern"},
    {"versetzt", "versetzen"}, {"erkundigt", "erkundigen"}, {"will", "wollen"}, {"befragt", "befragen"},
    // Rechnen und Bewegung
    {"berechnet", "berechnen"}, {"addiert", "addieren"}, {"zählt", "zählen"}, {"summiert", "summieren"},
    {"rechnet", "rechnen"}, {"ermittelt", "ermitteln"}, {"bildet", "bilden"}, {"subtrahiert", "subtrahieren"},
    {"zieht", "ziehen"}, {"multipliziert", "multiplizieren"}, {"dividiert", "dividieren"}, {"teilt", "teilen"},
    {"errechnet", "errechnen"}, {"befördert", "befördern"}, {"bringt", "bringen"}, {"transportiert", "transportieren"},
    {"fährt", "fahren"}, {"verliert", "verlieren"}, {"verbraucht", "verbrauchen"}, {"büßt", "büßen"},
    {"opfert", "opfern"},
    // Funktionen
    {"merkt", "merken"}, {"lernt", "lernen"}, {"speichert", "speichern"}, {"behält", "behalten"}, {"kennt", "kennen"},
    {"nimmt", "nehmen"}, {"übernimmt", "übernehmen"}, {"liefert", "liefern"}, {"reicht", "reichen"}, {"läuft", "laufen"},
    {"startet", "starten"}, {"lässt", "lassen"}, {"erinnert", "erinnern"},
    // Listen
    {"übergibt", "übergeben"}, {"kopiert", "kopieren"}, {"schenkt", "schenken"}, {"überreicht", "überreichen"},
    {"vermacht", "vermachen"}, {"überlässt", "überlassen"}, {"vererbt", "vererben"}, {"zeigt", "zeigen"},
    {"verweist", "verweisen"}, {"präsentiert", "präsentieren"}, {"fügt", "fügen"}, {"ergänzt", "ergänzen"},
    {"hängt", "hängen"}, {"schreibt", "schreiben"}, {"setzt", "setzen"}, {"löscht", "löschen"},
    {"entfernt", "entfernen"}, {"streicht", "streichen"}, {"tilgt", "tilgen"}, {"verwirft", "verwerfen"},
    {"holt", "holen"}, {"liest", "lesen"}, {"findet", "finden"}, {"wählt", "wählen"}, {"sucht", "suchen"},
    {"greift", "greifen"}, {"lost", "losen"}, {"pickt", "picken"}, {"erwählt", "erwählen"},
    // Dateien
    {"öffnet", "öffnen"}, {"schaut", "schauen"}, {"studiert", "studieren"}};

} // namespace

/**
 * @brief Liefert die 3. Person Plural eines Verbs.
 * @param singular Verb in der 3. Person Singular, wie es in Synonyme.md steht.
 * @return Pluralform ("sagt" → "sagen"); leer bei einem unbekannten Verb.
 */
std::string_view pluralform(std::string_view singular) {
    const auto* treffer = std::find_if(std::begin(VERBEN), std::end(VERBEN), [&](const Verb& v) { return v.singular == singular; });
    return treffer == std::end(VERBEN) ? std::string_view{} : treffer->plural;
}

} // namespace deutsch::parser

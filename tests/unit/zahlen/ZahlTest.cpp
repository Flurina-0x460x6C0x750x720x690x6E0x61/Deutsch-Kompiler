/**
 * @file ZahlTest.cpp
 * @brief Tests für Ganzzahlen und Textanalyse aus Zahl.hpp (Kommazahlen: KommazahlTest.cpp).
 *
 * Die Erwartungswerte stammen aus Python (int), nicht aus dem Prüfling.
 */
#include "TestRahmen.hpp"
#include "deutsch_laufzeit/Zahl.hpp"

#include <limits>
#include <string>

using namespace deu;

namespace {

/** @brief Liest 64 Hexziffern als 256-Bit-Wert. @param hex Ziffern, höchstwertige zuerst. @return Wert vom Typ T. */
template <class T> T vonHex(const std::string& hex) {
    T ergebnis{};
    for (std::size_t i = 0; i < 4; ++i) ergebnis.w[3 - i] = std::stoull(hex.substr(i * 16, 16), nullptr, 16);
    return ergebnis;
}
/** @brief Stellt einen 256-Bit-Wert dar. @param wert Ganzzahl oder Kommazahl. @return 64 Hexziffern, höchstwertige zuerst. */
template <class T> std::string hex(const T& wert) {
    std::string text;
    for (int i = 3; i >= 0; --i)
        for (int bit = 60; bit >= 0; bit -= 4) text += "0123456789abcdef"[(wert.w[i] >> bit) & 15U];
    return text;
}
/** @brief Liest eine Kommazahl aus ihrem Bitmuster. @param bits 64 Hexziffern. @return Kommazahl. */
[[maybe_unused]] Kommazahl k(const std::string& bits) { return vonHex<Kommazahl>(bits); }
/** @brief Baut eine Ganzzahl unabhängig vom Prüfling. @param dezimal Ziffern, optional mit "-" davor. @return Ganzzahl. */
[[maybe_unused]] Ganzzahl g(const std::string& dezimal) {
    Ganzzahl ergebnis{};
    const bool negativ = dezimal[0] == '-';
    for (std::size_t i = negativ ? 1 : 0; i < dezimal.size(); ++i) {
        unsigned __int128 uebertrag = static_cast<unsigned>(dezimal[i] - '0');
        for (auto& wort : ergebnis.w) {
            uebertrag += static_cast<unsigned __int128>(wort) * 10U;
            wort = static_cast<std::uint64_t>(uebertrag);
            uebertrag >>= 64;
        }
    }
    if (negativ) {
        unsigned __int128 uebertrag = 1;
        for (auto& wort : ergebnis.w) {
            uebertrag += static_cast<std::uint64_t>(~wort);
            wort = static_cast<std::uint64_t>(uebertrag);
            uebertrag >>= 64;
        }
    }
    return ergebnis;
}
/** @brief Schreibt eine Ganzzahl mit dem Prüfling. @param a Zahl. @return Geschriebener Text. */
std::string text(const Ganzzahl& a) {
    std::string puffer(GANZZAHL_TEXT_MAX + 1, '#');
    const std::size_t n = schreibe(puffer.data(), a);
    VERLANGE(n <= GANZZAHL_TEXT_MAX);
    PRUEFE(puffer[n] != '\0');
    return puffer.substr(0, n);
}
/** @brief Prüft Art und Leerraum eines Texts. @param t Text. @param art Erwartete Art. @param vorne Erwarteter Leerraum vorne. @param hinten Erwarteter Leerraum hinten. */
void pruefeAnalyse(const std::string& t, Textart art, std::size_t vorne = 0, std::size_t hinten = 0) {
    const Textanalyse a = analysiere(t.data(), t.size());
    const std::string name = "\"" + t + "\": ";
    PRUEFE_GLEICH(name + std::to_string(static_cast<int>(art)), name + std::to_string(static_cast<int>(a.art)));
    PRUEFE_GLEICH(name + std::to_string(vorne), name + std::to_string(a.vorne));
    PRUEFE_GLEICH(name + std::to_string(hinten), name + std::to_string(a.hinten));
}
/** @brief Prüft das Lesen einer Ganzzahl. @param t Text. @param erwartet Dezimaler Wert; nullptr bei AUSSERHALB. */
void pruefeLesen(const std::string& t, const char* erwartet) {
    Ganzzahl ziel = g("4711");
    const Zahlstatus status = liesGanzzahl(ziel, t.data(), t.size());
    PRUEFE_GLEICH(t + (erwartet ? " OK" : " AUSSERHALB"), t + (status == Zahlstatus::OK ? " OK" : status == Zahlstatus::AUSSERHALB ? " AUSSERHALB" : " ?"));
    PRUEFE_GLEICH(t + " " + hex(g(erwartet ? erwartet : "4711")), t + " " + hex(ziel));
}

const char* const MAXIMUM = "340282366920938463463374607431768211455";
const char* const MINIMUM = "-340282366920938463463374607431768211456";
const char* const UEBER_MAXIMUM = "340282366920938463463374607431768211456";
const char* const UNTER_MINIMUM = "-340282366920938463463374607431768211457";

/** @brief Rechenfall; nullptr als Ergebnis bedeutet AUSSERHALB. */
struct Ganzzahlfall { const char *a, *b, *summe, *differenz, *produkt; int vergleich; };
const Ganzzahlfall GANZZAHLFAELLE[] = {
    {"0", "0",
     "0", "0",
     "0", 0},
    {"1", "-1",
     "0", "2",
     "-1", 1},
    {"340282366920938463463374607431768211455", "0",
     "340282366920938463463374607431768211455", "340282366920938463463374607431768211455",
     "0", 1},
    {"340282366920938463463374607431768211455", "1",
     nullptr, "340282366920938463463374607431768211454",
     "340282366920938463463374607431768211455", 1},
    {"340282366920938463463374607431768211455", "340282366920938463463374607431768211455",
     nullptr, "0",
     nullptr, 0},
    {"340282366920938463463374607431768211455", "-1",
     "340282366920938463463374607431768211454", nullptr,
     "-340282366920938463463374607431768211455", 1},
    {"-340282366920938463463374607431768211456", "0",
     "-340282366920938463463374607431768211456", "-340282366920938463463374607431768211456",
     "0", -1},
    {"-340282366920938463463374607431768211456", "-1",
     nullptr, "-340282366920938463463374607431768211455",
     nullptr, -1},
    {"-340282366920938463463374607431768211456", "1",
     "-340282366920938463463374607431768211455", nullptr,
     "-340282366920938463463374607431768211456", -1},
    {"-340282366920938463463374607431768211456", "-340282366920938463463374607431768211456",
     nullptr, "0",
     nullptr, 0},
    {"-340282366920938463463374607431768211456", "340282366920938463463374607431768211455",
     "-1", nullptr,
     nullptr, -1},
    {"0", "-340282366920938463463374607431768211456",
     "-340282366920938463463374607431768211456", nullptr,
     "0", 1},
    {"-1", "-340282366920938463463374607431768211456",
     nullptr, "340282366920938463463374607431768211455",
     nullptr, 1},
    {"340282366920938463463374607431768211454", "1",
     "340282366920938463463374607431768211455", "340282366920938463463374607431768211453",
     "340282366920938463463374607431768211454", 1},
    {"-340282366920938463463374607431768211455", "-1",
     "-340282366920938463463374607431768211456", "-340282366920938463463374607431768211454",
     "340282366920938463463374607431768211455", -1},
    {"18446744073709551615", "1",
     "18446744073709551616", "18446744073709551614",
     "18446744073709551615", 1},
    {"18446744073709551616", "-1",
     "18446744073709551615", "18446744073709551617",
     "-18446744073709551616", 1},
    {"18446744073709551616", "18446744073709551616",
     "36893488147419103232", "0",
     nullptr, 0},
    {"18446744073709551616", "18446744073709551615",
     "36893488147419103231", "1",
     "340282366920938463444927863358058659840", 1},
    {"-18446744073709551616", "18446744073709551616",
     "0", "-36893488147419103232",
     "-340282366920938463463374607431768211456", -1},
    {"-18446744073709551616", "-18446744073709551616",
     "-36893488147419103232", "0",
     nullptr, 0},
    {"170141183460469231731687303715884105728", "2",
     "170141183460469231731687303715884105730", "170141183460469231731687303715884105726",
     nullptr, 1},
    {"170141183460469231731687303715884105728", "-2",
     "170141183460469231731687303715884105726", "170141183460469231731687303715884105730",
     "-340282366920938463463374607431768211456", 1},
    {"18446744073709551615", "18446744073709551617",
     "36893488147419103232", "-2",
     "340282366920938463463374607431768211455", -1},
    {"3", "-7",
     "-4", "10",
     "-21", 1},
    {"340282366920938463463374607431768211455", "2",
     nullptr, "340282366920938463463374607431768211453",
     nullptr, 1},
    {"-340282366920938463463374607431768211456", "2",
     "-340282366920938463463374607431768211454", nullptr,
     nullptr, -1},
    {"1", "-340282366920938463463374607431768211456",
     "-340282366920938463463374607431768211455", nullptr,
     "-340282366920938463463374607431768211456", 1},
    {"1", "340282366920938463463374607431768211455",
     nullptr, "-340282366920938463463374607431768211454",
     "340282366920938463463374607431768211455", -1},
    {"-703522804980", "82297603939414205115434461264733389503",
     "82297603939414205115434460561210584523", "-82297603939414205115434461968256194483",
     nullptr, -1},
    {"-114482969451", "54732743232424017409145942618065897305",
     "54732743232424017409145942503582927854", "-54732743232424017409145942732548866756",
     nullptr, -1},
    {"-400960934859", "-11128002533244650082",
     "-11128002934205584941", "11128002132283715223",
     "4461894298843095123439051008438", 1},
    {"-112845051484970423162657134645482828379", "-2896567715127970044",
     "-112845051484970423165553702360610798423", "-112845051484970423159760566930354858335",
     nullptr, -1},
    {"-994772969095893646396505569744", "10041470677475480693",
     "-994772969085852175719030089051", "-994772969105935117073981050437",
     nullptr, -1},
    {"-112616893997536909973265252865174376234", "183858682",
     "-112616893997536909973265252864990517552", "-112616893997536909973265252865358234916",
     nullptr, -1},
    {"-28182645504745951891", "-10873981957158210740",
     "-39056627461904162631", "-17308663547587741151",
     "306457578723593435931987561247679509340", -1},
    {"-10687325698669510025", "-62789376027057295004057313696916770470",
     "-62789376027057295014744639395586280495", "62789376027057294993369987998247260445",
     nullptr, 1},
    {"-118102668080267458495545451322165043550", "-44791732009661866215099498466566443976",
     "-162894400089929324710644949788731487526", "-73310936070605592280445952855598599574",
     nullptr, -1},
    {"72310066515005858348505873298293290729", "66343036572236836677168464913678314694",
     "138653103087242695025674338211971605423", "5967029942769021671337408384614976035",
     nullptr, 1},
    {"-14431252415988621877", "-20223314482800514384766456467303854173",
     "-20223314482800514399197708883292476050", "20223314482800514370335204051315232296",
     nullptr, 1},
    {"178547093391", "49791142265753538823838628140487379606",
     "49791142265753538823838628319034472997", "-49791142265753538823838627961940286215",
     nullptr, -1},
    {"-1172101206330750651658364079529", "-38423686266694472482766713116534532991",
     "-38423687438795678813517364774898612520", "38423685094593266152016061458170453462",
     nullptr, 1},
    {"-3644568382951354322", "17623368660724696241",
     "13978800277773341919", "-21267937043676050563",
     "-64229572221972981070082643483012503602", -1},
    {"-6025986117908654228", "-257448538",
     "-6025986118166102766", "-6025986117651205690",
     "1551381316063878648546118664", -1},
    {"17623463397321960037", "-13013571516189019229",
     "4609891881132940808", "30637034913510979266",
     "-229344201283988823282465023642962551473", 1},
    {"828624873825224397453103728279", "-16411726908796213082",
     "828624873808812670544307515197", "828624873841636124361899941361",
     nullptr, 1},
    {"430803594973", "-71801209735888026858639619827670892272",
     "-71801209735888026858639619396867297299", "71801209735888026858639620258474487245",
     nullptr, 1},
    {"-236518887198459099562735431832", "6368145832274802379",
     "-236518887192090953730460629453", "-236518887204827245395010234211",
     nullptr, -1},
    {"1170364484791605345254377926766", "-30818781706776385708941661145811227638",
     "-30818780536411900917336315891433300872", "30818782877140870500547006400189154404",
     nullptr, 1},
};
/** @brief Restfall mit vorzeichenlosen 256-Bit-Werten in Hexziffern. */
struct Restfall { const char *a, *b, *rest; };
const Restfall RESTFAELLE[] = {
    {"0000000000000000000000000000000000000000000000000000000000000000",
     "0000000000000000000000000000000000000000000000000000000000000001",
     "0000000000000000000000000000000000000000000000000000000000000000"},
    {"0000000000000000000000000000000000000000000000000000000000000000",
     "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff",
     "0000000000000000000000000000000000000000000000000000000000000000"},
    {"0000000000000000000000000000000000000000000000000000000000000005",
     "0000000000000000000000000000000000000000000000000000000000000001",
     "0000000000000000000000000000000000000000000000000000000000000000"},
    {"0000000000000000000000000000000000000000000000000000000000000005",
     "0000000000000000000000000000000000000000000000000000000000000005",
     "0000000000000000000000000000000000000000000000000000000000000000"},
    {"0000000000000000000000000000000000000000000000000000000000000005",
     "0000000000000000000000000000000000000000000000000000000000000007",
     "0000000000000000000000000000000000000000000000000000000000000005"},
    {"0000000000000000000000000000000000000000000000000000000000000007",
     "0000000000000000000000000000000000000000000000000000000000000005",
     "0000000000000000000000000000000000000000000000000000000000000002"},
    {"ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff",
     "0000000000000000000000000000000000000000000000000000000000000001",
     "0000000000000000000000000000000000000000000000000000000000000000"},
    {"ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff",
     "0000000000000000000000000000000000000000000000000000000000000002",
     "0000000000000000000000000000000000000000000000000000000000000001"},
    {"ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff",
     "000000000000000000000000000000000000000000000000000000000000000a",
     "0000000000000000000000000000000000000000000000000000000000000005"},
    {"ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff",
     "8000000000000000000000000000000000000000000000000000000000000000",
     "7fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff"},
    {"ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff",
     "fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffe",
     "0000000000000000000000000000000000000000000000000000000000000001"},
    {"ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff",
     "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff",
     "0000000000000000000000000000000000000000000000000000000000000000"},
    {"8000000000000000000000000000000000000000000000000000000000000000",
     "0000000000000000000000000000000000000000000000000000000000000003",
     "0000000000000000000000000000000000000000000000000000000000000002"},
    {"8000000000000000000000000000000000000000000000000000000000000000",
     "8000000000000000000000000000000000000000000000000000000000000001",
     "8000000000000000000000000000000000000000000000000000000000000000"},
    {"8000000000000000000000000000000000000000000000000000000000000001",
     "8000000000000000000000000000000000000000000000000000000000000000",
     "0000000000000000000000000000000000000000000000000000000000000001"},
    {"0000000000000000000000000000000000000000000000010000000000000000",
     "000000000000000000000000000000000000000000000000ffffffffffffffff",
     "0000000000000000000000000000000000000000000000000000000000000001"},
    {"0000000000000000000000000000000100000000000000000000000000000000",
     "0000000000000000000000000000000000000000000000010000000000000001",
     "0000000000000000000000000000000000000000000000000000000000000001"},
    {"2399c5b024be0816e98abd2bd4b90d9855c576214f1657a1c7404fc6e84e8487",
     "000000000000000000000000000000000fb296aa6f96e970658cf34c9984ca13",
     "000000000000000000000000000000000440d78cc3c05b5253b4991971b7a56a"},
    {"e94f06e1f57e41eb4b33b6d1fd085e4ec26c81a559a5587e7fb6024d00dfb48b",
     "0000000000000000000000000000000000000000000000002fec21013e191e27",
     "0000000000000000000000000000000000000000000000000385f0507e25e434"},
    {"77a38c60de8c386e8278bdc9b1eb9188a1c08f9844755a6a61e3f1844f0b98ca",
     "000000000000000000000000000000002206e64e72249035c033c309f8573277",
     "000000000000000000000000000000000a6ef7068b6a9fc2f28d7cb30d55d923"},
    {"9f2993d18a9ac952f90781ba5ddaab044885bfba8ebdfe6e4faad9b030add9f8",
     "0000000000000000000000000000000000000000000000000000000000000003",
     "0000000000000000000000000000000000000000000000000000000000000002"},
    {"1b1b49867f234eee26ba38ac4d606b1fb7c0e996da12a9f93198c9850220a2ff",
     "0000000000000000000000000000000000000000000000000000000000000005",
     "0000000000000000000000000000000000000000000000000000000000000000"},
    {"d388d79717f51c14fcf323fff068c153799f40ba257cc223485b6bdfa9c3398e",
     "0000000000000017939f38afcb379399ddbcba00d37dfbf0b4db082da1704acd",
     "000000000000000329c887cd28b23016504790d781207789fb77a858f6801876"},
    {"7868feddf90c70871185d13f2d4edef052e00dda58a3dfaa08a66ac9d7746f38",
     "2b97703b406b404e2443188fc679ff9fd1a833aedcfe6e8a53c2d3a7d4e1b99d",
     "213a1e677835efeac8ffa01fa05adfb0af8fa67c9ea702956120c37a2db0fbfe"},
    {"a0df0b1f9d889841f07588fc45d9c41ef606cf2d090cd23c481f694c98ccb6be",
     "0000000000000000000000000000000000000000000000000000000000000007",
     "0000000000000000000000000000000000000000000000000000000000000002"},
    {"15844889aeb08f3adf1679b0ad89601e8cad89d6dfea72272a69243bd55393a8",
     "00000000000000cff4c2274f3b646f02e9b574d0764763286deb564114fa5ed1",
     "00000000000000452aa2eb3d4d35cb789a4e387fa671b312f09467b381e3cd3c"},
    {"1de5e09ca95875fa37a15228364862d49bcf14e73ec850b2b0634f9dc05aaf0a",
     "00000000000000000000000000000000a2815777fb1da139a79feab5416d5349",
     "0000000000000000000000000000000000a90a9181d7f518cc98d858babd9cf3"},
    {"4cca6e703791347d35371b85b9f2835c6e73c8c7d0bd2df8f6aae1ee98c5824d",
     "da92644c535081a31a2b75a77be36e7ad1b32bf15b2c7d17b926dda95cfd5c99",
     "4cca6e703791347d35371b85b9f2835c6e73c8c7d0bd2df8f6aae1ee98c5824d"},
    {"17498034855fce3f6f43e056f04e908cf28c9fa2f4a485d52fe6a4c819974b8a",
     "000000000000000000000000000000000000000000000001e2a74715c84b281b",
     "0000000000000000000000000000000000000000000000010a145069358da55b"},
    {"a60873cd0cc67c4a673c8c649bea9f713903bc01e76257fc74277ceef9d0de18",
     "0000000000000000000000000000000000000000000000000000000000000005",
     "0000000000000000000000000000000000000000000000000000000000000003"},
    {"d94bea824c3ef71b13880d3c1c80ae0e1804a1755722b7cd923b9c8a18107abf",
     "00000000000000000000000000000000000000000000000091bb670201a949d7",
     "00000000000000000000000000000000000000000000000022c007d35ffa40a9"},
    {"067c3605ac742e0dd7d46c3a51bc037220dcdd9a5eb7b1fa95a83aa39c67669c",
     "0000000000000000000000000000000000000000000000000000000000000003",
     "0000000000000000000000000000000000000000000000000000000000000001"},
    {"205c94aaa22a232c598fac631571ce885d32b6db351ec85e24275020684ccc5e",
     "000000000000004453b077d146b1d0096f4608c19311ebec37b6d39dcdeacc63",
     "0000000000000042058feb6bf25ebd7ce4f62cedc6beb470558b1fb3461877ea"},
    {"99bb9e4b2d7e2d3b11018b11743b19cdaedd0e573e09fd05d714baf3bc604fbf",
     "0000000000000000000000000000000000000000000000000000000000000007",
     "0000000000000000000000000000000000000000000000000000000000000001"},
    {"08b1446623b4a0a4d2ac05058443841d91c5087a300729834642f74ee5f8a3b8",
     "f3371016737c67f7a26cf8f4d576c2f0e0d75608bdf15152dbaeaf858c5f6e75",
     "08b1446623b4a0a4d2ac05058443841d91c5087a300729834642f74ee5f8a3b8"},
    {"2a7074e5b7acf9306d1e16ddd04c42917e0f37a672c641c05bf4894a84b82436",
     "3e951a1f49b7c95259115bcf84122a3cac24d1eb14802b0b259d23c9ef3e32d7",
     "2a7074e5b7acf9306d1e16ddd04c42917e0f37a672c641c05bf4894a84b82436"},
    {"bdb7078c1dc5a5d8425c7fc6a92b48acc0d1143628c39ac493eacdf398f741e5",
     "0000000000000038a252569a21d45a21b6593791cab5991e83c1106d75f1b731",
     "000000000000001b3d7b118f4c0ba21e3d5b1b597e201e917eee3b65b1ad4951"},
};

/** @brief Rechenfunktion mit zwei Operanden. */
using Rechenfunktion = Zahlstatus (*)(Ganzzahl&, const Ganzzahl&, const Ganzzahl&);
/** @brief Prüft eine Rechnung samt "Ziel unverändert". @param name Operation. @param f Prüfling. @param a Links. @param b Rechts. @param erwartet Ergebnis oder nullptr. */
void pruefeRechnung(const char* name, Rechenfunktion f, const char* a, const char* b, const char* erwartet) {
    const std::string fall = std::string(a) + name + b + " = ";
    Ganzzahl ziel = g("4711");
    const Zahlstatus status = f(ziel, g(a), g(b));
    PRUEFE_GLEICH(fall + (erwartet ? "0" : "1"), fall + std::to_string(static_cast<int>(status)));
    PRUEFE_GLEICH(fall + hex(g(erwartet ? erwartet : "4711")), fall + hex(ziel));
}

} // namespace

TEST(Ganzzahl, AusMaschinenzahl) {
    PRUEFE_GLEICH(hex(g("0")), hex(ganzzahlAus(0)));
    PRUEFE_GLEICH(hex(g("1")), hex(ganzzahlAus(1)));
    PRUEFE_GLEICH(std::string(64, 'f'), hex(ganzzahlAus(-1)));
    PRUEFE_GLEICH(hex(g("9223372036854775807")), hex(ganzzahlAus(std::numeric_limits<std::int64_t>::max())));
    PRUEFE_GLEICH(hex(g("-9223372036854775808")), hex(ganzzahlAus(std::numeric_limits<std::int64_t>::min())));
}
TEST(Ganzzahl, Wertebereich) {
    for (const char* t : {"0", "1", "-1", MAXIMUM, MINIMUM}) PRUEFE(imWertebereich(g(t)));
    for (const char* t : {UEBER_MAXIMUM, UNTER_MINIMUM}) PRUEFE(!imWertebereich(g(t)));
    PRUEFE(!imWertebereich(vonHex<Ganzzahl>("7fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff")));
    PRUEFE(!imWertebereich(vonHex<Ganzzahl>("8000000000000000000000000000000000000000000000000000000000000000")));
    PRUEFE(!imWertebereich(vonHex<Ganzzahl>("0000000000000001000000000000000000000000000000000000000000000000")));
    PRUEFE(!imWertebereich(vonHex<Ganzzahl>("ffffffffffffffff000000000000000000000000000000000000000000000000")));
}
TEST(Ganzzahl, AlsMaschinenzahlPasst) {
    for (const std::int64_t wert : {std::int64_t{0}, std::int64_t{1}, std::int64_t{-1}, std::numeric_limits<std::int64_t>::max(), std::numeric_limits<std::int64_t>::min()}) {
        std::int64_t ziel = 4711;
        PRUEFE(alsMaschinenzahl(g(std::to_string(wert)), ziel));
        PRUEFE_GLEICH(wert, ziel);
    }
}
TEST(Ganzzahl, AlsMaschinenzahlZuGross) {
    for (const char* t : {"9223372036854775808", "-9223372036854775809", "18446744073709551615", "18446744073709551616", "-18446744073709551616", MAXIMUM, MINIMUM}) {
        std::int64_t ziel = 4711;
        PRUEFE(!alsMaschinenzahl(g(t), ziel));
        PRUEFE_GLEICH(4711, ziel);
    }
}
TEST(Ganzzahl, Addiere) {
    for (const auto& f : GANZZAHLFAELLE) pruefeRechnung(" + ", addiere, f.a, f.b, f.summe);
}
TEST(Ganzzahl, Subtrahiere) {
    for (const auto& f : GANZZAHLFAELLE) pruefeRechnung(" - ", subtrahiere, f.a, f.b, f.differenz);
}
TEST(Ganzzahl, Multipliziere) {
    for (const auto& f : GANZZAHLFAELLE) pruefeRechnung(" * ", multipliziere, f.a, f.b, f.produkt);
}
TEST(Ganzzahl, Negiere) {
    const char* const faelle[][2] = {{"0", "0"}, {"1", "-1"}, {"-1", "1"}, {"18446744073709551616", "-18446744073709551616"},
                                     {MAXIMUM, "-340282366920938463463374607431768211455"}, {"-340282366920938463463374607431768211455", MAXIMUM}};
    for (const auto& f : faelle) {
        Ganzzahl ziel{};
        PRUEFE_GLEICH(Zahlstatus::OK, negiere(ziel, g(f[0])));
        PRUEFE_GLEICH(hex(g(f[1])), hex(ziel));
    }
    Ganzzahl ziel = g("4711");
    PRUEFE_GLEICH(Zahlstatus::AUSSERHALB, negiere(ziel, g(MINIMUM)));
    PRUEFE_GLEICH(hex(g("4711")), hex(ziel));
}
TEST(Ganzzahl, Vergleiche) {
    for (const auto& f : GANZZAHLFAELLE) {
        PRUEFE_GLEICH(f.vergleich, vergleiche(g(f.a), g(f.b)));
        PRUEFE_GLEICH(-f.vergleich, vergleiche(g(f.b), g(f.a)));
        PRUEFE_GLEICH(0, vergleiche(g(f.a), g(f.a)));
    }
}
TEST(Ganzzahl, RestVorzeichenlos) {
    for (const auto& f : RESTFAELLE) {
        const std::string fall = std::string(f.a) + " mod " + f.b + " = ";
        PRUEFE_GLEICH(fall + f.rest, fall + hex(restVon(vonHex<Ganzzahl>(f.a), vonHex<Ganzzahl>(f.b))));
    }
}
TEST(Ganzzahl, Schreibe) {
    for (const char* t : {"0", "1", "-1", "9", "10", "-10", "1000000000000000000", "10000000000000000000", "18446744073709551616", "100000000000000000000000000000000000000", "-100000000000000000005", MAXIMUM, MINIMUM})
        PRUEFE_GLEICH(std::string(t), text(g(t)));
}
TEST(Ganzzahl, SchreibeGanzeSpeicherbreite) {
    // GANZZAHL_TEXT_MAX: "nimmt jede Ganzzahl als Text auf", also auch ±2^255.
    PRUEFE_GLEICH(std::string("57896044618658097711785492504343953926634992332820282019728792003956564819967"), text(vonHex<Ganzzahl>("7fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff")));
    PRUEFE_GLEICH(std::string("-57896044618658097711785492504343953926634992332820282019728792003956564819968"), text(vonHex<Ganzzahl>("8000000000000000000000000000000000000000000000000000000000000000")));
}

TEST(Textanalyse, Ganzzahl) {
    for (const char* t : {"22", "0", "007", "+5", "-5", "1e5", "1E5", "1e+5", "5e0", "1,5e1", "1,0e1", "1,00e2", "-1,25E+2", "1e99999999999999999999999999"})
        pruefeAnalyse(t, Textart::GANZZAHL);
    pruefeAnalyse(std::string(500, '9'), Textart::GANZZAHL);
}
TEST(Textanalyse, Kommazahl) {
    for (const char* t : {"1,25", "0,0", "-1,0", "+1,5", "1e-5", "1E-5", "1,0e0", "1,25e1", "1,000e2", "100e-2", "1,5e-1"})
        pruefeAnalyse(t, Textart::KOMMAZAHL);
}
TEST(Textanalyse, LeerraumUmZahl) {
    pruefeAnalyse(" 5 ", Textart::GANZZAHL, 1, 1);
    pruefeAnalyse(" \t5", Textart::GANZZAHL, 2, 0);
    pruefeAnalyse("-5\t  ", Textart::GANZZAHL, 0, 3);
    pruefeAnalyse("  1,5 ", Textart::KOMMAZAHL, 2, 1);
}
TEST(Textanalyse, NurLeerraum) {
    pruefeAnalyse(" ", Textart::NUR_LEERRAUM, 1, 0);
    pruefeAnalyse("\t", Textart::NUR_LEERRAUM, 1, 0);
    pruefeAnalyse(" \t  ", Textart::NUR_LEERRAUM, 4, 0);
}
TEST(Textanalyse, Text) {
    for (const char* t : {"", "Anna", " Anna ", "+", "-", " - ", "+ 5", "--5", "+-5", "1,", ",5", "1,,5", "1,5,5", "1.5", "1e", "1e+", "e5", "1,e5", "1e5,0", "1e5e5", "1 000", "5a", "a5", "0x10",
                          "5\n", "\n5", "\n", "5\r", "\xC2\xA0", "\xC2\xA0" "5", "\xE2\x88\x92" "5", "ä"})
        pruefeAnalyse(t, Textart::TEXT);
    pruefeAnalyse(std::string("5\0", 2), Textart::TEXT);
}
TEST(Textanalyse, LaengeBegrenztDenText) {
    const Textanalyse a = analysiere("12abc", 2);
    PRUEFE_GLEICH(Textart::GANZZAHL, a.art);
}
TEST(ByteSumme, Summen) {
    PRUEFE_GLEICH(hex(g("0")), hex(byteSumme("", 0)));
    PRUEFE_GLEICH(hex(g("382")), hex(byteSumme("Anna", 4)));
    PRUEFE_GLEICH(hex(g("359")), hex(byteSumme("\xC3\xA4", 2))); // ä
    PRUEFE_GLEICH(hex(g("510")), hex(byteSumme("\xFF\xFF", 2)));
    PRUEFE_GLEICH(hex(g("195")), hex(byteSumme("a\0b", 3)));
    PRUEFE_GLEICH(hex(g("65")), hex(byteSumme("Anna", 1)));
    const std::string lang(100000, '\xFF');
    PRUEFE_GLEICH(hex(g("25500000")), hex(byteSumme(lang.data(), lang.size())));
}
TEST(LiesGanzzahl, Gueltig) {
    pruefeLesen("0", "0");
    pruefeLesen("22", "22");
    pruefeLesen("+5", "5");
    pruefeLesen("-5", "-5");
    pruefeLesen(" \t5 ", "5");
    pruefeLesen("007", "7");
    pruefeLesen("1e5", "100000");
    pruefeLesen("-1E+5", "-100000");
    pruefeLesen("1,5e1", "15");
    pruefeLesen("1,00e2", "100");
    pruefeLesen("-1,25e4", "-12500");
    pruefeLesen("0e5", "0");
    pruefeLesen("1e38", "100000000000000000000000000000000000000");
    pruefeLesen("0," + std::string(199, '0') + "1e200", "1");
    pruefeLesen(std::string(300, '0') + "42", "42");
}
TEST(LiesGanzzahl, Grenzen) {
    pruefeLesen(MAXIMUM, MAXIMUM);
    pruefeLesen(MINIMUM, MINIMUM);
    pruefeLesen("3,40282366920938463463374607431768211455e38", MAXIMUM);
    pruefeLesen(UEBER_MAXIMUM, nullptr);
    pruefeLesen(UNTER_MINIMUM, nullptr);
    pruefeLesen("1e39", nullptr);
    pruefeLesen("-1e39", nullptr);
    pruefeLesen("1e77", nullptr);
    pruefeLesen("1e78", nullptr);
    pruefeLesen("115792089237316195423570985008687907853269984665640564039457584007913129639936", nullptr);
    pruefeLesen("115792089237316195423570985008687907853269984665640564039457584007913129639941", nullptr);
    pruefeLesen("1e99999999999999999999999999", nullptr);
    pruefeLesen("-1e18446744073709551616", nullptr);
    pruefeLesen(std::string(1000, '9'), nullptr);
}

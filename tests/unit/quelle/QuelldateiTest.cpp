/**
 * @file QuelldateiTest.cpp
 * @brief Tests zu Quelldatei.hpp und Quellposition.hpp (REQ-CLI-01, REQ-FILE-06, REQ-FILE-07, NFR-02).
 */
#include <stdlib.h>
#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "TestRahmen.hpp"
#include "deutsch/quelle/Quelldatei.hpp"

using namespace deutsch::quelle;
namespace fs = std::filesystem;

namespace {

const std::string BOM = "\xEF\xBB\xBF";   ///< UTF-8-BOM.

/** @brief Eigener temporärer Ordner; wird am Ende des Testfalls gelöscht. */
class TempOrdner {
public:
    /** @brief Legt den Ordner an. */
    TempOrdner() {
        std::string muster = (fs::temp_directory_path() / "deutsch-quelldatei-XXXXXX").string();
        if (mkdtemp(muster.data()) == nullptr) throw std::runtime_error("Temporärer Ordner fehlt");
        pfad_ = muster;
    }
    /** @brief Löscht den Ordner samt Inhalt. */
    ~TempOrdner() {
        std::error_code fehler;
        fs::remove_all(pfad_, fehler);
    }
    TempOrdner(const TempOrdner&) = delete;
    TempOrdner& operator=(const TempOrdner&) = delete;

    /** @brief Liefert den Ordner. @return Absoluter Pfad. */
    const fs::path& pfad() const { return pfad_; }

    /** @brief Schreibt eine Datei in den Ordner. @param name Dateiname. @param inhalt Rohe Bytes. @return Pfad der Datei. */
    std::string schreibe(const std::string& name, const std::string& inhalt) const {
        const fs::path ziel = pfad_ / name;
        std::ofstream aus(ziel, std::ios::binary);
        aus.write(inhalt.data(), static_cast<std::streamsize>(inhalt.size()));
        if (!aus) throw std::runtime_error("Testdatei nicht geschrieben");
        return ziel.string();
    }

private:
    fs::path pfad_;
};

/** @brief Wechselt das Arbeitsverzeichnis und stellt es am Ende wieder her. */
class Arbeitsverzeichnis {
public:
    /** @brief Wechselt das Verzeichnis. @param ziel Neues Arbeitsverzeichnis. */
    explicit Arbeitsverzeichnis(const fs::path& ziel) : vorher_(fs::current_path()) { fs::current_path(ziel); }
    /** @brief Stellt das vorige Verzeichnis wieder her. */
    ~Arbeitsverzeichnis() {
        std::error_code fehler;
        fs::current_path(vorher_, fehler);
    }
    Arbeitsverzeichnis(const Arbeitsverzeichnis&) = delete;
    Arbeitsverzeichnis& operator=(const Arbeitsverzeichnis&) = delete;

private:
    fs::path vorher_;
};

/** @brief Prüft, dass eine Datei mit unverändertem Inhalt gelesen wird. @param inhalt Rohe Bytes. */
void pruefeUnveraendert(const std::string& inhalt) {
    const TempOrdner ordner;
    const Ladeergebnis ist = ladeDatei(ordner.schreibe("Test.deu", inhalt));
    PRUEFE_GLEICH(Ladefehler::KEINER, ist.fehler);
    PRUEFE(ist.bytes == inhalt);
}

/** @brief Prüft, dass eine Datei als fehlend gilt. @param pfad Pfad. */
void pruefeFehlt(const std::string& pfad) {
    const Ladeergebnis ist = ladeDatei(pfad);
    PRUEFE_GLEICH(Ladefehler::FEHLT, ist.fehler);
    PRUEFE_GLEICH("", ist.bytes);
}

} // namespace

TEST(LadeDatei, LiestUnveraendert) {
    pruefeUnveraendert("Anna ist 5.\n");
    pruefeUnveraendert("Größe ist 5.\r\nEmma ist 2.\r\n\n");
    pruefeUnveraendert(BOM + "Anna ist 5.");
    pruefeUnveraendert(std::string("a\0b\xFF\x1A\0", 6));
}

TEST(LadeDatei, LeereDateiIstKeinFehler) { pruefeUnveraendert(""); }

TEST(LadeDatei, GrosseDatei) {
    std::string inhalt;
    for (int i = 0; i < 200000; ++i) inhalt += "Anna ist " + std::to_string(i) + ".\n";
    pruefeUnveraendert(inhalt);
}

TEST(LadeDatei, RelativerPfadAbArbeitsverzeichnis) {
    const TempOrdner ordner;
    fs::create_directory(ordner.pfad() / "unter");
    ordner.schreibe("unter/Test.deu", "innen");
    ordner.schreibe("Test.deu", "aussen");
    const Arbeitsverzeichnis wechsel(ordner.pfad());
    PRUEFE_GLEICH("aussen", ladeDatei("Test.deu").bytes);
    PRUEFE_GLEICH("innen", ladeDatei("unter/Test.deu").bytes);
    PRUEFE_GLEICH("aussen", ladeDatei("unter/../Test.deu").bytes);
}

TEST(LadeDatei, FehlendeDatei) {
    const TempOrdner ordner;
    pruefeFehlt((ordner.pfad() / "Fehlt.deu").string());
    pruefeFehlt((ordner.pfad() / "KeinOrdner" / "Fehlt.deu").string());
    pruefeFehlt("");
}

TEST(LadeDatei, VerzeichnisGiltAlsFehlend) {
    const TempOrdner ordner;
    fs::create_directory(ordner.pfad() / "Ordner.deu");
    pruefeFehlt(ordner.pfad().string());
    pruefeFehlt((ordner.pfad() / "Ordner.deu").string());
}

TEST(LadeDatei, FehlendeLeserechte) {
    if (geteuid() == 0) return;   // root darf jede Datei lesen
    const TempOrdner ordner;
    const std::string pfad = ordner.schreibe("Geheim.deu", "Anna ist 5.");
    fs::permissions(pfad, fs::perms::none);
    const Ladeergebnis ist = ladeDatei(pfad);
    PRUEFE_GLEICH(Ladefehler::KEINE_LESERECHTE, ist.fehler);
    PRUEFE_GLEICH("", ist.bytes);
}

TEST(LadeDatei, FehlendeSchreibrechteWerdenIgnoriert) {
    const TempOrdner ordner;
    const std::string pfad = ordner.schreibe("NurLesen.deu", "Anna ist 5.");
    fs::permissions(pfad, fs::perms::owner_read);
    const Ladeergebnis ist = ladeDatei(pfad);
    PRUEFE_GLEICH(Ladefehler::KEINER, ist.fehler);
    PRUEFE_GLEICH("Anna ist 5.", ist.bytes);
}

TEST(DateinameVon, TeilHinterDemLetztenSchraegstrich) {
    PRUEFE_GLEICH("Test.deu", dateinameVon("Test.deu"));
    PRUEFE_GLEICH("Test.deu", dateinameVon("ordner/Test.deu"));
    PRUEFE_GLEICH("Test.deu", dateinameVon("/a/b.c/Test.deu"));
    PRUEFE_GLEICH("Test.deu", dateinameVon("../Test.deu"));
    PRUEFE_GLEICH("Test.deu", dateinameVon("a//Test.deu"));
    PRUEFE_GLEICH("Größe.deu", dateinameVon("Maße/Größe.deu"));
    PRUEFE_GLEICH("Test", dateinameVon("ordner/Test"));
}

TEST(DateinameVon, LeererTeil) {
    PRUEFE_GLEICH("", dateinameVon(""));
    PRUEFE_GLEICH("", dateinameVon("/"));
    PRUEFE_GLEICH("", dateinameVon("ordner/"));
}

TEST(BibliotheknameVon, OhneVerzeichnisseUndLetzteEndung) {
    PRUEFE_GLEICH("Multiplikation", bibliotheknameVon("Multiplikation.deu"));
    PRUEFE_GLEICH("Multiplikation", bibliotheknameVon("/a/b/Multiplikation.deu"));
    PRUEFE_GLEICH("Liste", bibliotheknameVon("Liste.DEU"));
    PRUEFE_GLEICH("Größe", bibliotheknameVon("Größe.txt"));
    PRUEFE_GLEICH("Test.alt", bibliotheknameVon("Test.alt.deu"));
}

TEST(BibliotheknameVon, OhneEndung) {
    PRUEFE_GLEICH("Test", bibliotheknameVon("Test"));
    PRUEFE_GLEICH("Test", bibliotheknameVon("ordner.d/Test"));
    PRUEFE_GLEICH("Test", bibliotheknameVon("../Test"));
    PRUEFE_GLEICH("", bibliotheknameVon(""));
}

TEST(Quellverwaltung, LeerNachDemAnlegen) {
    const Quellverwaltung verwaltung;
    PRUEFE_GLEICH(0u, verwaltung.anzahl());
}

TEST(Quellverwaltung, NummeriertFortlaufendAbNull) {
    Quellverwaltung verwaltung;
    PRUEFE_GLEICH(0u, verwaltung.fuegeHinzu("B.deu", "b"));
    PRUEFE_GLEICH(1u, verwaltung.fuegeHinzu("A.deu", "a"));
    PRUEFE_GLEICH(2u, verwaltung.fuegeHinzu("B.deu", "b"));
    PRUEFE_GLEICH(3u, verwaltung.anzahl());
    PRUEFE_GLEICH("B.deu", verwaltung.datei(0).pfad);
    PRUEFE_GLEICH("A.deu", verwaltung.datei(1).pfad);
}

TEST(Quellverwaltung, FuelltAlleAngaben) {
    Quellverwaltung verwaltung;
    verwaltung.fuegeHinzu("Erste.deu", "");
    const DateiId id = verwaltung.fuegeHinzu("../ordner/Größe.alt.deu", "Anna ist 5.\r\n");
    const Quelldatei& datei = verwaltung.datei(id);
    PRUEFE_GLEICH(id, datei.id);
    PRUEFE_GLEICH("../ordner/Größe.alt.deu", datei.pfad);
    PRUEFE_GLEICH("Größe.alt.deu", datei.dateiname);
    PRUEFE_GLEICH("Größe.alt", datei.bibliothekname);
    PRUEFE_GLEICH("Anna ist 5.\r\n", datei.inhalt);
    PRUEFE_GLEICH("", verwaltung.datei(0).inhalt);
}

TEST(Quellverwaltung, EntferntFuehrendesBom) {
    Quellverwaltung verwaltung;
    PRUEFE_GLEICH("Anna", verwaltung.datei(verwaltung.fuegeHinzu("A", BOM + "Anna")).inhalt);
    PRUEFE_GLEICH("", verwaltung.datei(verwaltung.fuegeHinzu("B", BOM)).inhalt);
}

TEST(Quellverwaltung, LaesstAndereBytesStehen) {
    Quellverwaltung verwaltung;
    const std::vector<std::string> texte = {"Anna" + BOM, " " + BOM, BOM.substr(0, 2), BOM.substr(0, 1)};
    for (const std::string& text : texte) {
        PRUEFE_GLEICH(text, verwaltung.datei(verwaltung.fuegeHinzu("A.deu", text)).inhalt);
    }
}

TEST(Quellverwaltung, ReferenzenBleibenGueltig) {
    Quellverwaltung verwaltung;
    verwaltung.fuegeHinzu("Erste.deu", "erster Inhalt");
    const Quelldatei& erste = verwaltung.datei(0);
    for (int i = 0; i < 2000; ++i) verwaltung.fuegeHinzu("Weitere.deu", "x");
    PRUEFE_GLEICH("erster Inhalt", erste.inhalt);
    PRUEFE(&erste == &verwaltung.datei(0));
    PRUEFE_GLEICH(2001u, verwaltung.anzahl());
}

TEST(Quellposition, BeginntBeiEins) {
    const Quellposition stelle;
    PRUEFE_GLEICH(0u, stelle.datei);
    PRUEFE_GLEICH(1u, stelle.zeile);
    PRUEFE_GLEICH(1u, stelle.spalte);
}

TEST(Quellposition, VergleichtDateiDannZeileDannSpalte) {
    PRUEFE(Quellposition{0, 9, 9} < Quellposition{1, 1, 1});
    PRUEFE(Quellposition{0, 1, 9} < Quellposition{0, 2, 1});
    PRUEFE(Quellposition{0, 2, 9} < Quellposition{0, 2, 10});
    PRUEFE(Quellposition{1, 2, 3} == Quellposition{1, 2, 3});
    PRUEFE(Quellposition{1, 2, 3} != Quellposition{1, 2, 4});
}

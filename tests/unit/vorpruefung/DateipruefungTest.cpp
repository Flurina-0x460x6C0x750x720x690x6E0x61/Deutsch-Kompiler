/**
 * @file DateipruefungTest.cpp
 * @brief Tests zu Dateipruefung.hpp (REQ-FILE-01 bis REQ-FILE-06).
 */
#include <string>
#include <string_view>
#include <vector>

#include "TestRahmen.hpp"
#include "deutsch/vorpruefung/Dateipruefung.hpp"

using namespace deutsch::vorpruefung;
using namespace std::string_literals;
using deutsch::diagnose::Diagnose;
using deutsch::diagnose::DiagnoseSammler;
using deutsch::diagnose::Schwere;

namespace {

/** @brief Liefert die in der Dokumentation genannten Signaturen. @return ELF, PNG, JPEG, GIF, PDF, ZIP und gzip. */
std::vector<std::string> signaturen() {
    return {"\x7F" "ELF"s,  "\x89PNG\r\n\x1A\n"s, "\xFF\xD8\xFF\xE0"s,  "GIF87a"s,
            "GIF89a"s,      "%PDF-1.7"s,          "PK\x03\x04"s,        "\x1F\x8B\x08"s};
}

/** @brief Liefert alle Byte Order Marks für UTF-16 und UTF-32. @return Bytefolgen. */
std::vector<std::string> fremdeBoms() { return {"\xFF\xFE"s, "\xFE\xFF"s, "\xFF\xFE\0\0"s, "\0\0\xFE\xFF"s}; }

/** @brief Ergebnis einer Prüfung. */
struct Ergebnis {
    bool erlaubt = false;              ///< Rückgabewert von pruefeDatei.
    std::vector<Diagnose> meldungen;   ///< Gesammelte Meldungen.

    /** @brief Zählt die Meldungen einer Schwere. @param schwere Schwere. @return Anzahl. */
    std::size_t anzahl(Schwere schwere) const {
        std::size_t summe = 0;
        for (const Diagnose& meldung : meldungen) summe += meldung.schwere == schwere ? 1 : 0;
        return summe;
    }
};

/** @brief Prüft eine Datei mit einem frischen Sammler. @param pfad Pfad. @param bytes Inhalt. @return Ergebnis. */
Ergebnis pruefe(const std::string& pfad, std::string_view bytes) {
    const deutsch::quelle::Quellverwaltung quellen;
    DiagnoseSammler sammler(quellen);
    const bool erlaubt = pruefeDatei(pfad, bytes, sammler);
    return {erlaubt, sammler.alle()};
}

/** @brief Prüft, dass eine Datei mit genau einem Fehler abgewiesen wird. @param ist Ergebnis. @param text Erwarteter Fehlertext. @param code Erwarteter Fehlercode. */
void pruefeAbgewiesen(const Ergebnis& ist, const std::string& text, int code) {
    PRUEFE(!ist.erlaubt);
    PRUEFE_GLEICH(1u, ist.anzahl(Schwere::FEHLER));
    for (const Diagnose& meldung : ist.meldungen) {
        if (meldung.schwere != Schwere::FEHLER) continue;
        PRUEFE_GLEICH(text, meldung.text);
        PRUEFE_GLEICH(code, meldung.fehlercode);
        PRUEFE(!meldung.stelle.has_value());
    }
}

} // namespace

TEST(DeuEndung, JedeSchreibweise) {
    for (const char* endung : {".deu", ".deU", ".dEu", ".dEU", ".Deu", ".DeU", ".DEu", ".DEU"}) {
        PRUEFE(hatDeuEndung("Test"s + endung));
        PRUEFE(hatDeuEndung("/ordner.txt/Größe.alt"s + endung));
    }
}

TEST(DeuEndung, AndereEndungen) {
    for (const char* pfad : {"", "Test", "Test.txt", "Test.de", "Test.deux", "Test.deu.txt", "Test.deu ", "Testdeu", "deu",
                             "ordner.deu/Test", "ordner.deu/Test.txt"}) {
        PRUEFE(!hatDeuEndung(pfad));
    }
}

TEST(Binaerdatei, ErkenntGenannteSignaturen) {
    for (const std::string& signatur : signaturen()) {
        PRUEFE(istBinaerdatei(signatur + std::string(200, '\0')));
        PRUEFE(istBinaerdatei(signatur + "weitere Bytes"));
    }
}

TEST(Binaerdatei, TextIstKeineBinaerdatei) {
    for (const char* text : {"", "A", "Anna ist 5.\n", "Größe ist 5.", "PKW ist 5.", "GIF ist 5.", "PDF ist 5.", "ELF ist 5."}) {
        PRUEFE(!istBinaerdatei(text));
    }
}

TEST(Binaerdatei, UnvollstaendigeSignatur) {
    for (const std::string& anfang : {"\x7F" "EL"s, "\x89PN"s, "\xFF"s, "GI"s, "%PD"s, "P"s, "\x1F"s}) {
        PRUEFE(!istBinaerdatei(anfang));
    }
}

TEST(Binaerdatei, BeachtetNurDieErsten100Bytes) {
    for (const std::string& signatur : signaturen()) PRUEFE(!istBinaerdatei(std::string(100, 'a') + signatur));
}

TEST(Binaerdatei, ByteOrderMarksSindKeineSignaturen) {
    PRUEFE(!istBinaerdatei("\xEF\xBB\xBF"));
    PRUEFE(!istBinaerdatei("\xEF\xBB\xBF" "Anna ist 5."));
    for (const std::string& bom : fremdeBoms()) PRUEFE(!istBinaerdatei(bom));
    PRUEFE(!istBinaerdatei("\xFF\xFE" "A\0n\0"s));
    PRUEFE(!istBinaerdatei("\xFE\xFF" "\0A\0n"s));
}

TEST(FremdeBom, ErkenntUtf16UndUtf32) {
    for (const std::string& bom : fremdeBoms()) {
        PRUEFE(hatFremdeBom(bom));
        PRUEFE(hatFremdeBom(bom + "Anna"));
    }
}

TEST(FremdeBom, AndereAnfaenge) {
    for (const std::string& text : {""s, "Anna"s, "\xEF\xBB\xBF" "Anna"s, "\xFF"s, "\xFE"s, "\0\0\xFE"s, "\0\0"s,
                                    " \xFF\xFE"s, "Anna\xFE\xFF"s}) {
        PRUEFE(!hatFremdeBom(text));
    }
}

TEST(PruefeDatei, GueltigeDatei) {
    for (const char* pfad : {"Test.deu", "ordner/Test.DEU"}) {
        const Ergebnis ist = pruefe(pfad, "Größe ist 5.\r\n");
        PRUEFE(ist.erlaubt);
        PRUEFE(ist.meldungen.empty());
    }
}

TEST(PruefeDatei, Utf8BomIstErlaubt) {
    const Ergebnis ist = pruefe("Test.deu", "\xEF\xBB\xBF" "Anna ist 5.");
    PRUEFE(ist.erlaubt);
    PRUEFE(ist.meldungen.empty());
}

TEST(PruefeDatei, LeereDateiHatWederFalschenTypNochFalscheCodierung) {
    PRUEFE_GLEICH(0u, pruefe("Test.deu", "").anzahl(Schwere::FEHLER));
}

TEST(PruefeDatei, FremdeEndungGibtNurWarnung) {
    for (const std::string& name : {"Test.txt"s, "Test"s}) {
        const Ergebnis ist = pruefe("/ordner.deu/" + name, "Anna ist 5.");
        PRUEFE(ist.erlaubt);
        VERLANGE(ist.meldungen.size() == 1);
        PRUEFE_GLEICH(Schwere::WARNUNG, ist.meldungen[0].schwere);
        PRUEFE_GLEICH("[WARNUNG]: Die Datei " + name + " besitzt nicht die Endung '.deu'.", ist.meldungen[0].text);
        PRUEFE(!ist.meldungen[0].stelle.has_value());
    }
}

TEST(PruefeDatei, FalscherDateityp) {
    for (const std::string& signatur : signaturen()) {
        pruefeAbgewiesen(pruefe("ordner/Bild.deu", signatur + "\xFF\x80"),
                         "[FEHLER]: Die Datei Bild.deu besitzt den falschen Dateityp.", FEHLERCODE_FALSCHER_DATEITYP);
    }
}

TEST(PruefeDatei, SignaturGiltAuchBeiGueltigemUtf8) {
    pruefeAbgewiesen(pruefe("Dokument.deu", "%PDF-1.7\nText"),
                     "[FEHLER]: Die Datei Dokument.deu besitzt den falschen Dateityp.", FEHLERCODE_FALSCHER_DATEITYP);
}

TEST(PruefeDatei, FalscheCodierung) {
    const std::string text = "[FEHLER]: Test.deu: Die Datei ist nicht in UTF-8 codiert.";
    pruefeAbgewiesen(pruefe("ordner/Test.deu", "Gr\xF6\xDF" "e ist 5."), text, FEHLERCODE_DATEI_NICHT_UTF8);
    pruefeAbgewiesen(pruefe("ordner/Test.deu", std::string(5000, 'a') + "\xFC"), text, FEHLERCODE_DATEI_NICHT_UTF8);
}

TEST(PruefeDatei, FremdeBomIstFalscheCodierung) {
    for (const std::string& bom : fremdeBoms()) {
        pruefeAbgewiesen(pruefe("Test.deu", bom + "A\0\0\0"s), "[FEHLER]: Test.deu: Die Datei ist nicht in UTF-8 codiert.",
                         FEHLERCODE_DATEI_NICHT_UTF8);
    }
}

TEST(PruefeDatei, FalscheCodierungUnabhaengigVonDerEndung) {
    pruefeAbgewiesen(pruefe("Test.txt", "\xFC"), "[FEHLER]: Test.txt: Die Datei ist nicht in UTF-8 codiert.",
                     FEHLERCODE_DATEI_NICHT_UTF8);
}

TEST(PruefeDatei, SammeltUeberMehrereDateien) {
    const deutsch::quelle::Quellverwaltung quellen;
    DiagnoseSammler sammler(quellen);
    PRUEFE(!pruefeDatei("A.deu", "\xFC", sammler));
    PRUEFE(pruefeDatei("B.deu", "Anna ist 5.", sammler));
    PRUEFE(!pruefeDatei("C.deu", "%PDF-1.7", sammler));
    PRUEFE_GLEICH(2u, sammler.alle().size());
    PRUEFE_GLEICH(EXITCODE_DATEIFEHLER, sammler.exitCode());
}

#ifndef ANALYSE_HPP
#define ANALYSE_HPP
/**
 * @file Analyse.hpp
 * @brief Interner Kern der semantischen Analyse.
 *
 * Ein einziger Durchlauf-Code geht über alle Module. Er läuft zuerst ohne
 * Meldungen so oft, bis sich kein Typ, keine Schreibmenge und kein Export mehr
 * ändert (Ermittlung), dann ein letztes Mal mit Meldungen; nur das Modell
 * dieses Laufs wird verwendet. Was Durchläufe überlebt, steht in VarInfo,
 * FunktionInfo, StrukturInfo, ModulInfo und Schleifeninfo; alles andere
 * beginnt in jedem Durchlauf neu.
 *
 * Die Methoden sind bei ihrer Definition beschrieben:
 *   SemantischeAnalyse.cpp  Ablauf der Durchläufe, Module, Erreichbarkeit
 *   Namen.cpp               Gültigkeitsbereiche, Namen, Subjekte, Zustand
 *   Ausdruecke.cpp          Werte, Umwandlungen, Rechnungen, Bedingungen
 *   Zuweisungen.cpp         Ziele, Zuweisungen, Rechen-, Ein- und Ausgabeanweisungen
 *   Ablauf.cpp              Blöcke, Verzweigungen, Schleifen
 *   Funktionen.cpp          Definitionen, Parameter, Aufrufe, Rückgaben
 *   Sammlungen.cpp          Listen, Arrays, Strukturen
 */
#include <array>
#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "GeteilteKarte.hpp"
#include "Konstantenfaltung.hpp"
#include "deutsch/semantik/SemantischeAnalyse.hpp"

namespace deutsch::semantik {

using quelle::Quellposition;
using VarId = VariableId;

/** @brief Größte Anzahl von Elementen, deren Inhalt beim Kompilieren verfolgt wird. */
inline constexpr std::size_t MAX_VERFOLGTE_ELEMENTE = 10000;

/** @brief Zahl- oder Textart, die erst die Analyse bestimmt (Variable, Elementart, Feld, Rückgabe). */
struct Artwahl {
    bool offen = true;                ///< Art steht noch nicht fest.
    bool nurZahl = false;             ///< Als "Zahl" deklariert: nur int oder double (REQ-SYN-01).
    bool vorgabeZahl = false;         ///< Ohne Zuweisung double statt str.
    bool vorgabeFest = false;         ///< Die Vorgabe ist durch Deklaration oder erste Eingabe bestimmt.
    unsigned blockiert = 0;           ///< Durchlauf, in dem eine Zuweisung mit noch unbekannter Art vorkam.
};

struct FunktionInfo;

/** @brief Variable mit allem, was Durchläufe überlebt. */
struct VarInfo {
    std::string name;                      ///< Name im Quelltext.
    Typ typ;                               ///< Typ; bei wahl.offen ist element bzw. alles noch offen.
    Artwahl wahl;                          ///< Bestimmung der Art.
    bool istGlobal = false;                ///< Top-Level-Variable.
    bool istReferenz = false;              ///< Referenzparameter.
    bool istParameter = false;             ///< Parameter.
    bool istHilfsvariable = false;         ///< Von der Semantik angelegt.
    const FunktionInfo* funktion = nullptr;///< Besitzende Funktion oder nullptr.
};

/** @brief Strukturdefinition. */
struct StrukturInfo {
    std::unique_ptr<Strukturtyp> typ;              ///< Typ; die Adresse bleibt gleich.
    std::vector<Artwahl> wahl;                     ///< Je Feld.
    std::size_t modul = 0;                         ///< Definierendes Modul.
    bool exportiert = false;                       ///< Steht vor dem Marker (REQ-MOD-06).
    const ast::StrukturDefinition* knoten = nullptr; ///< AST.
    unsigned definiertIn = 0;                      ///< Durchlauf, in dem die Definition zuletzt erreicht wurde.
};

/** @brief Stelle, an die der letzte Rechenwert gespeichert wird: 0 beliebig, 1 bis 4 nach Rechenart. */
inline constexpr std::size_t ANZAHL_ERGEBNISSE = 5;

/** @brief Welche Hilfsvariablen für "das Ergebnis" gebraucht werden (REQ-SYN-14). */
struct Ergebnisbedarf {
    std::array<bool, 3> art{};           ///< Je Wertart: Die letzte Rechnung hatte sicher diese Art.
    std::optional<Wertart> misch;        ///< Gemeinsame Art, wenn Rechnungen verschiedener Art in Frage kommen.
    bool merker = false;                 ///< Zur Laufzeit wird geprüft, ob gerechnet wurde.
};

/** @brief Wirkungen eines Codeabschnitts auf Variablen außerhalb. */
struct Wirkung {
    std::set<VarId> geschrieben;         ///< Beschriebene Variablen.
    bool listen = false;                 ///< Eine Liste wurde verändert.
    bool verweise = false;               ///< "zeigt" hat eine Referenz gesetzt.
    /** @brief Nimmt Wirkungen auf. @param andere Weitere Wirkungen. @return true, wenn etwas neu ist. */
    bool vereinige(const Wirkung& andere);
};

/** @brief Funktionsdefinition. */
struct FunktionInfo {
    const ast::Funktionsdefinition* knoten = nullptr; ///< AST.
    std::size_t modul = 0;                 ///< Modul.
    FunktionId id = 0;                     ///< Index im Modell.
    std::vector<const ast::Parameter*> deklariert; ///< Parameter laut Phrase.
    std::vector<VarId> parameter;          ///< Variablen der Parameter; leer bis zum ersten Durchlauf.
    bool exportiert = false;               ///< Steht vor dem Marker (REQ-MOD-06).
    bool gueltig = true;                   ///< false bei doppelter Definition.
    bool gibtZurueck = false;              ///< Enthält eine Rückgabe.
    Typ rueckgabe;                         ///< Rückgabetyp; offen laut wahl.
    Artwahl wahl;                          ///< Bestimmung des Rückgabetyps.
    Wirkung wirkung;                       ///< Wirkungen auf Globale und Referenzparameter.
    std::array<Ergebnisbedarf, ANZAHL_ERGEBNISSE> bedarf{}; ///< Für "das Ergebnis".
    std::set<const FunktionInfo*> ruft;    ///< Erreichbare Aufrufe im letzten Durchlauf.
    bool zufall = false;                   ///< Enthält eine erreichbare Zufallsanweisung.
    unsigned definiertIn = 0;              ///< Durchlauf, in dem die Definition zuletzt erreicht wurde.
};

/** @brief Modul mit allem, was Durchläufe überlebt. */
struct ModulInfo {
    std::map<std::string, std::vector<FunktionInfo*>, std::less<>> funktionen;  ///< Alle auf oberster Ebene, nach Name.
    std::map<std::string, StrukturInfo*, std::less<>> strukturen;               ///< Alle auf oberster Ebene.
    std::map<std::string, VarId, std::less<>> globale;                          ///< Top-Level-Variablen.
    std::set<VarId> exporte;                                                    ///< Davon exportiert.
    std::set<std::string, std::less<>> eingebunden;                             ///< Alle Namen in Einbindungen, auch nicht auflösbare.
    std::array<Ergebnisbedarf, ANZAHL_ERGEBNISSE> bedarf{};                     ///< Für "das Ergebnis" auf oberster Ebene.
};

/** @brief Inhalt einer Liste, eines Arrays oder einer Struktur; einzelne Werte können unbekannt sein. */
using Inhalt = std::vector<OptKonst>;
using InhaltPtr = std::shared_ptr<const Inhalt>;

/** @brief Ob etwas auf dem Weg zur aktuellen Stelle geschehen ist. */
enum class Sicher { NIE, VIELLEICHT, IMMER };

/** @brief Was an der aktuellen Stelle über eine Variable bekannt ist. */
struct VarZustand {
    OptKonst wert;                     ///< Bekannter Einzelwert.
    InhaltPtr inhalt;                  ///< Bekannter Inhalt von Array und Struktur.
    std::uint32_t objekt = 0;          ///< Liste: Nummer des Listenobjekts.
    Sicher belegt = Sicher::NIE;       ///< Hat die Variable schon einen Wert erhalten?
    bool ersterDurchgang = false;      ///< belegt NIE gilt nur im sicher ausgeführten ersten Durchgang einer Schleife.
    unsigned tiefe = 0;                ///< Bei ersterDurchgang: Kontext::verzweigung am Schleifenanfang.
    bool ungelesen = false;            ///< Parameter, dessen übergebener Wert noch nicht gelesen wurde.
};

/** @brief Was über die letzte Rechnung bekannt ist. */
struct Ergebniszustand {
    Sicher gerechnet = Sicher::NIE;    ///< Wurde gerechnet?
    std::array<bool, 3> arten{};       ///< Mögliche Arten des Werts.
    OptKonst wert;                     ///< Bekannter Wert.
};

/** @brief Zustand an einer Stelle des Programms; billig zu kopieren. */
struct Zustand {
    bool erreichbar = true;                                       ///< Kann die Stelle erreicht werden?
    bool verweiseUnklar = false;                                  ///< Mehrere Listenvariablen können dasselbe Objekt meinen.
    GeteilteKarte<VarZustand> variablen;                          ///< Bekannte Variablen.
    GeteilteKarte<InhaltPtr> listen;                              ///< Inhalte der Listenobjekte.
    std::array<Ergebniszustand, ANZAHL_ERGEBNISSE> ergebnisse{};  ///< Letzte Rechnungen.
};

/** @brief Ausgewerteter Ausdruck. */
struct Wert {
    Typ typ;                              ///< Typ; UNBEKANNT, solange er nicht feststeht; FEHLER nach einem Fehler.
    bool elementOffen = false;            ///< Liste oder Array mit noch unbekannter Elementart.
    OptKonst konst;                       ///< Bekannter Einzelwert.
    InhaltPtr inhalt;                     ///< Bekannter Inhalt.
    std::optional<bool> wahr;             ///< Bekanntes Ergebnis einer Bedingung.
    MAusdruckPtr modell;                  ///< Modellausdruck; fehlt bei UNBEKANNT und FEHLER.
    Quellposition stelle;                 ///< Stelle für Meldungen.
    std::optional<VarId> variable;        ///< Direkt gelesene Variable.
};

/** @brief Was beschrieben oder verändert wird. */
struct Ziel {
    enum class Art { VARIABLE, LISTENELEMENT, ARRAYELEMENT, FELD, NUR_ERGEBNIS, FEHLER };
    Art art = Art::FEHLER;                ///< Art.
    VarId variable = 0;                   ///< Variable bzw. Behälter.
    Quellposition stelle;                 ///< Stelle.
    std::string name;                     ///< Name wie geschrieben.
    std::uint32_t feld = 0;               ///< FELD: Nummer.
    const ast::Ausdruck* position = nullptr; ///< Element: Position.
    const ast::Ausdruck* zeile = nullptr;    ///< Element: Zeile oder nullptr.
    std::optional<VarId> festePosition;      ///< Element: Hilfsvariable mit der schon ausgewerteten Position.
    std::optional<VarId> festeZeile;         ///< Element: Hilfsvariable mit der schon ausgewerteten Zeile.
    bool neu = false;                     ///< Die Variable wurde gerade angelegt.
};

/** @brief Worauf sich ein Pronomen bezieht. */
struct Bezug {
    std::optional<Ziel> ziel;             ///< Aufgelöstes Subjekt.
    ast::Name name;                       ///< Sonst der geschriebene Name.
};

/** @brief Gültigkeitsbereich (REQ-SYN-08). */
struct Bereich {
    const void* knoten = nullptr;                          ///< Kennzeichnet den Bereich über alle Durchläufe.
    std::map<std::string, VarId, std::less<>> namen;       ///< Variablen.
    std::vector<VarId> reihenfolge;                        ///< In der Reihenfolge ihrer Definition.
};

/** @brief Innerste Schleifen während der Analyse ihres Körpers. */
struct Schleifenkontext {
    const ast::Schleife* knoten = nullptr;   ///< AST.
    std::vector<Zustand> weiter;             ///< Zustände an "Durchgang überspringen".
    std::vector<Zustand> abbruch;            ///< Zustände an "Schleife abbrechen".
    std::optional<VarId> ersterDurchlauf;    ///< Merker für "verliert dabei" ohne "immer".
    bool verlaesstFunktion = false;          ///< Enthält ein erreichbares Programm- oder Funktionsende oder eine Rückgabe.
};

/** @brief Gemerkte Frage eines Dialogs (REQ-SEM-01). */
struct Dialogfrage {
    const ast::Frage* knoten = nullptr;      ///< Frage.
    std::vector<Ziel> frager;                ///< Fragende, aufgelöst an der Stelle der Frage.
    std::vector<Ziel> gefragter;             ///< Gefragte, aufgelöst an der Stelle der Frage.
};

/** @brief Alles, was beim Betreten einer Funktion neu beginnt. */
struct Kontext {
    FunktionInfo* funktion = nullptr;               ///< Funktion oder nullptr auf oberster Ebene.
    std::vector<Bereich> bereiche;                  ///< Äußerster zuerst.
    std::vector<Schleifenkontext*> schleifen;       ///< Offene Schleifen.
    std::vector<std::vector<std::pair<std::uint32_t, std::vector<VarId>>>> erwaehnt; ///< Je Block: Satz und seine Variablen.
    std::vector<Bezug> subjekt;                     ///< Subjekt für Pronomen.
    std::vector<Dialogfrage> fragen;                ///< Fragen, die bis hier gestellt worden sein können, in Quelltextreihenfolge.
    std::set<VarId> veraendert;                     ///< In der Funktion bisher verändert (Rekursionsprüfung).
    std::set<VarId> inBedingung;                    ///< Kamen bisher in Wenn-Bedingungen vor (Rekursionsprüfung).
    std::vector<VarId> lokale;                      ///< Lokale Variablen in Reihenfolge ihrer Anlage.
    unsigned verzweigung = 0;                       ///< Anzahl offener Blöcke, deren Ausführung nicht feststeht.
    std::set<VarId> merker;                         ///< Hilfsvariablen, die am Anfang der Funktion 0 sein müssen.
    Zustand zustand;                                ///< Zustand an der aktuellen Stelle.
};

/** @brief Führt die Analyse aus. */
class Analyse {
public:
    Analyse(const module::Modulgraph& graph, const quelle::Quellverwaltung& quellen, diagnose::DiagnoseSammler& sammler);
    std::unique_ptr<Modell> fuehreAus();

private:
    // --- SemantischeAnalyse.cpp ---
    void sammleDefinitionen(std::size_t modul);
    void durchlauf(bool endgueltig);
    void ermittle();
    enum class Vorgaben { ALLES_FEST, GESETZT, BLOCKIERT };
    Vorgaben setzeVorgaben(bool alle);
    bool istZufallErreichbar() const;
    void baueModell(Modell& modell);
    void pruefeParameterGegenBibliotheken(std::size_t modul);
    void verarbeiteModul(std::size_t modul);
    void melde(std::string_view vorlage, Quellposition stelle, const diagnose::Argumente& argumente = {});
    void meldeJeWert(std::string_view vorlage, Quellposition stelle, const diagnose::Argumente& argumente);

    // --- Namen.cpp ---
    struct Aufgeloest { enum class Art { GEFUNDEN, FEHLT, STILL } art = Art::FEHLT; std::size_t modul = 0; std::string name; };
    Aufgeloest loeseBibliothekAuf(const ast::Name& name, const char* artname);
    std::optional<VarId> sucheVariable(std::string_view name) const;
    std::optional<VarId> findeVariable(const ast::Name& name, bool& gemeldet);
    std::optional<VarId> verlangeVariable(const ast::Name& name);
    std::optional<VarId> findeBesitzer(const ast::FeldAusdruck& feld);
    bool pruefeName(const ast::Name& name, const char* verwendung);
    VarId legeAn(const ast::Name& name);
    VarId registriere(const void* knoten, const std::string& name, bool global);
    VarId hilfsvariable(const void* knoten, const std::string& name, Typ typ);
    const void* kontextknoten() const;
    std::array<Ergebnisbedarf, ANZAHL_ERGEBNISSE>& bedarf();
    bool istObersteEbene() const;
    bool streng() const;
    VarZustand vorgabezustand(VarId variable) const;
    InhaltPtr standardinhalt(const Typ& typ) const;
    InhaltPtr inhaltIn(const Zustand& zustand, std::uint32_t objekt) const;
    std::optional<Wertart> bekannteArt(const ast::Subjekt& subjekt);
    void stelleKopfVoran(MBlock& koerper);
    void betreteBereich(const void* knoten);
    void verlasseBereich();
    void erwaehne(VarId variable);
    bool istFunktionsname(const ast::Name& name) const;
    Ziel zielVariable(const ast::Name& name, bool anlegen);
    Ziel zielElement(const ast::Ausdruck& element);
    std::vector<ast::Name> namenVon(const ast::Subjekt& subjekt);
    std::vector<Ziel> loeseSubjektAuf(const ast::Subjekt& subjekt, bool anlegen);
    std::vector<Ziel> zweiErwaehnte(const ast::Subjekt& subjekt);
    std::optional<Ziel> bezugsziel(std::size_t nummer, const std::string& wort, Quellposition stelle);
    void setzeSubjekt(const ast::Subjekt& subjekt);
    void setzeSubjekt(const ast::Name& name);
    void setzeSubjekt(const std::vector<Ziel>& ziele);
    VarZustand& zustandVon(VarId variable);
    Zustand vereinige(const Zustand& a, const Zustand& b) const;
    void macheUnbekannt(Zustand& zustand) const;
    void wendeWirkungAn(const Wirkung& wirkung);
    void merkeSchreiben(VarId variable, Quellposition stelle);
    void merkeListenaenderung(VarId liste, const InhaltPtr& inhalt, Quellposition stelle);
    InhaltPtr inhaltVon(VarId variable);
    void neuesListenobjekt(VarId liste, const InhaltPtr& inhalt);
    void setzeInhalt(VarId variable, const InhaltPtr& inhalt);
    bool bestimmeArt(Artwahl& wahl, Typ& typ, const Wert& wert);
    void uebernimmTyp(VarId variable, const Wert& wert);
    void beendeStelle();

    // --- Ausdruecke.cpp ---
    Wert werteAus(const ast::Ausdruck& ausdruck, std::optional<Wertart> erwartet = std::nullopt);
    Wert werteNameAus(const ast::NameAusdruck& ausdruck);
    Wert werteTextAus(const ast::TextAusdruck& ausdruck);
    Wert werteZahlAus(const ast::ZahlAusdruck& ausdruck, std::optional<Wertart> erwartet);
    Wert werteFeldAus(const ast::FeldAusdruck& ausdruck);
    Wert werteNomenAus(const ast::NomenAusdruck& ausdruck, std::size_t nummer, bool fuerAusgabe);
    Wert werteErgebnisAus(const ast::ErgebnisAusdruck& ausdruck, bool rueckgabe);
    Wert liesErgebnis(std::size_t platz, Quellposition stelle, bool rueckgabe);
    Wert liesVariable(VarId variable, Quellposition stelle, bool warnen = true);
    Wert lies(const Ziel& ziel);
    static Wert fehlerwert(Quellposition stelle);
    static Wert unbekannterWert(Quellposition stelle);
    bool istEinzelwert(Wert& wert, const char* erwartet);
    Wert wandle(Wert wert, Wertart ziel, const std::string& zielname, bool still = false);
    Wert alsZahl(Wert wert, bool still = false);
    Wert alsText(Wert wert);
    Wert zahlAlsTextart(Wert wert);
    Wert rechne(deu::Rechenart op, Wert links, Wert rechts, std::optional<Wertart> ziel, Quellposition stelle);
    Typ rechentyp(deu::Rechenart op, const Wert& links, const Wert& rechts) const;
    bool meldeRechenfehler(deu::Rechenfehler fehler, Quellposition stelle);
    void warneText(deu::Textumwandlung umwandlung, Quellposition stelle);
    Wert rechneReihe(deu::Rechenart op, std::vector<Wert> werte, std::optional<Wertart> ziel, Quellposition stelle);
    Wert wendeWertnomenAn(Wert wert, const std::string& nomen, Quellposition stelle, bool fuerAusgabe);
    Wert mitEinheit(const ast::Ausdruck& ausdruck, const std::string& einheit, std::optional<Wertart> erwartet);
    std::string anzeige(const Wert& wert) const;
    Wert vergleicheWerte(ast::Vergleichsart art, bool nachLaenge, Wert links, Wert rechts, Quellposition stelle);
    static MAusdruckPtr klone(const MAusdruck& ausdruck);
    void warneWiederholung(const Wert& text, const Konstantenrechnung& rechnung, Quellposition stelle);
    static Wert ausKonst(Konst wert, Quellposition stelle);
    Wert pruefeBedingung(const ast::Bedingung& bedingung);
    Wert vergleiche(const ast::Bedingung& bedingung);
    Wert wahrheit(bool wert, Quellposition stelle);
    MAusdruckPtr modellVariable(VarId variable) const;
    static MAusdruckPtr knoten(MAusdruckArt art, Typ typ, MAusdruckPtr a = nullptr, MAusdruckPtr b = nullptr, MAusdruckPtr c = nullptr);

    // --- Zuweisungen.cpp ---
    Typ zieltyp(const Ziel& ziel, bool& offen) const;
    std::optional<Wertart> zielart(const Ziel& ziel) const;
    std::string zielname(const Ziel& ziel);
    MAusdruckPtr modellZiel(const Ziel& ziel);
    bool legeArtFest(const Ziel& ziel, const Wert& wert);
    Ziel mitFesterPosition(Ziel ziel);
    void weiseZu(const Ziel& ziel, Wert wert, bool anhaengen = false);
    void weiseAllenZu(const std::vector<Ziel>& ziele, Wert wert);
    void speichere(const Ziel& ziel, Wert wert);
    Wert kopiere(const Wert& wert) const;
    void merkeErgebnis(deu::Rechenart op, Wert& wert);
    void aendere(const Ziel& geschrieben, bool erhoehen, Wert betrag, Quellposition stelle, bool merken = true);
    Wert nachVerb(Wert wert, ast::Verbgruppe verb, std::optional<Wertart> art);
    Wert verkette(Wert erster, const std::vector<ast::Zuweisung::Folge>& folgen, Quellposition stelle);
    std::vector<Wert> funktionswerte(Quellposition stelle);
    MAnweisung& emittiere(MAnweisungArt art);
    void macheUnbekannt(const Ziel& ziel);
    void gibAus(Wert wert, DeuModus modus);
    void haengeAn(MAnweisungArt art, MAusdruckPtr ziel, MAusdruckPtr wert);
    Ziel mitNomen(Ziel ziel, const std::string& nomen, Quellposition stelle);
    bool pruefeDateiname(const ast::Name& datei);
    void deklaration(const ast::Deklaration& a);
    void zuweisung(const ast::Zuweisung& a);
    void berechnung(const ast::Berechnung& a);
    void werteRechnung(const ast::WerteRechnung& a);
    void durchErgebnis(const ast::DurchErgebnis& a);
    void zufallszahl(const ast::Zufallszahl& a);
    void ausgabe(const ast::Ausgabe& a);
    void eingabe(const ast::Eingabe& a);
    void frage(const ast::Frage& a);
    void antwort(const ast::Antwort& a);
    const Dialogfrage* frageAn(const ast::Subjekt& gefragter);
    void befoerderung(const ast::Befoerderung& a);
    void aenderung(const ast::Aenderung& a);
    void dateiSchreiben(const ast::DateiSchreiben& a);
    void dateiLesen(const ast::DateiLesen& a);

    // --- Ablauf.cpp ---
    MBlock block(const ast::Anweisungen& anweisungen, const void* knoten, bool eigenerBereich = true,
                 const std::vector<VarId>& bedingungsvariablen = {});
    void anweisung(const ast::Anweisung& a);
    void wenn(const ast::Wenn& a, std::size_t zweig);
    void schleife(const ast::Schleife& a);
    void schritt(const ast::Schleife& a);
    Wert schleifenbedingung(const ast::Schleife& a);
    void schrittAusBedingung(const ast::Bedingung& bedingung, std::set<VarId>& schon);
    void uebernimm(MBlock& quelle);
    Wert merkerwert(VarId merker, std::int64_t zahl);
    void setzeMerker(VarId merker, std::int64_t zahl);
    void schleifensteuerung(const ast::Schleifensteuerung& a);
    void programmende();
    void verlasseSchleifen();
    void funktionsende(const ast::Anweisung& a);
    std::vector<VarId> variablenIn(const ast::Bedingung* bedingung);
    void sammleVariablen(const ast::Ausdruck* ausdruck, std::vector<VarId>& ziel);

    // --- Funktionen.cpp ---
    void funktionsdefinition(const ast::Funktionsdefinition& a);
    void legeParameterAn(FunktionInfo& f);
    void rueckgabe(const ast::Rueckgabe& a);
    void aufruf(const ast::Aufruf& a);
    FunktionInfo* findeFunktion(const ast::Name& name, std::size_t argumente, bool& gemeldet);
    Wert rufeAuf(FunktionInfo& f, const ast::Aufruf& a);
    std::vector<std::size_t> ordneZu(const FunktionInfo& f, const ast::Aufruf& a, const std::vector<Wert>& werte, bool& fehler);
    /** @brief Variable, die nach einem Aufruf den umgewandelten Wert ihres Referenzparameters erhält. */
    struct Rueckschreibung { VarId variable = 0; VarId hilfsvariable = 0; Quellposition stelle; };
    Wert uebergebe(const FunktionInfo& f, std::size_t parameter, Wert wert, std::vector<Rueckschreibung>& zurueck);
    void schreibeZurueck(const std::vector<Rueckschreibung>& zurueck, Wert& ergebnis);
    void merkeAufruf(const FunktionInfo& f);
    void uebernimmWirkung(const FunktionInfo& f, const std::vector<std::optional<VarId>>& argumente, Quellposition stelle);
    void merkeZufall();
    void pruefeRekursion(const FunktionInfo& f, const ast::Aufruf& a);

    // --- Sammlungen.cpp ---
    void listeAnlegen(const ast::ListeAnlegen& a);
    void listenbildung(const ast::Listenbildung& a);
    void listeUebergeben(const ast::ListeUebergeben& a);
    void listeWeitergeben(const ast::ListeWeitergeben& a);
    void listeZeigen(const ast::ListeZeigen& a);
    void letztesLoeschen(const ast::ListeLetztesLoeschen& a);
    void listeHinzufuegen(const ast::ListeHinzufuegen& a);
    void listeHerausnehmen(const ast::ListeHerausnehmen& a);
    void wertSuchen(const ast::WertSuchen& a);
    std::optional<Ziel> definitionsziel(const ast::Name& name, TypArt art, const char* typwort);
    enum class Suchergebnis { UNKLAR, GEFUNDEN, FEHLT };
    static Suchergebnis sucheKonst(const InhaltPtr& inhalt, const Wert& gesucht, std::size_t& stelle);
    Wert sucheInStruktur(const ast::WertSuchen& a, VarId struktur, Wert gesucht);
    std::vector<std::uint32_t> suchfelder(const Strukturtyp& typ, const std::string& nomen, const Wert& gesucht) const;
    Wert inHilfsvariable(Wert wert, const std::string& name);
    void leere(VarId variable, Quellposition stelle);
    std::vector<Ziel> gebende(const ast::Name& name, const std::optional<ast::Subjekt>& plural, bool anlegen);
    void gibWeiter(const Ziel& geber, const Ziel& ziel, const std::string& name, Quellposition stelle);
    void gibAlleWeiter(const std::vector<Ziel>& geber, const Ziel& ziel, const std::string& name, Quellposition stelle);
    Wert wandleListe(Wert liste, Wertart art, const std::string& name, bool still = false);
    Wert wandleElement(Wert wert, Wertart art, const std::string& name);
    std::optional<Ziel> legeStrukturAn(const ast::Name& name, const Typ& typ);
    void wertLesen(const ast::WertLesen& a);
    void auswahl(const ast::Auswahl& a);
    void strukturdefinition(const ast::StrukturDefinition& a);
    void strukturinstanz(const ast::StrukturInstanz& a);
    void arraydefinition(const ast::ArrayDefinition& a);
    Wert baueListe(const std::vector<Wert>& elemente, const std::string& name, std::optional<Wertart> art, Quellposition stelle);
    void fuegeHinzu(const Ziel& liste, Wert wert);
    bool verlangeListe(const Ziel& ziel);
    Wert suchwert(Wert wert, Wertart elementart, bool mehrereFelder, bool& unmoeglich);
    Wert position(const ast::Ausdruck& ausdruck);
    Wert position(const Ziel& ziel);
    Wert zeile(const Ziel& ziel);
    std::optional<std::size_t> festePosition(const Ziel& ziel);
    bool pruefePosition(const Ziel& ziel);
    StrukturInfo* findeStruktur(const ast::Name& name);
    StrukturInfo* infoZu(const Strukturtyp* typ);
    const StrukturInfo* infoZu(const Strukturtyp* typ) const;
    std::optional<std::uint32_t> feldnummer(const Typ& typ, std::string_view name) const;

    const module::Modulgraph& graph_;
    const quelle::Quellverwaltung& quellen_;
    diagnose::DiagnoseSammler& sammler_;

    // Überleben alle Durchläufe.
    std::deque<VarInfo> vars_;   ///< Referenzen auf Einträge bleiben beim Anlegen weiterer gültig.
    std::map<std::pair<const void*, std::string>, VarId> ids_;
    std::vector<std::unique_ptr<FunktionInfo>> funktionen_;
    std::vector<std::unique_ptr<StrukturInfo>> strukturen_;
    std::vector<ModulInfo> module_;
    std::map<const ast::Schleife*, Wirkung> schleifen_;
    unsigned lauf_ = 0;
    bool konstanten_ = false;    ///< Bekannte Werte werden verfolgt.
    bool gelockert_ = false;     ///< Unbekannte Arten blockieren spätere Zuweisungen nicht mehr.
    bool endgueltig_ = false;    ///< Letzter Durchlauf mit Meldungen.
    bool geaendert_ = false;     ///< Etwas Überlebendes hat sich geändert.

    // Gelten für den aktuellen Durchlauf bzw. die aktuelle Stelle.
    std::size_t modul_ = 0;
    bool nachMarker_ = false;
    unsigned stumm_ = 0;                                    ///< Größer 0: keine Meldungen.
    Kontext k_;
    MBlock* ausgabe_ = nullptr;                             ///< Block, an den Anweisungen angehängt werden.
    std::vector<Wirkung*> senken_;                          ///< Sammeln Wirkungen offener Schleifen und Funktionen.
    std::uint32_t satz_ = 0;
    std::uint32_t naechstesObjekt_ = 1;
    const ast::Ausdruck* dies_ = nullptr;                   ///< Bedeutung von "dies".
    const ast::Ausdruck* partner_ = nullptr;                ///< Vergleichspartner der vorigen Bedingung (REQ-SYN-15).
    std::size_t subjektnummer_ = 0;                         ///< Welches Subjekt ein Pronomen meint (Plural).
    std::vector<VarId> globale_;
    std::vector<Funktion> modellfunktionen_;
    Funktion hauptprogramm_;
    std::set<const FunktionInfo*> hauptRuft_;
    bool hauptZufall_ = false;
};

/** @brief Übersetzt die Rechenart des AST. @param op Operation. @return Operation der Laufzeit. */
deu::Rechenart rechenart(ast::Rechenart op);
/** @brief Liefert den Ergebnisplatz einer Operation. @param op Operation. @return 1 bis 4. */
std::size_t ergebnisplatz(deu::Rechenart op);

} // namespace deutsch::semantik
#endif // ANALYSE_HPP

/**
 * @file ZwischencodeGenerator.cpp
 * @brief Komponente: codegen – Implementierung der Abbildung AST → Zwischencode.
 *
 * Verantwortung:
 *   Durchläuft das SemantischesModell und erzeugt für jeden Knoten das
 *   passenden Zwischencode über den ZwischencodeErbauer. Hier ist
 *   festgelegt, WIE jedes Sprachkonstrukt umgesetzt wird. Schnittstelle:
 *   siehe include/deutsch/codegen/ZwischencodeGenerator.hpp.
 */

#include "deutsch/codegen/ZwischencodeGenerator.hpp"
#include "Zwischencode.hpp"
#include "Namensmangling.hpp"
#include "LaufzeitSchnittstelle.hpp"

// ---------------------------------------------------------------------------
// Algorithmen / Ablauf (Gesamtprogramm)
// ---------------------------------------------------------------------------
//
// 1. Modulkopf: Zielplattform eintragen (F-001); alle benötigten
//    Laufzeitfunktionen über LaufzeitSchnittstelle als externe Funktionen
//    im Zwischencode-Modul eintragen.
//    Es werden nur tatsächlich verwendete Funktionen eingetragen (wird beim
//    Durchlauf gesammelt).
// 2. Typdefinitionen: Für jeden Strukturtyp (StrukturDefinition) einen
//    Aufbau mit Feldversätzen festlegen. Feldreihenfolge = Reihenfolge in
//    der Definition. Feldtypen stammen aus der Semantik (F-040: Feldtypen
//    aus erster Instanziierung abgeleitet).
// 3. Globale Variablen: Top-Level-Variablen jedes Moduls werden als
//    globale Variablen angelegt (nicht als lokale des Programmeinstiegs), weil Funktionen
//    sie ggf. lesen dürfen (F-047) und Module sie ggf. exportieren (F-005).
//    Initialwert Null; die eigentliche Zuweisung geschieht im
//    Modulinitialisierer in Quelltextreihenfolge.
// 4. Funktionen: Für jede Funktionsinstanz (F-050: bei generischen
//    Parametern eine Instanz pro Kombination von Argumenttypen) eine
//    Funktion im Zwischencode. Name aus Namensmangling.
// 5. Modulinitialisierer: Pro Modul eine interne Funktion, die den
//    Top-Level-Code VOR dem Einstiegspunkt-Marker ausführt.
// 6. Programmeinstieg (vom Startcode _start der Laufzeit aufgerufen):
//      - ruft deu_programmstart (Laufzeitinitialisierung, Zufallstabellen,
//        Konsole auf UTF-8 unter Windows),
//      - ruft die Modulinitialisierer in topologischer Reihenfolge
//        (Bibliotheken zuerst, Hauptprogramm zuletzt),
//      - führt den Code nach dem Einstiegspunkt-Marker des Hauptprogramms
//        aus (bei Bibliotheken wird dieser Teil NICHT erzeugt bzw. nie
//        aufgerufen),
//      - ruft deu_programmende und gibt 0 zurück.
//    Diese Reihenfolge entspricht Vorschlag (a) in F-006 und ist bis zur
//    Klärung vorläufig.
//
// ---------------------------------------------------------------------------
// Abbildung der Typen
// ---------------------------------------------------------------------------
//
//   int      → Ganzzahl, 64 Bit (F-019, vorläufig 64 Bit)
//   double   → Gleitkommazahl, 64 Bit (IEEE-754)
//   zeichen  → Ganzzahl, 32 Bit (Unicode-Codepoint; Arrays „wo Buchstaben ...“)
//   str      → Zeiger auf referenzgezähltes Laufzeitobjekt (deu_text)
//   list<T>  → Zeiger auf Laufzeitliste; Elementart als Kennung übergeben
//   array    → Zeiger auf Laufzeitfeld (2D, feste Größe)
//   struct   → Zeiger auf heap-allokierten, referenzgezählten Struct
//              (wegen Referenzsemantik „zeigt“, F-058). Alternative:
//              Wertsemantik mit Kopie – abhängig von F-058.
//   Einheiten (km, €, ...) erzeugen keinen Code (F-045, Variante a).
//
// ---------------------------------------------------------------------------
// Abbildung der Anweisungen (Auswahl, je AST-Knoten)
// ---------------------------------------------------------------------------
//
//   Zuweisung: Wert berechnen, ggf. Konvertierungsknoten umsetzen
//     (int→double und double→int: Umwandlungsbefehle des Zwischencodes;
//     Zahl→str: deu_text_aus_zahl;
//     str→Zahl: deu_text_bytesumme, REQ-SYN-02/F-042), alten Wert bei
//     referenzgezählten Typen freigeben (release), neuen Wert speichern.
//   Berechnung (Summe/Produkt/Differenz/Quotient): Rechenbefehle für
//     Ganzzahl bzw. Gleitkommazahl; Quotient nach F-043 (vorläufig immer double, Prüfung auf
//     Division durch 0 per Laufzeitaufruf deu_fehler_division_null mit
//     Datei/Zeile). Zusatz „und sagt das Ergebnis“ → Ausgabeaufruf.
//   EinAusgabe: „sagt/gibt aus“ → deu_ausgabe_* passend zum Typ;
//     „ruft/schreit/brüllt“ → Modus GROSS; „flüstert/...“ → Modus KLEIN
//     (REQ-SYN-04). „fragt nach“ → deu_eingabe_* (Typ aus F-066).
//     Dialog: Frage und Antwort sind nach der Semantik bereits Folgen aus
//     Textstücken und Ausdrücken; der Generator gibt sie stückweise aus
//     und schließt mit Zeilenumbruch ab. Bei „rechnet es aus“ wird vorher
//     die Zuweisung an B erzeugt (REQ-SEM-01).
//   WennAnweisung: Bedingung auswerten (Vergleichsbefehle; Strings über
//     deu_text_vergleiche, F-032), bedingter Sprung auf Dann-Block und
//     Fortsetzungsblock; „sonst“-Zweige nur, falls F-030 sie zulässt.
//   Schleife (REQ-SEM-02):
//     Zählschleife „solange, bis X N ist“: Blöcke Kopf/Rumpf/Ende; Kopf
//       prüft X <= N, Rumpf führt die Anweisungen aus und erhöht danach X
//       um 1 (bei double um 1,0, falls F-060 das erlaubt).
//     Bedingungsschleife „solange das X kleiner N ist“: wie oben, aber
//       ohne Inkrement; Vergleich vorläufig `<=` gemäß REQ-SEM-02, obwohl
//       F-032 das in Frage stellt. Eine Endlosschleife wird bewusst
//       erzeugt (Beispiel 10).
//   Nachgestellte Bedingung („, wenn dies ...“): wie WennAnweisung mit
//     genau einer Anweisung.
//   FunktionsDefinition/Rueckgabe/FunktionsAufruf: Parameter als lokale
//     Slots; „das Ergebnis“ ist ein von der Semantik angelegter
//     lokaler Slot (F-052). Aufruf mit „merkt sich ...“ speichert den
//     Rückgabewert im Subjekt; ohne wird er verworfen (ggf. release).
//   StrukturInstanziierung: Speicher über deu_objekt_neu, Felder setzen,
//     nicht initialisierte Felder mit Standardwert (F-053).
//   ArrayDefinition/ArraySchreiben: deu_feld_neu bzw. deu_feld_setze mit
//     nullbasierten Indizes (Ordinal − 1); Grenzprüfung zur Compile-Zeit
//     bereits erledigt, Laufzeitprüfung trotzdem in der Laufzeit (F-056).
//   ListenOperation: Aufrufe deu_liste_* ; „übergibt ... eine Liste“ =
//     deu_liste_tiefe_kopie, „zeigt“ = gleicher Zeiger + retain (F-058).
//   Zufall: deu_zufall_int / deu_zufall_double mit effektiven Grenzen;
//     gefaltete Konstanten (B − A == 2) kommen als Literal an.
//     „wählt ... aus“ → deu_liste_zufaelliges_element.
//   DateiOperation: deu_datei_anhaengen / _schreiben / _lesen (REQ-SYN-06).
//   Bewegung: Addition auf das Objekt, Subtraktion auf das Subjekt
//     (F-068, vorläufig wie Beispiel 9).
//
// ---------------------------------------------------------------------------
// Speicherverwaltung (F-059, vorläufig Referenzzählung)
// ---------------------------------------------------------------------------
//
//   - Jeder Wert eines referenzgezählten Typs, der in eine Variable, ein
//     Feld oder eine Liste geschrieben wird, erhält deu_behalte (retain);
//     überschriebene Werte deu_freigeben (release).
//   - Temporäre Werte (z. B. Ergebnis einer Konvertierung, das direkt
//     ausgegeben wird) werden nach der Verwendung freigegeben.
//   - Am Ende einer Funktion werden alle lokalen Slots freigegeben, außer
//     dem Rückgabewert (Eigentum geht an den Aufrufer).
//   - Globale Variablen werden in deu_programmende nicht einzeln
//     freigegeben (Prozessende), außer Valgrind-Sauberkeit wird gefordert.
//
// ---------------------------------------------------------------------------
// Zeileninformation für Laufzeitfehler (F-070)
// ---------------------------------------------------------------------------
//
//   Jeder Laufzeitaufruf, der fehlschlagen kann, erhält als zusätzliche
//   Argumente einen Zeiger auf eine globale Konstante mit dem Dateinamen
//   und die Zeilennummer (32 Bit). So kann die Laufzeit
//   „[LAUFZEITFEHLER] Datei:Zeile: ...“ ausgeben, ohne Debuginformation
//   auszuwerten. Debuginformationen (DWARF) sind eine spätere Erweiterung.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Leeres Programm: der Programmeinstieg ruft nur Start/Ende auf.
//   - Hauptprogramm ohne Einstiegspunkt-Marker: gesamter Code gilt als
//     Top-Level-Code (F-006).
//   - Bezeichner mit Umlauten: niemals direkt als Symbolnamen ausgeben,
//     immer über Namensmangling.
//   - String-Literale mit Umlauten: als UTF-8-Bytefolgen (Zwischencode).
//   - Ganzzahlüberlauf: vorläufig Wrap-around (F-019).
//   - Unbekannter AST-Knoten / fehlender Typ: interner Fehler über den
//     DiagnoseSammler, Erzeugung wird abgebrochen.
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-001, F-006, F-019, F-030, F-032, F-043, F-050, F-052, F-053, F-056,
//   F-058, F-059, F-060, F-064, F-068, F-069, F-070.

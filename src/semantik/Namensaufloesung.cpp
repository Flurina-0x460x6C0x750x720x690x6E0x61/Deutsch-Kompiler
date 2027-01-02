/**
 * ============================================================================
 *  Datei:        src/semantik/Namensaufloesung.cpp   (INTERN)
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Implementierung der zweiphasigen Namensauflösung (siehe Header).
 *
 * ----------------------------------------------------------------------------
 *  Phase A – Deklarationen sammeln
 * ----------------------------------------------------------------------------
 *  Für jedes Modul, nur oberste Ebene (bei Bibliotheken nur bis zum Marker,
 *  REQ-MOD-06):
 *   - StrukturDefinition → Strukturtyp im Namensraum TYPEN; Felder mit Typ
 *     UNBEKANNT. Feldnamen dürfen Wertnomen sein, andere reservierte Wörter
 *     nicht (REQ-LEX-01).
 *   - FunktionsDefinition → Funktionssymbol in der Überladungsmenge des
 *     Namens; Arität aus der ParameterDeklaration, ohne sie 0. Gleiche
 *     Arität doppelt → Fehler (REQ-SYN-01).
 *   - Namen unbenannter Parameter, der Reihe nach an die unbenannten
 *     (REQ-SYN-07): „A“…„Z“, „Ä“, „Ö“, „Ü“, „ẞ“, dann „Aa“…„Az“, „Aä“,
 *     „Aö“, „Aü“, „Aß“, „Ba“ …, danach mit einem Buchstaben mehr,
 *     unbegrenzt. Übersprungen werden die Namen aus Blacklist.txt (ohne
 *     Beachtung der Groß- und Kleinschreibung) und alle als Namen
 *     verbotenen Wörter (Wertnomen, Schlüsselnomen, Pronomen, Artikel,
 *     Schlüsselwörter; „Es“, „Im“ …). Selbst vergebene Namen werden nicht
 *     mit Blacklist.txt abgeglichen.
 *   - Namen der Top-Level-Variablen mit Definitionsstelle.
 *   - ModulImport → Verweis auf den Modul-Scope der Bibliothek. Zyklen sind
 *     erlaubt (REQ-MOD-10), deshalb werden zuerst alle Modul-Scopes
 *     angelegt.
 *   - Besitzt eine eingebundene Bibliothek <F> die Funktion <P> und die
 *     einbindende Datei eine Funktion <F> mit dem Parameter <P>, sind „für
 *     <F>.<P>“ und der qualifizierte Name nicht unterscheidbar →
 *     FEHLER_FUNKTION_NICHT_VON_PARAMETER_UNTERSCHEIDBAR (REQ-SYN-07).
 *
 * ----------------------------------------------------------------------------
 *  Phase B – Verwendungen auflösen
 * ----------------------------------------------------------------------------
 *  Besucher in Quelltextreihenfolge, damit „Verwendung vor Deklaration“
 *  erkannt wird:
 *   - Deklaration ohne Wert („Anna ist ein Text.“, „… eine Zahl.“, „… eine
 *     Gleitkommazahl.“) deklariert mit Standardwert; Lesen vor der ersten
 *     Zuweisung oder Eingabe → WARNUNG_VARIABLE_HAT_NOCH_KEINEN_WERT
 *     (REQ-SYN-01).
 *   - Bei deklarierenden Anweisungen: zuerst die Wert-Ausdrücke auflösen
 *     (rechte Seite), DANN das Ziel deklarieren. „Paul heißt Paul.“ bei
 *     unbekanntem Paul ist damit ein Fehler.
 *   - Neue Variable „<Name>s“ neben „<Name>“ bzw. umgekehrt →
 *     FEHLER_GENITIV_NAME_MIT_S_ANGELEGT bzw.
 *     FEHLER_GENITIV_NAME_OHNE_S_ANGELEGT (REQ-LEX-09).
 *   - Genitiv „Pauls Alter“: immer Genitiv von „Paul“, wenn es „Paul“ gibt;
 *     gibt es nur „Pauls“, ist deren Feld bzw. Wert gemeint (REQ-LEX-09).
 *   - Funktionskörper: neuen FUNKTION-Scope betreten, Parameter deklarieren.
 *     Jede sichtbare Variable darf Subjekt sein. Ist das Subjekt der
 *     Funktionsname, geht das Ergebnis einer Rechnung nur in „das
 *     Ergebnis“ bzw. „das Produkt“ … ein (REQ-SYN-14).
 *   - WerteRef („diese zwei Zahlen“, „diese Texte“) auf alle Parameter, alle
 *     bis dahin in der Funktion definierten Variablen und alle dort
 *     sichtbaren Top-Level-Variablen erweitern, in dieser Reihenfolge. Eine
 *     genannte Anzahl muss genau passen, sonst Fehler (REQ-SYN-14).
 *   - Schleifen, Verzweigungen: eigener BLOCK-Scope. Eine Zuweisung an einen
 *     außen sichtbaren Namen ändert die äußere Variable. Die Bedingung
 *     einer do-while-Schleife sieht die Variablen des Körpers
 *     (REQ-SYN-08).
 *   - Parameter oder Variable in einem Block mit dem Namen einer
 *     Top-Level-Variable → FEHLER_TOP_LEVEL_VARIABLE_ERNEUT_DEFINIERT; bei
 *     Variablen nur, wenn die Top-Level-Variable dort nicht sichtbar ist
 *     oder die Variable ausdrücklich deklariert wird (REQ-SYN-08).
 *   - Frage/Antwort: Frager/Gefragter müssen existieren (REQ-SEM-01).
 *   - „<X> und <Y> sind …“ hat der Parser schon unterschieden (Zahl/String
 *     danach → Zuweisung mit Plural-Subjekt, sonst Liste, REQ-LEX-09).
 *   - „<X> übergibt <Z> <Argument>“: <Z> ist Funktion → Aufruf; Variable →
 *     Zuweisung passend zu ihrem Typ; sonst Fehler (REQ-SYN-07).
 *
 *  Qualifizierte Namen und Dateinamen (REQ-MOD-05, REQ-MOD-10)
 *   - <Bibliothekname>.<Name> nur für Bibliotheken, die die Datei selbst
 *     einbindet. Funktionen der eigenen Datei stehen ohne Bibliothekname.
 *   - A.B.<Name> → FEHLER_AUFRUF_UEBER_ZYKLUS, auch ohne Zyklus.
 *   - Gleicht ein Dateiname im Quelltext <Bibliothek>.<Name> einer
 *     eingebundenen Bibliothek → FEHLER_DATEINAME_GLEICH_FUNKTION,
 *     FEHLER_DATEINAME_GLEICH_STRUKTUR bzw.
 *     FEHLER_NAMENSKONFLIKT_DATEINAME_VARIABLE. Vor dem Vergleich wird nur
 *     ein „./“ am Pfadanfang entfernt; die Meldung nennt den Pfad wie im
 *     Quelltext.
 *
 *  Top-Level-Variablen von Bibliotheken (REQ-SYN-08)
 *   - Funktionen dürfen die davor definierten Top-Level-Variablen ihrer
 *     Datei lesen und ändern, auch wenn sie aus einer anderen Datei
 *     aufgerufen werden; das führt zu keiner Meldung. Einbindende Dateien
 *     greifen mit <Bibliothekname>.<Variablenname> auf dieselbe Variable zu.
 *
 *  Parameter überschreiben (REQ-SYN-08)
 *   - Schreibt eine Funktion einen Parameter, bevor sie seinen übergebenen
 *     Wert gelesen hat (auch ohne späteres Lesen) →
 *     WARNUNG_PARAMETER_VOR_VERWENDUNG_GESCHRIEBEN an der Schreibstelle, in
 *     jeder Funktion jeder Datei.
 *
 *  Rekursion (REQ-SYN-07)
 *   - Beim eigenen Aufruf rückwärts bis zum Funktionsanfang gehen und alle
 *     veränderten Variablen merken. Mindestens eine davon muss als Argument
 *     übergeben werden und in der Bedingung einer Wenn-Verzweigung
 *     dazwischen stehen, sonst Fehler.
 *
 *  Anzahl der Argumente
 *   - Gibt es keine Funktion mit dieser Arität: FEHLER_ZU_VIELE_PARAMETER
 *     bzw. FEHLER_ZU_WENIGE_PARAMETER (REQ-SYN-07). Welche Anzahl bei
 *     mehreren Überladungen als „erwartet“ gilt, legt die Spezifikation
 *     nicht fest.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle und Fehlerbedingungen
 * ----------------------------------------------------------------------------
 *  - Bezeichner in FehlerAnweisungen: als „bekannt mit Typ FEHLER“
 *    vormerken, um Folgefehler zu unterdrücken.
 *  - Reservierte Wörter als Variablen-, Funktions-, Struktur- oder Feldname
 *    sind Fehler (FEHLER_VERBOTENES_WORT_ALS_NAME,
 *    FEHLER_VERBOTENER_ARTIKEL_ALS_NAME, …_ALS_FELD, REQ-LEX-01).
 *    Bibliotheknamen sind davon ausgenommen.
 *  - Ein Strukturtyp, der erst nach der Funktion definiert wird, ist in ihr
 *    unbekannt → Fehler (REQ-SYN-07).
 *  - Jeder Verweis auf eine nicht existierende Funktion oder Struktur ist
 *    ein Fehler (REQ-FILE-08); der Text ist noch nicht festgelegt.
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-005, F-024 qualifizierte Namen und Dateinamen (REQ-MOD-05,
 *        REQ-LEX-05); zu Pfaden zuletzt: nur „./“ am Anfang wird entfernt.
 *  F-014, F-015 reservierte Wörter (REQ-LEX-01).
 *  F-029, F-036 Bezeichner gegenüber Strings; Bsp. 3 korrigiert.
 *  F-040 Feldtypen (REQ-SYN-01).
 *  F-047, FF-111, FF-122 Gültigkeitsbereiche und überschriebene Parameter
 *        (REQ-SYN-08).
 *  F-048 implizite Deklaration (REQ-SYN-09).
 *  F-049 bis F-052 Funktionen (REQ-SYN-01, REQ-SYN-07, REQ-SYN-14).
 *  F-056 Arrayname Pflicht (REQ-SYN-12).
 *  FF-078, FF-095, FF-108, FF-119 Parameternamen: statt der „Ss“-Regel gilt
 *        Blacklist.txt (REQ-SYN-07).
 *  FF-088, FF-100 entfallen: keine Meldung mehr für Bibliotheksfunktionen,
 *        die Top-Level-Variablen verwenden (REQ-SYN-08).
 *  FF-099 Zuweisung oder Liste bei „sind“ (REQ-LEX-09).
 *  FF-140 Deklaration ohne Wert (REQ-SYN-01).
 */

#include "Namensaufloesung.hpp"

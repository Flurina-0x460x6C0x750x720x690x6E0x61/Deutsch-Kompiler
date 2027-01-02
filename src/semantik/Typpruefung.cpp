/**
 * ============================================================================
 *  Datei:        src/semantik/Typpruefung.cpp   (INTERN)
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Implementierung der Typinferenz/-prüfung (siehe Header).
 *
 * ============================================================================
 *  1. Grundverfahren
 * ============================================================================
 *  - Inferenz in Quelltextreihenfolge; wo die erste Zuweisung erst später
 *    steht („Emma ist eine Zahl.“, leere Liste, Array ohne Elementangabe,
 *    Parameter, Eingabe), wird der Typ vorab durch eine Suche nach vorne
 *    bestimmt und ab der Deklaration verwendet (Backtracking, REQ-SYN-01).
 *  - Ausdrücke werden bottom-up typisiert (Besucher liefert Typ des
 *    Kindes, Elternregel kombiniert).
 *  - Ausdruck vom Typ FEHLER → keine weitere Meldung (Folgefehler).
 *  - Konvertierungen werden als Konvertierungsknoten um den Ausdruck
 *    gelegt; Warnungen tragen die Position des konvertierten Ausdrucks.
 *  - Ist der Typ weder deterministisch ermittelbar noch durch eine Regel
 *    festgelegt, ist er str (REQ-SYN-01).
 *
 *  Werte in Regeln und Meldungen
 *  - Ob ein String ein Zahl-String ist, entscheidet über Typ und Warnung.
 *    Der Inhalt kommt aus der Konstantenfaltung.
 *  - String → Zahl, Inhalt bekannt: WARNUNG_STRING_IN_ZAHL (Zahl-String,
 *    nur Leerraum) bzw. WARNUNG_STRING_IN_ZAHL_BYTE_SUMME. Inhalt nicht
 *    bekannt: keine Warnung des Kompilers; der Knoten wird für die Warnung
 *    zur Laufzeit gekennzeichnet (WARNUNG_LAUFZEIT_…, REQ-SYN-02).
 *  - Double → Int: WARNUNG_GLEITKOMMAZAHL_IN_GANZZAHLVARIABLE, wenn der Wert
 *    bekannt ist, sonst
 *    WARNUNG_LAUFZEIT_GLEITKOMMAZAHL_ALS_GANZZAHL. Bei Elementen und Feldern
 *    steht statt des Variablennamens die Beschreibung aus REQ-SYN-02
 *    („Position 2 der Liste Flurina“).
 *  - Nennt eine Warnung <Wert> und steht er nicht fest (Eingabe), steht
 *    dort der Standardwert des Typs (REQ-SYN-01, REQ-SYN-10).
 *
 * ============================================================================
 *  2. Regeln im Detail
 * ============================================================================
 *  Zuweisung (REQ-SYN-01)
 *   - „hat den Wert“ und Synonyme: Typ des Werts bei der Erstzuweisung.
 *   - „ist“ und Synonyme: weist eine Zahl zu. Ein String wird mit Warnung
 *     umgewandelt; er legt den Typ wie seine Zahl fest („1,25“ → double,
 *     „22“ → int), jeder andere Text ergibt int. Gilt ebenso für Felder von
 *     Strukturen und Arrays, für Listenelemente und für „ist das Negative
 *     von“.
 *   - „ist der Wert, der … steht“: Typ des gelesenen Werts, ohne
 *     Umwandlung.
 *   - „heißt“ und Synonyme: immer Text. Eine Zahl wird mit
 *     WARNUNG_ZAHL_BEI_HEISST_IN_TEXT umgewandelt; ein Wert in
 *     Anführungszeichen ist schon ein String, ohne Warnung.
 *   - „Paul heißt Emma + 2.“ (Verkettung) hängt als Text an; eine einzige
 *     Warnung für den ganzen Satz mit dem Ergebnis als <Wert>. „Paul heißt
 *     <Emma + 2>.“ rechnet zuerst. „und“ hängt nicht an.
 *   - Rechnung ohne Klammern bei „ist“/„hat den Wert“: erst zuweisen, dann
 *     rechnen; der Typ stammt aus der Zuweisung („Emma / 2“ → int,
 *     gerundet). Mit Klammern erst rechnen; der Typ stammt aus dem
 *     Ergebnis (double).
 *   - Folgezuweisung: Umwandlung in den festen Typ (Bsp. 34: Flurina (int)
 *     ← "Apfel" → Byte-Summe 488 mit Warnung). Deklaration mit einem
 *     anderen Typ → FEHLER_TYPWECHSEL_BESTEHENDER_VARIABLE.
 *   - „Zahl“ ohne nähere Angabe: int bei Ganzzahl oder Text, der kein
 *     Zahl-String ist; double bei Gleitkommazahl; Zahl-String wie seine
 *     Zahl; nicht bestimmbar → double.
 *   - Wert mit km, m, g, kilo, Kilo oder Währung → double; Jahr/Jahre ohne
 *     Einfluss (REQ-SYN-02, REQ-SYN-17).
 *   - Umbenennung („hat sie in … umbenannt“): wie „heißt“ (REQ-SYN-11).
 *   - Zahl-Literal außerhalb des Wertebereichs: geprüft nach dem Typ der
 *     Variable, falls sie schon einen hat, sonst nach dem der Zahl
 *     (FEHLER_GANZZAHL_AUSSERHALB_WERTEBEREICH,
 *     FEHLER_GLEITKOMMAZAHL_AUSSERHALB_WERTEBEREICH).
 *   - Plural-Subjekt: Das Ergebnis erhalten alle Subjekte; jedes wird
 *     einzeln nach diesen Regeln geprüft. Einer Liste wird der Wert
 *     angehängt (REQ-LEX-09).
 *
 *  Wertnomen (REQ-SYN-10)
 *   - Heißt ein Feld der Strukturvariable so → dieses Feld.
 *   - Passt es nicht zum Typ: Umwandlung nur für diese Verwendung, mit
 *     WARNUNG_ZAHL_FUER_WERTNOMEN_IN_TEXT bzw.
 *     WARNUNG_TEXT_FUER_WERTNOMEN_IN_ZAHL (dann keine weitere Warnung aus
 *     REQ-SYN-02). Genannt wird die Grundform („Name“, nicht „Namen“).
 *
 *  Strukturen (REQ-SYN-01, REQ-SYN-11)
 *   - Feldtyp aus der ersten Zuweisung innerhalb der Datei, in der die
 *     Struktur definiert ist (Quelltextreihenfolge); dort keine → str.
 *     Andere Typen werden danach umgewandelt.
 *   - Unbekanntes oder doppelt initialisiertes Feld → Fehler. Nicht
 *     initialisiertes Feld → Standardwert mit Warnung; ein Feld „Name“ oder
 *     „Namen“ erhält stattdessen den Namen der Variable (Bsp. 30). Texte
 *     dieser Meldungen sind noch nicht festgelegt.
 *   - Einzelwert an die ganze Struktur, auch bei „heißt“ und „umbenannt“ →
 *     FEHLER_EINZELWERT_FUER_STRUKTUR.
 *
 *  Berechnungen (REQ-SYN-14)
 *   - Ergebnistyp: Typ.hpp „ergebnistypRechnung“; das Subjekt erhält ihn
 *     bei Erstzuweisung, sonst wird in seinen Typ umgewandelt. Der Typ des
 *     Subjekts ändert nicht, wie gerechnet wird (Ausnahme Leerraum, unten).
 *   - Addition: lauter Texte → aneinandergehängt. Ist ein Operand eine
 *     Zahl, wird jeder Text mit Warnung zur Zahl.
 *   - Subtraktion/Division: jeder Text wird mit Warnung zur Zahl.
 *   - Multiplikation: Zahl-String zählt als Zahl. Jeder andere Text wird
 *     wiederholt (WARNUNG_MIT_TEXTEN_MULTIPLIZIERT); bei zwei solchen
 *     Texten wird der erste zur Zahl. Gleitkommazahl als Anzahl: gerundet
 *     mit WARNUNG_TEXT_GLEITKOMMAZAHL_MAL_WIEDERHOLT bzw.
 *     WARNUNG_TEXTLITERAL_… (Literal) oder WARNUNG_LAUFZEIT_…; negativ:
 *     FEHLER_TEXT_WENIGER_ALS_NULL_MAL, zur Laufzeit Laufzeitfehler.
 *   - Zahl-Strings mit Leerraum: Wird das Ergebnis in einem Text
 *     gespeichert, wird der Leerraum je Seite mitverrechnet; in einer Zahl
 *     zählt er nicht. Der Knoten vermerkt deshalb den Zieltyp.
 *   - „diese … Zahlen“: jeder Text wird mit Warnung zur Zahl. „addiert/zählt
 *     diese … Texte“: jede Zahl wird mit
 *     WARNUNG_ZAHL_BEI_DIESE_TEXTE_IN_TEXT zum Text. „multipliziert diese …
 *     Texte“: je Zahl FEHLER_MULTIPLIZIERT_DIESE_TEXTE_ZAHL; das Ergebnis
 *     ist ein Text, auch bei lauter Zahl-Strings („6“), außer es wird in
 *     einer Zahlvariable gespeichert.
 *   - Listen, Arrays und Strukturen als Operand → Fehler (kein zulässiger
 *     Typ nach REQ-SYN-14, Text noch nicht festgelegt).
 *
 *  Vergleiche (REQ-SYN-15)
 *   - int/double gemischt → double.
 *   - Größer/Kleiner und ihre Synonyme: ein String wird mit Warnung zur
 *     Zahl. Ausnahme „länger“/„kürzer“: bei Strings Vergleich der Länge,
 *     ohne Umwandlung und ohne Warnung.
 *   - „gleich“/„ungleich“ auch für zwei Strings.
 *   - Fehlender Vergleichspartner: der der vorhergehenden Bedingung
 *     derselben Wenn-Anweisung (Bsp. 36; setzt der Parser ein).
 *
 *  Schleifen (REQ-SEM-02)
 *   - Zählschleife „bis X N ist“: X int oder double (Schrittweite 1 bzw.
 *     1,0); N Literal oder Bezeichner.
 *   - Vergleich mit „als“: automatische Schrittweite −1 bei „größer“, +1 bei
 *     „kleiner“; ohne „bis“ und „als“ keine.
 *   - Wird die Schleifenvariable im Körper nie verändert → Warnung; bei
 *     einer erkennbaren Endlosschleife → Warnung (Bsp. 10). Texte noch
 *     nicht festgelegt.
 *
 *  Zufall (REQ-SEM-03)
 *   - Beide Grenzen int → int; mindestens eine double → double.
 *   - int: B − A < 2 → FEHLER_ZUFALL_KEINE_GANZZAHL_IM_BEREICH; sonst
 *     B − A < 0,2 → FEHLER_ZUFALL_BEREICH_ZU_SCHMAL, exakt aus den
 *     Literalen gerechnet. Auch bei vertauschten Grenzen.
 *   - Zufallsauswahl: Ergebnistyp = Elementtyp der Liste.
 *
 *  Eingabe (REQ-SYN-18)
 *   - Hat die Variable noch keinen Typ, entscheidet die erste Zuweisung nach
 *     der Eingabe, sonst die nächste eindeutige. Keine eindeutige:
 *     Zahl-Eingabe („Zahl“, „Alter“, „Gewicht“) → double, Wert-Eingabe →
 *     str.
 *   - Der Knoten hält fest, ob nach einer Zahl gefragt wurde; davon hängen
 *     die Hinweise zur Laufzeit ab, auch bei einer Textvariable.
 *
 *  Listen (REQ-SYN-01, REQ-SYN-13)
 *   - Gemischtes Literal: sofortige Umwandlung in den gemeinsamen Typ, mit
 *     Warnung. Hinzufügen und Zuweisen: Umwandlung in den Elementtyp, beim
 *     Hinzufügen auch int → double mit Warnung (Bsp. 27: 8 → 8,0).
 *   - Suchen und Herausnehmen: Passt das Wertnomen nicht zum Elementtyp,
 *     wird der GESUCHTE Wert umgewandelt, nicht die Elemente:
 *     WARNUNG_ZAHL_BEI_SUCHE_IN_TEXT bzw. WARNUNG_STRING_IN_ZAHL…, einmal
 *     je Anweisung. Das Subjekt erhält den ursprünglichen Wert.
 *   - „… ihre Liste“: Subjekt keine Liste →
 *     WARNUNG_KEINE_LISTE_ALS_LISTE_UEBERGEBEN und Wert anhängen; Ziel keine
 *     Liste → FEHLER_KEINE_LISTE_ALS_LISTE_UEBERGEBEN.
 *
 *  Arrays (REQ-SYN-12)
 *   - Elementtyp: Buchstaben, Zeichenketten, Text → str; Zahlen → double;
 *     Ganzzahlen → int; ohne Angabe aus der ersten Zuweisung.
 *   - Formen ohne Zeile nur bei eindimensionalen, mit Zeile nur bei
 *     zweidimensionalen Arrays.
 *   - Wert suchen wie bei Listen; Herausnehmen ist nicht zulässig.
 *
 *  Strukturen durchsuchen (REQ-SYN-11)
 *   - Heißt das Wertnomen wie ein Feld → nur dieses; sonst die Felder mit
 *     passendem Typ; gibt es keines → alle Felder, mit Umwandlung des
 *     gesuchten Werts.
 *
 *  Bewegung (REQ-SYN-16)
 *   - Ziel String: mit Warnung zur Zahl, rechnen, Ergebnis wieder String.
 *     Sonst wird der Betrag in den Typ des Ziels umgewandelt (Bsp. 9: 2 km
 *     auf int → Warnung).
 *   - Ganze Liste, ganzes Array oder Struktur ohne Feld →
 *     FEHLER_GANZE_LISTE_…, FEHLER_GANZES_ARRAY_…, FEHLER_GANZE_STRUKTUR_…
 *     (…_ERHOEHT bzw. …_VERMINDERT); gilt auch für „zählt … dazu“ und
 *     „zieht … ab“.
 *   - „immer“ außerhalb einer Schleife → FEHLER_IMMER_AUSSERHALB_SCHLEIFE.
 *
 *  Funktionen (REQ-SYN-07)
 *   - Parametertypen stehen in der Phrase (Gleitkommazahl → double, Text →
 *     str, Struktur) oder ergeben sich per Backtracking aus der ersten
 *     Zuweisung im Funktionskörper: Zahl → int oder double, ohne eindeutige
 *     Zuweisung double (Bsp. 21–25); Variable/Parameter → ohne Zuweisung
 *     str. Argumente haben keinen Einfluss; jeder Körper wird genau einmal
 *     geprüft, auch wenn die Funktion nie aufgerufen wird.
 *   - Argumente → Parameter: zuerst benannte („für Zug.Hallo“), dann die
 *     übrigen nach Typen (n-tes Argument eines Typs → n-ter Parameter dieses
 *     Typs), dann der Rest der Reihe nach an die noch freien Parameter.
 *     Passt der Typ nicht, wird umgewandelt, mit
 *     WARNUNG_UEBERGABEWERT_UMGEWANDELT; int → double ohne Warnung.
 *   - Rückgabetyp = Typ des zurückgegebenen Werts; keine Rückgabe → KEIN.
 *     Ergebnis einer Funktion ohne Rückgabe speichern → Fehler. Mehrere
 *     Rückgaben mit verschiedenen Typen regelt die Spezifikation nicht.
 *     „Die Funktion endet hier.“ legt keinen Typ fest (REQ-SEM-07).
 *   - ImplizitesErgebnis: „das Ergebnis“ = letzte Rechnung der Funktion,
 *     „das Produkt“, „die Summe“ … = letzte Rechnung dieser Art. Keine davor
 *     → FEHLER_RUECKGABE_OHNE_ERGEBNIS (Rückgabe) bzw.
 *     FEHLER_ERGEBNIS_OHNE_RECHNUNG; nicht entscheidbar → Prüfung zur
 *     Laufzeit (REQ-SYN-14).
 *
 * ============================================================================
 *  3. Randfälle
 * ============================================================================
 *  - Ausgabe von Listen ist zulässig („1, 2 und 3“, leere Liste → leere
 *    Zeile, REQ-SYN-13). Die Ausgabe ganzer Arrays und Strukturen legt die
 *    Spezifikation nicht fest.
 *  - Datei lesen → str; Datei schreiben: String-Literal oder Variable, die
 *    zuerst in einen String umgewandelt wird (REQ-SYN-06).
 *  - „rechnet es aus und merkt sich das Ergebnis“ ändert den Typ von B
 *    nicht: Quotient in int-Variable → gerundet, mit Warnung (REQ-SEM-01,
 *    REQ-SYN-14; vgl. Bsp. 41).
 *  - „X ist "…"“ mit einem String, dessen Inhalt erst zur Laufzeit
 *    feststeht, als Erstzuweisung: Die Spezifikation nennt keinen eigenen
 *    Typ für diesen Fall.
 *
 * ============================================================================
 *  4. Geklärte Fragen
 * ============================================================================
 *  F-032 bis F-068: siehe Header.
 *  FF-096, FF-116 „ist“ weist auch bei Feldern eine Zahl zu; der Zusatz
 *        „der Wert“ behält den Typ (REQ-SYN-01).
 *  FF-104, FF-114 Zuordnung der Argumente (REQ-SYN-07).
 *  FF-125, FF-131, FF-134 bis FF-138 „heißt“ und <Wert> (REQ-SYN-01).
 *  FF-132 „diese <n> Zahlen“ zählt auch Variablen mit (REQ-SYN-14).
 *  FF-137, FF-139, FF-141, FF-143 Rechnen mit Texten (REQ-SYN-14); ältere
 *        Regeln (Ergebnis als Text bei − und ÷, ohne Warnung) gelten nicht
 *        mehr.
 *  FF-142, FF-144 „und“ verbindet nach „heißt“ nur Anweisungen (REQ-SYN-01).
 */

#include "Typpruefung.hpp"

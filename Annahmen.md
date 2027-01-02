# Annahmen

Verbindlich sind `Spezifikationen.md` und `Synonyme.md`. Diese Datei sammelt die Entscheidungen, die dort
nicht oder nicht eindeutig geregelt sind. Jede Annahme steht auch als Kommentar an der passenden Stelle im
Code. Herkunft und Abwägung: `docs/Auswertung_Fragen.md` und `docs/Auswertung_Sonderfaelle.md`.

## Rückfragen, die eine Entscheidung brauchen

1. **Wertebereich der Ganzzahlen.** REQ-SYN-01 spricht von „256 Bit mit Vorzeichen“, nennt in den Meldungen aber
   `-2^{128}` bis `2^{128} - 1`. Umgesetzt: gerechnet wird mit 256 Bit, gültig sind nur `-2^{128}` bis
   `2^{128} - 1`. Die Grenze steht an einer Stelle (`imWertebereich` in `runtime/src/Zahl.cpp`).

## Kommandozeile, Dateien, Bibliotheken

- Der Hilfetext geht bei `--Hilfe` nach stdout, bei falschen Argumenten nach stderr.
- Unbekannte oder doppelte Optionen, fehlende Optionswerte und ein Programmname mit `/` sind falsche Argumente.
- `--Hilfe` und `--Version` haben Vorrang vor allen anderen Argumenten, auch vor falschen; das erste der beiden gilt.
- Argumente, die mit `-` beginnen, sind Optionen; eine solche Datei wird als `./-Name.deu` übergeben.
- Die Nummern der internen Fehlercodes sind je Familie fortlaufend vergeben; Fehler der Master-Tabellen und interne
  Fehler haben den Code `1`.
- Dateisignaturen: Geprüft wird eine feste Liste gängiger Typen. Kurze Kennungen wie `BM` oder `MZ` zählen nur mit
  weiteren Merkmalen, weil ein Programm so beginnen könnte.
- Die semantische Analyse läuft nur, wenn höchstens der feste Endpunkt fehlt, Leerzeichen bzw. Tabulatoren falsch sind
  oder eine nicht eingebundene Datei fehlerhaft ist; sonst entstünden Folgefehler.
- `install.sh` installiert nach `~/.local`, als root nach `/usr/local`, und ergänzt `PATH` in `~/.profile` und
  vorhandenen Shell-Dateien.
- Ein fehlender Zielordner wird angelegt. Eine übergebene Quelldatei wird nie mit dem erzeugten Programm überschrieben.
- Die Master-Tabellen liegen nach der Installation in `../share/deutsch` neben dem Ordner des Kompilers.
- Bindet eine Datei sich selbst ein, gilt das als Zyklus: keine Meldung, und ihre Namen sind auch qualifiziert
  erreichbar. Sie zählt dadurch nicht als eingebunden.
- Binden mehrere Dateien dieselbe fehlende Datei ein, erscheint je einbindender Datei eine Meldung.
- Zu Bibliotheken mit Dateifehler oder doppelter Übergabe erscheint der Hinweis „nirgends eingebunden“ nicht zusätzlich.
- Master-Tabellen dürfen ein UTF-8-BOM und Windows-Zeilenenden enthalten. Zeilen nur aus Leerraum gelten als leer.
- Ein Bruch der Gleitkomma-Tabelle, der beim Umwandeln in 256 Bit zu 0 oder 1 wird, liegt außerhalb des Bereichs.
- „Kein Aufruf vor der Definition“ (REQ-SYN-07) gilt innerhalb einer Datei, nicht zwischen Dateien eines Zyklus.
- Auch eine übergebene, aber nicht eingebundene Bibliothek wird geprüft, und ihre Fehler werden ausgegeben (REQ-FILE-04);
  verwendet wird sie nicht (REQ-MOD-03).
- Bei einer Einbindung nennen Meldungen die Spalte des Bibliotheknamens.

## Lexer und Parser

- REQ-LEX-02a nimmt nur die Einrückung in Anführungszeichen aus. Auf oberster Ebene sind führende Tabulatoren und
  mehrere führende Leerzeichen ein Fehler.
- Ein kleingeschriebenes Wort am Satzanfang wird nur bei Artikeln, Pronomen und Schlüsselwörtern bzw. mit Warnung angenommen.
- Zahlwörter sind überall erlaubt, wo eine Zahl stehen darf.
- Zusätzlich zur EBNF angenommen, weil der Text der Spezifikation sie vorsieht: `Anna sagt 5.`, `ruft: "…"`,
  `flüstert: "…"`, `gibt aus: "…"`, Bezeichner bei `fügt der Liste … hinzu`, `Paul ist eine Person.`.
- Zwischen zwei Wörtern sowie zwischen einem Wort, einer Zahl oder Einheit und einem Anführungszeichen muss ein
  Leerzeichen stehen (`WennAnna`, `um"x"` sind Syntaxfehler).
- Trennbare Verben gelten in beiden Stellungen: `reicht weiter Anna ihre Liste` und `reicht Anna ihre Liste weiter`,
  ebenso `teilt mit`, `führt vor`, `wird genannt`, `wird bezeichnet als`.
- Elemente und Felder werden nur mit den Formen der EBNF zugewiesen (`Das Feld Alter der Struktur Paul ist 5.`);
  `Pauls Alter ist 5.` ist ungültig.
- `tuscheln` und `leise sprechen` gelten auch bei einem einzelnen Subjekt, weil Synonyme.md sie als Grundformen nennt.
- In Funktionskörpern darf bei `zählt … zusammen` das Trennzeichen zwischen zwei Werten fehlen (`zählt A B zusammen`).
  Könnten zwei Wörter auch ein Feldzugriff sein, gilt der Feldzugriff: `zählt Pauls Alter zusammen` nennt einen Wert.
- Bei einem Plural-Subjekt gilt neben `werden nun der Wert … übergeben` auch `wird nun der Wert … übergeben`, weil
  grammatisch `der Wert` das Subjekt ist.
- `er`, `sie` und `es` als Subjekt stehen immer für eine einzelne Variable; das Verb steht dann in der Einzahl
  (`schenkt sie`, nicht `schenken sie`).
- Bei `wird von <Variablen> ausgeführt und merkt sich das Ergebnis` gelten bei einem Plural-Subjekt `merkt` und `merken`
  (ebenso `erinnert`/`erinnern`), weil grammatisch die Funktion das Subjekt ist.
- Nach `heißt` ohne Klammern ist jede andere Operation als `+` oder `plus` ein Syntaxfehler.
- Im Verlustteil von `befördert … und verliert dabei …` gelten auch die Synonyme von `verliert`.
- Eine Funktion besitzt höchstens 1000 Parameter.
- Fehlt an einem Zeilenende der Punkt, wird nur der Zeilenumbruch gemeldet; die Zeilen werden danach einzeln gelesen.
- Umgestellte Satzstellung (`Solange …, sagt Anna …`) gilt wie nach `Wenn …,` auch nach `Solange …,`.
- Zu den Pronomen zählen auch `ihre`, `ihrer`, `seine` und `seiner`; die EBNF nennt sie nicht, die Phrasen verwenden
  sie (`… ihre Liste`).
- Als verbotene Schlüsselwörter gelten die Funktionswörter der Phrasen (`Wenn`, `Im`, `Und`, `Von`, `Beide` …), nicht
  Verben, Zahlwörter und die Partikel `Ab`, `An`, `Auf`, `Aus`, `Zu`.
- Als Währungskürzel gelten alle aktuellen ISO-4217-Codes, auch wenn die Währung ein eigenes Symbol hat (`EUR`).
- Ein Dateiname endet außer an Leerraum auch an Klammern und Anführungszeichen sowie an einem Komma oder Doppelpunkt
  am Ende; in Platzhaltern auch an Rechenzeichen.
- Satzzeichen ohne Bedeutung in der Grammatik (`!`, `?`, `;` …) sind ein Syntaxfehler, andere Sonderzeichen
  (`%`, `@` …) ein nicht erlaubtes Zeichen.
- `Anmerkung: "Emma" ist ein Name.` ist eine einzeilige Anmerkung. Der Punkt nach dem schließenden Anführungszeichen
  ist nur Pflicht, wenn die Anmerkung über mehrere Zeilen geht.
- Ein Zitat endet am ersten ungeschützten schließenden Zeichen seiner Art; gleichartige Anführungszeichen werden nicht
  verschachtelt.
- Mehrere Leerzeichen direkt vor dem schließenden Anführungszeichen eines Blocks in derselben Zeile sind ein Fehler.

## Typen und Semantik

- Mehrere `gibt … zurück` mit verschiedenen Typen: Die erste Rückgabe legt den Typ fest, spätere werden umgewandelt.
- `gleich` und `ungleich` zwischen Text und Zahl wandeln den Text um; Text mit Text wird Zeichen für Zeichen verglichen.
- `länger` und `kürzer` vergleichen bei Texten die Anzahl der Zeichen (Codepoints).
- Ganze Listen, Arrays und Strukturen können nicht verglichen, ganze Arrays und Strukturen nicht ausgegeben werden.
- Enthält ein Platzhalter einer Frage mehrere Operationen, gilt für sie dieselbe Rangfolge wie für Fragewörter.
- Plural-Subjekte (REQ-LEX-09) beim Weitergeben von Listen: `Anna und Paula übergeben Emma ihre Liste.` hängt die Werte
  beider Listen in dieser Reihenfolge aneinander. `zeigen … diese Liste` ist mit zwei Subjekten ein Fehler, weil ein Name
  nur auf eine Liste verweisen kann. Ebenso haben Definition, Parameter und Rückgabe einer Funktion nur ein Subjekt.
- Ein Strukturname darf nicht zugleich Variable oder Funktion derselben Datei sein.
- Hat ein Text mit unbekanntem Inhalt bei `ist` keinen Zieltyp, entsteht eine Kommazahl (`double`).
- `das Ergebnis` auf oberster Ebene meint nur Rechnungen derselben Ebene. Ob die Rechnung überhaupt ausgeführt wurde, wird
  bei Bedarf zur Laufzeit geprüft, nicht nur bei der Rückgabe.
- Ein Einzelwert für eine bestehende Liste ist im Singular ein Typfehler; bei `übergibt` und im Plural wird er angehängt.
- Bei Rekursion zählt `<N - 1>`, das nur im Argument steht, nicht als Veränderung der Variable.
- `FEHLER_EINZELWERT_FUER_STRUKTUR` nennt den Strukturnamen.
- `länger` und `kürzer` zwischen Text und Zahl vergleichen Textlängen.
- Texte über 1 MiB werden erst zur Laufzeit gebildet, nicht schon beim Kompilieren.
- Automatische Parameternamen überspringen Namen, die in derselben Funktion schon vergeben sind oder mit einem
  vergebenen ein Genitivpaar bilden (`As` neben `A`).
- Bei `den Wert` in Strukturen zählen die Felder, deren Art zum gesuchten Wert passt, sonst alle.
- Arrays mit mehr als 2^63 / 64 Feldern ergeben `FEHLER_ARRAYGROESSE`.
- Dieselbe Deklaration noch einmal ändert den Wert nicht, auch nicht bei Listen.
- Passt der Typ einer Variable nicht zu einem Referenzparameter, wird ihr Wert beim Aufruf umgewandelt und das Ergebnis
  nach dem Aufruf in den Typ der Variable zurückverwandelt. Ein Wert, der keine Variable ist, wird als Kopie übergeben.
- `das Ergebnis` nach einer Rechnung auf oberster Ebene ist verwendbar; die Einschränkung aus REQ-SYN-14 gilt nur für
  Ergebnisse, die in einer Funktion berechnet wurden.
- Eine Listen-, Struktur- oder Arraydefinition im Block für eine Top-Level-Variable gilt als erneute Definition.
- Je Variable gibt es nur eine automatische Schrittweite.
- Bei `die zwei` aus mehreren Sätzen zählt je Satz die zuerst genannte Variable.
- Listenmeldungen bei `übergibt` nennen den Empfänger.
- Geben zwei Variablen ihre Listen weiter, ersetzt das Ergebnis den alten Inhalt. Ist keine davon eine Liste, werden ihre
  Werte an eine bestehende Liste angehängt.
- Rechnet jemand anderes als die gefragte Person (`Lena rechnet es aus`), gilt die letzte Frage; das Ergebnis erhält, wer
  rechnet.
- Listen und Arrays sind keine Funktionsparameter, weil die EBNF (`param_type`) dafür keine Form kennt.
- Ein Referenzparameter wird nur zurückgeschrieben, wenn die Funktion ihn ändern kann; sonst würde bei abweichendem Typ
  aus `2,5` schon durch bloßes Lesen `2`.
- Nach einer Verzweigung, deren Ausgang nicht feststeht, kommen die Fragen beider Zweige infrage; es zählt die im
  Quelltext zuletzt geschriebene passende Frage.
- Bei Listen mit unbekanntem Inhalt erscheint für Ganzzahl → Kommazahl und Zahl → Text eine Warnung für die ganze Liste,
  für Text → Zahl und Kommazahl → Ganzzahl eine Warnung je Element.
- Hängt es erst zur Laufzeit davon ab, welches Strukturfeld gefunden wird, gilt der gemeinsame Typ der passenden Felder.

## Rechnen

- Ob ein Betrag unter dem kleinsten normalisierten Wert liegt, entscheidet der gerundete Betrag.
- Kommazahlen werden mit höchstens 71 gültigen Ziffern ausgegeben, auch bei Beträgen unter 1. Verglichen wird exakt.
- Gibt ein Zahl-String mit Leerraum an, wie oft ein Text wiederholt wird, zählt sein Leerraum nicht mit.
- Trifft ein Zahl-String mit Leerraum bei Subtraktion oder Division auf einen Text, der kein Zahl-String ist, gilt
  dieser Text für den Leerraum wie eine Zahl.
- Beim Addieren zweier Zahl-Strings steht auf jeder Seite zuerst der Leerraum des linken Operanden.
- Wird der Leerraum eines Zahl-Strings eine Kommazahl mal wiederholt, wird die Anzahl ohne eigene Warnung gerundet;
  bei einer negativen Zahl entfällt der Leerraum ohne Fehler.
- Beim Rechnen und Vergleichen wird ein Zahl-String zuerst in seinem eigenen Typ gelesen: `"1e99"` plus `0,5` ist ein
  Ganzzahl-Überlauf, die direkte Zuweisung von `"1e99"` an eine Kommazahl dagegen gültig.
- Zahl-Strings mit mehreren Kommas (`"1,2,4"`) sind keine Zahl-Literale und zählen als Byte-Summe.

## Laufzeit

- Kommazahlen werden immer ohne Exponent ausgegeben.
- Bei Zuweisungen wird zuerst der Wert ausgewertet, dann die Position des Ziels. Operanden werden von links nach
  rechts ausgewertet; ein späterer Funktionsaufruf ändert schon gelesene Einzelwerte nicht mehr.
- Nie aufgerufene Funktionen erscheinen nicht im erzeugten Programm.
- Eine mit `zeigt` erzeugte Referenz auf eine lokale Liste behält deren Objekt, statt am Ende des Gültigkeitsbereichs
  eine Kopie zu erhalten. Das Verhalten ist gleich, weil die lokale Variable danach nicht mehr erreichbar ist.
- stdout wird gepuffert und vor jeder Laufzeitmeldung und vor jeder Eingabe geleert, an einem Terminal nach jeder
  Ausgabe. Lässt sich stdout nicht beschreiben, läuft das Programm ohne Meldung weiter; eine vom
  Leser geschlossene Pipe (`programm | head -1`) beendet es wie unter Linux üblich.
- Nach jeder Eingabe wird der Rest des Eingabepuffers auch bei Pipes und umgeleiteten Dateien verworfen (REQ-SYN-18).
  Bei einer Datei ist das der ganze Rest, bei einer Pipe alles, was ohne Warten lesbar ist.
- CRLF gilt bei Eingaben als ein Zeilenumbruch. Ungültiges UTF-8 in einer Eingabe wird unverändert übernommen.
- Wird nach einem Wert (nicht nach einer Zahl) gefragt und ein Text in eine Zahlvariable eingegeben, erscheint die
  Warnung aus REQ-SYN-02 statt des Hinweises.
- GROSS und klein wandeln neben den deutschen auch die übrigen lateinischen Buchstaben bis U+017E sowie griechische und
  kyrillische um.
- Ein Schreibfehler nach dem Öffnen einer Datei (z. B. voller Datenträger) wird als „konnte nicht angelegt werden“
  gemeldet. Ein Verzeichnis statt einer Datei gilt beim Lesen als nicht vorhanden.
- Zufällige Kommazahlen: Bei negativen Zahlen ist der ganzzahlige Teil die nächstkleinere Ganzzahl. Liegen die Grenzen
  außerhalb des Ganzzahlbereichs, gilt Untergrenze + Breite · Bruchteil.
- Ein Textergebnis, das in einer Zahl gespeichert wird, löst die Umwandlungswarnung zur Laufzeit aus, sobald der
  Kompiler für einen der Operanden Warnungen verlangt.
- Liegt ein Wert erst beim Umwandeln außerhalb des Wertebereichs (`"1e80"` in eine Ganzzahl), gilt zur Laufzeit der
  Text für Rechenergebnisse. Der Text mit der Zahl gilt nur für eingegebene Zahlen.
- Speichermangel und Stapelüberlauf sind Laufzeitfehler mit dem Exit-Code 8.

## Architektur

- Die Semantik liefert statt eines annotierten AST ein eigenes, vollständig aufgelöstes Modell
  (`include/deutsch/semantik/Modell.hpp`).

## Ergänzte Meldungen

Die Spezifikation verlangt diese Meldungen oder setzt sie voraus, legt aber keinen Wortlaut fest. Die Texte stehen
in `include/deutsch/diagnose/Fehlermeldungen.hpp`, Abschnitt „Ergänzte Meldungen“.

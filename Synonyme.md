 # Synonyme und Alternativen

**Status:** verbindlich (Spezifikationen.md, REQ-LEX-08). Zeilen mit vier zusätzlichen Alternativen sind in
dieser Phase vollständig. Die Phrasen dieser Datei und der EBNF (Spezifikationen.md, Abschnitt 3.2)
sind gegenseitig abgeglichen; Phrasen der EBNF ohne eigene Zeile in den Abschnitten 1–7 stehen in
Abschnitt 11.

Die Wertnomen dieser Datei (Abschnitt 8), die Schlüsselnomen (Abschnitt 12, z. B. `Summe`, `Liste`, `Modul`, `Feld`,
`Zeile`) sowie Pronomen, Artikel und Schlüsselwörter sind reservierte Wörter und dürfen nicht als Variablen-,
Struktur- oder Funktionsnamen verwendet werden (REQ-LEX-01). Automatisch vergebene Parameternamen überspringen sie
(REQ-SYN-07).

## 0. Allgemeine Regeln

- **Bekannte Verben:** Alle Phrasen dieser Datei und alle Phrasen der EBNF gelten als bekannte Verben
  (REQ-LEX-01a).
- **Pluralformen:** Zu jedem Verb dieser Datei gilt auch seine Pluralform (3. Person Plural), z. B.
  `sagen`, `geben … aus`, `rufen`, `flüstern`, `antworten:`. Sie wird bei Plural-Subjekten verwendet
  (REQ-LEX-09). `tuscheln` und `leise sprechen` sind bereits ausdrücklich aufgeführt. Plural-Subjekte sind bei
  allen Anweisungen zulässig, daher gelten auch z. B. `sind`, `haben den Wert`, `verlieren`, `addieren`.
- **Text-Ausgaben:** Bei allen Ausgaben eines Textes steht vor dem öffnenden Anführungszeichen ein
  Doppelpunkt gefolgt von einem Leerzeichen (`sagt: "…"`, `antwortet: "…"`, `fragt … : "…"`); sonst ist die Ausgabe
  ungültig.

## 1. Zuweisung und Eingabe

| Operation | Grundform / Spezifikation | Zusätzliche Alternativen | Semantik- / Typ-Hinweis |
|---|---|---|---|
| Zuweisung einer Zahl | `ist` | `lautet`, `entspricht`, `beträgt`, `misst`, `beläuft sich auf` | Zahlzuweisung (`REQ-SYN-01`); ein String (Literal oder Wert einer String-Variable) wird mit Warnung in eine Zahl umgewandelt; das gilt auch bei Feldern von Strukturen und Arrays; erhält die Variable, das Feld oder das Element dabei den Typ, legt ein Zahl-String ihn wie seine Zahl fest (`ist "1,25"` → `double`, `ist "22"` → `int`), jeder andere Text ergibt `int` |
| Zuweisung eines Texts | `heißt` | `ist benannt`, `wird genannt`, `trägt den Namen`, `hat den Namen`, `wird bezeichnet als`, `wird betitelt`, `trägt die Bezeichnung`, `nennt sich`, `ist bezeichnet als`, `hat den Text`, `enthält den Text`, `beinhaltet den Text`, `besteht aus dem Text` | Weist immer einen Text zu; eine Zahl wird mit Warnung („Die Zahl '<Wert>' wird bei „heißt“ in einen Text umgewandelt.“) in einen String umgewandelt (`Paul heißt Emma.` → `"22"`); ein Wert in Anführungszeichen ist schon ein String, ohne Warnung (`REQ-SYN-01`); `Paul heißt Emma + 2.` hängt als Text an (`"222"`), `Paul heißt <Emma + 2>.` rechnet zuerst (`"24"`); zum Anhängen sind `+` und `plus` zulässig; `und` hängt nicht an, sondern verbindet zwei Anweisungen |
| Zuweisung (Typ aus dem Wert) | `hat den Wert`, `besitzt den Wert` | `erhält den Wert`, `bekommt den Wert`, `führt den Wert` | Der Typ ergibt sich aus dem Wert (Siehe `REQ-SYN-01`); die Bezeichnung ist nur eine Gruppierung; `von` danach ist optional, auch bei den Alternativen (`hat den Wert von Emma`, `besitzt den Wert von …`); eine Rechnung in Klammern wird zuerst gerechnet und dann zugewiesen (`hat den Wert von <Emma + 2>`), ohne Klammern wird zuerst zugewiesen und dann gerechnet (`hat den Wert von Emma + 2`); eine neue Variable erhält ihren Typ ohne Klammern aus der Zuweisung (`hat den Wert von Emma / 2` → `int`, gerundet mit Warnung), mit Klammern aus dem Ergebnis (`hat den Wert von <Emma / 2>` → `double`) |
| Deklaration ohne Wert | `ist ein Text`, `ist eine Zahl`, `ist eine Gleitkommazahl` | – | Legt nur den Typ fest; bis zur ersten Zuweisung gilt der Standardwert (`""`, `0`, `0,0`); bei `ist eine Zahl` legt die erste Zuweisung fest, ob der Typ `int` (Ganzzahl oder Text, der kein Zahl-String ist) oder `double` (sonst) ist; ein Zahl-String zählt wie seine Zahl (`"1,25"` → `double`); Lesen davor mit Warnung „Die Variable <Name> hat hier noch keinen Wert.“ (`REQ-SYN-01`) |
| Neuzuweisung | `wird nun der Wert … übergeben` | `wird nun der Wert … gegeben`, `wird nun der Wert … zugewiesen`, `wird nun der Wert … zugeteilt`, `wird nun der Wert … überreicht`, `wird nun der Wert … überlassen` | Überschreibt/weist neuen Wert zu |
| Feld ändern | `hat … in … geändert` | `hat … in … umgeändert`, `hat … in … abgeändert`, `hat … in … verwandelt`, `hat … in … umgewandelt`, `hat … in … korrigiert` | - |
| Eingabe einer Zahl | `fragt nach einer Zahl`, `fragt nach einem Alter`, `fragt nach einem Gewicht` | `bittet um eine Zahl`, `verlangt eine Zahl`, `erfragt eine Zahl`, `fordert eine Zahl`, `erbittet eine Zahl` | Typbestimmung siehe `REQ-SYN-18` |
| Eingabe eines Werts | `fragt nach einem Wert`, `fragt nach einem Namen`, `fragt nach einer Eingabe` | `bittet um einen Wert`, `verlangt einen Wert`, `erfragt einen Wert`, `fordert einen Wert`, `erbittet einen Wert` | Typbestimmung siehe `REQ-SYN-18` |

---

## 2. Ausgabe und Dialog

| Operation | Grundform / Spezifikation | Zusätzliche Alternativen | Semantik- / Ausgabe-Hinweis |
|---|---|---|---|
| Normale Ausgabe | `sagt`, `gibt … aus` | `erzählt`, `nennt`, `meldet`, `verkündet`, `äußert` | Ausgabe auf `stdout` mit `\n`; Text nur mit Doppelpunkt: `sagt: "…"` |
| Ausgabe in Großbuchstaben | `ruft`, `schreit`, `brüllt` | `grölt`, `kreischt`, `johlt`, `poltert`, `donnert` | - |
| Ausgabe in Kleinbuchstaben | `flüstert`, `tuschelt`, `spricht leise`, `tuscheln`, `leise sprechen` | `wispert`, `murmelt`, `raunt`, `haucht`, `nuschelt` | - |
| Antwort im Dialog | `antwortet:` | `entgegnet:`, `erwidert:`, `kontert:`, `versetzt:` | - |
| Frage im Dialog | `fragt … :` | `erkundigt sich bei … :`, `will von … wissen:`, `befragt … :`, `bittet … um Auskunft:` | - |

---

## 3. Rechnen und Bewegung

| Operation | Grundform / Spezifikation | Zusätzliche Alternativen | Reihenfolge / Semantik-Hinweis |
|---|---|---|---|
| Summe | `berechnet die Summe von … und …`, `berechnet die Summe von … und … aus`, `addiert … und …`, `zählt … und … zusammen` | `summiert … und …`, `rechnet … und … zusammen`, `ermittelt die Summe von … und …`, `bildet die Summe von … und …`, `zählt … dazu` | `A + B` (bzw. eigener Wert bei `zählt … dazu`; dort darf statt der Variable ein einzelnes Element einer Liste, eines Arrays oder einer Struktur stehen, `REQ-SYN-16`); `zusammen` nach `addiert` ist verboten, auch in Funktionskörpern; `zählt … und … zusammen` ist zulässig, auch mit mehr als zwei Werten (`zählt A, B und C zusammen`); in Funktionskörpern sind `zählt diese zwei Zahlen zusammen` und `addiert diese zwei Zahlen` zulässig, statt `zwei` jedes Zahlwort bis `zwölf` oder die Anzahl in Ziffern (`diese 2 Zahlen`), über zwölf nur in Ziffern (`diese 13 Zahlen`), passend zur Anzahl der Parameter und Variablen der Funktion und der dort sichtbaren Top-Level-Variablen, oder `diese Zahlen` für alle diese Parameter und Variablen; Texte werden bei `diese … Zahlen` immer mit Warnung in Zahlen umgewandelt (`REQ-SYN-14`); `rechnet … und … zusammen` ist eine Addition |
| Texte aneinanderhängen (in Funktionskörpern) | `addiert diese zwei Texte`, `zählt diese zwei Texte zusammen` | `summiert diese zwei Texte`, `rechnet diese zwei Texte zusammen` | Hängt die Werte aller Parameter und Variablen der Funktion und der dort sichtbaren Top-Level-Variablen aneinander; Zahlen werden mit Warnung in Texte umgewandelt und mit angehängt; Reihenfolge: Parameter in der Reihenfolge ihrer Deklaration, dann die Variablen der Funktion, dann die sichtbaren Top-Level-Variablen, jeweils in der Reihenfolge ihrer Definition; Anzahl wie bei `diese … Zahlen` (Zahlwort bis `zwölf` oder Ziffern), oder `diese Texte` für alle (`REQ-SYN-14`) |
| Differenz | `berechnet die Differenz von … und …`, `berechnet die Differenz von … und … aus`, `subtrahiert … und …` | `ermittelt die Differenz von … und …`, `bildet die Differenz von … und …`, `rechnet … minus …`, `zieht … ab` | `A - B` (bzw. eigener Wert bei `zieht … ab`; dort darf statt der Variable ein einzelnes Element einer Liste, eines Arrays oder einer Struktur stehen, `REQ-SYN-16`); `zusammen` nach `subtrahiert` ist verboten, auch in Funktionskörpern; `subtrahiert diese zwei Zahlen` ist ungültig, da die Reihenfolge eine Rolle spielt |
| Produkt | `berechnet das Produkt von … und …`, `berechnet das Produkt von … und … aus`, `multipliziert … und …` | `ermittelt das Produkt von … und …`, `bildet das Produkt von … und …`, `rechnet … mal …` | `A * B`; `zusammen` nach `multipliziert` ist verboten, auch in Funktionskörpern; in Funktionskörpern sind `multipliziert diese zwei Zahlen` und `multipliziert diese zwei Texte` zulässig, bei `diese … Texte` in der Reihenfolge wie beim Aneinanderhängen und nach den Regeln der Multiplikation mit Texten; bei `diese … Texte` muss jeder Wert ein Text sein, eine Zahl unter den Werten ist ein Fehler („Bei „multipliziert diese … Texte“ muss jeder Wert ein Text sein. Der Wert '<Wert>' ist jedoch eine Zahl.“); sind dabei alle Werte Zahl-Strings, ist das Ergebnis ein Text (`"6"`), außer es wird in einer Zahlvariable gespeichert (`REQ-SYN-14`); `berechnet das Produkt … und …` ohne `von` ist ungültig |
| Quotient | `berechnet den Quotienten von … und …`, `berechnet den Quotienten von … und … aus`, `dividiert … durch …` | `ermittelt den Quotienten von … und …`, `bildet den Quotienten von … und …`, `rechnet … geteilt durch …`, `teilt … durch …` | `A / B` als `double`, Nullprüfung von `B` vor der eigentlichen Berechnung; `dividiert … und …` ist ungültig; `dividiert diese zwei Zahlen` ist ungültig |
| Ausrechnen vor Antwort | `rechnet es aus` | `berechnet es`, `ermittelt es`, `errechnet es`, `rechnet es nach` | Vor `und antwortet:` |
| Erhöhen | `befördert … um …`, `wird um … erhöht` | `bringt … um …`, `transportiert … um …`, `fährt … um …`, `trägt … um …` | Erhöht Zielwert/Variablenwert; ein String wird dafür mit Warnung in eine Zahl umgewandelt, das Ergebnis wieder in einen String; bei einer Liste muss die Position, bei einem Array und einer Struktur das Feld angegeben sein, sonst Fehler (`REQ-SYN-16`); statt der Variable darf ein einzelnes Element stehen: die Position einer Liste (`Die Position 2 von der Liste Flurina …`), das Feld eines Arrays (`Das erste Feld vom Regal …`) oder das Feld einer Struktur (`Pauls Alter …`, `Das Alter von Max …`) |
| Vermindern | `verliert …` | `verbraucht …`, `büßt … ein`, `gibt … ab`, `opfert …` | Vermindert Zielwert/Variablenwert; ein String (auch ein String-Feld einer Struktur) wird dafür mit Warnung in eine Zahl umgewandelt, das Ergebnis wieder in einen String; bei einer Liste muss die Position, bei einem Array und einer Struktur das Feld angegeben sein, sonst Fehler (`REQ-SYN-16`); statt der Variable darf ein einzelnes Element stehen: die Position einer Liste (`Die Position 2 von der Liste Flurina …`), das Feld eines Arrays (`Das erste Feld vom Regal …`) oder das Feld einer Struktur (`Pauls Alter …`, `Das Alter von Max …`) |

---

## 4. Funktionen und Bibliotheken

| Operation | Grundform / Spezifikation | Zusätzliche Alternativen | Hinweis |
|---|---|---|---|
| Funktionsdefinition | `merkt sich folgende Schritte:`, `merkt sich:` | `lernt folgende Schritte:`, `speichert folgende Schritte:`, `behält folgende Schritte im Kopf:`, `kennt folgende Schritte:` | Nach dem Doppelpunkt steht ein Leerzeichen, dann das öffnende `'` |
| Parameterdeklaration | `nimmt …`, `übernimmt …`, `nimmt … entgegen` | - | Im Funktionskörper (`REQ-SYN-07`); Arten siehe nächste Zeile |
| Parameterarten | `Zahl`/`Zahlen`, `Gleitkommazahl`, `Text`/`Texte`, `Variable`/`Variablen`, `Parameter` | - | `Zahl` → `int` oder `double` nach der ersten Zuweisung im Funktionskörper (Text oder Ganzzahl → `int`, sonst und ohne eindeutige Zuweisung `double`, `REQ-SYN-01`), `Gleitkommazahl` → `double`, `Text` → `str`, `Variable`/`Parameter` → Typ aus der ersten Zuweisung (`REQ-SYN-07`) |
| Rückgabe | `gibt … zurück` | `liefert … zurück`, `reicht … zurück`, `meldet … zurück` | - |
| Funktionsaufruf (mit Argumenten) | `werden die Zahlen … gegeben`, `… übergeben` | `… gereicht`, `… überreicht`, `… geliefert`, `… zugespielt`, `… mitgegeben` | Funktionsaufruf mit Argumenten |
| Funktionsaufruf ohne Ergebnis (`0` Arg.) | `… wird ausgeführt` | `… läuft ab`, `… startet`, `… wird gestartet`, `… wird angestoßen`, `… wird durchgeführt` | Aufruf ohne Argumente, Ergebnis verworfen |
| Funktionsaufruf mit Ergebnis (`0` Arg.) | `… wird von <Variable> ausgeführt und merkt sich das Ergebnis.`, `<Variable> führt … aus und speichert das Ergebnis ab.` | `… wird für <Variable> ausgeführt und erinnert sich an das Ergebnis.`, `<Variable> lässt … laufen und merkt sich das Ergebnis.`, `<Variable> startet … und merkt sich das Ergebnis.`, `… liefert an <Variable>.` | Aufruf ohne Argumente, speichert Ergebnis in `<Variable>` |
| Bibliothek einbinden | `wird eingebunden`, `wird aufgerufen` | `wird eingefügt`, `wird geladen`, `wird importiert`, `wird verwendet`, `wird hinzugezogen` | Abhängigkeit von einer Bibliothek; Form: `Das Modul <Bibliothekname> wird eingebunden.` |

---

## 5. Listen, Kopie und Referenz

| Operation | Grundform / Spezifikation | Zusätzliche Alternativen | Hinweis |
|---|---|---|---|
| Tiefe Kopie | `übergibt`, `kopiert`, `schenkt` | `überreicht`, `vermacht`, `überlässt`, `reicht weiter`, `vererbt` | Erzeugt tiefe Kopie; bei `schenkt`, `vermacht` und `vererbt` wird danach die Quelle geleert, sofern sie eine Variable ist: Sie bleibt bestehen und enthält eine leere Liste bzw. den Standardwert (`REQ-SYN-03`); alle Verben dieser Zeile gelten auch in der Form `… ihre Liste`/`… seine Liste` (`REQ-SYN-13`) |
| Referenz | `zeigt` | `verweist auf`, `teilt mit`, `zeigt auf`, `führt vor`, `präsentiert` | Erzeugt Referenz |
| Element anhängen | `fügt der Liste … hinzu` | `ergänzt die Liste um …`, `hängt an die Liste … an`, `schreibt … auf die Liste`, `setzt … auf die Liste`, `nimmt … in die Liste auf` | Hängt Element an |
| Letztes Element löschen | `löscht den letzten Wert der Liste` | `entfernt den letzten Wert der Liste`, `streicht den letzten Wert der Liste`, `tilgt den letzten Wert der Liste`, `verwirft den letzten Wert der Liste` | Entfernt letztes Element; statt `Wert` darf jedes Wertnomen aus Abschnitt 8 stehen: `die letzte Zahl` meint eine Liste aus Zahlen, `den letzten Text` eine Liste aus Texten, `den letzten Wert` passt bei jedem Typ |
| Element herausnehmen | `nimmt aus … die Zahl … heraus` | `entfernt aus … die Zahl …`, `streicht aus … die Zahl …`, `holt aus … die Zahl … heraus`, `zieht aus … die Zahl … heraus` | Entfernt erstes Vorkommen dieses Werts; nur für Listen (`REQ-SYN-13`) |
| Element an Position herausnehmen | `nimmt aus … an Position … heraus` | `entfernt aus … an Position …`, `streicht aus … an Position …`, `holt aus … an Position … heraus`, `zieht aus … an Position … heraus` | Entfernt das Element an der angegebenen Position; nur für Listen (`REQ-SYN-13`) |
| Wert suchen und lesen | `liest aus … die Zahl …` | `liest die Zahl … aus …`, `findet in … die Zahl …`, `ermittelt aus … die Zahl …` | Liest erstes Vorkommen dieses Werts; gilt für Listen (`liest aus Flurina die Zahl 55`), Arrays (`liest aus dem Regal die Zahl 55`, bei einem weiblichen Namen `aus der Tafel`; zweidimensional Zeile für Zeile) und Strukturvariablen (`liest aus Paul die Zahl 22`; Felder in der Reihenfolge ihrer Definition, nur Felder, deren Typ zum Wertnomen passt; passt kein Feld, werden alle Felder durchsucht; heißt das Wertnomen wie ein Feld, etwa `das Alter 22`, wird nur dieses Feld durchsucht, `REQ-SYN-10`); bei Arrays steht in allen Formen dieser Zeile `dem`/`der` vor dem Arraynamen, bei `findet in …` also `findet in dem Regal die Zahl 55` bzw. `in der Tafel`; statt `in dem` ist auch die Kurzform `im` zulässig (`findet im Regal die Zahl 55`); passt das Wertnomen nicht zum Typ der Elemente bzw. Felder (`die Zahl 22` bei lauter Texten), wird der gesuchte Wert für den Vergleich in einen Text umgewandelt (`"22"`; gefunden wird nur ein Zeichen für Zeichen gleicher Text, also nicht `" 22 "`, `"+22"` oder `"22,0"`), das Subjekt erhält den ursprünglichen Wert, und die Warnung („Die Zahl '<Wert>' wird bei der Suche in einen Text umgewandelt.“) erscheint einmal je Anweisung; in der Gegenrichtung (`den Namen "Anna"` bei lauter Zahlen) wird der gesuchte Text mit Warnung in eine Zahl umgewandelt (`382`) und mit den Zahlen verglichen; Quelle bleibt unverändert (`REQ-SYN-11`, `REQ-SYN-12`, `REQ-SYN-13`) |
| Element an einer Stelle lesen | `liest aus … die Stelle …` | `liest an Stelle … aus …`, `liest den Wert an Position … aus …`, `liest aus … Position …`, `ermittelt an Stelle … aus …` | Liest an der Stelle x |
| Zufällige Auswahl | `wählt … aus` | `sucht … aus`, `greift … heraus`, `lost … aus`, `pickt … heraus`, `erwählt` | Zufallselement |

---

## 6. Kontrollstrukturen und Vergleiche

| Operation | Grundform / Spezifikation | Zusätzliche Alternativen | Hinweis |
|---|---|---|---|
| Bedingung | `Wenn`, `Falls` | `Sofern`, `Insofern`, `Wenn nun`, `Falls nun` | Verzweigung (`REQ-SEM-05`) |
| Größer | `größer`, `älter`, `schwerer` | `höher`, `länger`, `weiter`, `stärker` | Alle für Zahlen & Strings; ein String wird mit Warnung in eine Zahl umgewandelt (`"22"` → `22`, sonst UTF-8-Byte-Summe, `REQ-SYN-02`); Ausnahme `länger`: hier wird die Länge der Strings als Basis für den Vergleich verwendet, ohne Umwandlung und ohne Warnung (`REQ-SYN-15`) |
| Kleiner | `kleiner`, `jünger`, `leichter` | `niedriger`, `kürzer`, `geringer`, `schwächer` | Alle für Zahlen & Strings; ein String wird mit Warnung in eine Zahl umgewandelt (`"22"` → `22`, sonst UTF-8-Byte-Summe, `REQ-SYN-02`); Ausnahme `kürzer`: hier wird die Länge der Strings als Basis für den Vergleich verwendet, ohne Umwandlung und ohne Warnung (`REQ-SYN-15`) |
| Durchlauf überspringen | `wird dieser Schleifendurchgang übersprungen`, `wird dieser Schleifendurchgang abgebrochen` | `wird dieser Schleifendurchgang ausgelassen`, `wird dieser Schleifendurchgang beendet`, `wird dieser Schleifendurchgang verworfen`, `wird dieser Schleifendurchgang übergangen` | `continue` |
| Schleife beenden | `wird diese Schleife abgebrochen`, `wird diese Schleife übersprungen` | `wird diese Schleife beendet`, `wird diese Schleife verlassen`, `wird diese Schleife gestoppt`, `wird diese Schleife aufgegeben`, `wird diese Schleife unterbrochen` | `break` |

---

## 7. Dateien

| Operation | Grundform / Spezifikation | Zusätzliche Alternativen | Hinweis |
|---|---|---|---|
| Anhängen an Datei | `notiert sich:`, `schreibt sich auf:` | `vermerkt:`, `hält fest:`, `trägt ein:`, `ergänzt:`, `protokolliert:` | Append-Modus, UTF-8, `\n` |
| Datei überschreiben | `wird mit: … überschrieben` | `wird mit: … ersetzt`, `wird mit: … neu beschrieben`, `wird mit: … überspielt`, `wird mit: … neu befüllt` | Write-Modus, UTF-8, `\n` |
| Datei lesen | `liest … und merkt sich was drinnen steht` | `öffnet … und merkt sich was drinnen steht`, `liest … aus`, `schaut in … nach`, `holt sich den Inhalt von …`, `studiert …` | Liest gesamten Inhalt |

---

## 8. Wertnomen

| Kategorie | Basiswörter | Ergänzungen | Hinweis |
|---|---|---|---|
| Nur Zahlen | `Alter`, `Größe`, `Gewicht`, `Reichweite`, `Zahl` | `Länge`, `Höhe`, `Menge`, `Anzahl`, `Betrag` | Konvertierung bei Nicht-Zahlen, mit Warnung („Der Text '<Wert>' wird für das Wertnomen '<Wertnomen>' in eine Zahl umgewandelt.“, `REQ-SYN-10`) |
| Nur Text | `Name`, `Namen`, `Eingabe` | `Titel`, `Spruch`, `Satz`, `Bezeichnung`, `Wortlaut`, `Text` | Konvertierung bei Nicht-Text, mit Warnung („Die Zahl '<Wert>' wird für das Wertnomen '<Wertnomen>' in einen Text umgewandelt.“, `REQ-SYN-10`) |
| Jeder Typ | `Wert`, `Ergebnis` | `Inhalt`, `Angabe`, `Information`, `Stand` | Bei allen Typen ohne Konvertierung |

---

## 9. Fragewörter im Dialog

Für die erste lauffähige Version: Aus den Fragewörtern einer Frage im Dialog (`A fragt B: "…"`) erkennt der Kompiler,
welche Rechenoperation `B rechnet es aus` ausführt (REQ-SEM-01). Die Liste ist zum Teil aus den
Abschnitten 3 und 6 dieser Datei abgeleitet. Enthält eine Frage Wörter mehrerer Operationen
(z. B. `Um welchen Faktor bin ich älter …`), gilt:

- Eine Rechnung in einem Platzhalter (`<Gelgia durch Flurina>`) gibt die Operation an.
- Sonst haben Produkt und Quotient Vorrang vor Summe und Differenz; bei gleichrangigen Operationen gilt die zuerst
  genannte.
- Jedes Fragewort zählt gleich. Vergleichswörter (z. B. `älter`, `schwerer`, `größer`) sind Fragewörter der Differenz
  wie `mehr` und `weniger` (`Wie viel älter bin ich als du?`, Beispiele 12, 13).

| Operation | Fragewörter | Abgeleitet aus dieser Datei | Rechnung (Frager `A`, Gefragter `B`) |
|---|---|---|---|
| Summe | `zusammen` | `Summe` | `A + B` |
| Produkt | `mal`, `Produkt` | - | `A * B` |
| Differenz | `mehr`, `älter`, `schwerer`, `weniger`, `jünger`, `leichter` | `Differenz`, `größer`, `kleiner`, `höher`, `länger`, `weiter`, `stärker`, `niedriger`, `kürzer`, `geringer`, `schwächer` | `A - B` |
| Quotient | `Faktor`, `wievielmal` | `Quotient`, `geteilt` | `A / B` |

---

## 10. Währungen

Ein Wert mit Währungsangabe wird als `double` gespeichert (`REQ-SYN-02`). Als Währungsangabe gelten:

- alle Unicode-Währungssymbole (allgemeine Kategorie `Sc`, Stand Unicode 15.0):
  `$` `¢` `£` `¤` `¥` `֏` `؋` `߾` `߿` `৲` `৳` `৻` `૱` `௹` `฿` `៛` `₠` `₡` `₢` `₣` `₤` `₥` `₦` `₧` `₨` `₩` `₪` `₫` `€` `₭` `₮` `₯`
  `₰` `₱` `₲` `₳` `₴` `₵` `₶` `₷` `₸` `₹` `₺` `₻` `₼` `₽` `₾` `₿` `⃀` `꠸` `﷼` `﹩` `＄` `￠` `￡` `￥` `￦` `𑿝` `𑿞` `𑿟` `𑿠` `𞋿` `𞲰`
- für Währungen ohne eigenes Symbol die dreistelligen Währungscodes nach ISO 4217 (aktuelle Liste A.1 der Norm),
  z. B. `CHF`.

Ausgeschriebene Währungsnamen (z. B. `Euro`) sind gewöhnliche Bezeichner. Ein Symbol, das für mehrere Währungen steht
(z. B. `$`), ist für die Umwandlung in `double` unerheblich.

---

## 11. Weitere Phrasen der Grammatik

Phrasen der EBNF (Spezifikationen.md, Abschnitt 3.2), die in den Abschnitten 1–7 keine eigene Zeile haben. Sie
gelten als bekannte Verben (REQ-LEX-01a). Zusätzliche Alternativen sind bisher nicht festgelegt.

| Operation | Phrase (EBNF) | Regel (EBNF) | Hinweis |
|---|---|---|---|
| Zuweisung mit Alter | `ist … alt` | `assignment` | Einheit optional (`Jahr`, `Jahre`) |
| Zuweisung mit Einheit und Wertnomen | `hat <Zahl> <Einheit> <Wertnomen>` | `assignment` | z. B. `Das Auto hat 100 km Reichweite.`; Einheiten: `km`, `m`, `g`, `kilo`, `Kilo`, `Jahr`, `Jahre` und Währungsangaben (Abschnitt 10; `REQ-SYN-17`); ein Wert mit `km`, `m`, `g`, `kilo` oder `Kilo` wird wie bei Währungen als `double` gespeichert (`100 km` → `100,0`); eine Einheit darf direkt an der Zahl stehen (`5g`, `5km`) |
| Umbenennen | `hat … in … umbenannt` | `assignment` | wie `heißt` (`REQ-SYN-11`) |
| Negation | `ist das Negative von …` | `negation` | `REQ-SYN-14` |
| Negative Zahl | `ist minus <Zahl>` | `assignment` | `X ist minus 3.` weist `-3` zu, `X ist minus -3.` weist `3` zu (`REQ-SYN-14`) |
| Liste aus Werten | `…, … und … sind …` | `assignment` | z. B. `"Äpfel" … und "Trauben" sind Obst.` |
| Leere Liste | `ist eine Liste` | `list_operation` | `REQ-SYN-13` |
| Liste übergeben | `übergibt … eine Liste, auf dieser stehen die Zahlen …`, `übergibt … eine Liste, auf der die Zahlen … stehen` | `list_operation` | Verben siehe Abschnitt 5 |
| Bestehende Liste weitergeben | `übergibt … ihre Liste`, `kopiert … ihre Liste`, `schenkt … ihre Liste` (auch mit `seine Liste`) | `list_operation` | Verben siehe Abschnitt 5; das Ziel wird bei Bedarf angelegt; nach `schenkt`, `vermacht` und `vererbt` wird das Subjekt geleert; ist das Subjekt keine Liste, wird sein Wert mit Warnung an die Liste des Ziels angehängt (`REQ-SYN-13`) |
| Liste teilen | `zeigt … diese Liste` | `list_operation` | Verben siehe Abschnitt 5 |
| Strukturdefinition | `besteht aus` | `struct_def` | `REQ-SYN-11` |
| Struktur anlegen | `ist ein …, …` / `ist eine …, …` | `struct_instantiation` | Felder mit `besitzt`, `<Pronomen> <Feld> ist`, `hat … von` |
| Array anlegen | `besteht aus … Feldern`, `besteht aus … * … Feldern`, `…, wo … hineingeschrieben werden können` | `array_def` | `REQ-SYN-12` |
| Array-Feld schreiben | `Im … Feld in der … Zeile vom … wird … hineingeschrieben`, `Im … Feld vom … wird … hineingeschrieben`, `Das … Feld … vom … ist …`, `Die Position … des Arrays … ist …`, `Die Position … in der Zeile … des Arrays … ist …` | `array_write` | `REQ-SYN-12`; ohne Zeilenangabe bei eindimensionalen Arrays; statt `vom` auch `von dem` und `von der`; z. B. `Die Position 2 des Arrays Regal ist 5.`; statt `ist` jedes Zuweisungsverb aus Abschnitt 1 mit seinen Synonymen (`element_value`), z. B. `Die Position 2 des Arrays Regal hat den Wert 5.` |
| Array-Feld lesen | `ist der Wert, der im … Feld in der … Zeile vom … steht`, `ist der Wert, der im … Feld vom … steht` | `array_read` | `REQ-SYN-12`; ohne Zeilenangabe bei eindimensionalen Arrays; statt `vom` auch `von dem` und `von der`; eine neue Variable erhält den Typ des gelesenen Werts (`REQ-SYN-01`) |
| Element mit `der Wert` lesen | `ist der Wert, der an der Position … von der Liste … steht`, `ist der Wert, der an der Position … des Arrays … steht`, `ist der Wert, der an der Position … in der Zeile … des Arrays … steht` | `value_read` | `REQ-SYN-12`, `REQ-SYN-13`; Position und Zeile ab 1; bei zweidimensionalen Arrays mit `in der Zeile …`, bei eindimensionalen ohne; eine neue Variable erhält den Typ des gelesenen Werts (`REQ-SYN-01`) |
| Strukturfeld mit `der Wert` lesen | `ist der Wert, der im Feld … der Struktur … steht` | `value_read` | `REQ-SYN-11`; eine neue Variable erhält den Typ des gelesenen Werts (`REQ-SYN-01`) |
| Strukturfeld schreiben | `Das Feld … der Struktur … ist …` | `struct_field_reassign` | `REQ-SYN-11`; z. B. `Das Feld Alter der Struktur Paul ist 5.`; statt `ist` jedes Zuweisungsverb aus Abschnitt 1 mit seinen Synonymen (`element_value`), z. B. `Das Feld Name der Struktur Paul heißt "Paul".` |
| Listenelement schreiben | `Die Position … von der Liste … ist …`, `Die Stelle … von der Liste … ist …` | `list_write` | `REQ-SYN-13`; ersetzt das Element an der Position (ab 1), z. B. `Die Position 2 von der Liste Flurina ist 5.`; statt `ist` jedes Zuweisungsverb aus Abschnitt 1 mit seinen Synonymen (`element_value`), z. B. `Die Position 2 von der Liste Flurina hat den Wert 5.` |
| Element erhöhen oder vermindern | `die Position … von der Liste …`, `die Stelle … von der Liste …`, `das … Feld … vom …` (auch `von dem`, `von der`), `die Position … des Arrays …`, `die Position … in der Zeile … des Arrays …`, `<Variable im Genitiv> <Feld>`, `<Feld> von <Variable>`, `das Feld … der Struktur …` | `element_ref` | `REQ-SYN-16`; steht in den Anweisungen zum Erhöhen und Vermindern (Abschnitt 3) an der Stelle der Variable, auch als Subjekt von `befördert`, z. B. `Die Position 2 von der Liste Flurina wird um 5 erhöht.`, `Das Feld 3 vom Regal verliert den Wert 2.`, `Emma befördert Pauls Alter um 1 Jahr.` |
| Array-Feld ausgeben | `gibt das … Feld … aus` | `io_statement` | `REQ-SYN-12` |
| Ergebnis ausgeben | `…, und sagt das Ergebnis` | `calculation_stmt` | `REQ-SYN-14` |
| Ergebnis merken | `… und merkt sich das Ergebnis` | `calculation_stmt` | Beispiel 41 |
| Durch Ergebnis teilen | `…, und dividiert … durch diese Summe` (`dieses Produkt`, `diese Differenz`, `diesen Quotienten`) | `calculation_stmt` | Beispiel 42 |
| Zufallszahl | `sagt eine zufällige Zahl zwischen … und …` | `calculation_stmt` | `REQ-SEM-03` |
| Funktionsaufruf mit Ergebnis | `übergibt … die Zahlen … und merkt sich …, welches … zurückgibt` | `function_call` | Beispiele 24, 25 |
| Funktionsaufruf mit Übergebendem | `<Variable> übergibt <Funktion> <Argument>` | `function_call` | z. B. `Emma übergibt Flurina "Emma".`; Ergebnis wird verworfen; ein Platzhalter im Argument wird ausgewertet, ein Argument in Anführungszeichen bleibt aber ein String (`"<Emma>"` → `"22"`); ist das Ziel eine Variable, wird ihr der Wert passend zu ihrem Typ zugewiesen; existiert das Ziel nicht, ist das ein Fehler |
| Parameternamen | `wobei … heißt`, `wobei … heißen`, `wobei diese … heißt`, `welcher … heißt`, `welche … heißt`, `welches … heißt`, `… ist eine Zahl`/`… ist eine Referenz` | `function_param_decl` | `REQ-SYN-07`; `welcher`/`welche`/`welches` je nach Parameterart |
| Einstiegspunkt | `Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.` | `entry_point` | `REQ-MOD-06` |
| Programmende | `Das Programm endet hier.`, `Das Programm ist hier zu Ende.`, `Das Programm hört hier auf.`, `Das Programm wird hier beendet.`, `Das Programm stoppt hier.`, `Das Programm endet an dieser Stelle.` | `program_end` | `REQ-SEM-07`; alle Schreibweisen sind gleichbedeutend; mit `und` verbindbar (`Anna sagt 5 und das Programm endet hier.`), was im Satz dahinter steht, wird ignoriert; fester Endpunkt auf oberster Ebene, Pflicht im Hauptprogramm, der Text dahinter wird ignoriert; fehlt er: „Das Programm besitzt keinen festen Endpunkt.“; auch im Block einer Verzweigung oder Schleife außerhalb von Funktionen (beendet das Programm dort, zählt nicht als fester Endpunkt; der Rest des Blocks wird ignoriert); in Bibliotheken erlaubt, beendet dort nichts, der Text dahinter wird aber ebenfalls ignoriert und nicht weitergegeben; in einem Funktionskörper ein Fehler („Die Anweisung 'Das Programm endet hier.' darf nur außerhalb einer Funktion verwendet werden. …“) |
| Funktionsende | `Die Funktion endet hier.`, `Die Funktion ist hier zu Ende.`, `Die Funktion hört hier auf.`, `Die Funktion wird hier beendet.`, `Die Funktion stoppt hier.`, `Die Funktion endet an dieser Stelle.` | `function_end` | `REQ-SEM-07`; alle Schreibweisen sind gleichbedeutend; mit `und` verbindbar wie das Programmende; nur in Funktionskörpern und ihren Blöcken, keine Pflicht; beendet den Aufruf und gibt den Standardwert des Rückgabetyps zurück (`0`, `0,0`, `""`; bei `void` nichts; bei einer Struktur jedes Feld mit seinem Standardwert); der Rest des Körpers bzw. des Blocks wird ignoriert; außerhalb eines Funktionskörpers ein Fehler („Die Anweisung 'Die Funktion endet hier.' darf nur innerhalb einer Funktion verwendet werden. …“) |
| Anmerkung | `Anmerkung:` | `comment` | `REQ-LEX-07` |
| Schleife | `Solange …, …`, `…, solange …`, `solange, bis … ist` | `while_statement` | `REQ-SEM-02` |
| Verzweigung, Alternative | `…, sonst …, falls …`, `…, sonst …`, `dann` | `if_statement` | `REQ-SEM-05` |
| Nachgestellte Bedingung | `…, wenn dies …` | `inline_condition` | `REQ-SEM-04` |
| Gleichheit | `gleich`, `gleich groß ist wie`, `den gleichen Wert wie … hat`, `… und … gleich groß sind`, `<Operand> <Operand> ist` | `comparison` | `REQ-SYN-15` |
| Ungleichheit | `ungleich` | `comparison` | `REQ-SYN-15` |
| Größer/kleiner gleich | `größer gleich`, `kleiner gleich` | `comparison` | `REQ-SYN-15` |

---

## 12. Schlüsselnomen

Schlüsselnomen sind die großgeschriebenen Nomen, die wörtlich in einer Phrase dieser Datei oder der EBNF
(Spezifikationen.md, Abschnitt 3.2) stehen. Sie sind reservierte Wörter (REQ-LEX-01). Die Liste ist abschließend; sie
ist aus den Phrasen abgeleitet und wird bei jeder neuen Phrase nachgeführt.

- **Formen:** Als Schlüsselnomen zählen genau die Formen, die wörtlich in einer Phrase stehen (z. B. `Feldern`,
  `Quotienten`, `Zahlen`), und dazu ihre Grundform. Andere Formen (z. B. `Listen`, `Summen`) werden nicht abgeleitet
  und sind gewöhnliche Namen.
- **Wertnomen:** Die Wertnomen (Abschnitt 8) sind eine eigene Kategorie und stehen nicht in dieser Liste, auch wenn sie
  in Phrasen vorkommen (z. B. `Wert`, `Ergebnis`, `Zahl`, `Text`, `Namen`). Die Formen `Zahlen` und `Texte` stehen
  nicht in Abschnitt 8, aber wörtlich in Phrasen, und sind deshalb Schlüsselnomen.
- **Fragewörter und Einheiten:** Großgeschriebene Fragewörter (`Faktor`, Abschnitt 9) und großgeschriebene Einheiten
  (`Jahr`, `Jahre`, `Kilo`) zählen dazu. `km`, `kilo`, `g` und `m` sind kleingeschrieben und keine Bezeichner;
  ausgeschriebene Währungsnamen (`Euro`) sind gewöhnliche Namen (Abschnitt 10).
- **Feldnamen:** Schlüsselnomen dürfen auch nicht als Namen von Strukturfeldern verwendet werden; Wertnomen dürfen es
  (REQ-LEX-01).
- **Namen aus Beispielen** (z. B. `Emma`, `Auto`, `Obst`, `Regal`) sind keine Schlüsselnomen.

| Grundform | Weitere Formen aus den Phrasen | Phrase (Beispiel) |
|---|---|---|
| `Anmerkung` | – | `Anmerkung:` |
| `Array` | `Arrays` | `ist der Wert, der an der Position … des Arrays … steht` |
| `Auskunft` | – | `bittet … um Auskunft:` |
| `Buchstabe` | `Buchstaben` | `…, wo Buchstaben hineingeschrieben werden können` |
| `Differenz` | – | `berechnet die Differenz von … und …` |
| `Faktor` | – | Fragewort (Abschnitt 9) |
| `Feld` | `Feldern` | `Im … Feld vom … wird … hineingeschrieben`, `besteht aus … Feldern` |
| `Funktion` | – | `Die Funktion endet hier.` |
| `Ganzzahl` | `Ganzzahlen` | `…, wo Ganzzahlen hineingeschrieben werden können` |
| `Gleitkommazahl` | `Gleitkommazahlen` | `ist eine Gleitkommazahl` |
| `Jahr` | `Jahre` | `ist … Jahre alt` (Einheit) |
| `Kilo` | – | `hat <Zahl> <Einheit> <Wertnomen>` (Einheit) |
| `Kopf` | – | `behält folgende Schritte im Kopf:` |
| `Liste` | – | `ist eine Liste` |
| `Modul` | – | `Das Modul … wird eingebunden` |
| `Negative` | – | `ist das Negative von …` |
| `Parameter` | – | `nimmt … Parameter` |
| `Position` | – | `nimmt aus … an Position … heraus` |
| `Produkt` | – | `berechnet das Produkt von … und …` |
| `Programm` | – | `Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.`, `Das Programm endet hier.` |
| `Quotient` | `Quotienten` | `berechnet den Quotienten von … und …` |
| `Referenz` | – | `… ist eine Referenz` |
| `Schleife` | – | `wird diese Schleife abgebrochen` |
| `Schleifendurchgang` | – | `wird dieser Schleifendurchgang übersprungen` |
| `Schritt` | `Schritte` | `merkt sich folgende Schritte:` |
| `Stelle` | – | `liest aus … die Stelle …` |
| `Struktur` | – | `ist der Wert, der im Feld … der Struktur … steht` |
| `Summe` | – | `berechnet die Summe von … und …` |
| `Text` (Wertnomen, Abschnitt 8) | `Texte` | `addiert diese zwei Texte` |
| `Variable` | `Variablen` | `nimmt … Variablen` |
| `Zahl` (Wertnomen, Abschnitt 8) | `Zahlen` | `auf dieser stehen die Zahlen …` |
| `Zeichenkette` | `Zeichenketten` | `…, wo Zeichenketten hineingeschrieben werden können` |
| `Zeile` | – | `Im … Feld in der … Zeile vom … wird … hineingeschrieben` |

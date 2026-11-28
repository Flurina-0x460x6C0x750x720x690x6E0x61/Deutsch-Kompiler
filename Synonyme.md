# Synonyme und Alternativen

**Status:** verbindlich (Spezifikationen.md, REQ-LEX-08). Zeilen mit vier zusätzlichen Alternativen sind in
dieser Phase vollständig (FF-055). Offene Einzelpunkte stehen in `Fragen.txt`: FF-079 (welche Phrasen als
bekannte Verben gelten), FF-080 (Konvertierung bei Wertnomen und `ist`), FF-081 (Rechenphrasen mit
`zusammen`, `zwischen … aus`), FF-089 (Fragewörter, Abschnitt 9).

Alle Wörter dieser Datei sind reservierte Wörter und dürfen nicht als Variablennamen verwendet werden
(REQ-LEX-01).

## 1. Zuweisung und Eingabe

| Operation | Grundform / Spezifikation | Zusätzliche Alternativen | Semantik- / Typ-Hinweis |
|---|---|---|---|
| Zuweisung einer Zahl | `ist` | `lautet`, `entspricht`, `beträgt`, `misst`, `beläuft sich auf` | Zahlzuweisung (`REQ-SYN-01`); ein String wird mit Warnung in eine Zahl umgewandelt (FF-054) |
| Zuweisung (Typ aus dem Wert) | `hat den Wert`, `heißt`, `besitzt den Wert` | `trägt den Wert`, `erhält den Wert`, `bekommt den Wert`, `führt den Wert`, `wird genannt` | Der Typ ergibt sich aus dem Wert (Siehe `REQ-SYN-01`); die Bezeichnung ist nur eine Gruppierung (FF-054) |
| Neuzuweisung | `wird nun der Wert … übergeben` | `wird nun der Wert … gegeben`, `wird nun der Wert … zugewiesen`, `wird nun der Wert … zugeteilt`, `wird nun der Wert … überreicht`, `wird nun der Wert … überlassen` | Überschreibt/weist neuen Wert zu |
| Feld ändern | `hat … in … geändert` | `hat … in … umgeändert`, `hat … in … abgeändert`, `hat … in … verwandelt`, `hat … in … umgewandelt`, `hat … in … korrigiert` | - |
| Eingabe einer Zahl | `fragt nach einer Zahl`, `fragt nach einem Alter`, `fragt nach einem Gewicht` | `bittet um eine Zahl`, `verlangt eine Zahl`, `erfragt nach einer Zahl`, `fordert eine Zahl`, `erbittet um eine Zahl` | Typbestimmung siehe `REQ-SYN-18` |
| Eingabe eines Werts | `fragt nach einem Wert`, `fragt nach einem Namen`, `fragt nach einer Eingabe` | `bittet um einen Wert`, `verlangt einen Wert`, `erfragt nach einem Wert`, `fordert einen Wert`, `erbittet um einen Wert` | Typbestimmung siehe `REQ-SYN-18` |

---

## 2. Ausgabe und Dialog

| Operation | Grundform / Spezifikation | Zusätzliche Alternativen | Semantik- / Ausgabe-Hinweis |
|---|---|---|---|
| Normale Ausgabe | `sagt`, `gibt … aus` | `erzählt`, `nennt`, `meldet`, `verkündet`, `äußert` | Ausgabe auf `stdout` mit `\n` |
| Ausgabe in Großbuchstaben | `ruft`, `schreit`, `brüllt` | `grölt`, `kreischt`, `johlt`, `poltert`, `donnert` | - |
| Ausgabe in Kleinbuchstaben | `flüstert`, `tuschelt`, `spricht leise`, `tuscheln`, `leise sprechen` | `wispert`, `murmelt`, `raunt`, `haucht`, `nuschelt` | - |
| Antwort im Dialog | `antwortet:` | `entgegnet:`, `erwidert:`, `kontert:`, `versetzt:` | - |
| Frage im Dialog | `fragt … :` | `erkundigt sich bei … :`, `will von … wissen:`, `befragt … :`, `bittet … um Auskunft:` | - |

---

## 3. Rechnen und Bewegung

| Operation | Grundform / Spezifikation | Zusätzliche Alternativen | Reihenfolge / Semantik-Hinweis |
|---|---|---|---|
| Summe | `berechnet die Summe von … und …`, `addiert … und …`, `zählt … und … zusammen` | `summiert … und …`, `rechnet … und … zusammen`, `ermittelt die Summe von … und …`, `bildet die Summe von … und …`, `zählt … dazu` | `A + B` (bzw. eigener Wert bei `zählt … dazu`) |
| Differenz | `berechnet die Differenz von … und …`, `subtrahiert … und … zusammen` | `ermittelt die Differenz von … und …`, `bildet die Differenz von … und …`, `rechnet … minus …`, `zieht … ab` | `A - B` (bzw. eigener Wert bei `zieht … ab`) |
| Produkt | `berechnet das Produkt von … und …`, `multipliziert … und … zusammen` | `ermittelt das Produkt von … und …`, `bildet das Produkt von … und …`, `rechnet … mal …`, `nimmt … mal …` | `A * B` |
| Quotient | `berechnet den Quotienten von … und …`, `dividiert … durch …` | `ermittelt den Quotienten von … und …`, `bildet den Quotienten von … und …`, `rechnet … geteilt durch …`, `teilt … durch …` | `A / B` als `double`, Nullprüfung von `B` vor der eigentlichen Berechnung |
| Ausrechnen vor Antwort | `rechnet es aus` | `berechnet es`, `ermittelt es`, `errechnet es`, `rechnet es nach` | Vor `und antwortet:` |
| Erhöhen | `befördert … um …`, `wird um … erhöht` | `bringt … um …`, `transportiert … um …`, `fährt … um …`, `trägt … um …` | Erhöht Zielwert/Variablenwert |
| Vermindern | `verliert …` | `verbraucht …`, `büßt … ein`, `gibt … ab`, `opfert …` | Vermindert Zielwert/Variablenwert |

---

## 4. Funktionen und Module

| Operation | Grundform / Spezifikation | Zusätzliche Alternativen | Hinweis |
|---|---|---|---|
| Funktionsdefinition | `merkt sich folgende Schritte:`, `merkt sich:` | `lernt folgende Schritte:`, `speichert folgende Schritte:`, `behält folgende Schritte im Kopf:`, `kennt folgende Schritte:` | - |
| Parameterdeklaration | `nimmt …`, `übernimmt …`, `nimmt … entgegen` | - | Im Funktionskörper (`REQ-SYN-07`); Arten siehe nächste Zeile |
| Parameterarten | `Zahl`/`Zahlen`, `Gleitkommazahl`, `Text`/`Texte`, `Variable`/`Variablen`, `Parameter` | - | `Zahl` → `int`, `Gleitkommazahl` → `double`, `Text` → `str`, `Variable`/`Parameter` → Typ aus der ersten Zuweisung (`REQ-SYN-07`) |
| Rückgabe | `gibt … zurück` | `liefert … zurück`, `reicht … zurück`, `gibt … wieder`, `meldet … zurück` | - |
| Funktionsaufruf (mit Argumenten) | `werden die Zahlen … gegeben`, `… übergeben` | `… gereicht`, `… überreicht`, `… geliefert`, `… zugespielt`, `… mitgegeben` | Funktionsaufruf mit Argumenten |
| Funktionsaufruf ohne Ergebnis (`0` Arg.) | `… wird ausgeführt` | `… läuft ab`, `… startet`, `… wird gestartet`, `… wird angestoßen`, `… wird durchgeführt` | Aufruf ohne Argumente, Ergebnis verworfen |
| Funktionsaufruf mit Ergebnis (`0` Arg.) | `… wird von <Variable> ausgeführt und merkt sich das Ergebnis.`, `<Variable> führt … aus und speichert das Ergebnis ab.` | `… wird für <Variable> ausgeführt und erinnert sich an das Ergebnis.`, `<Variable> lässt … laufen und merkt sich das Ergebnis.`, `<Variable> startet … und merkt sich das Ergebnis.`, `… liefert an <Variable>.` | Aufruf ohne Argumente, speichert Ergebnis in `<Variable>` |
| Modul einbinden | `wird eingebunden`, `wird aufgerufen` | `wird eingefügt`, `wird geladen`, `wird importiert`, `wird verwendet`, `wird hinzugezogen` | Modulabhängigkeit |

---

## 5. Listen, Kopie und Referenz

| Operation | Grundform / Spezifikation | Zusätzliche Alternativen | Hinweis |
|---|---|---|---|
| Tiefe Kopie | `übergibt`, `kopiert`, `schenkt` | `überreicht`, `vermacht`, `überlässt`, `reicht weiter`, `vererbt` | Erzeugt tiefe Kopie |
| Referenz | `zeigt`, `teilt` | `verweist auf`, `teilt mit`, `zeigt auf`, `führt vor`, `präsentiert` | Erzeugt Referenz |
| Element anhängen | `fügt der Liste … hinzu` | `ergänzt die Liste um …`, `hängt an die Liste … an`, `schreibt … auf die Liste`, `setzt … auf die Liste`, `nimmt … in die Liste auf` | Hängt Element an |
| Letztes Element löschen | `löscht die letzte Zahl der Liste` | `entfernt die letzte Zahl der Liste`, `streicht die letzte Zahl der Liste`, `tilgt die letzte Zahl der Liste`, `verwirft die letzte Zahl der Liste` | Entfernt letztes Element |
| Element herausnehmen | `nimmt aus … die Zahl … heraus` | `entfernt aus … die Zahl …`, `streicht aus … die Zahl …`, `holt aus … die Zahl … heraus`, `zieht aus … die Zahl … heraus` | Entfernt erstes Vorkommen |
| Zufällige Auswahl | `wählt … aus` | `sucht … aus`, `greift … heraus`, `lost … aus`, `pickt … heraus`, `erwählt` | Zufallselement |

---

## 6. Kontrollstrukturen und Vergleiche

| Operation | Grundform / Spezifikation | Zusätzliche Alternativen | Hinweis |
|---|---|---|---|
| Bedingung | `Wenn`, `Falls` | `Sofern`, `Sobald`, `Insofern`, `Wenn nun`, `Falls nun` | Verzweigung (`REQ-SEM-05`) |
| Größer | `größer`, `älter`, `schwerer` | `höher`, `länger`, `weiter`, `stärker` | `älter`/`schwerer` für Zahlen; `länger` für Zahlen & Strings (hier wird die Länge der Strings als Basis für den Vergleich verwendet) |
| Kleiner | `kleiner`, `jünger`, `leichter` | `niedriger`, `kürzer`, `geringer`, `schwächer` | `jünger`/`leichter` für Zahlen; `kürzer` für Zahlen & Strings (hier wird die Länge der Strings als Basis für den Vergleich verwendet) |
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
| Nur Zahlen | `Alter`, `Größe`, `Gewicht`, `Reichweite`, `Zahl` | `Länge`, `Höhe`, `Menge`, `Anzahl`, `Betrag` | Konvertierung bei Nicht-Zahlen |
| Nur Text | `Name`, `Namen`, `Eingabe` | `Titel`, `Spruch`, `Satz`, `Bezeichnung`, `Wortlaut` | Konvertierung bei Nicht-Text |
| Jeder Typ | `Wert`, `Ergebnis` | `Inhalt`, `Antwort`, `Angabe`, `Information`, `Stand` | Bei allen Typen ohne Konvertierung |

---

## 9. Fragewörter im Dialog

Für die erste lauffähige Version (FF-069): Aus den Fragewörtern einer Frage im Dialog (`A fragt B: "…"`) erkennt der Kompiler,
welche Rechenoperation `B rechnet es aus` ausführt (REQ-SEM-01). Die Liste ist aus dem Vorschlag in FF-069 und aus den
Abschnitten 3 und 6 dieser Datei abgeleitet. Vorrang, wenn eine Frage Wörter mehrerer Operationen enthält
(z. B. `Um welchen Faktor bin ich älter …`): offen (FF-089).

| Operation | Fragewörter (aus FF-069) | Abgeleitet aus dieser Datei | Rechnung (Frager `A`, Gefragter `B`) |
|---|---|---|---|
| Summe | `zusammen` | `Summe` | `A + B` |
| Produkt | `mal`, `Produkt` | - | `A * B` |
| Differenz | `mehr`, `älter`, `schwerer`, `weniger`, `jünger`, `leichter` | `Differenz`, `größer`, `kleiner`, `höher`, `länger`, `weiter`, `stärker`, `niedriger`, `kürzer`, `geringer`, `schwächer` | `A - B` |
| Quotient | `Faktor`, `wievielmal` | `Quotient`, `geteilt` | `A / B` |

---

## 10. Währungen

Ein Wert mit Währungsangabe wird als `double` gespeichert (`REQ-SYN-02`). Als Währungsangabe gelten (FF-073):

- alle Unicode-Währungssymbole (allgemeine Kategorie `Sc`, Stand Unicode 15.0):
  `$` `¢` `£` `¤` `¥` `֏` `؋` `߾` `߿` `৲` `৳` `৻` `૱` `௹` `฿` `៛` `₠` `₡` `₢` `₣` `₤` `₥` `₦` `₧` `₨` `₩` `₪` `₫` `€` `₭` `₮` `₯`
  `₰` `₱` `₲` `₳` `₴` `₵` `₶` `₷` `₸` `₹` `₺` `₻` `₼` `₽` `₾` `₿` `⃀` `꠸` `﷼` `﹩` `＄` `￠` `￡` `￥` `￦` `𑿝` `𑿞` `𑿟` `𑿠` `𞋿` `𞲰`
- für Währungen ohne eigenes Symbol die dreistelligen Währungscodes nach ISO 4217 (aktuelle Liste A.1 der Norm),
  z. B. `CHF`.

Ausgeschriebene Währungsnamen (z. B. `Euro`) sind gewöhnliche Bezeichner. Ein Symbol, das für mehrere Währungen steht
(z. B. `$`), ist für die Umwandlung in `double` unerheblich.

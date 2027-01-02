#!/bin/sh
# Prüft den installierten Kompiler auf einem System ohne Entwicklungswerkzeuge.
set -eu
for werkzeug in gcc cc ld as; do
    if command -v "$werkzeug" >/dev/null 2>&1; then
        echo "[FEHLER]: $werkzeug ist vorhanden; der Test sagt nichts aus." >&2
        exit 1
    fi
done
ordner=$(mktemp -d)
cd "$ordner"
printf '%s\n' 'Anna ist 20.' 'Paula multipliziert Anna und 25.' 'Paula sagt ihren Wert.' \
    'Emma sagt eine zufällige Zahl zwischen 5 und 7.' 'Das Programm endet hier.' >Probe.deu
deutsch Probe.deu
ausgabe=$(./Probe)
erwartet='500
6'
if [ "$ausgabe" != "$erwartet" ]; then
    echo "[FEHLER]: unerwartete Ausgabe: $ausgabe" >&2
    exit 1
fi
if [ "$(ls)" != 'Probe
Probe.deu' ]; then
    echo "[FEHLER]: Der Kompiler hat Zwischendateien hinterlassen: $(ls)" >&2
    exit 1
fi
echo "Der installierte Kompiler funktioniert."

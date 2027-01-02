#!/bin/sh
# ==============================================================================
# Installiert den Deutsch-Kompiler (NFR-01).
#
#   ./install.sh [--Praefix <Ordner>] [--ohne-Pfad]
#
# Kopiert wird
#   <Praefix>/bin/deutsch                       der Kompiler
#   <Praefix>/share/deutsch/Mastertabelle_*.txt  die Master-Tabellen (REQ-SEM-03)
# und <Praefix>/bin wird bei Bedarf in PATH eingetragen, damit der Kompiler mit
# `deutsch …` aufgerufen werden kann. Standard für <Praefix> ist ~/.local, für
# root /usr/local.
#
# Liegt neben dem Skript ein fertiger Kompiler (bin/deutsch, siehe
# docker/Dockerfile), wird nur kopiert; es ist kein weiteres Werkzeug nötig.
# Sonst wird der Kompiler aus dem Quelltext gebaut (C++20-Compiler und CMake).
# ==============================================================================
set -eu

ordner=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
if [ "$(id -u)" -eq 0 ]; then
    praefix=/usr/local
else
    praefix=${HOME:?}/.local
fi
pfad_eintragen=ja

# Gibt einen Fehler aus und beendet das Skript.
fehler() {
    echo "[FEHLER]: $1" >&2
    exit 1
}

while [ $# -gt 0 ]; do
    case $1 in
        --Praefix)
            [ $# -ge 2 ] && [ -n "$2" ] || fehler "Nach --Praefix fehlt der Ordner."
            praefix=$2
            shift 2
            ;;
        --ohne-Pfad)
            pfad_eintragen=nein
            shift
            ;;
        *)
            echo "Aufruf: ./install.sh [--Praefix <Ordner>] [--ohne-Pfad]" >&2
            exit 2
            ;;
    esac
done
mkdir -p "$praefix"
praefix=$(CDPATH='' cd -- "$praefix" && pwd)

# --- Kompiler bereitstellen ---------------------------------------------------
if [ -x "$ordner/bin/deutsch" ]; then
    programm=$ordner/bin/deutsch
    tabellen=$ordner/share/deutsch
else
    command -v cmake >/dev/null 2>&1 || fehler "Zum Bauen wird CMake benötigt."
    bau=$ordner/build/installation
    # Statisch gelinkt, damit der Kompiler ohne Systembibliotheken läuft. Auf
    # einem System mit glibc entsteht so ein Kompiler für den eigenen Gebrauch;
    # veröffentlicht wird der mit musl gebaute (docker/Dockerfile, NFR-01).
    cmake -S "$ordner" -B "$bau" -DCMAKE_BUILD_TYPE=Release -DDEUTSCH_STATISCH=ON -DDEUTSCH_TESTS_BAUEN=OFF
    cmake --build "$bau" --target deutsch
    programm=$bau/bin/deutsch
    tabellen=$ordner
fi

# --- Kopieren -----------------------------------------------------------------
mkdir -p "$praefix/bin" "$praefix/share/deutsch"
# Erst unter anderem Namen kopieren: Ein gerade laufender Kompiler bleibt intakt.
cp "$programm" "$praefix/bin/.deutsch.neu"
chmod 755 "$praefix/bin/.deutsch.neu"
mv -f "$praefix/bin/.deutsch.neu" "$praefix/bin/deutsch"
for tabelle in Mastertabelle_Ganzzahl.txt Mastertabelle_Gleitkommazahl.txt; do
    cp -f "$tabellen/$tabelle" "$praefix/share/deutsch/$tabelle"
    chmod 644 "$praefix/share/deutsch/$tabelle"
done
echo "Installiert: $praefix/bin/deutsch ($("$praefix/bin/deutsch" --Version))"

# --- PATH ---------------------------------------------------------------------
case :$PATH: in
    *:"$praefix/bin":*) exit 0 ;;
esac
zeile="export PATH=\"$praefix/bin:\$PATH\""
if [ "$pfad_eintragen" = nein ]; then
    echo "Trage den Kompiler selbst in PATH ein: $zeile"
    exit 0
fi
# ~/.profile gilt für Anmeldungen; die übrigen Dateien nur, wenn es sie gibt.
for datei in "$HOME/.profile" "$HOME/.bash_profile" "$HOME/.bashrc" "$HOME/.zshrc"; do
    if [ "$datei" != "$HOME/.profile" ] && [ ! -f "$datei" ]; then
        continue
    fi
    if ! grep -qxF "$zeile" "$datei" 2>/dev/null; then
        printf '\n# Deutsch-Kompiler\n%s\n' "$zeile" >>"$datei"
        echo "PATH ergänzt in $datei"
    fi
done
echo "Öffne ein neues Terminal oder führe aus: $zeile"

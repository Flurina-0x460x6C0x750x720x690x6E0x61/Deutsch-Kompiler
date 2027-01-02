# ==============================================================================
# Baut den veröffentlichten Kompiler: vollständig statisch mit musl (NFR-01).
#
#   docker build -f docker/Dockerfile --target test .          bauen und prüfen
#   docker build -f docker/Dockerfile --output veroeffentlichung .
#                                       zusätzlich nach ./veroeffentlichung kopieren
#
# Der Ordner veroeffentlichung enthält install.sh, den Kompiler, die
# Master-Tabellen und die Lizenz; auf dem Zielgerät genügt ./install.sh.
# ==============================================================================

# --- Bauen und alle Tests ausführen -------------------------------------------
FROM alpine:3.20 AS bau
RUN apk add --no-cache cmake g++ make
COPY . /quelle
WORKDIR /quelle
RUN cmake -S . -B /bau -DCMAKE_BUILD_TYPE=Release -DDEUTSCH_STATISCH=ON \
 && cmake --build /bau -j"$(nproc)" \
 && ctest --test-dir /bau --output-on-failure -j"$(nproc)"
RUN strip /bau/bin/deutsch \
 && mkdir -p /paket/bin /paket/share/deutsch \
 && cp /bau/bin/deutsch /paket/bin/ \
 && cp Mastertabelle_*.txt /paket/share/deutsch/ \
 && cp install.sh LICENSE /paket/

# --- Minimalinstallation ohne Compiler und Linker -------------------------------
FROM alpine:3.20 AS test
COPY --from=bau /paket /paket
COPY docker/pruefe.sh /pruefe.sh
RUN /paket/install.sh && sh /pruefe.sh

# --- Nur das fertige Paket -------------------------------------------------------
FROM scratch AS paket
# Kopiert aus der Teststufe, damit nur ein geprüftes Paket entsteht.
COPY --from=test /paket /

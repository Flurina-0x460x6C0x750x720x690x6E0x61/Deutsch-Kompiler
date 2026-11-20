# ==============================================================================
# Laufzeitbibliothek `deutsch_laufzeit`
#
# Wird NICHT in den Kompiler gelinkt, sondern vom Kompiler (über die
# Werkzeugkette, siehe src/codegen/Werkzeugkette.cpp) zu jedem erzeugten
# Programm statisch dazugelinkt. Schnittstelle: C-ABI mit Präfix `deu_`
# (runtime/include/deutsch_laufzeit/Laufzeit.hpp).
#
# Offene Punkte: Sprache/ABI der Laufzeit und Zielplattformen (F-071),
# Speicherverwaltung (F-059). Sobald Windows als Ziel unterstützt wird, muss
# die Bibliothek zusätzlich für dieses Ziel gebaut werden.
# ==============================================================================

add_library(deutsch_laufzeit STATIC
    src/Speicher.cpp
    src/Zeichenkette.cpp
    src/Liste.cpp
    src/Feld.cpp
    src/Ausgabe.cpp
    src/Eingabe.cpp
    src/Datei.cpp
    src/Zufall.cpp
    src/Fehler.cpp
    src/Programmstart.cpp)
add_library(deutsch::laufzeit ALIAS deutsch_laufzeit)

target_include_directories(deutsch_laufzeit PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(deutsch_laufzeit PUBLIC cxx_std_20)
target_link_libraries(deutsch_laufzeit PRIVATE deutsch_warnungen deutsch_sanitizer)

# Die Laufzeit wird in fremde Programme gelinkt: positionsunabhängiger Code
# erlaubt sowohl PIE-Programme als auch eine spätere Shared-Variante.
set_target_properties(deutsch_laufzeit PROPERTIES POSITION_INDEPENDENT_CODE ON)

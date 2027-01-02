# ==============================================================================
# Laufzeitbibliothek `deutsch_laufzeit`
#
# Wird NICHT in den Kompiler gelinkt, sondern vom Kompiler (über die
# Werkzeugkette, siehe src/codegen/Werkzeugkette.cpp) zu jedem erzeugten
# Programm statisch dazugelinkt. Schnittstelle: C-ABI mit Präfix `deu_`
# (runtime/include/deutsch_laufzeit/Laufzeit.hpp).
#
# Die Laufzeit wird mit demselben (beliebigen) C++20-Compiler gebaut wie der
# Kompiler. Sie darf weder die libc noch die C++-Standardbibliothek
# verwenden (NFR-01): Systemaufrufe direkt, eigener Einsprungpunkt _start,
# keine Ausnahmen, kein RTTI. Die dafür nötigen Schalter (sinngemäß
# „freestanding, ohne Standardbibliotheken, ohne Ausnahmen/RTTI“) werden
# geplant nach CMAKE_CXX_COMPILER_ID gesetzt, damit kein bestimmter Compiler
# vorausgesetzt wird. Da die Laufzeit eine reine C-ABI exportiert und nichts
# aus der Laufzeitumgebung des Compilers benötigt, hängen die erzeugten
# Programme nicht davon ab, mit welchem Compiler die Laufzeit gebaut wurde.
#
# Speicherverwaltung: Garbage Collector in src/Speicher.cpp (REQ-SYN-03).
# Die Software-Arithmetik für 256-Bit-Zahlen (REQ-SYN-01) ist als eigene
# Quelldatei src/Zahl.cpp geplant und wird mit der Implementierung ergänzt.
# Ziel ist vorerst nur x86-64 unter Linux (NFR-01).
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

# Die Laufzeit wird in die erzeugten Programme gelinkt. Diese sind statisch
# mit fester Ladeadresse (src/codegen/ElfLinker.hpp); positionsunabhängiger
# Code ist dafür nicht nötig, hält aber spätere PIE-Programme offen.
set_target_properties(deutsch_laufzeit PROPERTIES POSITION_INDEPENDENT_CODE ON)

# ==============================================================================
# Laufzeitbibliothek `deutsch_laufzeit`
#
# Wird gebaut, in den Kompiler eingebettet (src/CMakeLists.txt) und von dessen
# eigenem Linker zu jedem erzeugten Programm gelinkt. Schnittstelle: C-ABI mit
# Präfix `deu_` (runtime/include/deutsch_laufzeit/Laufzeit.hpp).
#
# Die Laufzeit wird mit demselben (beliebigen) C++20-Compiler gebaut wie der
# Kompiler. Sie darf weder die libc noch die C++-Standardbibliothek
# verwenden (NFR-01): Systemaufrufe direkt, eigener Einsprungpunkt _start,
# keine Ausnahmen, kein RTTI. Die dafür nötigen Schalter (sinngemäß
# „freestanding, ohne Standardbibliotheken, ohne Ausnahmen/RTTI“) werden
# nach CMAKE_CXX_COMPILER_ID gesetzt, damit kein bestimmter Compiler
# vorausgesetzt wird. Da die Laufzeit eine reine C-ABI exportiert und nichts
# aus der Laufzeitumgebung des Compilers benötigt, hängen die erzeugten
# Programme nicht davon ab, mit welchem Compiler die Laufzeit gebaut wurde.
#
# Speicherverwaltung: Garbage Collector in src/Speicher.cpp (REQ-SYN-03).
# Die Software-Arithmetik für 256-Bit-Zahlen (REQ-SYN-01) steht in src/Zahl.cpp,
# die Rechenregeln (REQ-SYN-02, REQ-SYN-14) in src/Rechnung.cpp.
# Ziel ist nur x86-64 unter Linux (NFR-01).
# ==============================================================================

file(GLOB LAUFZEIT_QUELLEN CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

add_library(deutsch_laufzeit STATIC ${LAUFZEIT_QUELLEN})
add_library(deutsch::laufzeit ALIAS deutsch_laufzeit)
target_include_directories(deutsch_laufzeit
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_compile_features(deutsch_laufzeit PUBLIC cxx_std_20)
target_link_libraries(deutsch_laufzeit PRIVATE deutsch_warnungen)

# Immer optimiert und ohne Debuginformationen (REQ-SEM-06), unabhängig vom
# Build-Typ des Kompilers. Der Linker des Kompilers unterstützt nur die
# Relokationen, die mit diesen Schaltern entstehen.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(deutsch_laufzeit PRIVATE
        -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-stack-protector
        -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-pic -fno-pie -mcmodel=small
        -fcf-protection=none -fno-builtin -O2 -g0 -U_FORTIFY_SOURCE)
endif()
set_target_properties(deutsch_laufzeit PROPERTIES POSITION_INDEPENDENT_CODE OFF)

# Dieselben Quellen als gewöhnliche Bibliothek für Unit-Tests (mit Sanitizer).
# Ohne Programmstart.cpp (_start) und Grundfunktionen.cpp (memcpy …); Tests
# rufen zuerst deu_initialisiere auf.
if(DEUTSCH_TESTS_BAUEN)
    set(LAUFZEIT_TESTQUELLEN ${LAUFZEIT_QUELLEN})
    list(FILTER LAUFZEIT_TESTQUELLEN EXCLUDE REGEX "(Programmstart|Grundfunktionen|/Zahl|/Rechnung)\\.cpp$")
    add_library(deutsch_laufzeittest STATIC EXCLUDE_FROM_ALL ${LAUFZEIT_TESTQUELLEN})
    target_include_directories(deutsch_laufzeittest
        PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
        PRIVATE ${PROJECT_SOURCE_DIR}/include)
    target_compile_features(deutsch_laufzeittest PUBLIC cxx_std_20)
    target_link_libraries(deutsch_laufzeittest
        PUBLIC deutsch_zahlen
        PRIVATE deutsch_warnungen deutsch_sanitizer)
endif()

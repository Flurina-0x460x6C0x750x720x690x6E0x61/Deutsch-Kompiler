# ==============================================================================
# Deutsch-Kompiler – Wurzel-Konfiguration
# ==============================================================================
#
# Aufbau des Projekts (Details siehe docs/Architektur.md):
#   include/deutsch/<komponente>/   öffentliche Header (*.hpp, nur Deklarationen) der Kompiler-Komponenten
#   src/<komponente>/               Implementierung (*.cpp) und interne Header
#   apps/deutsch/                   Einstiegspunkt des Kommandozeilenprogramms `deutsch`
#   runtime/                        Laufzeitbibliothek, die zu erzeugten Programmen gelinkt wird
#   tests/                          Unit- und Integrationstests
#
# Aktueller Stand: Planungsphase. Alle Quelltextdateien enthalten nur
# Dokumentationskommentare, Include-Guards und #include-Zeilen. Die
# Bibliotheksziele werden dennoch gebaut, damit die Struktur (Include-Pfade,
# Abhängigkeiten, Warnungen) bereits jetzt überprüft wird.
#
# Der Kompiler hängt von keinem bestimmten C++-Compiler ab: Jeder Compiler mit
# C++20-Unterstützung, den CMake kennt, ist zulässig (NFR-01). Compiler-
# spezifische Schalter stehen ausschließlich in cmake/Compilerwarnungen.cmake
# und werden dort nach CMAKE_CXX_COMPILER_ID ausgewählt.
#
# Typische Aufrufe:
#   cmake -S . -B build/debug   -DCMAKE_BUILD_TYPE=Debug
#   cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/debug
#   ctest --test-dir build/debug
# ==============================================================================

cmake_minimum_required(VERSION 3.20)

# Projektversion = Kompiler-Version nach REQ-VER-01 (Startwert offen, siehe F-012).
project(DeutschKompiler
    VERSION 0.1.0
    DESCRIPTION "Kompiler für die deutschsprachige Programmiersprache .deu"
    LANGUAGES CXX)

# ------------------------------------------------------------------------------
# Optionen
# ------------------------------------------------------------------------------
option(DEUTSCH_TESTS_BAUEN            "Testkonfiguration (CTest) aktivieren"                  ON)
option(DEUTSCH_LAUFZEIT_BAUEN         "Laufzeitbibliothek für erzeugte Programme bauen"       ON)
option(DEUTSCH_TREIBER_BAUEN          "Programm 'deutsch' bauen (erst sinnvoll, sobald apps/deutsch/main.cpp implementiert ist)" OFF)
option(DEUTSCH_WARNUNGEN_ALS_FEHLER   "Compiler-Warnungen als Fehler behandeln (-Werror)"     OFF)
option(DEUTSCH_SANITIZER              "AddressSanitizer und UndefinedBehaviorSanitizer im Debug-Build" OFF)

# ------------------------------------------------------------------------------
# Build-Typ: Standard ist Debug (nur bei Single-Config-Generatoren relevant).
# ------------------------------------------------------------------------------
get_property(_deutsch_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT _deutsch_multi_config AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build-Typ (Debug oder Release)" FORCE)
endif()
if(NOT _deutsch_multi_config)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)
endif()

# ------------------------------------------------------------------------------
# Sprachstandard
# ------------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

message(STATUS "C++-Compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")

# Ausgabeverzeichnisse im Build-Baum
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/bin)

# ------------------------------------------------------------------------------
# Gemeinsame Einstellungen (Warnungen, Sanitizer) als INTERFACE-Ziele
# ------------------------------------------------------------------------------
list(APPEND CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)
include(Compilerwarnungen)

# ------------------------------------------------------------------------------
# Unterverzeichnisse
# ------------------------------------------------------------------------------
add_subdirectory(src)

if(DEUTSCH_LAUFZEIT_BAUEN)
    add_subdirectory(runtime)
endif()

if(DEUTSCH_TREIBER_BAUEN)
    add_subdirectory(apps/deutsch)
endif()

if(DEUTSCH_TESTS_BAUEN)
    enable_testing()
    add_subdirectory(tests)
endif()

# Erzeugt eine C++-Datei mit dem Inhalt einer Datei als Byte-Array.
# Aufruf: cmake -DEINGABE=<Datei> -DAUSGABE=<cpp> -DNAME=<Funktion> -DNAMENSRAUM=<ns> -P Einbetten.cmake
file(READ "${EINGABE}" _hex HEX)
string(LENGTH "${_hex}" _n)
math(EXPR _n "${_n} / 2")
string(REGEX REPLACE "([0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f])" "\\1\n" _hex "${_hex}")
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," _hex "${_hex}")
file(WRITE "${AUSGABE}" "// Automatisch erzeugt (cmake/Einbetten.cmake).
#include <cstddef>
#include <string_view>
namespace ${NAMENSRAUM} {
std::string_view ${NAME}();
namespace {
alignas(16) constexpr unsigned char BYTES[] = {
${_hex}0x00};
}
std::string_view ${NAME}() { return {reinterpret_cast<const char*>(BYTES), ${_n}}; }
}
")

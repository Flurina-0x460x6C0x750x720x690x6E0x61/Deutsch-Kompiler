/**
 * @file Version.cpp
 * @brief Version des Kompilers.
 */
#include "deutsch/treiber/Version.hpp"

namespace deutsch::treiber {

/** @brief Liefert die Version aus der obersten CMakeLists.txt. @return Text wie "0.1.0". */
std::string_view version() { return DEUTSCH_VERSION; }

} // namespace deutsch::treiber

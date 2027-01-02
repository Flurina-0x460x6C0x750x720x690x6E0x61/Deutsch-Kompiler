#ifndef VERSION_HPP
#define VERSION_HPP
/**
 * @file Version.hpp
 * @brief Version des Kompilers (REQ-CLI-04, REQ-VER-01).
 */
#include <string_view>

namespace deutsch::treiber {

/** @brief Liefert die Version aus der obersten CMakeLists.txt. @return Text wie "0.1.0". */
std::string_view version();

} // namespace deutsch::treiber
#endif // VERSION_HPP

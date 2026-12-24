#pragma once

#include <string>

namespace tvw {

// ASCII lowercase plus Czech/Slovak diacritics folded to ASCII, so a query
// typed without accents still matches names written with them.
std::string foldText(const std::string &text);

bool foldedContains(const std::string &haystack, const std::string &needle);
bool foldedStartsWith(const std::string &text, const std::string &prefix);

} // namespace tvw

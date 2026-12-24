#include "tvwidgets/textfold.h"

#include <cctype>
#include <cstring>

namespace tvw {

namespace {

struct Folding {
    const char *accented;
    char plain;
};

constexpr Folding kFoldings[] = {
    {"á", 'a'}, {"Á", 'a'}, {"ä", 'a'}, {"Ä", 'a'}, {"č", 'c'}, {"Č", 'c'},
    {"ď", 'd'}, {"Ď", 'd'}, {"é", 'e'}, {"É", 'e'}, {"ě", 'e'}, {"Ě", 'e'},
    {"í", 'i'}, {"Í", 'i'}, {"ĺ", 'l'}, {"Ĺ", 'l'}, {"ľ", 'l'}, {"Ľ", 'l'},
    {"ň", 'n'}, {"Ň", 'n'}, {"ó", 'o'}, {"Ó", 'o'}, {"ô", 'o'}, {"Ô", 'o'},
    {"ö", 'o'}, {"Ö", 'o'}, {"ŕ", 'r'}, {"Ŕ", 'r'}, {"ř", 'r'}, {"Ř", 'r'},
    {"š", 's'}, {"Š", 's'}, {"ť", 't'}, {"Ť", 't'}, {"ú", 'u'}, {"Ú", 'u'},
    {"ů", 'u'}, {"Ů", 'u'}, {"ü", 'u'}, {"Ü", 'u'}, {"ý", 'y'}, {"Ý", 'y'},
    {"ž", 'z'}, {"Ž", 'z'},
};

} // namespace

std::string foldText(const std::string &text)
{
    std::string out;
    out.reserve(text.size());
    for (std::size_t i = 0; i < text.size();) {
        const auto c = static_cast<unsigned char>(text[i]);
        if (c < 0x80) {
            out.push_back(static_cast<char>(std::tolower(c)));
            ++i;
            continue;
        }
        bool folded = false;
        for (const auto &f : kFoldings) {
            const std::size_t len = std::strlen(f.accented);
            if (text.compare(i, len, f.accented) == 0) {
                out.push_back(f.plain);
                i += len;
                folded = true;
                break;
            }
        }
        if (!folded) {
            out.push_back(static_cast<char>(c));
            ++i;
        }
    }
    return out;
}

bool foldedContains(const std::string &haystack, const std::string &needle)
{
    return needle.empty() ||
           foldText(haystack).find(foldText(needle)) != std::string::npos;
}

bool foldedStartsWith(const std::string &text, const std::string &prefix)
{
    const std::string p = foldText(prefix);
    return foldText(text).compare(0, p.size(), p) == 0;
}

} // namespace tvw

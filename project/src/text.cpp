#include "text.h"

#include <algorithm>
#include <cctype>

namespace nano_edr {

namespace {

char LowerAscii(char character) {
    return static_cast<char>(
        std::tolower(static_cast<unsigned char>(character)));
}

bool SameNoCase(char left, char right) {
    return LowerAscii(left) == LowerAscii(right);
}

}  // namespace

std::string LowerAscii(const std::string& text) {
    std::string result = text;
    for (char& character : result) {
        character = LowerAscii(character);
    }
    return result;
}

bool TextEquals(const std::string& text, const std::string& expected) {
    return std::ranges::equal(text, expected, SameNoCase);
}

bool TextContains(const std::string& text, const std::string& needle) {
    if (needle.empty()) {
        return true;
    }
    return !std::ranges::search(text, needle, SameNoCase).empty();
}

bool TextEndsWith(const std::string& text, const std::string& suffix) {
    if (suffix.size() > text.size()) {
        return false;
    }
    return std::equal(suffix.rbegin(), suffix.rend(),
                      text.rbegin(), SameNoCase);
}

}  // namespace nano_edr

#ifndef SHORTHAND_STRING_UNESCAPE_H
#define SHORTHAND_STRING_UNESCAPE_H

#include <cstddef>
#include <string>

namespace shorthand {
namespace util {

inline std::string unescapeShortStringLiteral(const std::string &value) {
    std::string inner = value;
    if (inner.size() >= 2 && inner.front() == '"' && inner.back() == '"') {
        inner = inner.substr(1, inner.size() - 2);
    }
    std::string decoded;
    decoded.reserve(inner.size());
    for (std::size_t i = 0; i < inner.size(); ++i) {
        if (inner[i] == '\\' && i + 1 < inner.size()) {
            const char next = inner[++i];
            switch (next) {
                case '"':
                    decoded.push_back('"');
                    break;
                case '\\':
                    decoded.push_back('\\');
                    break;
                case 'n':
                    decoded.push_back('\n');
                    break;
                case 'r':
                    decoded.push_back('\r');
                    break;
                case 't':
                    decoded.push_back('\t');
                    break;
                default:
                    decoded.push_back('\\');
                    decoded.push_back(next);
                    break;
            }
        } else {
            decoded.push_back(inner[i]);
        }
    }
    return decoded;
}

}  // namespace util
}  // namespace shorthand

#endif  // SHORTHAND_STRING_UNESCAPE_H

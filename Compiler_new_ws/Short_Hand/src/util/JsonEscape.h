#ifndef SHORTHAND_UTIL_JSON_ESCAPE_H
#define SHORTHAND_UTIL_JSON_ESCAPE_H

#include <cstddef>
#include <ostream>
#include <string>
#include <string_view>

namespace shorthand::util {
namespace detail {

inline constexpr char kJsonHexDigits[] = "0123456789abcdef";

template <typename WriteBytes, typename WriteChar>
inline void escapeJsonChars(std::string_view value, WriteBytes &&write_bytes,
                            WriteChar &&write_char) {
    for (unsigned char ch : value) {
        switch (ch) {
        case '"':
            write_bytes("\\\"", 2);
            break;
        case '\\':
            write_bytes("\\\\", 2);
            break;
        case '\b':
            write_bytes("\\b", 2);
            break;
        case '\f':
            write_bytes("\\f", 2);
            break;
        case '\n':
            write_bytes("\\n", 2);
            break;
        case '\r':
            write_bytes("\\r", 2);
            break;
        case '\t':
            write_bytes("\\t", 2);
            break;
        default:
            if (ch < 0x20U) {
                const char buf[6] = {'\\',
                                     'u',
                                     '0',
                                     '0',
                                     kJsonHexDigits[(ch >> 4U) & 0x0FU],
                                     kJsonHexDigits[ch & 0x0FU]};
                write_bytes(buf, 6);
            } else {
                write_char(static_cast<char>(ch));
            }
            break;
        }
    }
}

} // namespace detail

inline void writeJsonEscaped(std::ostream &out, std::string_view value) {
    detail::escapeJsonChars(
        value,
        [&out](const char *data, std::size_t size) {
            out.write(data, static_cast<std::streamsize>(size));
        },
        [&out](char ch) { out.put(ch); });
}

inline std::string jsonEscape(std::string_view value) {
    std::string out;
    out.reserve(value.size());
    detail::escapeJsonChars(
        value, [&out](const char *data, std::size_t size) { out.append(data, size); },
        [&out](char ch) { out.push_back(ch); });
    return out;
}

} // namespace shorthand::util

#endif // SHORTHAND_UTIL_JSON_ESCAPE_H

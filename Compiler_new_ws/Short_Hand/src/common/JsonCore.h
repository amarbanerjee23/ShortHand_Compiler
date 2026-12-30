#pragma once

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace shorthand::json {

constexpr std::size_t kMaxJsonDepth = 64;

inline void appendJsonEscaped(std::string &out, std::string_view value) {
    static constexpr char kHexDigits[] = "0123456789abcdef";
    for (unsigned char c : value) {
        switch (c) {
        case '"':
            out += "\\\"";
            break;
        case '\\':
            out += "\\\\";
            break;
        case '\b':
            out += "\\b";
            break;
        case '\f':
            out += "\\f";
            break;
        case '\n':
            out += "\\n";
            break;
        case '\r':
            out += "\\r";
            break;
        case '\t':
            out += "\\t";
            break;
        default:
            if (c < 0x20U) {
                out += "\\u00";
                out.push_back(kHexDigits[(c >> 4U) & 0x0FU]);
                out.push_back(kHexDigits[c & 0x0FU]);
            } else {
                out.push_back(static_cast<char>(c));
            }
            break;
        }
    }
}

inline std::string jsonEscape(std::string_view value) {
    std::string out;
    out.reserve(value.size());
    appendJsonEscaped(out, value);
    return out;
}

inline void writeJsonString(std::ostream &out, std::string_view value) {
    out.put('"');
    out << jsonEscape(value);
    out.put('"');
}

template <typename Traits> class JsonParser {
  public:
    using Value = typename Traits::Value;

    explicit JsonParser(std::string_view source) : source_(source) {}

    Value parse() {
        skipWhitespace();
        Value result = parseValue(0);
        skipWhitespace();
        if (position_ != source_.size())
            fail("trailing data");
        return result;
    }

  private:
    std::string_view source_;
    std::size_t position_ = 0;

    [[noreturn]] void fail(const std::string &message) const {
        Traits::fail(position_, message);
    }

    void skipWhitespace() {
        while (position_ < source_.size()) {
            const char c = source_[position_];
            if (c != ' ' && c != '\t' && c != '\r' && c != '\n')
                break;
            ++position_;
        }
    }

    char peek() const {
        if (position_ >= source_.size())
            fail("unexpected end of input");
        return source_[position_];
    }

    bool consume(char expected) {
        if (position_ < source_.size() && source_[position_] == expected) {
            ++position_;
            return true;
        }
        return false;
    }

    void expect(char expected) {
        if (!consume(expected))
            fail(std::string("expected '") + expected + "'");
    }

    void expectLiteral(std::string_view literal) {
        if (source_.size() - position_ < literal.size() ||
            source_.substr(position_, literal.size()) != literal) {
            fail("invalid literal");
        }
        position_ += literal.size();
    }

    Value parseValue(std::size_t depth) {
        if (depth > kMaxJsonDepth)
            fail("nesting depth exceeds 64");
        skipWhitespace();
        const char c = peek();
        if (c == '{')
            return parseObject(depth);
        if (c == '[')
            return parseArray(depth);
        if (c == '"')
            return Traits::makeString(parseString());
        if (c == 't') {
            expectLiteral("true");
            return Traits::makeBool(true);
        }
        if (c == 'f') {
            expectLiteral("false");
            return Traits::makeBool(false);
        }
        if (c == 'n') {
            expectLiteral("null");
            return Traits::makeNull();
        }
        if (c == '-' || (c >= '0' && c <= '9'))
            return parseNumber();
        fail("unexpected token");
    }

    static int hexValue(char c) {
        if (c >= '0' && c <= '9')
            return c - '0';
        if (c >= 'a' && c <= 'f')
            return c - 'a' + 10;
        if (c >= 'A' && c <= 'F')
            return c - 'A' + 10;
        return -1;
    }

    unsigned int parseUnicodeUnit() {
        if (position_ + 4 > source_.size())
            fail("incomplete unicode escape");
        unsigned int unit = 0;
        for (int index = 0; index < 4; ++index) {
            const int value = hexValue(source_[position_++]);
            if (value < 0)
                fail("invalid unicode escape");
            unit = (unit << 4U) | static_cast<unsigned int>(value);
        }
        return unit;
    }

    static void appendUtf8(std::string &output, unsigned int codePoint) {
        if (codePoint <= 0x7FU) {
            output.push_back(static_cast<char>(codePoint));
        } else if (codePoint <= 0x7FFU) {
            output.push_back(static_cast<char>(0xC0U | (codePoint >> 6U)));
            output.push_back(static_cast<char>(0x80U | (codePoint & 0x3FU)));
        } else if (codePoint <= 0xFFFFU) {
            output.push_back(static_cast<char>(0xE0U | (codePoint >> 12U)));
            output.push_back(static_cast<char>(0x80U | ((codePoint >> 6U) & 0x3FU)));
            output.push_back(static_cast<char>(0x80U | (codePoint & 0x3FU)));
        } else {
            output.push_back(static_cast<char>(0xF0U | (codePoint >> 18U)));
            output.push_back(static_cast<char>(0x80U | ((codePoint >> 12U) & 0x3FU)));
            output.push_back(static_cast<char>(0x80U | ((codePoint >> 6U) & 0x3FU)));
            output.push_back(static_cast<char>(0x80U | (codePoint & 0x3FU)));
        }
    }

    std::string parseString() {
        expect('"');
        std::string output;
        while (position_ < source_.size()) {
            const unsigned char c = static_cast<unsigned char>(source_[position_++]);
            if (c == '"')
                return output;
            if (c < 0x20U)
                fail("unescaped control character in string");
            if (c != '\\') {
                output.push_back(static_cast<char>(c));
                continue;
            }
            if (position_ >= source_.size())
                fail("incomplete string escape");
            const char escape = source_[position_++];
            switch (escape) {
            case '"':
                output.push_back('"');
                break;
            case '\\':
                output.push_back('\\');
                break;
            case '/':
                output.push_back('/');
                break;
            case 'b':
                output.push_back('\b');
                break;
            case 'f':
                output.push_back('\f');
                break;
            case 'n':
                output.push_back('\n');
                break;
            case 'r':
                output.push_back('\r');
                break;
            case 't':
                output.push_back('\t');
                break;
            case 'u': {
                unsigned int codePoint = parseUnicodeUnit();
                if (codePoint >= 0xD800U && codePoint <= 0xDBFFU) {
                    if (position_ + 2 > source_.size() || source_[position_] != '\\' ||
                        source_[position_ + 1] != 'u') {
                        fail("high surrogate must be followed by a low surrogate");
                    }
                    position_ += 2;
                    const unsigned int low = parseUnicodeUnit();
                    if (low < 0xDC00U || low > 0xDFFFU)
                        fail("invalid low surrogate");
                    codePoint = 0x10000U + ((codePoint - 0xD800U) << 10U) + (low - 0xDC00U);
                } else if (codePoint >= 0xDC00U && codePoint <= 0xDFFFU) {
                    fail("unexpected low surrogate");
                }
                appendUtf8(output, codePoint);
                break;
            }
            default:
                fail("invalid string escape");
            }
        }
        fail("unterminated string");
    }

    Value parseNumber() {
        const std::size_t start = position_;
        consume('-');
        if (position_ >= source_.size())
            fail("incomplete number");
        if (source_[position_] == '0') {
            ++position_;
            if (position_ < source_.size() && source_[position_] >= '0' &&
                source_[position_] <= '9') {
                fail("leading zero in number");
            }
        } else {
            if (source_[position_] < '1' || source_[position_] > '9')
                fail("invalid number");
            while (position_ < source_.size() && source_[position_] >= '0' &&
                   source_[position_] <= '9') {
                ++position_;
            }
        }
        if (consume('.')) {
            if (position_ >= source_.size() || source_[position_] < '0' ||
                source_[position_] > '9') {
                fail("fraction has no digits");
            }
            while (position_ < source_.size() && source_[position_] >= '0' &&
                   source_[position_] <= '9') {
                ++position_;
            }
        }
        if (position_ < source_.size() &&
            (source_[position_] == 'e' || source_[position_] == 'E')) {
            ++position_;
            if (position_ < source_.size() &&
                (source_[position_] == '+' || source_[position_] == '-')) {
                ++position_;
            }
            if (position_ >= source_.size() || source_[position_] < '0' ||
                source_[position_] > '9') {
                fail("exponent has no digits");
            }
            while (position_ < source_.size() && source_[position_] >= '0' &&
                   source_[position_] <= '9') {
                ++position_;
            }
        }
        const std::string token(source_.substr(start, position_ - start));
        char *end = nullptr;
        errno = 0;
        const double value = std::strtod(token.c_str(), &end);
        if (errno == ERANGE || end == nullptr || *end != '\0' || !std::isfinite(value))
            fail("invalid number");
        return Traits::makeNumber(value);
    }

    Value parseArray(std::size_t depth) {
        auto values = Traits::makeArray();
        expect('[');
        skipWhitespace();
        if (consume(']'))
            return Traits::finishArray(std::move(values));
        while (true) {
            Traits::pushArray(values, parseValue(depth + 1));
            skipWhitespace();
            if (consume(']'))
                return Traits::finishArray(std::move(values));
            expect(',');
            skipWhitespace();
        }
    }

    Value parseObject(std::size_t depth) {
        auto values = Traits::makeObject();
        expect('{');
        skipWhitespace();
        if (consume('}'))
            return Traits::finishObject(std::move(values));
        while (true) {
            if (peek() != '"')
                fail("object key must be a string");
            std::string key = parseString();
            skipWhitespace();
            expect(':');
            Value member = parseValue(depth + 1);
            if (!Traits::insertObject(values, key, std::move(member)))
                fail("duplicate object key: " + key);
            skipWhitespace();
            if (consume('}'))
                return Traits::finishObject(std::move(values));
            expect(',');
            skipWhitespace();
        }
    }
};

template <typename Traits> inline typename Traits::Value parseJson(std::string_view source) {
    return JsonParser<Traits>(source).parse();
}

} // namespace shorthand::json

#pragma once
#include "../common/JsonCore.h"
#include <cmath>
#include <iomanip>
#include <initializer_list>
#include <limits>
#include <locale>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace shorthand::c3eco {
class Json {
  public:
    enum class Kind { Null, Boolean, Number, String, Array, Object };

    Kind kind = Kind::Null;
    bool boolean = false;
    double number = 0.0;
    std::string string;
    std::vector<Json> array;
    std::map<std::string, Json> object;
};

// Shared bounded parser and the unchanged PR90 assessment producer.
void require(bool condition, const std::string &message);

inline Json makeJsonString(std::string value) {
    Json j;
    j.kind = Json::Kind::String;
    j.string = std::move(value);
    return j;
}

inline Json makeJsonBoolean(bool value) {
    Json j;
    j.kind = Json::Kind::Boolean;
    j.boolean = value;
    return j;
}

inline Json makeJsonNumber(double value, const char *nonFiniteError = nullptr) {
    if (nonFiniteError != nullptr)
        require(std::isfinite(value), nonFiniteError);
    Json j;
    j.kind = Json::Kind::Number;
    j.number = value;
    return j;
}

inline Json makeJsonArray() {
    Json j;
    j.kind = Json::Kind::Array;
    return j;
}

inline Json makeJsonObject(std::initializer_list<std::pair<const std::string, Json>> fields = {}) {
    Json j;
    j.kind = Json::Kind::Object;
    j.object = fields;
    return j;
}

inline std::string canonicalJson(const Json &j,
                                 const char *nonFiniteError = "non-finite JSON number",
                                 const char *invalidKindError = "invalid JSON kind") {
    switch (j.kind) {
    case Json::Kind::Null:
        return "null";
    case Json::Kind::Boolean:
        return j.boolean ? "true" : "false";
    case Json::Kind::String:
        return "\"" + shorthand::json::jsonEscape(j.string) + "\"";
    case Json::Kind::Number: {
        require(std::isfinite(j.number), nonFiniteError);
        std::ostringstream out;
        out.imbue(std::locale::classic());
        out << std::setprecision(std::numeric_limits<double>::max_digits10) << j.number;
        return out.str();
    }
    case Json::Kind::Array: {
        std::string out = "[";
        for (const auto &v : j.array) {
            if (out.size() > 1)
                out += ',';
            out += canonicalJson(v, nonFiniteError, invalidKindError);
        }
        return out + ']';
    }
    case Json::Kind::Object: {
        std::string out = "{";
        for (const auto &v : j.object) {
            if (out.size() > 1)
                out += ',';
            out += "\"" + shorthand::json::jsonEscape(v.first) + "\":" +
                   canonicalJson(v.second, nonFiniteError, invalidKindError);
        }
        return out + '}';
    }
    }
    throw std::runtime_error(invalidKindError);
}
std::string readFile(const std::string &path);
std::string jsonEscape(const std::string &value);
Json parseJson(std::string source);
const Json &jsonMember(const Json &object, const std::string &key);
const Json &jsonMember(const Json &object, const char *key);
std::string jsonString(const Json &object, const std::string &key);
bool jsonBoolean(const Json &object, const std::string &key);
double jsonNumber(const Json &object, const std::string &key);
void requireExactKeys(const Json &object, const std::set<std::string> &keys,
                      const std::string &description);
bool validIsoDate(const std::string &value);
int daysInMonth(int year, int month);
std::vector<std::string> splitTsv(const std::string &line);
void assessDirectory(const std::string &directory, const std::string &output,
                     const std::string &markdownOutput = "");
} // namespace shorthand::c3eco

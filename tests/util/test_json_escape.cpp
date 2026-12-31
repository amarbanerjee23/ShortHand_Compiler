#include "ast/ModuleAST.h"
#include "util/JsonEscape.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

static int fail(const std::string &message) {
    std::cerr << "FAIL: " << message << '\n';
    return 1;
}

static bool checkBoth(const std::string &input, const std::string &expected,
                      const std::string &label) {
    const std::string actual_str = shorthand::util::jsonEscape(input);
    if (actual_str != expected) {
        std::cerr << "FAIL [" << label << "] jsonEscape mismatch: expected '" << expected
                  << "' got '" << actual_str << "'\n";
        return false;
    }
    std::ostringstream out;
    out << std::uppercase << std::hex << std::setfill('*');
    shorthand::util::writeJsonEscaped(out, input);
    if (out.str() != expected) {
        std::cerr << "FAIL [" << label << "] writeJsonEscaped mismatch: expected '" << expected
                  << "' got '" << out.str() << "'\n";
        return false;
    }
    // Verify stream formatting flags are not clobbered.
    out.str("");
    out.clear();
    out << std::setw(4) << 0xab;
    if (out.str() != "**AB") {
        std::cerr << "FAIL [" << label << "] stream flags mutated: got '" << out.str() << "'\n";
        return false;
    }
    return true;
}

int main() {
    if (!checkBoth("", "", "empty"))
        return 1;
    if (!checkBoth("plain ASCII 0123 !@#", "plain ASCII 0123 !@#", "plain"))
        return 1;
    if (!checkBoth("\"", "\\\"", "quote"))
        return 1;
    if (!checkBoth("\\", "\\\\", "backslash"))
        return 1;
    if (!checkBoth("\b", "\\b", "backspace"))
        return 1;
    if (!checkBoth("\f", "\\f", "formfeed"))
        return 1;
    if (!checkBoth("\n", "\\n", "newline"))
        return 1;
    if (!checkBoth("\r", "\\r", "carriage_return"))
        return 1;
    if (!checkBoth("\t", "\\t", "tab"))
        return 1;

    // Verify every control byte 0x00..0x1F produces RFC 8259 output with lowercase \u00xx.
    const char hex[] = "0123456789abcdef";
    for (unsigned int code = 0; code < 0x20U; ++code) {
        std::string input(1, static_cast<char>(code));
        std::string expected;
        switch (code) {
        case '\b':
            expected = "\\b";
            break;
        case '\f':
            expected = "\\f";
            break;
        case '\n':
            expected = "\\n";
            break;
        case '\r':
            expected = "\\r";
            break;
        case '\t':
            expected = "\\t";
            break;
        default:
            expected = std::string("\\u00") + hex[(code >> 4U) & 0x0FU] + hex[code & 0x0FU];
            break;
        }
        if (!checkBoth(input, expected, "ctrl_" + std::to_string(code)))
            return 1;
    }

    // Embedded NUL and mixed special characters.
    std::string mixed = std::string("a\0b\"c\\d\be\ff\ng\rh\ti\x1fj", 19);
    if (!checkBoth(mixed, "a\\u0000b\\\"c\\\\d\\be\\ff\\ng\\rh\\ti\\u001fj", "mixed"))
        return 1;

    // Boundary characters 0x20 (space), 0x7F (DEL), and UTF-8 bytes >= 0x80 remain untouched.
    const std::string utf8 = " \x7f\xc3\xa9\xe2\x82\xac";
    if (!checkBoth(utf8, utf8, "utf8_and_boundaries"))
        return 1;

    // Verify ModuleAST::writeJson snapshot has no regressions and uses RFC 8259 escaping.
    AST_MODULE_PREAMBLE preamble("src/\"app\".short");
    preamble.setPackage("acme.ai", SourceRange{{1, 1}, {1, 15}});
    preamble.setModule("acme.app", SourceRange{{2, 1}, {2, 16}});
    preamble.addImport("acme.lib", "lib", SourceRange{{3, 1}, {3, 22}});
    preamble.addImport("acme.raw", "", SourceRange{{4, 1}, {4, 16}});
    std::ostringstream ast_json;
    preamble.writeJson(ast_json);
    const std::string expected_ast =
        "{\"schema\":\"shorthand.module.ast.v1\",\"language_version\":\"beta-0.3\","
        "\"source_path\":\"src/\\\"app\\\".short\",\"resolver_status\":\"not_resolved\","
        "\"package\":{\"name\":\"acme.ai\",\"source_path\":\"src/\\\"app\\\".short\","
        "\"range\":{\"begin\":{\"line\":1,\"column\":1},\"end\":{\"line\":1,\"column\":15}}},"
        "\"module\":{\"name\":\"acme.app\",\"source_path\":\"src/\\\"app\\\".short\","
        "\"range\":{\"begin\":{\"line\":2,\"column\":1},\"end\":{\"line\":2,\"column\":16}}},"
        "\"imports\":[{\"path\":\"acme.lib\",\"alias\":\"lib\","
        "\"source_path\":\"src/\\\"app\\\".short\","
        "\"range\":{\"begin\":{\"line\":3,\"column\":1},\"end\":{\"line\":3,\"column\":22}}},"
        "{\"path\":\"acme.raw\",\"alias\":null,"
        "\"source_path\":\"src/\\\"app\\\".short\","
        "\"range\":{\"begin\":{\"line\":4,\"column\":1},\"end\":{\"line\":4,\"column\":16}}}]}";
    if (ast_json.str() != expected_ast) {
        return fail("ModuleAST::writeJson snapshot mismatch:\nactual:   " + ast_json.str() +
                    "\nexpected: " + expected_ast);
    }

    std::cout << "PASS JsonEscape RFC 8259 and ModuleAST snapshot unit tests\n";
    return 0;
}

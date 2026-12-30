#include "SourceTools.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

enum class ReadStatus { Ok, OpenOrReadError, SizeLimitExceeded };

void usage() {
    std::cerr << "usage: shorthand_tool <source.short> <format|lint|fix> [--output <path>]\n";
}

ReadStatus readFile(const std::string &path, std::string &content) {
    std::ifstream in(path, std::ios::binary);
    if (!in)
        return ReadStatus::OpenOrReadError;

    content.clear();
    char chunk[65536];
    while (in) {
        const std::size_t remaining = shorthand::tooling::kMaxSourceBytes - content.size();
        const std::size_t toRead = std::min<std::size_t>(sizeof(chunk), remaining + 1);
        in.read(chunk, static_cast<std::streamsize>(toRead));
        const std::streamsize got = in.gcount();
        if (got > 0) {
            const std::size_t count = static_cast<std::size_t>(got);
            if (count > remaining) {
                content.clear();
                return ReadStatus::SizeLimitExceeded;
            }
            content.append(chunk, count);
        }
    }
    if (!in.eof()) {
        content.clear();
        return ReadStatus::OpenOrReadError;
    }
    return ReadStatus::Ok;
}

bool writeFile(const std::string &path, const std::string &content) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << content;
    return static_cast<bool>(out);
}

} // namespace

int main(int argc, char **argv) {
    if (argc != 3 && argc != 5) {
        usage();
        return 2;
    }
    if (argc == 5 && std::string(argv[3]) != "--output") {
        usage();
        return 2;
    }

    const std::string path = argv[1];
    const std::string mode = argv[2];
    if (mode != "format" && mode != "lint" && mode != "fix") {
        usage();
        return 2;
    }
    if (mode == "fix" && argc != 5) {
        std::cerr << "error: fix mode requires --output so source files are never mutated implicitly\n";
        return 2;
    }

    std::string source;
    const ReadStatus readStatus = readFile(path, source);
    if (readStatus == ReadStatus::SizeLimitExceeded) {
        std::cerr << "error: source file exceeds maximum size of "
                  << shorthand::tooling::kMaxSourceBytes << " bytes: " << path << '\n';
        return 2;
    }
    if (readStatus != ReadStatus::Ok) {
        std::cerr << "error: could not read source file: " << path << '\n';
        return 2;
    }

    try {
        if (mode == "lint") {
            const auto diagnostics = shorthand::tooling::lintSource(source);
            if (argc == 5) {
                std::ofstream out(argv[4], std::ios::binary | std::ios::trunc);
                if (!out) {
                    std::cerr << "error: could not open output file: " << argv[4] << '\n';
                    return 2;
                }
                shorthand::tooling::writeDiagnosticsJson(path, diagnostics, out);
            } else {
                shorthand::tooling::writeDiagnosticsJson(path, diagnostics, std::cout);
            }
            return diagnostics.empty() ? 0 : 1;
        }

        const std::string formatted = shorthand::tooling::formatSource(source);
        if (argc == 5) {
            if (!writeFile(argv[4], formatted)) {
                std::cerr << "error: could not write output file: " << argv[4] << '\n';
                return 2;
            }
        } else {
            std::cout << formatted;
        }
        return 0;
    } catch (const std::length_error &ex) {
        std::cerr << "error: " << ex.what() << '\n';
        return 2;
    }
}

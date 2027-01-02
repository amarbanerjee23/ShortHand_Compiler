#include "../common/JsonCore.h"
#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <optional>
#include <random>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace shorthand::lsp {

constexpr std::size_t kMaxMessageBytes = 1024 * 1024;
constexpr std::size_t kMaxFileReadBytes = 1024U * 1024U;
constexpr std::size_t kMaxManifestBytes = 1024U * 1024U;
constexpr std::size_t kMaxManifestLineBytes = 16U * 1024U;
constexpr std::size_t kMaxManifestLines = 4096U;
constexpr int kRequestCancelled = -32800;

class Json {
public:
    using Object = std::map<std::string, Json>;
    using Array = std::vector<Json>;
    using Storage = std::variant<std::nullptr_t, bool, double, std::string, Object, Array>;

    Json() : value_(nullptr) {}
    Json(std::nullptr_t) : value_(nullptr) {}
    Json(bool value) : value_(value) {}
    Json(int value) : value_(static_cast<double>(value)) {}
    Json(long long value) : value_(static_cast<double>(value)) {}
    Json(double value) : value_(value) {}
    Json(const char *value) : value_(std::string(value)) {}
    Json(std::string value) : value_(std::move(value)) {}
    Json(Object value) : value_(std::move(value)) {}
    Json(Array value) : value_(std::move(value)) {}

    bool isNull() const { return std::holds_alternative<std::nullptr_t>(value_); }
    const std::string *asString() const { return std::get_if<std::string>(&value_); }
    const Object *asObject() const { return std::get_if<Object>(&value_); }
    Object *asObject() { return std::get_if<Object>(&value_); }
    const Array *asArray() const { return std::get_if<Array>(&value_); }
    const bool *asBool() const { return std::get_if<bool>(&value_); }
    const double *asNumber() const { return std::get_if<double>(&value_); }

    const Json *get(const std::string &key) const {
        const Object *object = asObject();
        if (!object) return nullptr;
        auto it = object->find(key);
        return it == object->end() ? nullptr : &it->second;
    }

    std::optional<std::string> getString(const std::string &key) const {
        const Json *item = get(key);
        if (!item || !item->asString()) return std::nullopt;
        return *item->asString();
    }

    std::optional<long long> getInteger(const std::string &key) const {
        const Json *item = get(key);
        if (!item || !item->asNumber()) return std::nullopt;
        const double value = *item->asNumber();
        if (!std::isfinite(value) || std::floor(value) != value ||
            value < static_cast<double>(std::numeric_limits<long long>::min()) ||
            value > static_cast<double>(std::numeric_limits<long long>::max())) return std::nullopt;
        return static_cast<long long>(value);
    }

    std::string dump() const {
        std::ostringstream out;
        dumpInto(out);
        return out.str();
    }

private:
    Storage value_;

    static void dumpString(std::ostream &out, const std::string &value) {
        shorthand::json::writeJsonString(out, value);
    }

    void dumpInto(std::ostream &out) const {
        if (isNull()) { out << "null"; return; }
        if (const bool *value = asBool()) { out << (*value ? "true" : "false"); return; }
        if (const double *value = asNumber()) {
            if (std::floor(*value) == *value &&
                *value >= static_cast<double>(std::numeric_limits<long long>::min()) &&
                *value <= static_cast<double>(std::numeric_limits<long long>::max())) {
                out << static_cast<long long>(*value);
            } else {
                out << std::setprecision(17) << *value;
            }
            return;
        }
        if (const std::string *value = asString()) { dumpString(out, *value); return; }
        if (const Object *object = asObject()) {
            out << '{';
            bool first = true;
            for (const auto &entry : *object) {
                if (!first) out << ',';
                first = false;
                dumpString(out, entry.first);
                out << ':';
                entry.second.dumpInto(out);
            }
            out << '}';
            return;
        }
        const Array &array = *asArray();
        out << '[';
        for (std::size_t i = 0; i < array.size(); ++i) {
            if (i) out << ',';
            array[i].dumpInto(out);
        }
        out << ']';
    }
};

struct LspJsonTraits {
    using Value = Json;
    using Array = Json::Array;
    using Object = Json::Object;

    static Value makeNull() { return Json(nullptr); }
    static Value makeBool(bool v) { return Json(v); }
    static Value makeNumber(double v) { return Json(v); }
    static Value makeString(std::string v) { return Json(std::move(v)); }
    static Array makeArray() { return {}; }
    static void pushArray(Array &arr, Value v) { arr.push_back(std::move(v)); }
    static Value finishArray(Array arr) { return Json(std::move(arr)); }
    static Object makeObject() { return {}; }
    static bool insertObject(Object &obj, std::string key, Value v) {
        return obj.emplace(std::move(key), std::move(v)).second;
    }
    static Value finishObject(Object obj) { return Json(std::move(obj)); }
    [[noreturn]] static void fail(std::size_t position, const std::string &message) {
        throw std::runtime_error(message + " at byte " + std::to_string(position));
    }
};

std::optional<Json> parseJson(const std::string &text, std::string &error) {
    try {
        return shorthand::json::parseJson<LspJsonTraits>(text);
    } catch (const std::runtime_error &ex) {
        error = ex.what();
        return std::nullopt;
    }
}

struct Position { int line = 0; int character = 0; };
struct SourceLocation { std::string uri; int line = 0; int start = 0; int end = 0; };
struct Document { std::string text; long long version = 0; };

static std::vector<std::string> splitLines(const std::string &text) {
    std::vector<std::string> lines;
    std::string current;
    for (char ch : text) {
        if (ch == '\n') { lines.push_back(current); current.clear(); }
        else if (ch != '\r') current.push_back(ch);
    }
    lines.push_back(current);
    return lines;
}

static bool identifierChar(unsigned char ch) {
    return std::isalnum(ch) || ch == '_';
}

static std::size_t utf16ColumnToByte(const std::string &line, int utf16Column) {
    if (utf16Column <= 0) return 0;
    std::size_t byte = 0;
    int units = 0;
    while (byte < line.size() && units < utf16Column) {
        unsigned char lead = static_cast<unsigned char>(line[byte]);
        std::size_t width = 1;
        unsigned codepoint = lead;
        if ((lead & 0xE0) == 0xC0 && byte + 1 < line.size()) { width = 2; codepoint = lead & 0x1F; }
        else if ((lead & 0xF0) == 0xE0 && byte + 2 < line.size()) { width = 3; codepoint = lead & 0x0F; }
        else if ((lead & 0xF8) == 0xF0 && byte + 3 < line.size()) { width = 4; codepoint = lead & 0x07; }
        for (std::size_t i = 1; i < width; ++i) {
            unsigned char continuation = static_cast<unsigned char>(line[byte + i]);
            if ((continuation & 0xC0) != 0x80) { width = 1; codepoint = lead; break; }
            codepoint = (codepoint << 6) | (continuation & 0x3F);
        }
        int needed = codepoint > 0xFFFF ? 2 : 1;
        if (units + needed > utf16Column) break;
        units += needed;
        byte += width;
    }
    return byte;
}

static int byteColumnToUtf16(const std::string &line, std::size_t byteColumn) {
    byteColumn = std::min(byteColumn, line.size());
    std::size_t byte = 0;
    int units = 0;
    while (byte < byteColumn) {
        unsigned char lead = static_cast<unsigned char>(line[byte]);
        std::size_t width = 1;
        unsigned codepoint = lead;
        if ((lead & 0xE0) == 0xC0 && byte + 1 < line.size()) { width = 2; codepoint = lead & 0x1F; }
        else if ((lead & 0xF0) == 0xE0 && byte + 2 < line.size()) { width = 3; codepoint = lead & 0x0F; }
        else if ((lead & 0xF8) == 0xF0 && byte + 3 < line.size()) { width = 4; codepoint = lead & 0x07; }
        for (std::size_t i = 1; i < width; ++i) {
            unsigned char continuation = static_cast<unsigned char>(line[byte + i]);
            if ((continuation & 0xC0) != 0x80) { width = 1; codepoint = lead; break; }
            codepoint = (codepoint << 6) | (continuation & 0x3F);
        }
        if (byte + width > byteColumn) break;
        units += codepoint > 0xFFFF ? 2 : 1;
        byte += width;
    }
    return units;
}

static std::string wordAt(const std::string &text, Position position) {
    const auto lines = splitLines(text);
    if (position.line < 0 || static_cast<std::size_t>(position.line) >= lines.size()) return {};
    const std::string &line = lines[static_cast<std::size_t>(position.line)];
    if (position.character < 0) return {};
    std::size_t index = utf16ColumnToByte(line, position.character);
    if (index > line.size()) index = line.size();
    if (index == line.size() && index > 0) --index;
    if (line.empty() || !identifierChar(static_cast<unsigned char>(line[index]))) {
        if (index > 0 && identifierChar(static_cast<unsigned char>(line[index - 1]))) --index;
        else return {};
    }
    std::size_t begin = index;
    std::size_t end = index + 1;
    while (begin > 0 && identifierChar(static_cast<unsigned char>(line[begin - 1]))) --begin;
    while (end < line.size() && identifierChar(static_cast<unsigned char>(line[end]))) ++end;
    return line.substr(begin, end - begin);
}

static std::string percentDecode(const std::string &value) {
    std::string out;
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '%' && i + 2 < value.size()) {
            auto hex = [](char ch) -> int {
                if (ch >= '0' && ch <= '9') return ch - '0';
                if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
                if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
                return -1;
            };
            int high = hex(value[i + 1]);
            int low = hex(value[i + 2]);
            if (high >= 0 && low >= 0) {
                out.push_back(static_cast<char>((high << 4) | low));
                i += 2;
                continue;
            }
        }
        out.push_back(value[i]);
    }
    return out;
}

static fs::path uriToPath(const std::string &uri) {
    const std::string prefix = "file://";
    if (uri.rfind(prefix, 0) != 0) return {};
    std::string decoded = percentDecode(uri.substr(prefix.size()));
#ifdef _WIN32
    if (decoded.size() >= 3 && decoded[0] == '/' && std::isalpha(static_cast<unsigned char>(decoded[1])) && decoded[2] == ':')
        decoded.erase(decoded.begin());
#endif
    return fs::path(decoded);
}

static std::string pathToUri(const fs::path &path) {
    std::string raw = fs::absolute(path).generic_string();
    std::ostringstream out;
#ifdef _WIN32
    out << "file:///";
#else
    out << "file://";
#endif
    for (unsigned char ch : raw) {
        if (std::isalnum(ch) || ch == '/' || ch == ':' || ch == '-' || ch == '_' || ch == '.' || ch == '~') out << static_cast<char>(ch);
        else out << '%' << std::uppercase << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(ch)
                 << std::nouppercase << std::dec;
    }
    return out.str();
}

static Json makePosition(int line, int character) {
    return Json::Object{{"character", character}, {"line", line}};
}

static Json makeRange(int line, int start, int end) {
    return Json::Object{{"end", makePosition(line, end)}, {"start", makePosition(line, start)}};
}

static Json makeLocation(const SourceLocation &location) {
    return Json::Object{{"range", makeRange(location.line, location.start, location.end)}, {"uri", location.uri}};
}

static std::optional<Position> requestPosition(const Json &request) {
    const Json *params = request.get("params");
    const Json *position = params ? params->get("position") : nullptr;
    if (!position) return std::nullopt;
    auto line = position->getInteger("line");
    auto character = position->getInteger("character");
    if (!line || !character || *line < 0 || *character < 0 || *line > INT32_MAX || *character > INT32_MAX)
        return std::nullopt;
    return Position{static_cast<int>(*line), static_cast<int>(*character)};
}

static std::optional<std::string> requestUri(const Json &request) {
    const Json *params = request.get("params");
    const Json *document = params ? params->get("textDocument") : nullptr;
    if (!document) return std::nullopt;
    return document->getString("uri");
}

static std::string idKey(const Json *id) {
    if (!id || id->isNull()) return {};
    if (const std::string *value = id->asString()) return "s:" + *value;
    if (const double *value = id->asNumber()) {
        std::ostringstream out;
        out << "n:" << std::setprecision(17) << *value;
        return out.str();
    }
    return {};
}

class TempDirectory {
public:
    TempDirectory() {
        std::random_device rd;
        for (int attempt = 0; attempt < 32; ++attempt) {
            std::ostringstream name;
            name << "shorthand-lsp-" << std::hex << rd() << '-' << rd();
            path_ = fs::temp_directory_path() / name.str();
            std::error_code ec;
            if (fs::create_directory(path_, ec)) return;
        }
        throw std::runtime_error("unable to create temporary analysis directory");
    }
    ~TempDirectory() { std::error_code ec; fs::remove_all(path_, ec); }
    const fs::path &path() const { return path_; }
private:
    fs::path path_;
};

struct ProcessResult {
    bool launched = false;
    bool executableNotFound = false;
    int exitCode = -1;
    std::string launchError;
};

#ifdef _WIN32
static std::wstring quoteWindowsArg(const std::wstring &arg) {
    if (!arg.empty() && arg.find_first_of(L" \t\n\v\"") == std::wstring::npos)
        return arg;
    std::wstring out;
    out.push_back(L'"');
    std::size_t backslashes = 0;
    for (wchar_t ch : arg) {
        if (ch == L'\\') {
            ++backslashes;
            continue;
        }
        if (ch == L'"') {
            out.append(backslashes * 2U + 1U, L'\\');
            out.push_back(L'"');
            backslashes = 0;
            continue;
        }
        if (backslashes > 0) {
            out.append(backslashes, L'\\');
            backslashes = 0;
        }
        out.push_back(ch);
    }
    if (backslashes > 0)
        out.append(backslashes * 2U, L'\\');
    out.push_back(L'"');
    return out;
}

static ProcessResult runCompilerParse(const fs::path &compilerPath, const fs::path &sourcePath,
                                      const fs::path &stdoutPath, const fs::path &stderrPath) {
    ProcessResult result;
    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(SECURITY_ATTRIBUTES);
    sa.lpSecurityDescriptor = nullptr;
    sa.bInheritHandle = TRUE;

    HANDLE inHandle = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
                                  OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    HANDLE outHandle =
        CreateFileW(stdoutPath.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
                    CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    HANDLE errHandle =
        CreateFileW(stderrPath.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
                    CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (inHandle == INVALID_HANDLE_VALUE || outHandle == INVALID_HANDLE_VALUE ||
        errHandle == INVALID_HANDLE_VALUE) {
        const DWORD err = GetLastError();
        if (inHandle != INVALID_HANDLE_VALUE)
            CloseHandle(inHandle);
        if (outHandle != INVALID_HANDLE_VALUE)
            CloseHandle(outHandle);
        if (errHandle != INVALID_HANDLE_VALUE)
            CloseHandle(errHandle);
        result.launchError =
            "failed to open process stdio handles (Win32 error " + std::to_string(err) + ")";
        return result;
    }

    STARTUPINFOW si{};
    si.cb = sizeof(STARTUPINFOW);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = inHandle;
    si.hStdOutput = outHandle;
    si.hStdError = errHandle;

    PROCESS_INFORMATION pi{};
    std::wstring cmdLine = quoteWindowsArg(compilerPath.wstring()) + L" " +
                           quoteWindowsArg(sourcePath.wstring()) + L" parse";
    const BOOL created = CreateProcessW(nullptr, cmdLine.data(), nullptr, nullptr, TRUE,
                                        CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
    const DWORD createErr = created ? 0 : GetLastError();
    CloseHandle(inHandle);
    CloseHandle(outHandle);
    CloseHandle(errHandle);

    if (!created) {
        result.executableNotFound =
            (createErr == ERROR_FILE_NOT_FOUND || createErr == ERROR_PATH_NOT_FOUND ||
             createErr == ERROR_ACCESS_DENIED || createErr == ERROR_BAD_EXE_FORMAT);
        result.launchError = "CreateProcessW failed with Win32 error " + std::to_string(createErr);
        return result;
    }

    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exitCode = 1;
    if (!GetExitCodeProcess(pi.hProcess, &exitCode))
        exitCode = 1;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    result.launched = true;
    result.exitCode = static_cast<int>(exitCode);
    return result;
}
#else
static ProcessResult runCompilerParse(const fs::path &compilerPath, const fs::path &sourcePath,
                                      const fs::path &stdoutPath, const fs::path &stderrPath) {
    ProcessResult result;
    const int outFd = ::open(stdoutPath.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (outFd < 0) {
        result.launchError =
            std::string("failed to open stdout capture file: ") + std::strerror(errno);
        return result;
    }
    const int errFd = ::open(stderrPath.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (errFd < 0) {
        const int savedErrno = errno;
        ::close(outFd);
        result.launchError =
            std::string("failed to open stderr capture file: ") + std::strerror(savedErrno);
        return result;
    }

    int errPipe[2] = {-1, -1};
    if (::pipe(errPipe) != 0) {
        const int savedErrno = errno;
        ::close(outFd);
        ::close(errFd);
        result.launchError =
            std::string("failed to create exec error pipe: ") + std::strerror(savedErrno);
        return result;
    }
    (void)::fcntl(errPipe[0], F_SETFD, FD_CLOEXEC);
    (void)::fcntl(errPipe[1], F_SETFD, FD_CLOEXEC);

    const std::string compilerStr = compilerPath.string();
    const std::string sourceStr = sourcePath.string();
    const pid_t pid = ::fork();
    if (pid < 0) {
        const int savedErrno = errno;
        ::close(errPipe[0]);
        ::close(errPipe[1]);
        ::close(outFd);
        ::close(errFd);
        result.launchError = std::string("fork failed: ") + std::strerror(savedErrno);
        return result;
    }

    if (pid == 0) {
        ::close(errPipe[0]);
        const int devNull = ::open("/dev/null", O_RDONLY);
        if (devNull >= 0) {
            (void)::dup2(devNull, STDIN_FILENO);
            if (devNull != STDIN_FILENO)
                ::close(devNull);
        }
        (void)::dup2(outFd, STDOUT_FILENO);
        (void)::dup2(errFd, STDERR_FILENO);
        if (outFd != STDOUT_FILENO && outFd != STDERR_FILENO)
            ::close(outFd);
        if (errFd != STDOUT_FILENO && errFd != STDERR_FILENO)
            ::close(errFd);

        std::string arg0 = compilerStr;
        std::string arg1 = sourceStr;
        std::string arg2 = "parse";
        char *argv[] = {arg0.data(), arg1.data(), arg2.data(), nullptr};
        ::execvp(argv[0], argv);
        const int execErrno = errno;
        const ssize_t ignored = ::write(errPipe[1], &execErrno, sizeof(execErrno));
        (void)ignored;
        ::close(errPipe[1]);
        ::_exit(127);
    }

    ::close(errPipe[1]);
    ::close(outFd);
    ::close(errFd);

    int execErrno = 0;
    std::size_t totalRead = 0;
    char *errBuf = reinterpret_cast<char *>(&execErrno);
    while (totalRead < sizeof(execErrno)) {
        const ssize_t n = ::read(errPipe[0], errBuf + totalRead, sizeof(execErrno) - totalRead);
        if (n > 0) {
            totalRead += static_cast<std::size_t>(n);
        } else if (n < 0 && errno == EINTR) {
            continue;
        } else {
            break;
        }
    }
    ::close(errPipe[0]);

    int wstatus = 0;
    while (::waitpid(pid, &wstatus, 0) < 0) {
        if (errno != EINTR) {
            wstatus = 0;
            break;
        }
    }

    if (totalRead == sizeof(execErrno)) {
        result.launched = false;
        result.executableNotFound =
            (execErrno == ENOENT || execErrno == ENOTDIR || execErrno == EACCES);
        result.launchError = std::strerror(execErrno);
        return result;
    }

    result.launched = true;
    if (WIFEXITED(wstatus))
        result.exitCode = WEXITSTATUS(wstatus);
    else if (WIFSIGNALED(wstatus))
        result.exitCode = 128 + WTERMSIG(wstatus);
    else
        result.exitCode = -1;
    return result;
}
#endif

static std::optional<std::string> readBoundedRegularFile(const fs::path &path,
                                                         std::size_t maxBytes) {
    std::error_code ec;
    if (!fs::is_regular_file(path, ec) || ec)
        return std::nullopt;
    const std::uintmax_t size = fs::file_size(path, ec);
    if (ec || size > maxBytes)
        return std::nullopt;

    std::ifstream in(path, std::ios::binary);
    if (!in)
        return std::nullopt;

    std::string out;
    char buffer[8192];
    while (in) {
        const std::size_t remaining = (maxBytes + 1U) - out.size();
        const std::size_t toRead = std::min<std::size_t>(sizeof(buffer), remaining);
        in.read(buffer, static_cast<std::streamsize>(toRead));
        const std::streamsize count = in.gcount();
        if (count > 0)
            out.append(buffer, static_cast<std::size_t>(count));
        if (out.size() > maxBytes)
            return std::nullopt;
    }
    if (in.bad())
        return std::nullopt;
    return out;
}

static std::string readFile(const fs::path &path) {
    return readBoundedRegularFile(path, kMaxFileReadBytes).value_or(std::string());
}

static Json::Array compilerDiagnostics(const std::string &text) {
    Json::Array diagnostics;
    try {
        TempDirectory temp;
        fs::path source = temp.path() / "document.short";
        fs::path stdoutPath = temp.path() / "compiler.out";
        fs::path stderrPath = temp.path() / "compiler.err";
        { std::ofstream out(source, std::ios::binary); out << text; }

        const char *configured = std::getenv("SHORTHAND_COMPILER");
        const std::string compiler = configured && *configured ? configured : "short_hand";
        const ProcessResult run =
            runCompilerParse(fs::path(compiler), source, stdoutPath, stderrPath);
        if (!run.launched) {
            std::string message = "compiler parser rejected document";
            if (run.executableNotFound) {
                message = "ShortHand compiler oracle unavailable; set SHORTHAND_COMPILER to the "
                          "short_hand executable";
            } else if (!run.launchError.empty()) {
                message = "ShortHand compiler launch failed: " + run.launchError;
            }
            diagnostics.emplace_back(Json::Object{{"code", "SHLSP900"},
                                                  {"message", message},
                                                  {"range", makeRange(0, 0, 1)},
                                                  {"severity", 1},
                                                  {"source", "shorthand-lsp"}});
            return diagnostics;
        }
        const std::string errors = readFile(stderrPath);
        if (run.exitCode == 0)
            return diagnostics;

        const auto sourceLines = splitLines(text);
        const std::regex structured(R"((.+?):(\d+):(\d+):\s+(error|warning):\s+\[([^\]]+)\]\s+(.+?)\s+\[range\s+(\d+):(\d+)-(\d+):(\d+)\])");
        auto begin = std::sregex_iterator(errors.begin(), errors.end(), structured);
        auto end = std::sregex_iterator();
        for (auto it = begin; it != end; ++it) {
            const std::smatch &match = *it;
            int beginLine = std::max(1, std::stoi(match[7].str())) - 1;
            int beginByteColumn = std::max(1, std::stoi(match[8].str())) - 1;
            int endLine = std::max(1, std::stoi(match[9].str())) - 1;
            int endByteColumn = std::max(1, std::stoi(match[10].str()));
            int beginColumn = beginByteColumn;
            int endColumn = endByteColumn;
            if (beginLine >= 0 && static_cast<std::size_t>(beginLine) < sourceLines.size())
                beginColumn = byteColumnToUtf16(sourceLines[static_cast<std::size_t>(beginLine)],
                                                static_cast<std::size_t>(beginByteColumn));
            if (endLine >= 0 && static_cast<std::size_t>(endLine) < sourceLines.size())
                endColumn = byteColumnToUtf16(sourceLines[static_cast<std::size_t>(endLine)],
                                              static_cast<std::size_t>(endByteColumn));
            Json range = Json::Object{
                {"end", makePosition(endLine, endColumn)},
                {"start", makePosition(beginLine, beginColumn)}};
            diagnostics.emplace_back(Json::Object{
                {"code", match[5].str()},
                {"message", match[6].str()},
                {"range", std::move(range)},
                {"severity", match[4].str() == "warning" ? 2 : 1},
                {"source", "shorthand-compiler"}});
        }
        if (!diagnostics.empty()) return diagnostics;

        diagnostics.emplace_back(Json::Object{{"code", "SHLSP900"},
                                              {"message", "compiler parser rejected document"},
                                              {"range", makeRange(0, 0, 1)},
                                              {"severity", 1},
                                              {"source", "shorthand-lsp"}});
        return diagnostics;
    } catch (const std::exception &ex) {
        diagnostics.emplace_back(Json::Object{
            {"code", "SHLSP901"},
            {"message", std::string("compiler analysis failed: ") + ex.what()},
            {"range", makeRange(0, 0, 1)},
            {"severity", 1},
            {"source", "shorthand-lsp"}});
        return diagnostics;
    }
}

static std::optional<fs::path> findManifest(fs::path sourcePath) {
    std::error_code ec;
    fs::path current = fs::absolute(sourcePath, ec).parent_path();
    if (ec) return std::nullopt;
    for (int depth = 0; depth < 16 && !current.empty(); ++depth) {
        fs::path candidate = current / "shorthand.package";
        if (fs::is_regular_file(candidate, ec) && !ec) return candidate;
        fs::path parent = current.parent_path();
        if (parent == current) break;
        current = parent;
    }
    return std::nullopt;
}

static bool relativePathIsSafe(const fs::path &path) {
    if (path.empty() || path.is_absolute() || path.has_root_path() || path.has_root_name() ||
        path.has_root_directory())
        return false;
    for (const fs::path &part : path) {
        if (part == "..")
            return false;
    }
    return path.lexically_normal().extension() == ".short";
}

static bool pathWithinRoot(const fs::path &root, const fs::path &candidate) {
    std::error_code ec;
    fs::path relative = fs::relative(candidate, root, ec);
    if (ec || relative.empty())
        return !ec && candidate == root;
    if (relative.is_absolute())
        return false;
    for (const fs::path &part : relative) {
        if (part == "..")
            return false;
    }
    return true;
}

static std::map<std::string, fs::path> loadModuleMap(const fs::path &manifest) {
    std::map<std::string, fs::path> modules;
    const auto content = readBoundedRegularFile(manifest, kMaxManifestBytes);
    if (!content)
        return modules;

    std::istringstream in(*content);
    std::string line;
    std::size_t lineCount = 0;
    const std::regex moduleLine(R"(^\s*module\s+([A-Za-z_][A-Za-z0-9_.]*)\s+([^\s#]+)\s*$)");
    while (std::getline(in, line)) {
        ++lineCount;
        if (lineCount > kMaxManifestLines || line.size() > kMaxManifestLineBytes)
            return {};
        std::smatch match;
        if (!std::regex_match(line, match, moduleLine))
            continue;
        const fs::path relPath(match[2].str());
        if (!relativePathIsSafe(relPath))
            continue;
        modules[match[1].str()] = manifest.parent_path() / relPath.lexically_normal();
    }
    return modules;
}

static std::optional<SourceLocation> importDefinition(const std::string &uri,
                                                       const std::string &text,
                                                       const std::string &word) {
    fs::path sourcePath = uriToPath(uri);
    if (sourcePath.empty()) return std::nullopt;
    auto manifest = findManifest(sourcePath);
    if (!manifest) return std::nullopt;
    std::error_code rootEc;
    const fs::path canonicalRoot = fs::canonical(manifest->parent_path(), rootEc);
    if (rootEc || canonicalRoot.empty())
        return std::nullopt;
    auto modules = loadModuleMap(*manifest);
    const std::regex importLine(R"(^\s*import\s+([A-Za-z_][A-Za-z0-9_.]*)(?:\s+as\s+([A-Za-z_][A-Za-z0-9_]*))?\s*;)");
    for (const auto &line : splitLines(text)) {
        std::smatch match;
        if (!std::regex_search(line, match, importLine)) continue;
        const std::string module = match[1].str();
        const std::string alias = match[2].matched ? match[2].str() : module.substr(module.find_last_of('.') + 1);
        if (word != alias && module.find(word) == std::string::npos) continue;
        auto found = modules.find(module);
        if (found != modules.end()) {
            std::error_code targetEc;
            const fs::path canonicalTarget = fs::canonical(found->second, targetEc);
            if (targetEc || canonicalTarget.empty())
                return std::nullopt;
            if (!pathWithinRoot(canonicalRoot, canonicalTarget))
                return std::nullopt;
            if (canonicalTarget.extension() != ".short")
                return std::nullopt;
            const auto targetText = readBoundedRegularFile(canonicalTarget, kMaxFileReadBytes);
            if (!targetText)
                return std::nullopt;
            const auto targetLines = splitLines(*targetText);
            const std::string marker = "module " + module;
            for (std::size_t lineIndex = 0; lineIndex < targetLines.size(); ++lineIndex) {
                std::size_t markerColumn = targetLines[lineIndex].find(marker);
                if (markerColumn == std::string::npos) continue;
                std::size_t nameColumn = markerColumn + std::string("module ").size();
                return SourceLocation{
                    pathToUri(canonicalTarget), static_cast<int>(lineIndex),
                    byteColumnToUtf16(targetLines[lineIndex], nameColumn),
                    byteColumnToUtf16(targetLines[lineIndex], nameColumn + module.size())};
            }
            return SourceLocation{pathToUri(canonicalTarget), 0, 0, 0};
        }
    }
    return std::nullopt;
}

static std::optional<SourceLocation> localDefinition(const std::string &uri,
                                                      const std::string &text,
                                                      const std::string &word) {
    if (word.empty()) return std::nullopt;
    const auto lines = splitLines(text);
    const std::regex declaration(R"((?:^|[^A-Za-z0-9_])(?:def\s+)?(?:int|float|double|string|bool|void|tensor|model)\s+([A-Za-z_][A-Za-z0-9_]*))");
    for (std::size_t i = 0; i < lines.size(); ++i) {
        auto begin = std::sregex_iterator(lines[i].begin(), lines[i].end(), declaration);
        auto end = std::sregex_iterator();
        for (auto it = begin; it != end; ++it) {
            const std::smatch &match = *it;
            if (match[1].str() != word) continue;
            std::size_t column = lines[i].find(word, static_cast<std::size_t>(match.position(0)));
            return SourceLocation{uri, static_cast<int>(i), byteColumnToUtf16(lines[i], column),
                                  byteColumnToUtf16(lines[i], column + word.size())};
        }
    }
    return std::nullopt;
}

static Json::Array documentSymbols(const std::string &text) {
    Json::Array symbols;
    const auto lines = splitLines(text);
    const std::regex functionDecl(R"(\bdef\s+(?:int|float|double|string|bool|void)\s+([A-Za-z_][A-Za-z0-9_]*))");
    const std::regex valueDecl(R"(\b(?:int|float|double|string|bool|void|tensor|model)\s+([A-Za-z_][A-Za-z0-9_]*))");
    const std::regex moduleDecl(R"(^\s*(?:package|module)\s+([A-Za-z_][A-Za-z0-9_.]*))");
    for (std::size_t i = 0; i < lines.size(); ++i) {
        std::smatch match;
        int kind = 13;
        std::string name;
        if (std::regex_search(lines[i], match, functionDecl)) { name = match[1].str(); kind = 12; }
        else if (std::regex_search(lines[i], match, moduleDecl)) { name = match[1].str(); kind = 2; }
        else if (std::regex_search(lines[i], match, valueDecl)) { name = match[1].str(); kind = 13; }
        else continue;
        std::size_t column = lines[i].find(name);
        Json range = makeRange(static_cast<int>(i), byteColumnToUtf16(lines[i], column),
                               byteColumnToUtf16(lines[i], column + name.size()));
        symbols.emplace_back(Json::Object{{"kind", kind}, {"name", name}, {"range", range}, {"selectionRange", range}});
    }
    return symbols;
}

static Json::Array completions(const std::string &text) {
    static const std::array<const char *, 35> keywords = {
        "package", "module", "import", "as", "def", "int", "float", "string", "bool",
        "tensor", "model", "infer", "print", "if", "else", "while", "return", "greenai_contract",
        "greenai_measure", "certification_profile", "certification", "functional_unit", "workload", "boundary",
        "measurement_plan", "ai_lifecycle", "rag_pipeline", "token_budget", "model_routing",
        "guardrails", "true", "false", "cpu", "gpu", "auto"};
    std::set<std::string> labels;
    for (const char *keyword : keywords) labels.insert(keyword);
    const std::regex identifier(R"([A-Za-z_][A-Za-z0-9_]*)");
    for (auto it = std::sregex_iterator(text.begin(), text.end(), identifier); it != std::sregex_iterator(); ++it)
        labels.insert(it->str());
    Json::Array items;
    for (const auto &label : labels) items.emplace_back(Json::Object{{"kind", 14}, {"label", label}});
    return items;
}

class Server {
public:
    int run(std::istream &in, std::ostream &out, std::ostream &err) {
        out_ = &out;
        err_ = &err;
        while (!exitRequested_) {
            std::string body;
            ReadResult read = readMessage(in, body);
            if (read == ReadResult::End) break;
            if (read == ReadResult::Fatal) return 2;

            std::string parseError;
            auto parsed = parseJson(body, parseError);
            if (!parsed || !parsed->asObject()) {
                sendError(nullptr, -32700, "Parse error");
                continue;
            }
            handle(*parsed);
        }
        return shutdownRequested_ ? 0 : 1;
    }

private:
    enum class ReadResult { Ok, End, Fatal };
    std::ostream *out_ = nullptr;
    std::ostream *err_ = nullptr;
    std::unordered_map<std::string, Document> documents_;
    std::set<std::string> cancelled_;
    bool initialized_ = false;
    bool shutdownRequested_ = false;
    bool exitRequested_ = false;

    ReadResult readMessage(std::istream &in, std::string &body) {
        std::string line;
        std::optional<std::size_t> contentLength;
        bool sawHeader = false;
        while (std::getline(in, line)) {
            sawHeader = true;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty()) break;
            const std::string prefix = "Content-Length:";
            if (line.rfind(prefix, 0) == 0) {
                if (contentLength) { *err_ << "error: duplicate Content-Length header\n"; return ReadResult::Fatal; }
                std::string value = line.substr(prefix.size());
                value.erase(0, value.find_first_not_of(" \t"));
                if (value.empty() || value.find_first_not_of("0123456789") != std::string::npos) {
                    *err_ << "error: invalid Content-Length header\n"; return ReadResult::Fatal;
                }
                try {
                    unsigned long long parsed = std::stoull(value);
                    if (parsed == 0 || parsed > kMaxMessageBytes) {
                        *err_ << "error: Content-Length exceeds bounded LSP message size\n"; return ReadResult::Fatal;
                    }
                    contentLength = static_cast<std::size_t>(parsed);
                } catch (...) {
                    *err_ << "error: invalid Content-Length header\n"; return ReadResult::Fatal;
                }
            }
        }
        if (!sawHeader && in.eof()) return ReadResult::End;
        if (!contentLength) { *err_ << "error: missing Content-Length header\n"; return ReadResult::Fatal; }
        body.assign(*contentLength, '\0');
        in.read(body.data(), static_cast<std::streamsize>(*contentLength));
        if (static_cast<std::size_t>(in.gcount()) != *contentLength) {
            *err_ << "error: truncated LSP message body\n"; return ReadResult::Fatal;
        }
        return ReadResult::Ok;
    }

    void send(const Json &message) {
        const std::string body = message.dump();
        *out_ << "Content-Length: " << body.size() << "\r\n\r\n" << body;
        out_->flush();
    }

    void sendResult(const Json *id, Json result) {
        send(Json::Object{{"id", id ? *id : Json(nullptr)}, {"jsonrpc", "2.0"}, {"result", std::move(result)}});
    }

    void sendError(const Json *id, int code, const std::string &message) {
        send(Json::Object{{"error", Json::Object{{"code", code}, {"message", message}}},
                          {"id", id ? *id : Json(nullptr)}, {"jsonrpc", "2.0"}});
    }

    void publishDiagnostics(const std::string &uri, const Document &document) {
        send(Json::Object{{"jsonrpc", "2.0"}, {"method", "textDocument/publishDiagnostics"},
                          {"params", Json::Object{{"diagnostics", compilerDiagnostics(document.text)},
                                                   {"uri", uri}, {"version", document.version}}}});
    }

    void handle(const Json &request) {
        const Json *id = request.get("id");
        const auto method = request.getString("method");
        if (!method) { if (id) sendError(id, -32600, "Invalid Request"); return; }

        if (*method == "$/cancelRequest") {
            const Json *params = request.get("params");
            const Json *cancelId = params ? params->get("id") : nullptr;
            const std::string key = idKey(cancelId);
            if (!key.empty()) cancelled_.insert(key);
            return;
        }

        const std::string key = idKey(id);
        if (!key.empty() && cancelled_.erase(key) != 0) {
            sendError(id, kRequestCancelled, "Request cancelled");
            return;
        }

        if (*method == "initialize") {
            initialized_ = true;
            Json::Object capabilities{
                {"completionProvider", Json::Object{{"resolveProvider", false}, {"triggerCharacters", Json::Array{Json(".")}}}},
                {"definitionProvider", true},
                {"documentSymbolProvider", true},
                {"hoverProvider", true},
                {"positionEncoding", "utf-16"},
                {"textDocumentSync", 1}};
            sendResult(id, Json::Object{{"capabilities", std::move(capabilities)},
                                        {"serverInfo", Json::Object{{"name", "shorthand-lsp"}, {"version", "0.1.0"}}}});
            return;
        }
        if (*method == "initialized") return;
        if (*method == "shutdown") { shutdownRequested_ = true; sendResult(id, Json(nullptr)); return; }
        if (*method == "exit") { exitRequested_ = true; return; }
        if (!initialized_) { if (id) sendError(id, -32002, "Server not initialized"); return; }
        if (shutdownRequested_) { if (id) sendError(id, -32600, "Server is shutting down"); return; }

        if (*method == "textDocument/didOpen") {
            const Json *params = request.get("params");
            const Json *doc = params ? params->get("textDocument") : nullptr;
            auto uri = doc ? doc->getString("uri") : std::nullopt;
            auto text = doc ? doc->getString("text") : std::nullopt;
            auto version = doc ? doc->getInteger("version") : std::nullopt;
            if (!uri || !text) return;
            Document document{*text, version.value_or(0)};
            documents_[*uri] = document;
            publishDiagnostics(*uri, document);
            return;
        }
        if (*method == "textDocument/didChange") {
            auto uri = requestUri(request);
            const Json *params = request.get("params");
            const Json *changes = params ? params->get("contentChanges") : nullptr;
            if (!uri || !changes || !changes->asArray() || changes->asArray()->empty()) return;
            const Json &last = changes->asArray()->back();
            auto text = last.getString("text");
            if (!text) return;
            auto found = documents_.find(*uri);
            if (found == documents_.end()) return;
            found->second.text = *text;
            const Json *doc = params->get("textDocument");
            if (doc) found->second.version = doc->getInteger("version").value_or(found->second.version + 1);
            publishDiagnostics(*uri, found->second);
            return;
        }
        if (*method == "textDocument/didClose") {
            auto uri = requestUri(request);
            if (!uri) return;
            documents_.erase(*uri);
            send(Json::Object{{"jsonrpc", "2.0"}, {"method", "textDocument/publishDiagnostics"},
                              {"params", Json::Object{{"diagnostics", Json::Array{}}, {"uri", *uri}}}});
            return;
        }

        auto uri = requestUri(request);
        if (!uri) { if (id) sendError(id, -32602, "Missing textDocument URI"); return; }
        auto found = documents_.find(*uri);
        if (found == documents_.end()) { if (id) sendError(id, -32602, "Document is not open"); return; }

        if (*method == "textDocument/completion") {
            sendResult(id, completions(found->second.text));
            return;
        }
        if (*method == "textDocument/documentSymbol") {
            sendResult(id, documentSymbols(found->second.text));
            return;
        }
        if (*method == "textDocument/hover") {
            auto position = requestPosition(request);
            if (!position) { sendError(id, -32602, "Missing position"); return; }
            std::string word = wordAt(found->second.text, *position);
            if (word.empty()) { sendResult(id, Json(nullptr)); return; }
            static const std::set<std::string> keywords = {"package","module","import","as","def","int","float","string","bool","tensor","model","infer","print","if","else","while","return","greenai_contract","greenai_measure","certification_profile","certification","functional_unit","workload","boundary","measurement_plan","ai_lifecycle","rag_pipeline","token_budget","model_routing","guardrails"};
            std::string value = keywords.count(word) ? "`" + word + "` - ShortHand language keyword"
                                                     : "`" + word + "` - ShortHand source symbol";
            sendResult(id, Json::Object{{"contents", Json::Object{{"kind", "markdown"}, {"value", value}}}});
            return;
        }
        if (*method == "textDocument/definition") {
            auto position = requestPosition(request);
            if (!position) { sendError(id, -32602, "Missing position"); return; }
            std::string word = wordAt(found->second.text, *position);
            auto imported = importDefinition(*uri, found->second.text, word);
            if (imported) { sendResult(id, makeLocation(*imported)); return; }
            auto local = localDefinition(*uri, found->second.text, word);
            if (local) { sendResult(id, makeLocation(*local)); return; }
            sendResult(id, Json(nullptr));
            return;
        }

        if (id) sendError(id, -32601, "Method not found");
    }
};

} // namespace shorthand::lsp

int main() {
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    shorthand::lsp::Server server;
    return server.run(std::cin, std::cout, std::cerr);
}

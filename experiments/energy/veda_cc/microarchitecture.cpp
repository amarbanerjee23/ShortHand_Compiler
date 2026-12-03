// An in-order trace model. One tick per instruction; blocking loads, finite
// FIFO store buffer, write-allocate direct-mapped data cache, 64-byte lines.
// Deliberately excludes instruction latency, coherence, speculative execution
// and hardware-specific power. See README for the meaning of ticks.
#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <deque>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

using Count = std::uint64_t;
struct Store {
    Count line, ready;
};
struct Model {
    std::vector<Count> tags;
    const size_t capacity;
    const Count miss_latency;
    Count ticks = 0, misses = 0, backpressure = 0;
    std::deque<Store> pending;
    Model(size_t sets, size_t slots, Count latency)
        : tags(sets, std::numeric_limits<Count>::max()), capacity(slots), miss_latency(latency) {}
    void retire() {
        while (!pending.empty() && pending.front().ready <= ticks)
            pending.pop_front();
    }
    void access(Count line, bool store) {
        retire();
        if (store && pending.size() == capacity) {
            const Count stall = pending.front().ready - ticks;
            ticks += stall;
            backpressure += stall;
            retire();
        }
        Count &tag = tags[line % tags.size()];
        const bool miss = tag != line;
        tag = line;
        misses += miss;
        Count latency = miss ? miss_latency : 1;
        if (store) {
            Count ready = ticks + latency;
            if (!pending.empty())
                ready = std::max(ready, pending.back().ready);
            pending.push_back({line, ready});
        } else {
            for (const auto &s : pending)
                if (s.line == line)
                    ticks = std::max(ticks, s.ready);
            ticks += latency;
        }
    }
    Count drained() const {
        return pending.empty() ? ticks : std::max(ticks, pending.back().ready);
    }
};

Count number(std::string_view token, int base) {
    Count value = 0;
    auto result = std::from_chars(token.data(), token.data() + token.size(), value, base);
    if (result.ec != std::errc{} || result.ptr != token.data() + token.size())
        throw std::invalid_argument("malformed trace number");
    return value;
}
int main() {
    try {
        Model compact(256, 2, 24), wide(1024, 8, 64);
        Count instructions = 0, accesses = 0;
        std::string str;
        while (std::getline(std::cin, str)) {
            std::string_view s(str);
            auto first = s.find_first_not_of(' ');
            if (first == s.npos || s.substr(first, 2) == "==")
                continue;
            s.remove_prefix(first);
            const char kind = s.front();
            if (s.size() < 4 || s[1] != ' ' || std::string_view("ILSM").find(kind) == s.npos)
                throw std::invalid_argument("unexpected Lackey record");
            const auto address_start = s.find_first_not_of(' ', 1);
            if (address_start == s.npos)
                throw std::invalid_argument("missing address");
            s.remove_prefix(address_start);
            const auto comma = s.find(',');
            if (comma == s.npos)
                throw std::invalid_argument("missing reference size");
            Count addr = number(s.substr(0, comma), 16), bytes = number(s.substr(comma + 1), 10);
            if (!bytes || bytes > 65536 || addr > std::numeric_limits<Count>::max() - (bytes - 1))
                throw std::invalid_argument("invalid reference range");
            if (kind == 'I') {
                ++instructions;
                ++compact.ticks;
                ++wide.ticks;
                continue;
            }
            if (!instructions)
                throw std::invalid_argument("missing instruction");
            ++accesses;
            for (auto *m : {&compact, &wide}) {
                auto lines = [&](bool store) {
                    for (Count l = addr / 64; l <= (addr + bytes - 1) / 64; ++l)
                        m->access(l, store);
                };
                if (kind != 'S')
                    lines(false);
                if (kind != 'L')
                    lines(true);
            }
        }
        if (!instructions || !std::cin.eof())
            throw std::invalid_argument("incomplete trace");
        std::cout << "{\"instructions\":" << instructions << ",\"data_references\":" << accesses;
        auto emit = [](const char *name, const Model &m) {
            std::cout << ",\"" << name << "\":{\"ticks\":" << m.drained()
                      << ",\"data_misses\":" << m.misses
                      << ",\"store_buffer_stalls\":" << m.backpressure << "}";
        };
        emit("compact", compact);
        emit("wide", wide);
        std::cout << "}\n";
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 2;
    }
}

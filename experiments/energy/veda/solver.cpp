// Exact extrema for a shared nonnegative linear event-cost model.
// Each invocation solves one side of one comparison. See README.md for proof.
#include <gmpxx.h>
#include <algorithm>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

using Q = mpq_class;

struct Term {
    Q candidate, baseline, low, high;
};

Q read_unsigned() {
    std::string s;
    if (!(std::cin >> s) || s.empty() || s.find_first_not_of("0123456789/") != s.npos)
        throw std::invalid_argument("expected an unsigned rational");
    Q q(s, 10);
    if (q.get_den() == 0) throw std::invalid_argument("zero rational denominator");
    q.canonicalize();
    return q;
}

void emit(const Q& ratio, const std::vector<Q>& weights) {
    std::cout << ratio;
    for (const auto& w : weights) std::cout << ' ' << w;
    std::cout << '\n';
}

// For the unrestricted cone, each finite ratio is a baseline-weighted
// average of per-coordinate ratios. A baseline-zero coordinate can add
// arbitrarily much to the numerator while another coordinate supplies B>0.
void cone(const std::vector<Term>& terms, bool maximize) {
    int best = -1;
    bool unbounded = false;
    Q ratio = 0;
    for (size_t i = 0; i < terms.size(); ++i) {
        const auto& t = terms[i];
        if (t.baseline == 0) {
            unbounded |= t.candidate > 0;
            continue;
        }
        Q r = t.candidate / t.baseline;
        if (best < 0 || (maximize ? r > ratio : r < ratio)) {
            best = static_cast<int>(i);
            ratio = r;
        }
    }
    if (best < 0) throw std::invalid_argument("no positive baseline in cone");
    if (maximize && unbounded) {
        std::cout << "unbounded\n";
        return;
    }
    std::vector<Q> weights(terms.size(), 0);
    weights[best] = 1;
    emit(ratio, weights);
}

// The best vertex uses upper weights on a prefix ordered by a_i/b_i.
// Sweep those n+1 vertices, retaining the best exact ratio and its witness.
void box(const std::vector<Term>& terms, bool maximize, Q numerator, Q denominator) {
    std::vector<size_t> order(terms.size());
    std::iota(order.begin(), order.end(), 0);
    for (const auto& t : terms) {
        numerator += t.low * t.candidate;
        denominator += t.low * t.baseline;
    }
    if (denominator <= 0 || numerator < 0)
        throw std::invalid_argument("model includes undefined or negative energy");
    std::stable_sort(order.begin(), order.end(), [&](size_t i, size_t j) {
        const auto& a = terms[i];
        const auto& b = terms[j];
        // Treat 0/0 as zero for sorting; that coordinate has no effect.
        bool ai = a.baseline == 0 && a.candidate > 0;
        bool bi = b.baseline == 0 && b.candidate > 0;
        if (ai != bi) return maximize ? ai : bi;
        Q left = a.candidate * (b.baseline == 0 ? Q(1) : b.baseline);
        Q right = b.candidate * (a.baseline == 0 ? Q(1) : a.baseline);
        return maximize ? left > right : left < right;
    });
    Q best = numerator / denominator;
    size_t prefix = 0;
    for (size_t k = 0; k < order.size(); ++k) {
        const auto& t = terms[order[k]];
        numerator += (t.high - t.low) * t.candidate;
        denominator += (t.high - t.low) * t.baseline;
        Q ratio = numerator / denominator;
        if (maximize ? ratio > best : ratio < best) {
            best = ratio;
            prefix = k + 1;
        }
    }
    std::vector<Q> weights(terms.size());
    for (size_t k = 0; k < order.size(); ++k) {
        auto i = order[k];
        weights[i] = k < prefix ? terms[i].high : terms[i].low;
    }
    emit(best, weights);
}

int main(int argc, char** argv) {
    try {
        if (argc != 3) throw std::invalid_argument("usage: solver cone|box min|max");
        std::string mode = argv[1], direction = argv[2];
        if ((direction != "min" && direction != "max") || (mode != "cone" && mode != "box"))
            throw std::invalid_argument("unknown solve mode");
        bool maximize = direction == "max";
        size_t n;
        if (!(std::cin >> n) || n == 0 || n > 512) throw std::invalid_argument("invalid dimension");
        Q candidate_error = read_unsigned(), baseline_error = read_unsigned();
        std::vector<Term> terms;
        for (size_t i = 0; i < n; ++i) {
            Term t{read_unsigned(), read_unsigned(), read_unsigned(), read_unsigned()};
            if (t.low > t.high) throw std::invalid_argument("reversed coefficient bounds");
            terms.push_back(t);
        }
        std::string extra;
        if (std::cin >> extra) throw std::invalid_argument("trailing input");
        if (mode == "cone") {
            if (candidate_error != 0 || baseline_error != 0)
                throw std::invalid_argument("cone does not support absolute residuals");
            cone(terms, maximize);
        } else {
            box(terms, maximize, maximize ? candidate_error : -candidate_error,
                maximize ? -baseline_error : baseline_error);
        }
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 2;
    }
}

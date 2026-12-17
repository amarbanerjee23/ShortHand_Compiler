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

Q read_signed() {
    std::string s;
    if (!(std::cin >> s) || s.empty())
        throw std::invalid_argument("expected a signed rational");
    size_t start = (s[0] == '-') ? 1 : 0;
    if (start >= s.size() || s.find_first_not_of("0123456789/", start) != s.npos)
        throw std::invalid_argument("expected a signed rational");
    Q q(s, 10);
    if (q.get_den() == 0) throw std::invalid_argument("zero rational denominator");
    q.canonicalize();
    return q;
}

// Maximize or minimize (a^T w + alpha) / (b^T w + beta) subject to C w <= d, w >= 0
// using Charnes-Cooper homogenization y = t * w, t >= 0, b^T y + beta * t = 1,
// C y - d t + s = 0, s >= 0, solved via exact mpq_class Two-Phase Bland's-Rule Simplex.
void polytope(bool maximize) {
    size_t n = 0, m = 0;
    if (!(std::cin >> n >> m) || n == 0 || n > 64 || m == 0 || m > 256)
        throw std::invalid_argument("invalid polytope dimensions");

    Q alpha = read_signed();
    Q beta = read_signed();
    if (beta < 0) throw std::invalid_argument("polytope requires nonnegative beta");

    std::vector<Q> a(n), b(n);
    for (size_t j = 0; j < n; ++j) a[j] = read_signed();
    bool has_pos_denom = (beta > 0);
    for (size_t j = 0; j < n; ++j) {
        b[j] = read_signed();
        if (b[j] < 0) throw std::invalid_argument("polytope requires nonnegative denominator weights");
        if (b[j] > 0) has_pos_denom = true;
    }
    if (!has_pos_denom) throw std::invalid_argument("polytope denominator is identically zero");

    std::vector<std::vector<Q>> C(m, std::vector<Q>(n));
    std::vector<Q> d(m);
    for (size_t r = 0; r < m; ++r) {
        for (size_t j = 0; j < n; ++j) C[r][j] = read_signed();
        d[r] = read_signed();
    }
    std::string extra;
    if (std::cin >> extra) throw std::invalid_argument("trailing input");

    // Columns: [y_0..y_{n-1}, t, s_0..s_{m-1}, u_0] plus RHS column at index `rhs_col`.
    const size_t num_rows = m + 1;
    const size_t t_col = n;
    const size_t slack_base = n + 1;
    const size_t art_col = n + 1 + m;
    const size_t num_vars = art_col + 1;
    const size_t rhs_col = num_vars;

    std::vector<std::vector<Q>> T(num_rows, std::vector<Q>(num_vars + 1, Q(0)));
    for (size_t r = 0; r < m; ++r) {
        for (size_t j = 0; j < n; ++j) T[r][j] = C[r][j];
        T[r][t_col] = -d[r];
        T[r][slack_base + r] = Q(1);
        T[r][rhs_col] = Q(0);
    }
    for (size_t j = 0; j < n; ++j) T[m][j] = b[j];
    T[m][t_col] = beta;
    T[m][art_col] = Q(1);
    T[m][rhs_col] = Q(1);

    std::vector<size_t> basis(num_rows);
    for (size_t r = 0; r < m; ++r) basis[r] = slack_base + r;
    basis[m] = art_col;

    auto pivot_op = [&](size_t pr, size_t pc) {
        Q piv = T[pr][pc];
        if (piv == 0) throw std::logic_error("zero pivot");
        for (size_t c = 0; c <= rhs_col; ++c) T[pr][c] /= piv;
        for (size_t r = 0; r < num_rows; ++r) {
            if (r == pr || T[r][pc] == 0) continue;
            Q factor = T[r][pc];
            for (size_t c = 0; c <= rhs_col; ++c) T[r][c] -= factor * T[pr][c];
        }
        basis[pr] = pc;
    };

    auto run_simplex = [&](const std::vector<Q>& obj, bool allow_art_enter) {
        constexpr int kMaxIter = 20000;
        for (int iter = 0; iter < kMaxIter; ++iter) {
            // Compute reduced costs r_c = obj[c] - sum_r obj[basis[r]] * T[r][c]
            // Bland's rule: pick smallest column index with reduced cost > 0.
            size_t enter = rhs_col;
            size_t max_col = allow_art_enter ? num_vars : art_col;
            for (size_t c = 0; c < max_col; ++c) {
                Q zc = Q(0);
                for (size_t r = 0; r < num_rows; ++r) zc += obj[basis[r]] * T[r][c];
                if (obj[c] > zc) {
                    enter = c;
                    break;
                }
            }
            if (enter == rhs_col) return; // optimal

            size_t leave = num_rows;
            Q min_ratio = 0;
            for (size_t r = 0; r < num_rows; ++r) {
                if (T[r][enter] <= 0) continue;
                Q ratio = T[r][rhs_col] / T[r][enter];
                if (leave == num_rows || ratio < min_ratio ||
                    (ratio == min_ratio && basis[r] < basis[leave])) {
                    leave = r;
                    min_ratio = ratio;
                }
            }
            if (leave == num_rows)
                throw std::invalid_argument("unbounded ratio or zero denominator in polytope");
            pivot_op(leave, enter);
        }
        throw std::runtime_error("simplex iteration limit exceeded");
    };

    // Phase 1: maximize -u_0.
    std::vector<Q> p1_obj(num_vars, Q(0));
    p1_obj[art_col] = Q(-1);
    run_simplex(p1_obj, true);

    for (size_t r = 0; r < num_rows; ++r) {
        if (basis[r] == art_col) {
            if (T[r][rhs_col] != 0)
                throw std::invalid_argument("infeasible polytope or nonpositive denominator");
            size_t swap_col = art_col;
            for (size_t c = 0; c < art_col; ++c) {
                if (T[r][c] != 0) {
                    swap_col = c;
                    break;
                }
            }
            if (swap_col == art_col)
                throw std::invalid_argument("degenerate artificial basis row cannot be eliminated");
            pivot_op(r, swap_col);
            break;
        }
    }

    // Phase 2: maximize c_eff^T z where c_eff = (a, alpha) for max, (-a, -alpha) for min.
    std::vector<Q> p2_obj(num_vars, Q(0));
    Q sign = maximize ? Q(1) : Q(-1);
    for (size_t j = 0; j < n; ++j) p2_obj[j] = sign * a[j];
    p2_obj[t_col] = sign * alpha;
    run_simplex(p2_obj, false);

    std::vector<Q> z_opt(num_vars, Q(0));
    for (size_t r = 0; r < num_rows; ++r) z_opt[basis[r]] = T[r][rhs_col];

    Q t_star = z_opt[t_col];
    if (t_star <= 0)
        throw std::invalid_argument("polytope optimal solution has nonpositive homogenizing variable");

    std::vector<Q> w(n);
    for (size_t j = 0; j < n; ++j) w[j] = z_opt[j] / t_star;

    // Extract dual vector p^T = c_B^T B^{-1} directly from columns [slack_base .. art_col] of T.
    std::vector<Q> p_dual(num_rows, Q(0));
    for (size_t i = 0; i < num_rows; ++i) {
        size_t inv_col = slack_base + i;
        Q acc = Q(0);
        for (size_t r = 0; r < num_rows; ++r) acc += p2_obj[basis[r]] * T[r][inv_col];
        p_dual[i] = acc;
    }

    std::vector<Q> lambda(m);
    for (size_t r = 0; r < m; ++r) lambda[r] = p_dual[r];
    Q mu = maximize ? p_dual[m] : -p_dual[m];

    // Internal primal-dual certificate self-verification before output.
    Q num_val = alpha;
    Q den_val = beta;
    for (size_t j = 0; j < n; ++j) {
        if (w[j] < 0) throw std::logic_error("primal negative w");
        num_val += a[j] * w[j];
        den_val += b[j] * w[j];
    }
    if (den_val <= 0) throw std::invalid_argument("polytope optimal denominator nonpositive");
    Q primal_ratio = num_val / den_val;

    for (size_t r = 0; r < m; ++r) {
        Q lhs = Q(0);
        for (size_t j = 0; j < n; ++j) lhs += C[r][j] * w[j];
        if (lhs > d[r]) throw std::logic_error("primal C w <= d violated");
        if (lambda[r] < 0) throw std::logic_error("dual negative lambda");
    }

    if (maximize) {
        for (size_t j = 0; j < n; ++j) {
            Q lhs = mu * b[j];
            for (size_t r = 0; r < m; ++r) lhs += C[r][j] * lambda[r];
            if (lhs < a[j]) throw std::logic_error("dual max structural constraint violated");
        }
        Q t_lhs = mu * beta;
        for (size_t r = 0; r < m; ++r) t_lhs -= d[r] * lambda[r];
        if (t_lhs < alpha) throw std::logic_error("dual max homogenization constraint violated");
    } else {
        for (size_t j = 0; j < n; ++j) {
            Q lhs = mu * b[j];
            for (size_t r = 0; r < m; ++r) lhs -= C[r][j] * lambda[r];
            if (lhs > a[j]) throw std::logic_error("dual min structural constraint violated");
        }
        Q t_lhs = mu * beta;
        for (size_t r = 0; r < m; ++r) t_lhs += d[r] * lambda[r];
        if (t_lhs > alpha) throw std::logic_error("dual min homogenization constraint violated");
    }
    if (primal_ratio != mu) throw std::logic_error("strong duality gap detected");

    std::cout << primal_ratio;
    for (const auto& wi : w) std::cout << ' ' << wi;
    std::cout << ' ' << mu;
    for (const auto& lr : lambda) std::cout << ' ' << lr;
    std::cout << '\n';
}

int main(int argc, char** argv) {
    try {
        if (argc != 3) throw std::invalid_argument("usage: solver cone|box|polytope min|max");
        std::string mode = argv[1], direction = argv[2];
        if ((direction != "min" && direction != "max") ||
            (mode != "cone" && mode != "box" && mode != "polytope"))
            throw std::invalid_argument("unknown solve mode");
        bool maximize = direction == "max";
        if (mode == "polytope") {
            polytope(maximize);
            return 0;
        }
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

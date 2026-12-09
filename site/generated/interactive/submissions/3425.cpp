#include <bits/stdc++.h>
using namespace std;

namespace {

constexpr uint32_t MAX_N = 1000000000u;
constexpr uint32_t LO_BITS = 15;
constexpr uint32_t LO_MOD = 1u << LO_BITS;
constexpr uint32_t LO_MASK = LO_MOD - 1;
constexpr uint32_t H_MAX = MAX_N >> LO_BITS;  // 30517
constexpr uint32_t L_MAX = MAX_N & LO_MASK;   // 18944

constexpr uint64_t EXPLICIT_LIMIT = 200000ULL;
constexpr int SAMPLE_SIZE = 4096;

uint8_t pc[LO_MOD];
double cost_tbl[SAMPLE_SIZE + 1];
double xlogx_tbl[SAMPLE_SIZE + 1];
mt19937_64 rng(0x9e3779b97f4a7c15ULL);

void init_tables() {
    pc[0] = 0;
    for (uint32_t i = 1; i < LO_MOD; ++i) {
        pc[i] = static_cast<uint8_t>(pc[i >> 1] + (i & 1u));
    }
    cost_tbl[0] = 0.0;
    cost_tbl[1] = 0.0;
    cost_tbl[2] = 1.0;
    for (int w = 3; w <= 10; ++w) {
        cost_tbl[w] = 1.0 + 0.03 * (w - 2);
    }
    for (int w = 11; w <= SAMPLE_SIZE; ++w) {
        cost_tbl[w] = 1.24 + 0.30 * log2(static_cast<double>(w) / 10.0);
    }
    xlogx_tbl[0] = 0.0;
    for (int w = 1; w <= SAMPLE_SIZE; ++w) {
        xlogx_tbl[w] = static_cast<double>(w) * log2(static_cast<double>(w));
    }
}

struct Key {
    uint64_t lo = 0;
    uint64_t hi = 0;
    bool operator==(const Key& o) const { return lo == o.lo && hi == o.hi; }
    bool operator<(const Key& o) const { return (lo != o.lo) ? (lo < o.lo) : (hi < o.hi); }
};

inline uint64_t splitmix64(uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

inline uint64_t hash_key(const Key& k) {
    return splitmix64(k.lo ^ splitmix64(k.hi + 0x517cc1b727220a95ULL));
}

inline void set_nibble(Key& k, int idx, uint64_t val) {
    if (idx < 16) {
        k.lo |= (val << (4 * idx));
    } else {
        k.hi |= (val << (4 * (idx - 16)));
    }
}

void run_mitm(
    const vector<uint32_t>& X,
    const vector<int>& C,
    uint64_t& total_count,
    uint32_t& min_n,
    bool& explicit_mode,
    vector<uint32_t>& cand,
    vector<uint32_t>& samples
) {
    int K_all = static_cast<int>(X.size());
    int start_j = max(0, K_all - 32);
    int K = K_all - start_j;

    vector<uint32_t> xjL(K), xjH(K);
    vector<int> c_sub(K);
    for (int i = 0; i < K; ++i) {
        xjL[i] = X[start_j + i] & LO_MASK;
        xjH[i] = X[start_j + i] >> LO_BITS;
        c_sub[i] = C[start_j + i];
    }

    vector<uint32_t> splits = {0u, 1u, L_MAX + 1u, LO_MOD};
    splits.reserve(K + 4);
    for (int i = 0; i < K; ++i) {
        splits.push_back(xjL[i]);
    }
    sort(splits.begin(), splits.end());
    splits.erase(unique(splits.begin(), splits.end()), splits.end());
    int num_iv = static_cast<int>(splits.size()) - 1;

    struct Entry {
        Key key;
        uint16_t start = 0;
        uint16_t cnt = 0;
    };
    struct Match {
        uint32_t nH;
        uint16_t iv;
        uint16_t start;
        uint16_t cnt;
        uint64_t pref_end;
    };

    vector<vector<uint16_t>> iv_nL(num_iv);
    vector<Match> matches;
    total_count = 0;
    min_n = UINT32_MAX;

    uint32_t xH_plus_b[32];
    for (int t = 0; t < num_iv; ++t) {
        uint32_t lo = splits[t];
        uint32_t hi = splits[t + 1];
        for (int i = 0; i < K; ++i) {
            uint32_t b = (lo < xjL[i]) ? 1u : 0u;
            xH_plus_b[i] = xjH[i] + b;
        }
        uint32_t h_lo = max((lo == 0u ? 1u : 0u), xH_plus_b[K - 1]);
        uint32_t h_hi = (lo > L_MAX) ? (H_MAX - 1u) : H_MAX;
        if (h_lo > h_hi) continue;

        vector<pair<Key, uint16_t>> items;
        items.reserve(hi - lo);
        for (uint32_t nL = lo; nL < hi; ++nL) {
            Key key;
            for (int i = 0; i < K; ++i) {
                uint32_t val = pc[(nL - xjL[i]) & LO_MASK];
                set_nibble(key, i, val);
            }
            items.push_back({key, static_cast<uint16_t>(nL)});
        }
        sort(items.begin(), items.end());

        iv_nL[t].resize(items.size());
        for (size_t i = 0; i < items.size(); ++i) {
            iv_nL[t][i] = items[i].second;
        }

        size_t unique_cnt = 0;
        for (size_t i = 0; i < items.size(); ) {
            size_t j = i + 1;
            while (j < items.size() && items[j].first == items[i].first) ++j;
            ++unique_cnt;
            i = j;
        }

        size_t cap = 16;
        while (cap < unique_cnt * 2 + 4) cap <<= 1;
        size_t mask = cap - 1;
        vector<Entry> ht(cap);
        for (size_t i = 0; i < items.size(); ) {
            size_t j = i + 1;
            while (j < items.size() && items[j].first == items[i].first) ++j;
            size_t pos = hash_key(items[i].first) & mask;
            while (ht[pos].cnt != 0) pos = (pos + 1) & mask;
            ht[pos] = {items[i].first, static_cast<uint16_t>(i), static_cast<uint16_t>(j - i)};
            i = j;
        }

        for (uint32_t nH = h_lo; nH <= h_hi; ++nH) {
            Key req;
            bool ok = true;
            for (int i = 0; i < K; ++i) {
                int d = c_sub[i] - static_cast<int>(pc[nH - xH_plus_b[i]]);
                if (static_cast<unsigned>(d) > 15u) {
                    ok = false;
                    break;
                }
                set_nibble(req, i, static_cast<uint64_t>(d));
            }
            if (!ok) continue;

            size_t pos = hash_key(req) & mask;
            while (ht[pos].cnt != 0) {
                if (ht[pos].key == req) {
                    uint16_t st = ht[pos].start;
                    uint16_t cnt = ht[pos].cnt;
                    total_count += cnt;
                    uint32_t cand_min = (nH << LO_BITS) | static_cast<uint32_t>(iv_nL[t][st]);
                    if (cand_min < min_n) min_n = cand_min;
                    matches.push_back({nH, static_cast<uint16_t>(t), st, cnt, total_count});
                    break;
                }
                pos = (pos + 1) & mask;
            }
        }
    }

    if (total_count == 0) return;

    if (total_count <= EXPLICIT_LIMIT) {
        explicit_mode = true;
        cand.clear();
        cand.reserve(static_cast<size_t>(total_count));
        for (const auto& m : matches) {
            const auto& arr = iv_nL[m.iv];
            uint32_t hi_part = m.nH << LO_BITS;
            for (uint16_t i = 0; i < m.cnt; ++i) {
                uint32_t n = hi_part | static_cast<uint32_t>(arr[m.start + i]);
                bool valid = true;
                for (int j = 0; j < start_j; ++j) {
                    if (__builtin_popcount(n - X[j]) != C[j]) {
                        valid = false;
                        break;
                    }
                }
                if (valid) cand.push_back(n);
            }
        }
        sort(cand.begin(), cand.end());
        total_count = cand.size();
        if (!cand.empty()) min_n = cand[0];
    } else {
        samples.resize(SAMPLE_SIZE);
        for (int i = 0; i < SAMPLE_SIZE; ++i) {
            uint64_t r = rng() % total_count;
            auto it = upper_bound(
                matches.begin(), matches.end(), r,
                [](uint64_t val, const Match& m) { return val < m.pref_end; }
            );
            uint64_t prev_end = (it == matches.begin()) ? 0ULL : (it - 1)->pref_end;
            uint32_t off = static_cast<uint32_t>(r - prev_end);
            samples[i] = (it->nH << LO_BITS) | static_cast<uint32_t>(iv_nL[it->iv][it->start + off]);
        }
    }
}

uint32_t find_endgame_query(
    const vector<uint32_t>& ms,
    uint32_t m_min,
    bool only_perfect,
    bool& found_perfect
) {
    found_perfect = false;
    if (m_min <= 1u) {
        uint32_t seen = 0;
        bool ok = true;
        for (uint32_t m : ms) {
            uint32_t bit = 1u << __builtin_popcount(m - 1u);
            if (seen & bit) { ok = false; break; }
            seen |= bit;
        }
        found_perfect = ok;
        return 1u;
    }

    auto is_perfect = [&](uint32_t x) -> bool {
        uint32_t seen = 0;
        for (uint32_t m : ms) {
            uint32_t bit = 1u << __builtin_popcount(m - x);
            if (seen & bit) return false;
            seen |= bit;
        }
        return true;
    };

    auto eval_cost = [&](uint32_t x) -> pair<double, int> {
        int cnt[31] = {};
        int mx = 0;
        for (uint32_t m : ms) {
            int p = __builtin_popcount(m - x);
            if (++cnt[p] > mx) mx = cnt[p];
        }
        double sc = 0.0;
        for (int p = 0; p <= 30; ++p) {
            if (cnt[p]) sc += static_cast<double>(cnt[p]) * cost_tbl[cnt[p]];
        }
        return {sc, mx};
    };

    // Fast path for 2 candidates: subtracting m_min always distinguishes them in 1 query.
    if (ms.size() == 2) {
        found_perfect = true;
        return m_min;
    }

    uint32_t best_x = m_min;
    auto [best_sc, best_mx] = eval_cost(best_x);
    if (best_mx == 1) {
        found_perfect = true;
        return best_x;
    }

    auto consider_full = [&](uint32_t x) -> bool {
        if (x < 1u || x > m_min) return false;
        auto [sc, mx] = eval_cost(x);
        if (mx == 1) {
            found_perfect = true;
            best_x = x;
            best_sc = sc;
            best_mx = 1;
            return true;
        }
        if (sc < best_sc - 1e-12 || (fabs(sc - best_sc) <= 1e-12 && mx < best_mx)) {
            best_x = x;
            best_sc = sc;
            best_mx = mx;
        }
        return false;
    };

    // Exhaustive search when m_min is small
    if (m_min <= 40000u) {
        if (only_perfect) {
            for (uint32_t x = m_min; x >= 1u; --x) {
                if (is_perfect(x)) {
                    found_perfect = true;
                    return x;
                }
            }
            return best_x;
        } else {
            for (uint32_t x = 1u; x <= m_min; ++x) {
                if (consider_full(x)) return best_x;
            }
            return best_x;
        }
    }

    int max_bit = 31 - __builtin_clz(m_min);

    // Compute bit marginals for density-matched random sampling
    double q[30] = {};
    for (uint32_t m : ms) {
        uint32_t t = m;
        while (t) {
            int b = __builtin_ctz(t);
            q[b] += 1.0;
            t &= t - 1u;
        }
    }
    for (int b = 0; b < 30; ++b) q[b] /= static_cast<double>(ms.size());

    // Structured seeds
    for (uint32_t d = 0; d < 64u && d < m_min; ++d) {
        if (consider_full(m_min - d)) return best_x;
    }
    for (uint32_t x = 1u; x <= 64u && x <= m_min; ++x) {
        if (consider_full(x)) return best_x;
    }
    for (int b = 0; b <= max_bit; ++b) {
        if (consider_full(1u << b)) return best_x;
        if (b >= 1 && consider_full((1u << b) - 1u)) return best_x;
    }
    for (size_t i = 0; i < ms.size(); ++i) {
        for (size_t j = 0; j < i; ++j) {
            uint32_t diff = ms[i] - ms[j];
            if (consider_full(diff)) return best_x;
            if (diff > 1u && consider_full(diff - 1u)) return best_x;
            if (diff < m_min && consider_full(diff + 1u)) return best_x;
        }
    }

    // Random search for a perfect 1-query separator (plus cost tracking on first 2500)
    auto gen_random_x = [&](int idx) -> uint32_t {
        int mode = idx & 3;
        if (mode == 0) {
            return 1u + static_cast<uint32_t>(rng() % m_min);
        } else if (mode == 1) {
            uint32_t x = 0;
            for (int b = max_bit; b >= 0; --b) {
                double p = clamp(q[b], 0.05, 0.95);
                if (static_cast<double>(rng() & 0xFFFFu) < p * 65536.0) {
                    if ((x | (1u << b)) <= m_min) x |= (1u << b);
                }
            }
            return max(1u, x);
        } else if (mode == 2) {
            int b = 1 + static_cast<int>(rng() % max_bit);
            uint32_t lim = min(m_min, (1u << b) - 1u);
            return 1u + static_cast<uint32_t>(rng() % lim);
        } else {
            uint32_t x = m_min;
            int flips = 1 + static_cast<int>(rng() % 6);
            for (int f = 0; f < flips; ++f) {
                int b = static_cast<int>(rng() % (max_bit + 1));
                uint32_t nx = x ^ (1u << b);
                if (nx >= 1u && nx <= m_min) x = nx;
            }
            return x;
        }
    };

    int total_rand = (ms.size() <= 20) ? 40000 : 12000;
    int cost_rand = only_perfect ? 0 : 2500;
    for (int i = 0; i < total_rand; ++i) {
        uint32_t x = gen_random_x(i);
        if (i < cost_rand) {
            if (consider_full(x)) return best_x;
        } else {
            if (is_perfect(x)) {
                found_perfect = true;
                return x;
            }
        }
    }

    if (only_perfect) return best_x;

    // Hill climb from best_x
    uint32_t cur_x = best_x;
    double cur_sc = best_sc;
    int cur_mx = best_mx;
    for (int pass = 0; pass < 3; ++pass) {
        bool improved = false;
        for (int b = 0; b <= max_bit; ++b) {
            uint32_t nx = cur_x ^ (1u << b);
            if (nx >= 1u && nx <= m_min) {
                auto [sc, mx] = eval_cost(nx);
                if (mx == 1) {
                    found_perfect = true;
                    return nx;
                }
                if (sc < cur_sc - 1e-12 || (fabs(sc - cur_sc) <= 1e-12 && mx < cur_mx)) {
                    cur_x = nx; cur_sc = sc; cur_mx = mx;
                    improved = true;
                }
            }
        }
        for (int b = 0; b < max_bit; ++b) {
            uint32_t nx = cur_x ^ (3u << b);
            if (nx >= 1u && nx <= m_min) {
                auto [sc, mx] = eval_cost(nx);
                if (mx == 1) {
                    found_perfect = true;
                    return nx;
                }
                if (sc < cur_sc - 1e-12 || (fabs(sc - cur_sc) <= 1e-12 && mx < cur_mx)) {
                    cur_x = nx; cur_sc = sc; cur_mx = mx;
                    improved = true;
                }
            }
        }
        if (!improved) break;
    }

    return cur_x;
}

uint32_t choose_query_main(
    const vector<uint32_t>& samples,
    uint32_t m_min,
    bool is_exact
) {
    if (m_min <= 1u) return 1u;

    int max_bit = 31 - __builtin_clz(m_min);
    uint32_t low_mask = (max_bit > 0) ? ((1u << max_bit) - 1u) : 1u;

    double q[30] = {};
    for (uint32_t m : samples) {
        uint32_t t = m;
        while (t) {
            int b = __builtin_ctz(t);
            q[b] += 1.0;
            t &= t - 1u;
        }
    }
    double inv_sz = 1.0 / static_cast<double>(samples.size());
    for (int b = 0; b < 30; ++b) q[b] *= inv_sz;

    auto eval = [&](uint32_t x) -> double {
        int cnt[31] = {};
        for (uint32_t m : samples) {
            cnt[__builtin_popcount(m - x)]++;
        }
        double sc = 0.0;
        if (is_exact) {
            for (int p = 0; p <= 30; ++p) {
                if (cnt[p]) sc += static_cast<double>(cnt[p]) * cost_tbl[cnt[p]];
            }
        } else {
            for (int p = 0; p <= 30; ++p) {
                if (cnt[p]) sc += xlogx_tbl[cnt[p]];
            }
        }
        return sc;
    };

    vector<uint32_t> seeds;
    seeds.reserve(1024);
    auto add_seed = [&](uint32_t x) {
        if (x >= 1u && x <= m_min) seeds.push_back(x);
    };
    auto add_pattern = [&](uint32_t x) {
        if (x >= 1u && x <= m_min) seeds.push_back(x);
        uint32_t masked = x & low_mask;
        if (masked >= 1u && masked <= m_min) seeds.push_back(masked);
    };

    // 1. Small integers, boundary values, powers of 2
    for (uint32_t x = 1u; x <= 16u && x <= m_min; ++x) add_seed(x);
    add_seed(m_min);
    if (m_min > 1u) add_seed(m_min - 1u);
    add_seed(m_min >> 1);
    add_seed(m_min >> 2);
    for (int b = 0; b <= max_bit; ++b) {
        add_seed(1u << b);
        if (b >= 1) add_seed((1u << b) - 1u);
    }

    // 2. Periodic symmetric block patterns (e.g. 1010..., 1100..., 111000...)
    for (int blk = 1; blk <= 6; ++blk) {
        for (int ph = 0; ph < 2 * blk; ++ph) {
            uint32_t x = 0;
            for (int b = 0; b <= max_bit; ++b) {
                if ((((b + ph) / blk) & 1) != 0) x |= (1u << b);
            }
            add_pattern(x);
        }
    }

    // 3. Asymmetric periodic block patterns
    constexpr pair<int, int> asym[] = {
        {1, 2}, {2, 1}, {1, 3}, {3, 1}, {1, 4}, {4, 1},
        {2, 3}, {3, 2}, {1, 5}, {5, 1}, {2, 4}, {4, 2}
    };
    for (auto [ones, zeros] : asym) {
        int period = ones + zeros;
        for (int ph = 0; ph < period; ++ph) {
            uint32_t x = 0;
            for (int b = 0; b <= max_bit; ++b) {
                if (((b + ph) % period) < ones) x |= (1u << b);
            }
            add_pattern(x);
        }
    }

    // 4. Markov borrow-tracking deterministic patterns matching exact bit marginals q[b]
    constexpr double taus[] = {0.20, 0.30, 0.40, 0.45, 0.50, 0.55, 0.60, 0.70, 0.80};
    for (double tau : taus) {
        double p = 0.0;
        uint32_t x = 0;
        for (int b = 0; b <= max_bit; ++b) {
            double p0 = (1.0 - q[b]) * p;
            double p1 = (1.0 - q[b]) + q[b] * p;
            if (fabs(p1 - tau) < fabs(p0 - tau)) {
                x |= (1u << b);
                p = p1;
            } else {
                p = p0;
            }
        }
        add_pattern(x);
        // Also clamped top-down version
        uint32_t clamped = 0;
        for (int b = max_bit; b >= 0; --b) {
            if ((x & (1u << b)) && (clamped | (1u << b)) <= m_min) {
                clamped |= (1u << b);
            }
        }
        add_seed(clamped);
    }

    // 5. Density-matched random patterns & uniform random patterns
    int num_rand = (is_exact && samples.size() <= 300) ? 400 : 80;
    for (int i = 0; i < num_rand; ++i) {
        double scale = 0.5 + static_cast<double>(rng() & 0xFFFFu) / 65536.0;
        uint32_t x = 0;
        for (int b = max_bit; b >= 0; --b) {
            double prob = clamp(q[b] * scale, 0.04, 0.96);
            if (static_cast<double>(rng() & 0xFFFFu) < prob * 65536.0) {
                if ((x | (1u << b)) <= m_min) x |= (1u << b);
            }
        }
        add_seed(x);
    }
    for (int i = 0; i < num_rand; ++i) {
        if ((i & 1) == 0) {
            add_seed(1u + static_cast<uint32_t>(rng() % m_min));
        } else {
            int b = 1 + static_cast<int>(rng() % max(1, max_bit));
            uint32_t lim = min(m_min, (1u << b) - 1u);
            add_seed(1u + static_cast<uint32_t>(rng() % max(1u, lim)));
        }
    }

    sort(seeds.begin(), seeds.end());
    seeds.erase(unique(seeds.begin(), seeds.end()), seeds.end());

    vector<pair<double, uint32_t>> scored;
    scored.reserve(seeds.size());
    for (uint32_t x : seeds) {
        scored.push_back({eval(x), x});
    }
    int num_starts = min<int>(5, static_cast<int>(scored.size()));
    nth_element(scored.begin(), scored.begin() + num_starts, scored.end());
    sort(scored.begin(), scored.begin() + num_starts);

    double best_sc = scored[0].first;
    uint32_t best_x = scored[0].second;

    // Bit-flip & adjacent-2-bit-flip hill climbing from the top seeds
    for (int s = 0; s < num_starts; ++s) {
        double cur_sc = scored[s].first;
        uint32_t cur_x = scored[s].second;
        for (int pass = 0; pass < 3; ++pass) {
            bool improved = false;
            for (int b = 0; b <= max_bit; ++b) {
                uint32_t nx = cur_x ^ (1u << b);
                if (nx >= 1u && nx <= m_min) {
                    double sc = eval(nx);
                    if (sc < cur_sc - 1e-12) {
                        cur_sc = sc;
                        cur_x = nx;
                        improved = true;
                    }
                }
            }
            for (int b = 0; b < max_bit; ++b) {
                uint32_t nx = cur_x ^ (3u << b);
                if (nx >= 1u && nx <= m_min) {
                    double sc = eval(nx);
                    if (sc < cur_sc - 1e-12) {
                        cur_sc = sc;
                        cur_x = nx;
                        improved = true;
                    }
                }
            }
            if (!improved) break;
        }
        if (cur_sc < best_sc - 1e-12) {
            best_sc = cur_sc;
            best_x = cur_x;
        }
    }

    return best_x;
}

}  // namespace

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    init_tables();

    int c0;
    if (!(cin >> c0) || c0 == -1) return 0;

    vector<uint32_t> X = {0u};
    vector<int> C = {c0};
    bool explicit_mode = false;
    vector<uint32_t> cand;
    vector<uint32_t> samples;
    uint64_t total_count = 0;
    uint32_t min_n = 0;

    run_mitm(X, C, total_count, min_n, explicit_mode, cand, samples);
    if (total_count == 0) return 0;

    bool peel_mode = (c0 <= 6);
    int prev_k = -1;
    int cur_c = c0;

    while (true) {
        if (explicit_mode) {
            if (cand.empty()) return 0;
            if (cand.size() == 1) {
                cout << "! " << cand[0] << "\n" << flush;
                return 0;
            }
            min_n = cand[0];
        } else {
            if (total_count == 0) return 0;
            if (total_count == 1) {
                cout << "! " << min_n << "\n" << flush;
                return 0;
            }
        }

        uint32_t X_cur = X.back();
        uint32_t m_min = min_n - X_cur;
        uint32_t x = 1u;

        if (peel_mode) {
            bool found_perf = false;
            if (explicit_mode && cand.size() <= 30) {
                vector<uint32_t> ms;
                ms.reserve(cand.size());
                for (uint32_t n : cand) ms.push_back(n - X_cur);
                uint32_t px = find_endgame_query(ms, m_min, true, found_perf);
                if (found_perf) x = px;
            }
            if (!found_perf) {
                x = (prev_k == -1) ? 1u : (1u << prev_k);
                if (x > m_min) x = m_min;
            }
        } else {
            if (explicit_mode && cand.size() <= 30) {
                vector<uint32_t> ms;
                ms.reserve(cand.size());
                for (uint32_t n : cand) ms.push_back(n - X_cur);
                bool found_perf = false;
                x = find_endgame_query(ms, m_min, false, found_perf);
            } else {
                vector<uint32_t> eval_ms;
                bool is_exact = false;
                if (explicit_mode && cand.size() <= static_cast<size_t>(SAMPLE_SIZE)) {
                    eval_ms.reserve(cand.size());
                    for (uint32_t n : cand) eval_ms.push_back(n - X_cur);
                    is_exact = true;
                } else if (explicit_mode) {
                    eval_ms.resize(SAMPLE_SIZE);
                    for (int i = 0; i < SAMPLE_SIZE; ++i) {
                        eval_ms[i] = cand[rng() % cand.size()] - X_cur;
                    }
                    is_exact = false;
                } else {
                    eval_ms.reserve(samples.size());
                    for (uint32_t n : samples) eval_ms.push_back(n - X_cur);
                    is_exact = false;
                }
                x = choose_query_main(eval_ms, m_min, is_exact);
            }
        }

        if (x < 1u) x = 1u;
        if (x > m_min) x = m_min;

        cout << "- " << x << "\n" << flush;

        int c;
        if (!(cin >> c) || c == -1) return 0;

        uint32_t new_X = X_cur + x;
        if (c == 0) {
            cout << "! " << new_X << "\n" << flush;
            return 0;
        }

        if (peel_mode) {
            if (prev_k == -1) {
                prev_k = c - cur_c + 1;
            } else {
                prev_k = prev_k + c - cur_c + 1;
            }
            cur_c = c;
        }

        X.push_back(new_X);
        C.push_back(c);

        if (explicit_mode) {
            vector<uint32_t> nxt;
            nxt.reserve(cand.size() / 4 + 1);
            for (uint32_t n : cand) {
                if (__builtin_popcount(n - new_X) == c) {
                    nxt.push_back(n);
                }
            }
            cand.swap(nxt);
        } else {
            run_mitm(X, C, total_count, min_n, explicit_mode, cand, samples);
        }
    }
}

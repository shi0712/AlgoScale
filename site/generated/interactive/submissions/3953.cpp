#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

static int64 N;
static long long query_count = 0;

struct PairHash {
    size_t operator()(const pair<int64,int64>& p) const noexcept {
        uint64_t x = (uint64_t)p.first;
        uint64_t y = (uint64_t)p.second;
        x ^= x >> 23; x *= 0x2127599bf4325c37ULL; x ^= x >> 47;
        y ^= y >> 23; y *= 0x2127599bf4325c37ULL; y ^= y >> 47;
        return (size_t)(x ^ (y + 0x9e3779b97f4a7c15ULL + (x<<6) + (x>>2)));
    }
};

static unordered_map<pair<int64,int64>, bool, PairHash> cache;

static bool ask(int64 x, int64 y) {
    if (x < 1 || x > N || y < 1 || y > N) return false;
    auto key = make_pair(x, y);
    auto it = cache.find(key);
    if (it != cache.end()) return it->second;
    cout << "? " << x << " " << y << "\n" << flush;
    string s;
    if (!(cin >> s)) exit(0);
    bool res = (s == "true");
    cache.emplace(key, res);
    ++query_count;
    return res;
}

static inline bool probe(int64 x0, int64 y0, int dir, int64 d) {
    return ask(x0 + (int64)dir * d, y0);
}

static int64 exp_extent(int64 x0, int64 y0, int dir) {
    int64 lo = 0;
    int64 d = 1;
    while (probe(x0, y0, dir, d)) {
        lo = d;
        d *= 2;
    }
    int64 hi = d;
    while (hi - lo > 1) {
        int64 mid = lo + (hi - lo) / 2;
        if (probe(x0, y0, dir, mid)) lo = mid;
        else hi = mid;
    }
    return lo;
}

static inline int64 first_with_parity(int64 lo, int p) {
    if ((lo & 1LL) != p) ++lo;
    return lo;
}

// If parity >= 0, only values e with e%2 == parity are allowed.
static int64 comparator_extent(int64 x0, int64 y0, int dir, int64 lo, int64 hi, int parity = -1) {
    while (true) {
        if (parity < 0) {
            if (hi - lo <= 1) break;
        } else {
            int64 f = first_with_parity(lo, parity);
            if (f >= hi || f + 2 >= hi) {
                if (f < hi) return f;
                // shouldn't happen; fall back
                return lo;
            }
        }
        int64 d = lo + (hi - lo) / 2;
        if (d <= max(2 * lo + 1, lo + 3)) {
            if (probe(x0, y0, dir, d)) lo = d;
            else hi = d;
        } else {
            if (!probe(x0, y0, dir, d)) {
                hi = d;
            } else {
                if (!probe(x0, y0, dir, d / 2)) {
                    hi = d / 2;
                } else {
                    if (d <= 4 * lo + 3) {
                        lo = d;
                    } else {
                        if (!probe(x0, y0, dir, d / 4)) hi = d / 4;
                        else lo = d;
                    }
                }
            }
        }
    }
    if (parity < 0) return lo;
    int64 f = first_with_parity(lo, parity);
    return (f < hi) ? f : lo;
}

static int64 find_extent(int64 x0, int64 y0, int dir, int64 hi_exclusive, int parity = -1) {
    if (hi_exclusive <= 1) return 0;
    if (hi_exclusive <= 16) {
        return exp_extent(x0, y0, dir);
    }
    int bits = 64 - __builtin_clzll((unsigned long long)(hi_exclusive - 1));
    int64 T = 1LL << (bits / 2);
    if (T >= hi_exclusive) T = 1;
    if (T > 0) {
        if (!probe(x0, y0, dir, T)) {
            return exp_extent(x0, y0, dir);
        }
    }
    // Either the extent is at least T, or T happened to be in a later red
    // block.  In both cases the full comparator search (with cached queries)
    // is safe and takes about log2(hi_exclusive) queries.
    return comparator_extent(x0, y0, dir, 0, hi_exclusive, parity);
}

// Allow multiple (x,y) queries to determine the index among 0..4 given a
// set of candidate tests.  Each test is represented by a coordinate and a
// predicate over the true index.  We use the four generic column tests.
static int determine_c(int64 Lx, int64 M, int64 Y0, int cLo, int cHi) {
    vector<int> cand;
    for (int c = cLo; c <= cHi; ++c) cand.push_back(c);
    while (cand.size() > 1) {
        // test definitions: returns coordinate x for column test, predicate on c
        struct Test { int64 x; int type; }; // type: 0 c>=2, 1 c<=2, 2 c==0, 3 c==4
        Test tests[4] = {
            {Lx - M - 1, 0},
            {Lx + 2 * M, 1},
            {Lx + 4 * M, 2},
            {Lx - 4 * M, 3}
        };
        int best = -1, bestScore = 100;
        for (int ti = 0; ti < 4; ++ti) {
            int cntT = 0;
            for (int c : cand) {
                bool val;
                switch (tests[ti].type) {
                    case 0: val = (c >= 2); break;
                    case 1: val = (c <= 2); break;
                    case 2: val = (c == 0); break;
                    default: val = (c == 4); break;
                }
                if (val) ++cntT;
            }
            int cntF = (int)cand.size() - cntT;
            if (cntT == 0 || cntF == 0) continue;
            int score = max(cntT, cntF);
            if (score < bestScore) { bestScore = score; best = ti; }
        }
        if (best < 0) break;
        bool res = ask(tests[best].x, Y0);
        vector<int> nxt;
        for (int c : cand) {
            bool val;
            switch (tests[best].type) {
                case 0: val = (c >= 2); break;
                case 1: val = (c <= 2); break;
                case 2: val = (c == 0); break;
                default: val = (c == 4); break;
            }
            if (val == res) nxt.push_back(c);
        }
        cand.swap(nxt);
    }
    return cand.empty() ? cLo : cand[0];
}

static int determine_rr(int64 X0, int64 Ly, int64 M, int rrLo, int rrHi, int parity) {
    vector<int> cand;
    for (int r = rrLo; r <= rrHi; ++r) if ((r & 1) == parity) cand.push_back(r);
    if (cand.empty()) {
        for (int r = rrLo; r <= rrHi; ++r) cand.push_back(r);
    }
    while (cand.size() > 1) {
        struct Test { int64 y; int type; }; // 0 rr>=2, 1 rr<=2, 2 rr==4, 3 rr==0
        Test tests[4] = {
            {Ly - M - 1, 0},
            {Ly + 2 * M, 1},
            {Ly - 4 * M, 2},
            {Ly + 4 * M, 3}
        };
        int best = -1, bestScore = 100;
        for (int ti = 0; ti < 4; ++ti) {
            int cntT = 0;
            for (int r : cand) {
                bool val;
                switch (tests[ti].type) {
                    case 0: val = (r >= 2); break;
                    case 1: val = (r <= 2); break;
                    case 2: val = (r == 4); break;
                    default: val = (r == 0); break;
                }
                if (val) ++cntT;
            }
            int cntF = (int)cand.size() - cntT;
            if (cntT == 0 || cntF == 0) continue;
            int score = max(cntT, cntF);
            if (score < bestScore) { bestScore = score; best = ti; }
        }
        if (best < 0) break;
        bool res = ask(X0, tests[best].y);
        vector<int> nxt;
        for (int r : cand) {
            bool val;
            switch (tests[best].type) {
                case 0: val = (r >= 2); break;
                case 1: val = (r <= 2); break;
                case 2: val = (r == 4); break;
                default: val = (r == 0); break;
            }
            if (val == res) nxt.push_back(r);
        }
        cand.swap(nxt);
    }
    return cand.empty() ? rrLo : cand[0];
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int64 X0, Y0;
    if (!(cin >> N >> X0 >> Y0)) return 0;

    cache.reserve(1024);
    cache.max_load_factor(0.7f);

    int64 maxM = N / 5;

    int64 rMax = min(N - X0, maxM - 1);
    int64 aMax = min(X0 - 1, maxM - 1);

    // Find r first; then use it to tighten the bound (and parity) for a.
    int64 r = find_extent(X0, Y0, +1, rMax + 1, -1);
    int64 aBound = min(aMax, maxM - 1 - r); // a <= maxM - 1 - r
    int parity = (int)(r & 1LL);            // M odd => a == r (mod 2)
    int64 a = find_extent(X0, Y0, -1, aBound + 1, parity);
    int64 M = a + r + 1;

    int64 Lx = X0 - a;

    // Vertical offset b = Y0 - Ly.
    int64 lowB = max<int64>(0, (M - 1) - (N - Y0));
    int64 highB = min<int64>(M - 1, Y0 - 1);
    int64 lo = lowB, hi = highB + 1;
    while (hi - lo > 1) {
        int64 mid = lo + (hi - lo) / 2;
        if (ask(X0, Y0 - mid)) lo = mid;
        else hi = mid;
    }
    int64 b = lo;
    int64 Ly = Y0 - b;

    // Feasible column range from board fitting in the meadow.
    int cLo = (int)max<int64>(0, 5 - (N - Lx + 1) / M);
    int cHi = (int)min<int64>(4, (Lx - 1) / M);
    if (cLo > cHi) { cLo = 0; cHi = 4; }
    int c = determine_c(Lx, M, Y0, cLo, cHi);

    int rrLo = (int)max<int64>(0, 5 - (N - Ly + 1) / M);
    int rrHi = (int)min<int64>(4, (Ly - 1) / M);
    if (rrLo > rrHi) { rrLo = 0; rrHi = 4; }
    int rr = determine_rr(X0, Ly, M, rrLo, rrHi, c & 1);

    int64 bx = Lx - (int64)c * M;
    int64 by = Ly - (int64)rr * M;
    int64 cx = bx + (5 * M - 1) / 2;
    int64 cy = by + (5 * M - 1) / 2;

    cout << "! " << cx << " " << cy << "\n" << flush;
    return 0;
}

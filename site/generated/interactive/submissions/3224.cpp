#include <bits/stdc++.h>
using namespace std;

using u32 = uint32_t;
using u64 = uint64_t;
using i64 = int64_t;

static u64 binom[31][31];

[[noreturn]] void quitGame() {
    exit(0);
}

i64 ask(u64 x) {
    cout << "- " << x << '\n' << flush;
    i64 r;
    if (!(cin >> r) || r == -1) quitGame();
    return r;
}

[[noreturn]] void finish(u64 n) {
    cout << "! " << n << '\n' << flush;
    quitGame();
}

u32 nextCombination(u32 c) {
    u32 r = c & (~c + 1);
    u32 n = c + r;
    return (((n ^ c) >> 2) >> __builtin_ctz(r)) | n;
}

array<u32, 31> responseCounts(u32 y, int k) {
    static u32 dp[2][31][31];
    static u32 ndp[2][31][31];

    memset(dp, 0, sizeof(dp));
    dp[0][0][0] = 1;

    for (int bit = 0; bit < 30; ++bit) {
        memset(ndp, 0, sizeof(ndp));
        int yb = (y >> bit) & 1;

        for (int borrow = 0; borrow < 2; ++borrow) {
            for (int a = 0; a <= k; ++a) {
                for (int b = 0; b <= 30; ++b) {
                    u32 val = dp[borrow][a][b];
                    if (!val) continue;

                    for (int nb = 0; nb <= 1; ++nb) {
                        int d = nb - yb - borrow;
                        int rb, nextBorrow;
                        if (d < 0) {
                            rb = d + 2;
                            nextBorrow = 1;
                        } else {
                            rb = d;
                            nextBorrow = 0;
                        }

                        if (a + nb <= k && b + rb <= 30) {
                            ndp[nextBorrow][a + nb][b + rb] += val;
                        }
                    }
                }
            }
        }
        memcpy(dp, ndp, sizeof(dp));
    }

    array<u32, 31> res{};
    for (int q = 0; q <= 30; ++q) res[q] = dp[0][k][q];
    return res;
}

u32 randomValidNumber(int k, mt19937_64 &rng) {
    while (true) {
        int pos[30];
        iota(pos, pos + 30, 0);
        u32 mask = 0;

        for (int i = 0; i < k; ++i) {
            int j = i + int(rng() % u64(30 - i));
            swap(pos[i], pos[j]);
            mask |= (1u << pos[i]);
        }

        if (mask <= 1000000000u) return mask;
    }
}

struct Score {
    u32 mx;
    u64 sq;
    u32 y;
};

bool betterScore(const Score &a, const Score &b) {
    if (a.mx != b.mx) return a.mx < b.mx;
    return a.sq < b.sq;
}

pair<u32, u64> evaluateOn(const vector<u32> &sample, u32 y) {
    u32 cnt[31]{};
    for (u32 m : sample) {
        ++cnt[__builtin_popcount(m - y)];
    }

    u32 mx = 0;
    u64 sq = 0;
    for (int i = 0; i <= 30; ++i) {
        mx = max(mx, cnt[i]);
        sq += u64(cnt[i]) * cnt[i];
    }
    return {mx, sq};
}

pair<u32, array<u32, 31>> chooseInitialQuery(int k) {
    mt19937_64 rng(0x123456789abcdef0ULL ^ u64(k) * 0x9e3779b97f4a7c15ULL);

    vector<u32> sample;
    sample.reserve(20000);
    while (sample.size() < 20000) {
        sample.push_back(randomValidNumber(k, rng));
    }

    u32 minY = (1u << k) - 1;
    vector<u32> opts;

    auto add = [&](u32 y) {
        if (y >= 1 && y <= minY) opts.push_back(y);
    };

    add(1);
    add(minY);

    for (int j = 0; j < k; ++j) {
        u32 v = (1u << j);
        add(v);
        if (v > 1) add(v - 1);
        if (minY >= v) add(minY - v);
        add(minY ^ (v - 1));
    }

    bool exhaustive = (minY <= 4096);
    if (exhaustive) {
        for (u32 y = 1; y <= minY; ++y) add(y);
    } else {
        for (int i = 0; i < 2048; ++i) {
            add(u32(rng() % minY + 1));
        }
    }

    sort(opts.begin(), opts.end());
    opts.erase(unique(opts.begin(), opts.end()), opts.end());

    vector<Score> scores;
    scores.reserve(opts.size());

    for (u32 y : opts) {
        auto [mx, sq] = evaluateOn(sample, y);
        scores.push_back({mx, sq, y});
    }

    sort(scores.begin(), scores.end(), betterScore);

    vector<u32> exactY;
    int lim = min<int>(64, scores.size());
    for (int i = 0; i < lim; ++i) exactY.push_back(scores[i].y);
    exactY.push_back(1);
    exactY.push_back(minY);

    sort(exactY.begin(), exactY.end());
    exactY.erase(unique(exactY.begin(), exactY.end()), exactY.end());

    u32 bestY = 1;
    array<u32, 31> bestCounts{};
    u64 bestMax = ~0ULL;
    u64 bestSq = ~0ULL;

    for (u32 y : exactY) {
        auto counts = responseCounts(y, k);
        u32 mx = 0;
        u64 sq = 0;

        for (int q = 0; q <= 30; ++q) {
            mx = max(mx, counts[q]);
            sq += u64(counts[q]) * counts[q];
        }

        if (mx < bestMax || (mx == bestMax && sq < bestSq)) {
            bestMax = mx;
            bestSq = sq;
            bestY = y;
            bestCounts = counts;
        }
    }

    return {bestY, bestCounts};
}

u32 chooseNextQuery(const vector<u32> &cur, u32 minCur, int p,
                    u64 subtractSum, int queryIndex) {
    if (minCur <= 1) return 1;

    size_t n = cur.size();
    u64 seed = 0x9e3779b97f4a7c15ULL;
    seed ^= u64(n) * 0xbf58476d1ce4e5b9ULL;
    seed ^= u64(minCur) * 0x94d049bb133111ebULL;
    seed ^= u64(p) * 0x2545f4914f6cdd1dULL;
    seed ^= subtractSum * 0xd6e8feb86659fd93ULL;
    seed ^= u64(queryIndex + 1) * 0xa0761d6478bd642fULL;
    mt19937_64 rng(seed);

    vector<u32> opts;
    auto add = [&](u32 y) {
        if (y >= 1 && y <= minCur) opts.push_back(y);
    };

    add(1);
    add(minCur);

    bool exhaustive = (minCur <= 4096);
    if (exhaustive) {
        for (u32 y = 1; y <= minCur; ++y) add(y);
    }

    for (u64 v = 1; v <= minCur; v <<= 1) {
        add(u32(v));
        if (v > 1) add(u32(v - 1));
        add(u32(minCur - v + 1));
        add(u32(minCur ^ (v - 1)));
    }

    int randomCount = 0;
    if (!exhaustive) {
        if (n <= 64) randomCount = 50000;
        else if (n <= 2000) randomCount = 4096;
        else if (n <= 60000) randomCount = 512;
        else randomCount = 384;
    }

    for (int i = 0; i < randomCount; ++i) {
        add(u32(rng() % minCur + 1));
    }

    int targetedCount = (n <= 64 ? int(n) : 16);
    for (int i = 0; i < targetedCount; ++i) {
        size_t idx;
        if (i == 0) idx = 0;
        else if (i == 1) idx = n - 1;
        else idx = size_t(rng() % n);

        u32 m = cur[idx];
        if (m >> 1) add(m >> 1);
        add(m & -m);

        u32 bits = m;
        while (bits) {
            int j = __builtin_ctz(bits);
            add(m ^ (1u << j));
            bits &= bits - 1;
        }

        for (int j = 0; j < 30; ++j) {
            u32 v = (1u << j);
            if (v <= m) {
                u32 y = m - v;
                if (y) add(y);
            }
        }
    }

    if (n <= 300) {
        for (size_t i = 0; i < n; ++i) {
            for (size_t j = i + 1; j < n; ++j) {
                u32 a = cur[i], b = cur[j];
                u32 d = (a > b ? a - b : b - a);
                if (d >= 1 && d <= minCur) {
                    add(d);
                    if (d > 1) add(d - 1);
                    if (d < minCur) add(d + 1);
                }
            }
        }
    }

    sort(opts.begin(), opts.end());
    opts.erase(unique(opts.begin(), opts.end()), opts.end());

    if (n <= 60000) {
        u32 bestY = 1;
        u32 bestMax = ~0u;
        u64 bestSq = ~0ULL;

        for (u32 y : opts) {
            auto [mx, sq] = evaluateOn(cur, y);
            if (mx < bestMax || (mx == bestMax && sq < bestSq)) {
                bestMax = mx;
                bestSq = sq;
                bestY = y;
            }
            if (mx == 1) return y;
        }
        return bestY;
    }

    auto makeSample = [&](size_t sz) {
        vector<u32> s;
        s.reserve(sz);
        s.push_back(cur[0]);
        s.push_back(cur[n - 1]);
        while (s.size() < sz) s.push_back(cur[size_t(rng() % n)]);
        return s;
    };

    vector<u32> sample1 = makeSample(50000);
    vector<Score> scores;
    scores.reserve(opts.size());

    for (u32 y : opts) {
        auto [mx, sq] = evaluateOn(sample1, y);
        scores.push_back({mx, sq, y});
    }

    sort(scores.begin(), scores.end(), betterScore);

    vector<u32> sample2 = makeSample(50000);
    u32 bestY = scores[0].y;
    u32 bestMax = ~0u;
    u64 bestSq = ~0ULL;

    int lim = min<int>(16, scores.size());
    for (int i = 0; i < lim; ++i) {
        u32 y = scores[i].y;
        auto [mx, sq] = evaluateOn(sample2, y);
        if (mx < bestMax || (mx == bestMax && sq < bestSq)) {
            bestMax = mx;
            bestSq = sq;
            bestY = y;
        }
    }

    return bestY;
}

[[noreturn]] void solveStructured(int p, u64 subtractSum) {
    if (p <= 0) finish(subtractSum);

    u64 knownLow = 0;
    int u = p;

    while (true) {
        int i = u - 1;
        u64 x = knownLow + (1ULL << i);
        i64 q = ask(x);
        subtractSum += x;

        if (u == 1) {
            u64 remaining = 0;
            if (q > 0) remaining = (1ULL << q) - 1;
            finish(subtractSum + remaining);
        }

        if (q == u - 1) {
            knownLow = 0;
        } else {
            knownLow = (1ULL << q) - (1ULL << i);
        }
        --u;
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    for (int i = 0; i <= 30; ++i) {
        binom[i][0] = binom[i][i] = 1;
        for (int j = 1; j < i; ++j) {
            binom[i][j] = binom[i - 1][j - 1] + binom[i - 1][j];
        }
    }

    int k;
    if (!(cin >> k)) return 0;

    const u32 LIMIT = (1u << 30);
    const u32 MAX_N = 1000000000u;

    vector<u32> cur;
    u64 subtractSum = 0;
    int p = k;

    u64 total = binom[30][k];

    if (total <= 35000000ULL) {
        cur.reserve(size_t(total));
        u32 c = (1u << k) - 1;

        while (c < LIMIT) {
            if (c <= MAX_N) cur.push_back(c);
            c = nextCombination(c);
        }
    } else {
        auto [y, counts] = chooseInitialQuery(k);
        i64 q = ask(y);

        subtractSum = y;
        p = int(q);
        cur.reserve(counts[q]);

        u32 c = (1u << k) - 1;
        while (c < LIMIT) {
            if (c <= MAX_N) {
                u32 m = c - y;
                if (u32(__builtin_popcount(m)) == u32(q)) {
                    cur.push_back(m);
                }
            }
            c = nextCombination(c);
        }
    }

    int usedQueries = 0;

    while (true) {
        if (cur.size() == 1) {
            finish(subtractSum + cur[0]);
        }
        if (cur.empty()) {
            solveStructured(p, subtractSum);
        }

        u32 minCur = *min_element(cur.begin(), cur.end());
        u32 y = chooseNextQuery(cur, minCur, p, subtractSum, usedQueries);

        i64 q = ask(y);
        subtractSum += y;
        p = int(q);
        ++usedQueries;

        size_t write = 0;
        for (size_t i = 0; i < cur.size(); ++i) {
            u32 m = cur[i];
            if (u32(__builtin_popcount(m - y)) == u32(q)) {
                cur[write++] = m - y;
            }
        }
        cur.resize(write);

        if (cur.size() == 1) {
            finish(subtractSum + cur[0]);
        }
        if (cur.empty() || usedQueries >= 12) {
            solveStructured(p, subtractSum);
        }
    }
}

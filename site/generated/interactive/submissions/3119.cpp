#include <bits/stdc++.h>
using namespace std;

using ull = unsigned long long;
using u32 = uint32_t;

static constexpr u32 LIMIT = 1000000000;

struct CandidateSet {
    vector<ull> bits;

    CandidateSet() {
        bits.assign((LIMIT >> 6) + 1, 0);
    }

    void add(u32 x) {
        bits[x >> 6] |= 1ULL << (x & 63);
    }

    ull count() const {
        ull result = 0;
        for (ull w : bits) result += (ull)__builtin_popcountll(w);
        return result;
    }

    u32 first() const {
        for (size_t i = 0; i < bits.size(); ++i) {
            if (bits[i]) return (u32)(i * 64 + __builtin_ctzll(bits[i]));
        }
        return 0;
    }

    vector<ull> sample(ull shift, ull total, size_t want) const {
        vector<ull> result;
        if (want == 0) return result;
        result.reserve(want);

        ull step = total / want;
        ull rem = total % want;
        ull nextRank = 0;
        ull rank = 0;
        ull taken = 0;

        for (size_t i = 0; i < bits.size(); ++i) {
            ull w = bits[i];
            while (w) {
                int b = __builtin_ctzll(w);
                if (rank == nextRank) {
                    u32 x = (u32)(i * 64 + b);
                    result.push_back((ull)x - shift);
                    ++taken;
                    nextRank += step + (taken <= rem ? 1ULL : 0ULL);
                }
                ++rank;
                w &= w - 1;
            }
        }
        return result;
    }

    ull filter(ull shift, int response) {
        ull result = 0;
        for (size_t i = 0; i < bits.size(); ++i) {
            ull w = bits[i];
            ull keep = 0;
            while (w) {
                int b = __builtin_ctzll(w);
                u32 x = (u32)(i * 64 + b);
                if ((ull)x >= shift &&
                    __builtin_popcountll((ull)x - shift) == response) {
                    keep |= 1ULL << b;
                    ++result;
                }
                w &= w - 1;
            }
            bits[i] = keep;
        }
        return result;
    }
};

static uint64_t rngState = 0x9E3779B97F4A7C15ULL;

static uint64_t nextRandom() {
    rngState += 0x9E3779B97F4A7C15ULL;
    uint64_t z = rngState;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

static long double entropyOf(const vector<ull>& values, ull x) {
    int histogram[64] = {};
    for (ull v : values) {
        ++histogram[__builtin_popcountll(v - x)];
    }

    long double result = 0;
    long double total = (long double)values.size();
    for (int h : histogram) {
        if (h) {
            long double p = (long double)h / total;
            result -= p * logl(p);
        }
    }
    return result;
}

static ull chooseSubtraction(ull minimum, const vector<ull>& values) {
    vector<ull> xs;

    auto add = [&](ull x) {
        if (x >= 1 && x <= minimum) xs.push_back(x);
    };

    if (minimum <= 4000) {
        for (ull x = 1; x <= minimum; ++x) add(x);
    } else {
        for (int k = 0; k <= 30; ++k) {
            ull p = 1ULL << k;
            add(p);
            add(p - 1);
            add(p + 1);
            add(minimum - p);
            add(minimum - (p - 1));
            add(minimum - (p + 1));
        }

        for (int d = 0; d <= 100; ++d) add(minimum - (ull)d);
        for (int d = 1; d <= 10; ++d) add(minimum / (ull)d);
        add(minimum / 2 + 1);
        add(minimum / 3 + 1);
        add(minimum * 2 / 3);
        add(minimum * 3 / 4);

        for (int i = 0; i < 3000; ++i) {
            add(1 + nextRandom() % minimum);
        }
    }

    sort(xs.begin(), xs.end());
    xs.erase(unique(xs.begin(), xs.end()), xs.end());

    vector<ull> smallValues;
    size_t smallSize = min<size_t>(values.size(), 5000);
    smallValues.reserve(smallSize);
    for (size_t i = 0; i < smallSize; ++i) {
        smallValues.push_back(values[i * values.size() / smallSize]);
    }

    ull bestX = minimum;
    long double bestEntropy = -1;

    if ((long double)xs.size() * (long double)values.size() <= 30000000.0L) {
        for (ull x : xs) {
            long double e = entropyOf(values, x);
            if (e > bestEntropy) {
                bestEntropy = e;
                bestX = x;
            }
        }
    } else {
        vector<pair<long double, ull>> preliminary;
        preliminary.reserve(xs.size());
        for (ull x : xs) {
            preliminary.push_back({entropyOf(smallValues, x), x});
        }

        sort(preliminary.begin(), preliminary.end(),
             [](const pair<long double, ull>& a,
                const pair<long double, ull>& b) {
                 if (a.first != b.first) return a.first > b.first;
                 return a.second < b.second;
             });

        if (preliminary.size() > 100) preliminary.resize(100);

        for (const auto& entry : preliminary) {
            long double e = entropyOf(values, entry.second);
            if (e > bestEntropy) {
                bestEntropy = e;
                bestX = entry.second;
            }
        }
    }

    return bestX;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int initialCount;
    if (!(cin >> initialCount)) return 0;
    if (initialCount < 1 || initialCount > 30) return 0;

    CandidateSet candidates;

    ull current = (1ULL << initialCount) - 1;
    while (current <= LIMIT) {
        candidates.add((u32)current);

        int t = __builtin_ctzll(current);
        ull r = current + (1ULL << t);
        ull next = (((r ^ current) >> 2) >> t) | r;
        if (next <= current) break;
        current = next;
    }

    ull total = candidates.count();
    ull subtracted = 0;

    while (total > 1) {
        u32 firstOriginal = candidates.first();
        ull minimum = (ull)firstOriginal - subtracted;

        if (minimum == 0) {
            cout << "! " << subtracted << '\n' << flush;
            return 0;
        }

        vector<ull> values = candidates.sample(
            subtracted, total, (size_t)min<ull>(total, 30000)
        );

        ull x = chooseSubtraction(minimum, values);

        cout << "- " << x << '\n' << flush;

        int response;
        if (!(cin >> response) || response < 0) return 0;

        subtracted += x;

        if (response == 0) {
            cout << "! " << subtracted << '\n' << flush;
            return 0;
        }

        total = candidates.filter(subtracted, response);
        if (total == 0) return 0;
    }

    if (total == 1) {
        cout << "! " << candidates.first() << '\n' << flush;
    }

    return 0;
}

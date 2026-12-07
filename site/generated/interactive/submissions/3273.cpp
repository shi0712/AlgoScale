#include <bits/stdc++.h>
using namespace std;

using u128 = unsigned __int128;

static int N, K, knownT;
static vector<int> known;
static uint64_t rngState;

static constexpr int BLOCK = 40;
static constexpr int SMALL = 22;
static constexpr int MAXQ = 10;

static constexpr int HCAP = 1 << 21;
static constexpr int MAX_SUMS = 1 << 20;
static constexpr size_t MAX_CANDIDATES = 200000;
static constexpr size_t MAX_REFINE_CANDIDATES = 100000;

static inline uint64_t nextRand() {
    uint64_t z = (rngState += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

static inline uint64_t mix64(uint64_t x) {
    x ^= x >> 30;
    x *= 0xbf58476d1ce4e5b9ULL;
    x ^= x >> 27;
    x *= 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

static void assignRange(int l, int r, int value) {
    for (int i = l; i < r; ++i) {
        if (known[i] == -1) {
            known[i] = value;
            if (value) ++knownT;
        }
    }
}

static void assignBlock(int l, int m, uint64_t mask) {
    for (int i = 0; i < m; ++i) {
        if (known[l + i] == -1) {
            int value = (int)((mask >> i) & 1ULL);
            known[l + i] = value;
            if (value) ++knownT;
        }
    }
}

// Already known positions are kept correct. S contains unknown positions.
// The returned value is the number of true answers inside S.
static int ask(const vector<int>& S) {
    string s(N, 'F');
    for (int i = 0; i < N; ++i) {
        if (known[i] == 1) s[i] = 'T';
    }
    for (int p : S) s[p] = 'T';

    cout << s << '\n';
    cout.flush();

    int response;
    if (!(cin >> response)) exit(0);
    if (response == -1 || response == N) exit(0);

    int numerator = response - N + (int)S.size() + K - knownT;
    return numerator / 2;
}

static int askRange(int l, int len) {
    vector<int> S;
    S.reserve(len);
    for (int i = 0; i < len; ++i) S.push_back(l + i);
    return ask(S);
}

static int askMask(int l, int m, uint64_t mask) {
    vector<int> S;
    while (mask) {
        int b = __builtin_ctzll(mask);
        S.push_back(l + b);
        mask &= mask - 1;
    }
    return ask(S);
}

static int worstCost[BLOCK + 1][BLOCK + 1];
static int worstSplit[BLOCK + 1][BLOCK + 1];

static void initWorst() {
    const int INF = 1000000;
    for (int m = 1; m <= BLOCK; ++m) {
        worstCost[m][0] = worstCost[m][m] = 0;
        for (int k = 1; k < m; ++k) {
            int best = INF;
            int bestA = 1;
            for (int a = 1; a < m; ++a) {
                int mx = 0;
                int lo = max(0, k - (m - a));
                int hi = min(a, k);
                for (int j = lo; j <= hi; ++j) {
                    mx = max(mx, worstCost[a][j] +
                                   worstCost[m - a][k - j]);
                }
                int value = 1 + mx;
                if (value < best ||
                    (value == best && abs(2 * a - m) < abs(2 * bestA - m))) {
                    best = value;
                    bestA = a;
                }
            }
            worstCost[m][k] = best;
            worstSplit[m][k] = bestA;
        }
    }
}

static void solveKnown(int l, int len, int ones) {
    if (ones == 0) {
        assignRange(l, l + len, 0);
        return;
    }
    if (ones == len) {
        assignRange(l, l + len, 1);
        return;
    }

    int a = worstSplit[len][ones];
    int leftOnes = askRange(l, a);
    solveKnown(l, a, leftOnes);
    solveKnown(l + a, len - a, ones - leftOnes);
}

// Exhaustive candidate-set solver for small blocks.
static bool solveSmall(int l, int m, int ones) {
    uint32_t full = (1u << m) - 1;
    vector<uint32_t> candidates;
    for (uint32_t mask = 0; mask <= full; ++mask) {
        if (__builtin_popcount(mask) == ones) candidates.push_back(mask);
    }

    if (candidates.empty()) return false;
    if (candidates.size() == 1) {
        assignBlock(l, m, candidates[0]);
        return true;
    }

    while (candidates.size() > 1) {
        if (candidates.size() == 2) {
            // If this sheet is correct, ask() terminates successfully.
            // Otherwise the other candidate is necessarily the answer.
            askMask(l, m, candidates[0]);
            assignBlock(l, m, candidates[1]);
            return true;
        }

        uint32_t first = candidates[0];
        uint32_t difference = 0;
        for (uint32_t c : candidates) difference |= (c ^ first);

        uint32_t bestMask = 0;
        long long bestScore = LLONG_MAX;

        auto evaluate = [&](uint32_t mask) {
            if (mask == 0) return;
            int freq[SMALL + 1] = {};
            int groups = 0;
            for (uint32_t c : candidates) {
                int v = __builtin_popcount(c & mask);
                if (freq[v]++ == 0) ++groups;
            }
            if (groups < 2) return;

            long long score = 0;
            for (int v = 0; v <= m; ++v) {
                score += 1LL * freq[v] * freq[v];
            }
            if (score < bestScore) {
                bestScore = score;
                bestMask = mask;
            }
        };

        evaluate(difference);
        evaluate(full ^ difference);
        evaluate(first);
        evaluate(full ^ first);

        uint32_t bits = difference;
        while (bits) {
            uint32_t bit = bits & -bits;
            evaluate(bit);
            bits ^= bit;
        }

        int trials;
        if (candidates.size() > 100000) trials = 32;
        else if (candidates.size() > 20000) trials = 64;
        else trials = 160;

        for (int it = 0; it < trials; ++it) {
            evaluate((uint32_t)(nextRand() & full));
            evaluate((uint32_t)(nextRand() & difference));
        }

        if (bestMask == 0) bestMask = difference & -difference;

        int value = askMask(l, m, bestMask);
        vector<uint32_t> next;
        next.reserve(candidates.size());
        for (uint32_t c : candidates) {
            if (__builtin_popcount(c & bestMask) == value) {
                next.push_back(c);
            }
        }

        if (next.empty() || next.size() == candidates.size()) return false;
        candidates.swap(next);
    }

    assignBlock(l, m, candidates[0]);
    return true;
}

static void shuffleVec(vector<int>& v) {
    for (int i = (int)v.size() - 1; i > 0; --i) {
        int j = (int)(nextRand() % (uint64_t)(i + 1));
        swap(v[i], v[j]);
    }
}

static uint64_t sumKey(int a, int b, int bits) {
    uint64_t key = 0;
    uint64_t mul = 1;
    for (int j = 0; j < bits; ++j) {
        int value = ((a >> j) & 1) + ((b >> j) & 1);
        key += (uint64_t)value * mul;
        mul *= 3;
    }
    return key;
}

static vector<uint16_t> codeSet[10];

static void initCodeSets() {
    for (int bits = 5; bits <= 9; ++bits) {
        int total = 1 << bits;
        int lowWeight = max(1, bits / 3);
        int highWeight = bits - lowWeight;

        vector<int> pool;
        for (int c = 1; c + 1 < total; ++c) {
            int w = __builtin_popcount((unsigned)c);
            if (w >= lowWeight && w <= highWeight) pool.push_back(c);
        }

        int target = min(40, (int)pool.size());
        vector<int> bestSel;

        for (int restart = 0; restart < 24 && (int)bestSel.size() < target;
             ++restart) {
            shuffleVec(pool);
            vector<int> sel;
            unordered_set<uint64_t> sums;
            sums.reserve(2000);

            for (int c : pool) {
                bool ok = true;
                for (int s : sel) {
                    if (sums.count(sumKey(c, s, bits))) {
                        ok = false;
                        break;
                    }
                }
                if (ok) {
                    for (int s : sel) sums.insert(sumKey(c, s, bits));
                    sel.push_back(c);
                    if ((int)sel.size() == target) break;
                }
            }

            if (sel.size() > bestSel.size()) bestSel = sel;
        }

        vector<int> sel = bestSel;
        vector<char> used(total, 0);
        for (int c : sel) used[c] = 1;

        unordered_set<uint64_t> sums;
        sums.reserve(2000);
        for (int i = 0; i < (int)sel.size(); ++i) {
            for (int j = i + 1; j < (int)sel.size(); ++j) {
                sums.insert(sumKey(sel[i], sel[j], bits));
            }
        }

        while ((int)sel.size() < target) {
            int best = -1;
            int bestScore = INT_MIN;
            for (int c : pool) {
                if (used[c]) continue;

                int md = bits;
                for (int s : sel) {
                    md = min(md, __builtin_popcount((unsigned)(c ^ s)));
                }

                int collisions = 0;
                for (int s : sel) {
                    if (sums.count(sumKey(c, s, bits))) ++collisions;
                }

                int score = md * 100 - collisions * 200 +
                            (int)(nextRand() % 1000);
                if (score > bestScore) {
                    bestScore = score;
                    best = c;
                }
            }

            if (best == -1) break;
            for (int s : sel) sums.insert(sumKey(best, s, bits));
            sel.push_back(best);
            used[best] = 1;
        }

        codeSet[bits].assign(sel.begin(), sel.end());
    }
}

static vector<u128> hashKeys(HCAP);
static vector<uint32_t> hashVals(HCAP);
static vector<u128> subsetSums(MAX_SUMS);

static inline size_t hashPos(u128 x) {
    uint64_t lo = (uint64_t)x;
    uint64_t hi = (uint64_t)(x >> 64);
    uint64_t h = mix64(lo ^ mix64(hi + 0xd6e8feb86659fd93ULL));
    return (size_t)(h & (HCAP - 1));
}

static inline void insertLeft(u128 key, uint32_t mask) {
    size_t p = hashPos(key);
    while (hashVals[p] != 0) p = (p + 1) & (HCAP - 1);
    hashKeys[p] = key;
    hashVals[p] = mask + 1;
}

struct DecodeResult {
    vector<uint64_t> candidates;
    bool tooMany = false;
};

static DecodeResult decodeBlock(
    int m, int q,
    const array<int, MAXQ>& response,
    const array<uint64_t, MAXQ>& rows) {

    fill(hashVals.begin(), hashVals.end(), 0);

    u128 col[BLOCK] = {};
    for (int r = 0; r < q; ++r) {
        uint64_t bits = rows[r];
        while (bits) {
            int b = __builtin_ctzll(bits);
            col[b] |= ((u128)1) << (8 * r);
            bits &= bits - 1;
        }
    }

    u128 packedResponse = 0;
    u128 guards = 0;
    for (int r = 0; r < q; ++r) {
        packedResponse |= ((u128)response[r]) << (8 * r);
        guards |= ((u128)1) << (8 * r + 7);
    }

    int h = m / 2;
    int leftCount = 1 << h;
    int rightCount = 1 << (m - h);

    subsetSums[0] = 0;
    insertLeft(0, 0);

    for (uint32_t mask = 1; mask < (uint32_t)leftCount; ++mask) {
        int b = __builtin_ctz(mask);
        subsetSums[mask] =
            subsetSums[mask & (mask - 1)] + col[b];
        insertLeft(subsetSums[mask], mask);
    }

    DecodeResult result;
    result.candidates.reserve(64);
    u128 guardedResponse = packedResponse | guards;

    for (uint32_t rightMask = 0; rightMask < (uint32_t)rightCount; ++rightMask) {
        if (rightMask) {
            int b = __builtin_ctz(rightMask);
            subsetSums[rightMask] =
                subsetSums[rightMask & (rightMask - 1)] + col[h + b];
        }

        u128 rightSum = subsetSums[rightMask];
        u128 target = guardedResponse - rightSum;

        if ((target & guards) != guards) continue;
        u128 leftKey = target & ~guards;

        size_t p = hashPos(leftKey);
        while (hashVals[p] != 0) {
            if (hashKeys[p] == leftKey) {
                uint64_t candidate =
                    ((uint64_t)rightMask << h) |
                    (uint64_t)(hashVals[p] - 1);
                result.candidates.push_back(candidate);
                if (result.candidates.size() > MAX_CANDIDATES) {
                    result.tooMany = true;
                    return result;
                }
            }
            p = (p + 1) & (HCAP - 1);
        }
    }

    return result;
}

static bool refineCandidates(int l, int m, vector<uint64_t>& candidates) {
    if (candidates.empty() || candidates.size() > MAX_REFINE_CANDIDATES) {
        return false;
    }
    if (candidates.size() == 1) {
        assignBlock(l, m, candidates[0]);
        return true;
    }
    if (candidates.size() == 2) {
        askMask(l, m, candidates[0]);
        assignBlock(l, m, candidates[1]);
        return true;
    }

    uint64_t fullMask = (1ULL << m) - 1;

    while (candidates.size() > 1) {
        if (candidates.size() == 2) {
            askMask(l, m, candidates[0]);
            assignBlock(l, m, candidates[1]);
            return true;
        }

        uint64_t difference = 0;
        uint64_t first = candidates[0];
        for (uint64_t c : candidates) difference |= (c ^ first);

        uint64_t bestMask = 0;
        long long bestScore = LLONG_MAX;
        size_t candidateCount = candidates.size();

        auto evaluate = [&](uint64_t mask) {
            if (mask == 0) return;
            int freq[BLOCK + 1] = {};
            int groups = 0;
            for (uint64_t c : candidates) {
                int v = __builtin_popcountll(c & mask);
                if (freq[v]++ == 0) ++groups;
            }
            if (groups < 2) return;

            long long score = 0;
            for (int v = 0; v <= m; ++v) {
                score += 1LL * freq[v] * freq[v];
            }
            if (score < bestScore) {
                bestScore = score;
                bestMask = mask;
            }
        };

        evaluate(difference);
        evaluate(fullMask ^ difference);
        evaluate(first);
        evaluate(fullMask ^ first);

        uint64_t bits = difference;
        while (bits) {
            uint64_t bit = bits & -bits;
            evaluate(bit);
            bits ^= bit;
        }

        int trials;
        if (candidateCount > 100000) trials = 24;
        else if (candidateCount > 20000) trials = 48;
        else if (candidateCount > 3000) trials = 96;
        else trials = 192;

        for (int it = 0; it < trials; ++it) {
            evaluate(nextRand() & fullMask);
            evaluate(nextRand() & difference);
        }

        if (bestMask == 0) bestMask = difference & -difference;

        int value = askMask(l, m, bestMask);
        vector<uint64_t> next;
        next.reserve(candidates.size());
        for (uint64_t c : candidates) {
            if (__builtin_popcountll(c & bestMask) == value) {
                next.push_back(c);
            }
        }

        if (next.empty() || next.size() == candidates.size()) return false;
        candidates.swap(next);
    }

    assignBlock(l, m, candidates[0]);
    return true;
}

static void processBlock(int l, int m, int ones, int q) {
    array<uint64_t, MAXQ> rows{};
    array<int, MAXQ> response{};

    uint64_t fullMask = (1ULL << m) - 1;
    rows[0] = fullMask;
    response[0] = ones;

    int bits = q - 1;
    for (int i = 0; i < m; ++i) {
        int code = codeSet[bits][i];
        for (int r = 1; r < q; ++r) {
            if ((code >> (r - 1)) & 1) rows[r] |= 1ULL << i;
        }
    }

    for (int r = 1; r < q; ++r) {
        response[r] = askMask(l, m, rows[r]);
    }

    DecodeResult decoded = decodeBlock(m, q, response, rows);

    if (!decoded.tooMany && decoded.candidates.size() == 1) {
        assignBlock(l, m, decoded.candidates[0]);
        return;
    }

    if (!decoded.tooMany && !decoded.candidates.empty() &&
        refineCandidates(l, m, decoded.candidates)) {
        return;
    }

    solveKnown(l, m, ones);
}

static void finish() {
    string s(N, 'F');
    for (int i = 0; i < N; ++i) {
        if (known[i] == 1) s[i] = 'T';
    }

    cout << s << '\n';
    cout.flush();

    int response;
    if (cin >> response) {
        if (response == -1 || response == N) exit(0);
    }
    exit(0);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> N)) return 0;

    rngState = (uint64_t)chrono::steady_clock::now().time_since_epoch().count();
    rngState ^= (uint64_t)N << 32;

    known.assign(N, -1);
    knownT = 0;

    initWorst();

    string initial(N, 'F');
    cout << initial << '\n';
    cout.flush();

    int firstResponse;
    if (!(cin >> firstResponse)) return 0;
    if (firstResponse == -1 || firstResponse == N) return 0;

    K = N - firstResponse;

    if (K == N) {
        assignRange(0, N, 1);
        finish();
    }

    if (N <= SMALL) {
        if (!solveSmall(0, N, K)) solveKnown(0, N, K);
        finish();
    }

    initCodeSets();

    for (int l = 0; l < N; l += BLOCK) {
        int m = min(BLOCK, N - l);
        bool last = (l + m == N);

        int ones;
        if (last) {
            ones = K - knownT;
        } else {
            ones = askRange(l, m);
        }

        if (ones == 0 || ones == m) {
            assignRange(l, l + m, ones == m ? 1 : 0);
            continue;
        }

        if (m <= SMALL) {
            if (!solveSmall(l, m, ones)) solveKnown(l, m, ones);
            continue;
        }

        int q = min(MAXQ, max(6, (m + 3) / 4));
        int sparseCost = worstCost[m][min(ones, m - ones)];

        if (sparseCost <= q - 1) {
            solveKnown(l, m, ones);
        } else {
            processBlock(l, m, ones, q);
        }
    }

    finish();
    return 0;
}

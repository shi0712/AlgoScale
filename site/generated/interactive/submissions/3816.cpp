#include <bits/stdc++.h>
using namespace std;

using u32 = uint32_t;
using u64 = uint64_t;

static inline u64 splitmix64(u64 x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

struct Entry {
    u64 key;
    u32 idx;
    u32 cnt;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    u64 seed = chrono::steady_clock::now().time_since_epoch().count();
    seed ^= (u64)(uintptr_t)&seed;
    mt19937_64 rng(seed);

    auto sendSheet = [&](const string& s) -> int {
        cout << s << '\n' << flush;
        int r;
        if (!(cin >> r)) exit(0);
        if (r == -1) exit(0);
        if (r == n) exit(0);
        return r;
    };

    string baseSheet(n, 'F');
    int baseline = sendSheet(baseSheet);
    int totalOnes = n - baseline;

    const int BLOCK = 20;
    int blocks = (n + BLOCK - 1) / BLOCK;

    vector<int> blockSize(blocks), blockCount(blocks);
    for (int i = 0; i < blocks; ++i) {
        int st = i * BLOCK;
        blockSize[i] = min(BLOCK, n - st);
    }

    auto makeLocalQuery = [&](int start, u64 mask) -> string {
        string s(n, 'F');
        u64 m = mask;
        while (m) {
            int b = __builtin_ctzll(m);
            m &= m - 1;
            int pos = start + b;
            if (0 <= pos && pos < n) s[pos] = 'T';
        }
        return s;
    };

    auto queryLocalCount = [&](int start, u64 mask, int size) -> int {
        string s = makeLocalQuery(start, mask);
        int r = sendSheet(s);
        return (r - baseline + size) / 2;
    };

    int sumKnown = 0;
    for (int i = 0; i + 1 < blocks; ++i) {
        int sz = blockSize[i];
        u64 full = (sz == 64 ? ~0ULL : ((1ULL << sz) - 1));
        int c = queryLocalCount(i * BLOCK, full, sz);
        blockCount[i] = c;
        sumKnown += c;
    }
    blockCount[blocks - 1] = totalOnes - sumKnown;

    vector<u32> blockMask(blocks, 0);

    u64 C[25][25]{};
    for (int i = 0; i <= 24; ++i) {
        C[i][0] = C[i][i] = 1;
        for (int j = 1; j < i; ++j) C[i][j] = C[i - 1][j - 1] + C[i - 1][j];
    }

    auto iterateCombinations = [&](int len, int ones, auto&& func) {
        if (ones < 0 || ones > len) return;
        if (ones == 0) {
            func((u32)0);
            return;
        }
        u32 x = (1u << ones) - 1u;
        u32 limit = (1u << len);
        while (x < limit) {
            func(x);
            u32 low = x & (~x + 1u);
            u32 nxt = x + low;
            x = nxt | (((nxt ^ x) >> 2) / low);
        }
    };

    auto hashMaskWithWeights = [&](u32 mask, const vector<u64>& col, int offset) -> u64 {
        u64 h = 0;
        while (mask) {
            int b = __builtin_ctz(mask);
            mask &= mask - 1;
            h += col[offset + b];
        }
        return h;
    };

    auto solveBySingleton = [&](int startA, int lenA, int blockA,
                                int startB, int lenB, int blockB) {
        u32 ma = 0, mb = 0;
        for (int i = 0; i < lenA; ++i) {
            int c = queryLocalCount(startA, 1ULL << i, 1);
            if (c == 1) ma |= (1u << i);
        }
        for (int i = 0; i < lenB; ++i) {
            int c = queryLocalCount(startB, 1ULL << i, 1);
            if (c == 1) mb |= (1u << i);
        }
        blockMask[blockA] = ma;
        if (blockB >= 0) blockMask[blockB] = mb;
    };

    auto solvePair = [&](int blockA, int blockB) {
        int startA = blockA * BLOCK;
        int lenA = blockSize[blockA];
        int countA = blockCount[blockA];

        int startB = (blockB >= 0 ? blockB * BLOCK : startA + lenA);
        int lenB = (blockB >= 0 ? blockSize[blockB] : 0);
        int countB = (blockB >= 0 ? blockCount[blockB] : 0);

        u64 waysA = C[lenA][countA];
        u64 waysB = (blockB >= 0 ? C[lenB][countB] : 1);

        if (waysA == 1 && waysB == 1) {
            blockMask[blockA] = (countA == lenA ? ((lenA == 32 ? 0xffffffffu : ((1u << lenA) - 1))) : 0u);
            if (blockB >= 0) {
                blockMask[blockB] = (countB == lenB ? ((lenB == 32 ? 0xffffffffu : ((1u << lenB) - 1))) : 0u);
            }
            return;
        }

        int totalLen = lenA + lenB;
        int start = startA;

        vector<u64> queryMasks;
        vector<int> targets;
        vector<u64> weights;

        auto addRandomQuery = [&]() {
            u64 mask = rng();
            if (totalLen < 64) mask &= ((1ULL << totalLen) - 1);
            else mask &= ~0ULL;

            int sz = __builtin_popcountll(mask);
            string s = makeLocalQuery(start, mask);
            int r = sendSheet(s);
            int cnt = (r - baseline + sz) / 2;

            queryMasks.push_back(mask);
            targets.push_back(cnt);
            weights.push_back(rng() | 1ULL);
        };

        double bits = log2((double)max<u64>(1, waysA)) +
                      (blockB >= 0 ? log2((double)max<u64>(1, waysB)) : 0.0);
        int initialQueries = max(3, (int)ceil(bits / 2.7 + 1.3));
        for (int i = 0; i < initialQueries; ++i) addRandomQuery();

        bool solved = false;
        int attempts = 0;

        while (!solved && attempts < 30) {
            ++attempts;

            int m = (int)queryMasks.size();
            vector<u64> col(totalLen, 0);
            u64 targetHash = 0;

            for (int t = 0; t < m; ++t) {
                targetHash += weights[t] * (u64)targets[t];
                u64 qm = queryMasks[t];
                while (qm) {
                    int b = __builtin_ctzll(qm);
                    qm &= qm - 1;
                    if (b < totalLen) col[b] += weights[t];
                }
            }

            size_t tableCap = 16;
            while (tableCap < (size_t)waysB * 2 + 1) tableCap <<= 1;
            vector<Entry> table(tableCap);
            size_t tableMask = tableCap - 1;

            auto insertHash = [&](u64 key, u32 idx) {
                size_t pos = splitmix64(key) & tableMask;
                while (table[pos].cnt != 0 && table[pos].key != key) {
                    pos = (pos + 1) & tableMask;
                }
                if (table[pos].cnt == 0) {
                    table[pos].key = key;
                    table[pos].idx = idx;
                    table[pos].cnt = 1;
                } else {
                    ++table[pos].cnt;
                }
            };

            auto findHash = [&](u64 key) -> const Entry* {
                size_t pos = splitmix64(key) & tableMask;
                while (table[pos].cnt != 0) {
                    if (table[pos].key == key) return &table[pos];
                    pos = (pos + 1) & tableMask;
                }
                return nullptr;
            };

            iterateCombinations(lenB, countB, [&](u32 maskB) {
                u64 h = hashMaskWithWeights(maskB, col, lenA);
                insertHash(h, maskB);
            });

            u64 matches = 0;
            u32 foundA = 0, foundB = 0;

            iterateCombinations(lenA, countA, [&](u32 maskA) {
                if (matches > 1) return;
                u64 hA = hashMaskWithWeights(maskA, col, 0);
                u64 wanted = targetHash - hA;
                const Entry* e = findHash(wanted);
                if (e) {
                    matches += e->cnt;
                    if (matches == e->cnt) {
                        foundA = maskA;
                        foundB = e->idx;
                    }
                }
            });

            if (matches == 1) {
                u64 combined = (u64)foundA | ((u64)foundB << lenA);
                bool ok = true;
                for (int t = 0; t < m; ++t) {
                    int got = __builtin_popcountll(combined & queryMasks[t]);
                    if (got != targets[t]) {
                        ok = false;
                        break;
                    }
                }
                if (ok) {
                    blockMask[blockA] = foundA;
                    if (blockB >= 0) blockMask[blockB] = foundB;
                    solved = true;
                    return;
                }
            }

            addRandomQuery();
        }

        if (!solved) {
            solveBySingleton(startA, lenA, blockA, startB, lenB, blockB);
        }
    };

    for (int i = 0; i < blocks; i += 2) {
        int b2 = (i + 1 < blocks ? i + 1 : -1);
        solvePair(i, b2);
    }

    string answer(n, 'F');
    for (int b = 0; b < blocks; ++b) {
        int st = b * BLOCK;
        u32 mask = blockMask[b];
        while (mask) {
            int bit = __builtin_ctz(mask);
            mask &= mask - 1;
            if (st + bit < n) answer[st + bit] = 'T';
        }
    }

    cout << answer << '\n' << flush;
    int finalResp;
    if (!(cin >> finalResp)) return 0;
    if (finalResp == -1) return 0;
    if (finalResp == n) return 0;

    if (!(cin)) return 0;

    string recovered(n, 'F');
    for (int i = 0; i < n; ++i) {
        string s(n, 'F');
        s[i] = 'T';
        int r = sendSheet(s);
        int bit = (r - baseline + 1) / 2;
        if (bit == 1) recovered[i] = 'T';
    }

    cout << recovered << '\n' << flush;
    int rr;
    if (!(cin >> rr)) return 0;
    if (rr == -1) return 0;
    return 0;
}

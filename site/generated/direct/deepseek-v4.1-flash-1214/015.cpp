#include <bits/stdc++.h>
using namespace std;

class FastInput {
    static constexpr size_t BUFSIZE = 1 << 20;
    char buf[BUFSIZE];
    size_t pos = 0, len = 0;

    inline char getChar() {
        if (pos == len) {
            len = fread(buf, 1, BUFSIZE, stdin);
            pos = 0;
            if (len == 0) return 0;
        }
        return buf[pos++];
    }

public:
    uint64_t nextUInt() {
        char c;
        do {
            c = getChar();
        } while (c <= ' ' && c != 0);

        uint64_t x = 0;
        while (c >= '0' && c <= '9') {
            x = x * 10 + (uint64_t)(c - '0');
            c = getChar();
        }
        return x;
    }
};

static uint64_t seedLo[32];
static uint64_t seedHi[32];
static uint64_t rankSeedLo[33];
static uint16_t rankSeedHi[33];

static inline uint64_t splitmix64(uint64_t &state) {
    uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

// Random-looking 80-bit fingerprint of a canonical basis row.
// Pivot position is incorporated through per-pivot random seeds.
static inline void hashRow(int pivot, uint32_t x, uint64_t &outLo, uint16_t &outHi) {
    uint64_t z = (uint64_t)x ^ seedLo[pivot];
    z ^= z >> 30;
    z *= 0xbf58476d1ce4e5b9ULL;
    z ^= z >> 27;
    z *= 0x94d049bb133111ebULL;
    z ^= z >> 31;
    outLo = z;

    uint64_t w = ((uint64_t)x ^ seedHi[pivot]) * 0x9e3779b97f4a7c15ULL;
    w ^= w >> 32;
    outHi = (uint16_t)(w >> 16);
}

static uint32_t radixCnt[1024];

// LSD radix sort of (lo, hi) pairs, interpreted as the 80-bit value
// (hi << 64) | lo.
static void radixSort80(vector<uint64_t> &lo, vector<uint16_t> &hi,
                        unique_ptr<uint64_t[]> &tmpLo,
                        unique_ptr<uint16_t[]> &tmpHi,
                        size_t &tmpCap) {
    const size_t n = lo.size();
    if (n <= 1) return;

    if (tmpCap < n) {
        tmpLo.reset(new uint64_t[n]);
        tmpHi.reset(new uint16_t[n]);
        tmpCap = n;
    }

    uint64_t *curLo = lo.data();
    uint16_t *curHi = hi.data();
    uint64_t *dstLo = tmpLo.get();
    uint16_t *dstHi = tmpHi.get();

    // 80 bits = 8 digits of 10 bits.
    for (int pass = 0; pass < 8; ++pass) {
        memset(radixCnt, 0, sizeof(radixCnt));

        if (pass < 6) {
            const int shift = pass * 10;
            for (size_t i = 0; i < n; ++i) {
                uint32_t d = (uint32_t)((curLo[i] >> shift) & 1023ULL);
                ++radixCnt[d];
            }
        } else if (pass == 6) {
            for (size_t i = 0; i < n; ++i) {
                uint32_t d = (uint32_t)(((curLo[i] >> 60) |
                                         ((uint64_t)curHi[i] << 4)) & 1023ULL);
                ++radixCnt[d];
            }
        } else {
            for (size_t i = 0; i < n; ++i) {
                ++radixCnt[curHi[i] >> 6];
            }
        }

        uint32_t sum = 0;
        for (int j = 0; j < 1024; ++j) {
            uint32_t c = radixCnt[j];
            radixCnt[j] = sum;
            sum += c;
        }

        if (pass < 6) {
            const int shift = pass * 10;
            for (size_t i = 0; i < n; ++i) {
                uint32_t d = (uint32_t)((curLo[i] >> shift) & 1023ULL);
                uint32_t p = radixCnt[d]++;
                dstLo[p] = curLo[i];
                dstHi[p] = curHi[i];
            }
        } else if (pass == 6) {
            for (size_t i = 0; i < n; ++i) {
                uint32_t d = (uint32_t)(((curLo[i] >> 60) |
                                         ((uint64_t)curHi[i] << 4)) & 1023ULL);
                uint32_t p = radixCnt[d]++;
                dstLo[p] = curLo[i];
                dstHi[p] = curHi[i];
            }
        } else {
            for (size_t i = 0; i < n; ++i) {
                uint32_t d = curHi[i] >> 6;
                uint32_t p = radixCnt[d]++;
                dstLo[p] = curLo[i];
                dstHi[p] = curHi[i];
            }
        }

        swap(curLo, dstLo);
        swap(curHi, dstHi);
    }

    // 8 swaps: final result is back in lo/hi.
}

int main() {
    FastInput in;

    uint64_t rngState =
        (uint64_t)chrono::steady_clock::now().time_since_epoch().count() ^
        0x123456789abcdef0ULL;

    for (int p = 0; p < 32; ++p) {
        seedLo[p] = splitmix64(rngState);
        seedHi[p] = splitmix64(rngState);
    }
    for (int t = 0; t <= 32; ++t) {
        rankSeedLo[t] = splitmix64(rngState);
        rankSeedHi[t] = (uint16_t)splitmix64(rngState);
    }

    const size_t T = (size_t)in.nextUInt();

    string output;
    output.reserve(T * 12 + 16);

    vector<uint64_t> keysLo;
    vector<uint16_t> keysHi;
    vector<uint32_t> rankOneValues;

    unique_ptr<uint64_t[]> tmpLo;
    unique_ptr<uint16_t[]> tmpHi;
    size_t tmpCap = 0;

    for (size_t tc = 0; tc < T; ++tc) {
        const int n = (int)in.nextUInt();

        keysLo.clear();
        keysHi.clear();
        rankOneValues.clear();

        const size_t maxCandidates = (size_t)30 * (size_t)n;
        if (keysLo.capacity() < maxCandidates) {
            keysLo.reserve(maxCandidates);
            keysHi.reserve(maxCandidates);
        }
        if (rankOneValues.capacity() < (size_t)n) {
            rankOneValues.reserve((size_t)n);
        }

        uint32_t basis[32] = {};
        int posBasis[32] = {};

        bool hasZero = false;
        bool hasFull = false;

        for (int i = 1; i <= n; ++i) {
            uint32_t a = (uint32_t)in.nextUInt();

            if (a == 0) {
                hasZero = true;
                continue;
            }

            rankOneValues.push_back(a);

            // Insert into max-position linear basis.
            uint32_t x = a;
            int pos = i;

            while (x != 0) {
                int j = 31 - __builtin_clz(x);

                if (basis[j] == 0) {
                    basis[j] = x;
                    posBasis[j] = pos;
                    break;
                }

                if (posBasis[j] < pos) {
                    swap(posBasis[j], pos);
                    swap(basis[j], x);
                }

                x ^= basis[j];
            }

            // Collect current basis vectors with their positions.
            uint64_t ordered[32];
            int k = 0;
            for (int j = 0; j < 32; ++j) {
                if (basis[j] != 0) {
                    ordered[k++] =
                        ((uint64_t)(uint32_t)posBasis[j] << 32) | basis[j];
                }
            }

            if (k == 32) hasFull = true;

            if (k >= 2) {
                sort(ordered, ordered + k, greater<uint64_t>());

                // RREF basis for the prefix of ordered[].
                uint32_t rb[32];
                uint64_t contribLo[32];
                uint16_t contribHi[32];

                uint32_t selectedMask = 0;
                uint64_t totalLo = 0;
                uint16_t totalHi = 0;

                const int limit = (k < 31 ? k : 31);

                for (int t = 1; t <= limit; ++t) {
                    uint32_t v = (uint32_t)ordered[t - 1];
                    int pivot = 31 - __builtin_clz(v);

                    uint32_t cur = v;

                    // Eliminate already selected lower pivots from cur.
                    uint32_t present = cur & selectedMask;
                    while (present != 0) {
                        int q = 31 - __builtin_clz(present);
                        cur ^= rb[q];
                        present ^= (1u << q);
                    }

                    // Clear the new pivot from selected higher rows.
                    if (pivot < 31) {
                        uint32_t higher =
                            selectedMask & (~0u << (pivot + 1));

                        while (higher != 0) {
                            int h = 31 - __builtin_clz(higher);
                            higher ^= (1u << h);

                            if ((rb[h] >> pivot) & 1u) {
                                totalLo ^= contribLo[h];
                                totalHi ^= contribHi[h];

                                rb[h] ^= cur;
                                hashRow(h, rb[h], contribLo[h], contribHi[h]);

                                totalLo ^= contribLo[h];
                                totalHi ^= contribHi[h];
                            }
                        }
                    }

                    // Insert the new pivot row.
                    rb[pivot] = cur;
                    selectedMask |= (1u << pivot);

                    hashRow(pivot, cur, contribLo[pivot], contribHi[pivot]);
                    totalLo ^= contribLo[pivot];
                    totalHi ^= contribHi[pivot];

                    // Rank 1 and rank 32 are handled separately.
                    if (t >= 2) {
                        keysLo.push_back(totalLo ^ rankSeedLo[t]);
                        keysHi.push_back(
                            (uint16_t)(totalHi ^ rankSeedHi[t]));
                    }
                }
            }
        }

        // Count distinct one-dimensional subspaces = distinct nonzero values.
        sort(rankOneValues.begin(), rankOneValues.end());
        uint64_t distinctRankOne = 0;
        if (!rankOneValues.empty()) {
            distinctRankOne = 1;
            for (size_t i = 1; i < rankOneValues.size(); ++i) {
                if (rankOneValues[i] != rankOneValues[i - 1]) {
                    ++distinctRankOne;
                }
            }
        }

        // Deduplicate all rank 2..31 subspaces.
        uint64_t distinctMiddle = 0;
        if (!keysLo.empty()) {
            radixSort80(keysLo, keysHi, tmpLo, tmpHi, tmpCap);

            distinctMiddle = 1;
            const size_t m = keysLo.size();
            for (size_t i = 1; i < m; ++i) {
                if (keysLo[i] != keysLo[i - 1] ||
                    keysHi[i] != keysHi[i - 1]) {
                    ++distinctMiddle;
                }
            }
        }

        uint64_t answer = distinctMiddle + distinctRankOne;
        if (hasZero) ++answer;
        if (hasFull) ++answer;

        output += to_string(answer);
        output.push_back('\n');
    }

    fwrite(output.data(), 1, output.size(), stdout);
    return 0;
}

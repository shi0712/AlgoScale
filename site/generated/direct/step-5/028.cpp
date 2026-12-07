#include <bits/stdc++.h>
using namespace std;

using u32 = uint32_t;
using u64 = uint64_t;

static constexpr int MOD = 998244353;
static constexpr int MAXA = 6000;
static constexpr int THRESHOLD = 61;

static inline u32 mulmod(u32 a, u32 b) {
    return (u64)a * b % MOD;
}

static inline u32 addmod(u32 a, u32 b) {
    u32 s = a + b;
    if (s >= MOD) s -= MOD;
    return s;
}

u32 modpow(u32 a, int e) {
    u32 r = 1;
    while (e) {
        if (e & 1) r = mulmod(r, a);
        a = mulmod(a, a);
        e >>= 1;
    }
    return r;
}

// After this transform:
// f[mask] = product of original f[t] over all t subset of mask.
void subsetProductZeta(vector<u32>& f, int bits) {
    int n = 1 << bits;
    for (int bit = 0; bit < bits; ++bit) {
        int step = 1 << bit;
        for (int start = 0; start < n; start += (step << 1)) {
            u32* base = f.data() + start;
            for (int j = 0; j < step; ++j) {
                base[step + j] = mulmod(base[step + j], base[j]);
            }
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<int> cnt(MAXA + 1, 0);
    for (int i = 0; i < n; ++i) {
        int a;
        cin >> a;
        ++cnt[a];
    }

    // Smallest prime factors.
    vector<int> spf(MAXA + 1, 0);
    for (int i = 2; i <= MAXA; ++i) {
        if (spf[i] != 0) continue;
        spf[i] = i;
        if ((long long)i * i <= MAXA) {
            for (int j = i * i; j <= MAXA; j += i) {
                if (spf[j] == 0) spf[j] = i;
            }
        }
    }

    // Inverses modulo MOD.
    vector<u32> inv(MAXA + 1);
    inv[1] = 1;
    for (int i = 2; i <= MAXA; ++i) {
        inv[i] = MOD - (u64)(MOD / i) * inv[MOD % i] % MOD;
    }

    vector<vector<int>> fac(MAXA + 1);
    vector<char> relevant(MAXA + 1, false);
    vector<u32> c(MAXA + 1, 1); // c[a] = (1+a)^cnt[a]

    for (int a = 1; a <= MAXA; ++a) {
        if (cnt[a] == 0) continue;

        int x = a;
        while (x > 1) {
            int p = spf[x];
            fac[a].push_back(p);
            relevant[p] = true;
            while (x % p == 0) x /= p;
        }
        c[a] = modpow((u32)(1 + a), cnt[a]);
    }

    // Only these primes > 61 can share a number <= 6000
    // with another prime > 61.
    static const int specialPrimes[6] = {67, 71, 73, 79, 83, 89};
    vector<int> specialIndex(MAXA + 1, -1);
    for (int i = 0; i < 6; ++i) {
        specialIndex[specialPrimes[i]] = i;
    }

    // Relevant primes <= 61.
    vector<int> smallPrimes;
    for (int p = 2; p <= THRESHOLD; ++p) {
        if (relevant[p]) smallPrimes.push_back(p);
    }

    int m = (int)smallPrimes.size();
    int N = 1 << m;

    vector<int> smallIndex(MAXA + 1, -1);
    for (int i = 0; i < m; ++i) {
        smallIndex[smallPrimes[i]] = i;
    }

    // For small-only a, grouped by its largest prime factor.
    // The stored mask excludes that largest prime.
    vector<vector<pair<int, u32>>> smallGroups(m);

    // Ordinary multiples of each large prime.
    vector<vector<pair<int, u32>>> specialItems(6);
    vector<vector<pair<int, u32>>> regularItems(MAXA + 1);
    vector<char> isRegularLarge(MAXA + 1, false);

    // edgeC[i][j] is the contribution of values whose only large
    // prime factors are specialPrimes[i] and specialPrimes[j].
    u32 edgeC[6][6];
    for (int i = 0; i < 6; ++i)
        for (int j = 0; j < 6; ++j)
            edgeC[i][j] = 1;

    u32 cOne = 1;

    for (int a = 1; a <= MAXA; ++a) {
        if (cnt[a] == 0) continue;

        vector<int> large;
        int smallMask = 0;

        for (int p : fac[a]) {
            if (p <= THRESHOLD) {
                smallMask |= (1 << smallIndex[p]);
            } else {
                large.push_back(p);
            }
        }

        if (large.empty()) {
            if (a == 1) {
                cOne = c[a];
            } else {
                int largest = fac[a].back();
                int k = smallIndex[largest];
                int maskWithoutLargest =
                    smallMask & ~(1 << k);
                smallGroups[k].push_back({maskWithoutLargest, c[a]});
            }
        } else if (large.size() == 1) {
            int p = large[0];
            int si = specialIndex[p];
            if (si != -1) {
                specialItems[si].push_back({smallMask, c[a]});
            } else {
                regularItems[p].push_back({smallMask, c[a]});
                isRegularLarge[p] = true;
            }
        } else if (large.size() == 2) {
            // With threshold 61, such a value is exactly p*q:
            // 2 * 67 * 71 > 6000.
            int i = specialIndex[large[0]];
            int j = specialIndex[large[1]];
            edgeC[i][j] = mulmod(edgeC[i][j], c[a]);
            edgeC[j][i] = edgeC[i][j];
        }
    }

    // Global factor T = product over relevant primes (1 - 1/p).
    // The six special primes are included even when irrelevant;
    // their extra factors cancel against their DP factors.
    u32 T = 1;
    for (int p = 2; p <= MAXA; ++p) {
        if (relevant[p]) {
            T = mulmod(T, mulmod((u32)(p - 1), inv[p]));
        }
    }
    for (int p : specialPrimes) {
        if (!relevant[p]) {
            T = mulmod(T, mulmod((u32)(p - 1), inv[p]));
        }
    }

    // Group ordinary large primes by the number of small-prime bits
    // on which their factors depend.
    vector<vector<int>> regularByLevel(m + 1);
    for (int p = THRESHOLD + 1; p <= MAXA; ++p) {
        if (!isRegularLarge[p]) continue;
        int limit = MAXA / p;
        int k = 0;
        while (k < m && smallPrimes[k] <= limit) ++k;
        regularByLevel[k].push_back(p);
    }

    vector<u32> dp(N, 0), tmp(N);
    dp[0] = cOne;

    // Process small primes from smallest to largest.
    for (int k = 0; k <= m; ++k) {
        int Nk = 1 << k;
        int full = Nk - 1;

        // Ordinary large primes whose cofactors use only these k bits.
        for (int p : regularByLevel[k]) {
            fill(tmp.begin(), tmp.begin() + Nk, 1);

            for (auto [mask, value] : regularItems[p]) {
                tmp[mask] = mulmod(tmp[mask], value);
            }

            subsetProductZeta(tmp, k);

            u32 wp = inv[p - 1];
            for (int mask = 0; mask < Nk; ++mask) {
                u32 ap = tmp[full ^ mask];
                dp[mask] = mulmod(dp[mask], addmod(ap, wp));
            }
        }

        if (k == m) break;

        int q = smallPrimes[k];

        // Small-only numbers whose largest prime factor is q.
        fill(tmp.begin(), tmp.begin() + Nk, 1);
        for (auto [mask, value] : smallGroups[k]) {
            tmp[mask] = mulmod(tmp[mask], value);
        }
        subsetProductZeta(tmp, k);

        u32 wq = inv[q - 1];

        // Add bit k: 0 means q is not selected, 1 means selected.
        for (int mask = 0; mask < Nk; ++mask) {
            u32 value = dp[mask];
            u32 d = tmp[full ^ mask];

            dp[mask] = mulmod(value, d);
            dp[mask | Nk] = mulmod(value, wq);
        }
    }

    // Compute A_p(mask) for the six special primes.
    array<vector<u32>, 6> A;
    for (int i = 0; i < 6; ++i) {
        A[i].resize(N);
        fill(A[i].begin(), A[i].end(), 1);

        for (auto [mask, value] : specialItems[i]) {
            A[i][mask] = mulmod(A[i][mask], value);
        }
        subsetProductZeta(A[i], m);
    }

    const u32 w[6] = {
        inv[66], inv[70], inv[72],
        inv[78], inv[82], inv[88]
    };

    const u32 e01 = edgeC[0][1]; // 67*71
    const u32 e02 = edgeC[0][2]; // 67*73
    const u32 e03 = edgeC[0][3]; // 67*79
    const u32 e04 = edgeC[0][4]; // 67*83
    const u32 e05 = edgeC[0][5]; // 67*89
    const u32 e12 = edgeC[1][2]; // 71*73
    const u32 e13 = edgeC[1][3]; // 71*79
    const u32 e14 = edgeC[1][4]; // 71*83
    const u32 e23 = edgeC[2][3]; // 73*79

    // Constants for the four assignments of primes 67 and 71.
    u32 c83[4], tt[4], te23[4], xx[4], ee[4];
    for (int a = 0; a < 2; ++a) {
        for (int b = 0; b < 2; ++b) {
            int id = (a << 1) | b;
            c83[id] = mulmod(a ? e04 : 1, b ? e14 : 1);
            tt[id] = mulmod(a ? e03 : 1, b ? e13 : 1);
            te23[id] = mulmod(tt[id], e23);
            xx[id] = mulmod(a ? e02 : 1, b ? e12 : 1);
            ee[id] = (a && b) ? e01 : 1;
        }
    }

    u32 Z = 0;
    int full = N - 1;

    for (int mask = 0; mask < N; ++mask) {
        int comp = full ^ mask;

        u32 a0 = A[0][comp];
        u32 a1 = A[1][comp];
        u32 a2 = A[2][comp];
        u32 a3 = A[3][comp];
        u32 a4 = A[4][comp];
        u32 a5 = A[5][comp];

        u32 h = 0;

        // Sum over selections of special primes 67 and 71.
        // Primes 73, 79, 83, 89 are eliminated analytically.
        for (int a = 0; a < 2; ++a) {
            u32 u0 = a ? a0 : w[0];
            u32 f89 = a ? addmod(mulmod(e05, a5), w[5])
                        : addmod(a5, w[5]);

            for (int b = 0; b < 2; ++b) {
                int id = (a << 1) | b;
                u32 u1 = b ? a1 : w[1];

                u32 f83 = addmod(mulmod(c83[id], a4), w[4]);
                u32 f0 = addmod(mulmod(tt[id], a3), w[3]);
                u32 f1 = addmod(mulmod(te23[id], a3), w[3]);

                u32 inner = addmod(
                    mulmod(w[2], f0),
                    mulmod(mulmod(a2, xx[id]), f1)
                );

                u32 term = mulmod(u0, u1);
                term = mulmod(term, ee[id]);
                term = mulmod(term, f89);
                term = mulmod(term, f83);
                term = mulmod(term, inner);

                h = addmod(h, term);
            }
        }

        Z = addmod(Z, mulmod(dp[mask], h));
    }

    cout << mulmod(T, Z) << '\n';
    return 0;
}

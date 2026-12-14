#include <bits/stdc++.h>
using namespace std;

static constexpr int MOD = 998244353;
static constexpr int MAX_A = 6000;

inline int mul_mod(int a, int b) {
    return int((long long)a * b % MOD);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    cin >> n;

    // All primes <= sqrt(6000) are at most 73.
    // A number <= 6000 can contain at most one prime > 73.
    vector<int> smallPrimes;
    {
        vector<bool> composite(78, false);
        for (int i = 2; i <= 77; ++i) {
            if (!composite[i]) {
                smallPrimes.push_back(i);
                if (i * i <= 77) {
                    for (int j = i * i; j <= 77; j += i) {
                        composite[j] = true;
                    }
                }
            }
        }
    }

    const int K = (int)smallPrimes.size(); // 21
    const int FULL = 1 << K;

    // Precompute inverses up to 6000.
    vector<int> inv(MAX_A + 1, 1);
    for (int i = 2; i <= MAX_A; ++i) {
        inv[i] = MOD - int((long long)(MOD / i) * inv[MOD % i] % MOD);
    }

    // For each value: mask of small prime divisors and remaining large prime.
    vector<int> smallMask(MAX_A + 1, 0);
    vector<int> largePrime(MAX_A + 1, 0);

    for (int x = 1; x <= MAX_A; ++x) {
        int t = x;
        int mask = 0;
        for (int i = 0; i < K; ++i) {
            int p = smallPrimes[i];
            if (t % p == 0) {
                mask |= (1 << i);
                while (t % p == 0) t /= p;
            }
        }
        smallMask[x] = mask;
        if (t > 1) largePrime[x] = t;
    }

    // smooth[mask]: product of (1 + a_i) for smooth a_i with exact mask.
    vector<int> smooth(FULL, 1);

    // Groups by their large prime factor.
    vector<vector<pair<int, int>>> groups(MAX_A + 1);
    vector<int> maxCofactor(MAX_A + 1, 0);

    for (int i = 0; i < n; ++i) {
        int x;
        cin >> x;

        int mask = smallMask[x];
        int factor = x + 1;
        int q = largePrime[x];

        if (q == 0) {
            smooth[mask] = mul_mod(smooth[mask], factor);
        } else {
            groups[q].push_back({mask, factor});
            maxCofactor[q] = max(maxCofactor[q], x / q);
        }
    }

    // F[k][mask] stores the product of large-prime group factors
    // whose small-prime dependency lies in the first k primes.
    vector<vector<int>> F(K + 1);
    for (int k = 0; k <= K; ++k) {
        F[k].assign(1 << k, 1);
    }

    // Process every large-prime group.
    for (int q = 74; q <= MAX_A; ++q) {
        auto &v = groups[q];
        if (v.empty()) continue;

        sort(v.begin(), v.end());

        vector<pair<int, int>> agg;
        agg.reserve(v.size());

        for (auto [mask, factor] : v) {
            if (!agg.empty() && agg.back().first == mask) {
                agg.back().second = mul_mod(agg.back().second, factor);
            } else {
                agg.push_back({mask, factor});
            }
        }

        int maxBit = -1;
        for (auto [mask, factor] : agg) {
            if (mask != 0) {
                maxBit = max(maxBit, 31 - __builtin_clz((unsigned)mask));
            }
        }
        int k = maxBit + 1; // dependency on first k small primes

        int M = maxCofactor[q];

        // Any prime p > M/2 can only occur alone in a cofactor <= M.
        int kLow = int(upper_bound(smallPrimes.begin(), smallPrimes.end(), M / 2)
                       - smallPrimes.begin());
        kLow = min(kLow, k);

        int lowSize = 1 << kLow;
        int highCount = k - kLow;

        vector<int> low(lowSize, 1);
        vector<int> highWeight(highCount, 1);

        for (auto [mask, factor] : agg) {
            if (mask == 0) {
                low[0] = mul_mod(low[0], factor);
            } else if ((mask & (mask - 1)) == 0) {
                // Singleton support.
                int b = __builtin_ctz((unsigned)mask);
                if (b < kLow) {
                    low[mask] = mul_mod(low[mask], factor);
                } else {
                    highWeight[b - kLow] =
                        mul_mod(highWeight[b - kLow], factor);
                }
            } else {
                // Non-singleton supports can only use primes <= M/2.
                low[mask] = mul_mod(low[mask], factor);
            }
        }

        // Multiplicative subset zeta transform on low bits.
        for (int b = 0; b < kLow; ++b) {
            int step = 1 << b;
            int jump = step << 1;
            for (int base = 0; base < lowSize; base += jump) {
                for (int j = 0; j < step; ++j) {
                    int to = base + step + j;
                    low[to] = mul_mod(low[to], low[base + j]);
                }
            }
        }

        int highSize = 1 << highCount;
        vector<int> highProduct(highSize, 1);
        for (int mask = 1; mask < highSize; ++mask) {
            int b = __builtin_ctz((unsigned)mask);
            highProduct[mask] =
                mul_mod(highProduct[mask & (mask - 1)], highWeight[b]);
        }

        // For this large prime q:
        // f(T) = 1 + c_q * (P_q(T) - 1) = 1/q + c_q * P_q(T),
        // where c_q = (q - 1) / q.
        int invQ = inv[q];
        int cq = mul_mod(q - 1, invQ);

        auto &target = F[k];

        for (int h = 0; h < highSize; ++h) {
            int hp = highProduct[h];
            int base = h << kLow;

            for (int l = 0; l < lowSize; ++l) {
                int P = mul_mod(low[l], hp);
                int f = invQ + mul_mod(cq, P);
                if (f >= MOD) f -= MOD;

                int idx = base + l;
                target[idx] = mul_mod(target[idx], f);
            }
        }
    }

    // Multiplicative subset zeta transform for smooth numbers.
    for (int b = 0; b < K; ++b) {
        int step = 1 << b;
        int jump = step << 1;
        for (int base = 0; base < FULL; base += jump) {
            for (int j = 0; j < step; ++j) {
                int to = base + step + j;
                smooth[to] = mul_mod(smooth[to], smooth[base + j]);
            }
        }
    }

    // Combine all F[k] prefix-dependent functions.
    // g[T] = product_k F[k][T mod 2^k].
    vector<int> g(FULL, 0);
    g[0] = F[0][0];

    for (int k = 1; k <= K; ++k) {
        int half = 1 << (k - 1);
        auto &fk = F[k];

        // High half must use the old values of the low half.
        for (int i = 0; i < half; ++i) {
            g[half + i] = mul_mod(g[i], fk[half + i]);
        }
        for (int i = 0; i < half; ++i) {
            g[i] = mul_mod(g[i], fk[i]);
        }
    }

    // H[T] = sum over subsets whose small-prime union is a subset of T,
    // with large-prime corrections already included.
    //
    // Final answer:
    // sum_T H[T] * prod_{p in T}(p-1) / prod_p p.
    vector<int> weight(FULL, 1);

    int sum = mul_mod(mul_mod(smooth[0], g[0]), weight[0]);

    for (int mask = 1; mask < FULL; ++mask) {
        int b = __builtin_ctz((unsigned)mask);
        weight[mask] = mul_mod(weight[mask & (mask - 1)],
                               smallPrimes[b] - 1);

        int H = mul_mod(smooth[mask], g[mask]);
        int term = mul_mod(H, weight[mask]);

        sum += term;
        if (sum >= MOD) sum -= MOD;
    }

    int invProduct = 1;
    for (int p : smallPrimes) {
        invProduct = mul_mod(invProduct, inv[p]);
    }

    int answer = mul_mod(sum, invProduct);
    cout << answer << '\n';

    return 0;
}

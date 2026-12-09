#include <algorithm>
#include <iostream>
#include <numeric>
#include <vector>

using namespace std;

constexpr int MOD = 998244353;
constexpr int MAXV = 6000;

long long modpow(long long base, long long exp) {
    long long res = 1;
    base %= MOD;
    while (exp > 0) {
        if (exp & 1) res = res * base % MOD;
        base = base * base % MOD;
        exp >>= 1;
    }
    return res;
}

long long modinv(long long x) {
    return modpow(x, MOD - 2);
}

// Fast Zeta Transform (Subset Sum / SOS) on array of size 2^B
void zeta_transform(vector<int>& a, int B) {
    int n = 1 << B;
    for (int bit = 0; bit < B; ++bit) {
        int step = 1 << bit;
        for (int base = 0; base < n; base += (step << 1)) {
            for (int i = 0; i < step; ++i) {
                int val = a[base + i + step] + a[base + i];
                if (val >= MOD) val -= MOD;
                a[base + i + step] = val;
            }
        }
    }
}

// Inverse Zeta Transform on array of size 2^B
void inv_zeta_transform(vector<int>& a, int B) {
    int n = 1 << B;
    for (int bit = 0; bit < B; ++bit) {
        int step = 1 << bit;
        for (int base = 0; base < n; base += (step << 1)) {
            for (int i = 0; i < step; ++i) {
                int val = a[base + i + step] - a[base + i];
                if (val < 0) val += MOD;
                a[base + i + step] = val;
            }
        }
    }
}

struct Item {
    int sub_highest; // Highest bit in sub_mask (-1 if sub_mask == 0)
    int sub_mask;    // Mask of remaining small primes
    int weight;      // (1 + v)^cnt - 1 mod MOD
};

int highest_bit(int mask) {
    return mask == 0 ? -1 : 31 - __builtin_clz(mask);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<int> cnt(MAXV + 1, 0);
    for (int i = 0; i < n; ++i) {
        int x;
        cin >> x;
        ++cnt[x];
    }

    // Sieve primes up to MAXV
    vector<bool> is_prime(MAXV + 1, true);
    is_prime[0] = is_prime[1] = false;
    vector<int> small_primes;
    vector<int> small_idx(MAXV + 1, -1);
    vector<int> pi_small(MAXV + 1, 0);

    for (int i = 2; i <= MAXV; ++i) {
        pi_small[i] = pi_small[i - 1];
        if (is_prime[i]) {
            if (i * i <= MAXV) {
                small_idx[i] = static_cast<int>(small_primes.size());
                small_primes.push_back(i);
                ++pi_small[i];
            }
            for (int j = i * i; j <= MAXV; j += i) {
                is_prime[j] = false;
            }
        }
    }

    const int S = static_cast<int>(small_primes.size()); // 21 primes <= 77

    // Factorize every v in [2, MAXV] into small_mask and at most one large_prime > 77
    vector<vector<Item>> smooth_groups(S);
    vector<vector<Item>> large_groups(MAXV + 1);

    for (int v = 2; v <= MAXV; ++v) {
        if (cnt[v] == 0) continue;

        int tmp = v;
        int smask = 0;
        for (int k = 0; k < S; ++k) {
            int p = small_primes[k];
            if (tmp % p == 0) {
                smask |= (1 << k);
                while (tmp % p == 0) tmp /= p;
            }
        }

        int w = static_cast<int>((modpow(1 + v, cnt[v]) - 1 + MOD) % MOD);
        if (tmp == 1) {
            // 73-smooth number: group by its largest prime factor
            int k = highest_bit(smask);
            int other_mask = smask ^ (1 << k);
            smooth_groups[k].push_back({highest_bit(other_mask), other_mask, w});
        } else {
            // tmp is the unique prime factor > 77
            large_groups[tmp].push_back({highest_bit(smask), smask, w});
        }
    }

    // 1. Process v = 1 and all 73-smooth numbers progressively from 2^0 up to 2^S
    vector<int> dp(1, static_cast<int>(modpow(2, cnt[1])));
    vector<int> H;

    for (int k = 0; k < S; ++k) {
        int prev_sz = 1 << k;
        dp.resize(prev_sz << 1, 0);

        auto& grp = smooth_groups[k];
        if (grp.empty()) continue;

        sort(grp.begin(), grp.end(), [](const Item& a, const Item& b) {
            return a.sub_highest < b.sub_highest;
        });

        H.assign(prev_sz, 0);
        for (const auto& it : grp) {
            int limit = (it.sub_highest == -1) ? 1 : (1 << (it.sub_highest + 1));
            for (int s = limit - 1; s >= 0; --s) {
                if (H[s]) {
                    int idx = s | it.sub_mask;
                    H[idx] = (H[idx] + 1LL * H[s] * it.weight) % MOD;
                }
            }
            H[it.sub_mask] = (H[it.sub_mask] + it.weight) % MOD;
        }

        // OR-convolve dp[0 .. prev_sz-1] with H[0 .. prev_sz-1] into dp[prev_sz .. 2*prev_sz-1]
        vector<int> dp_low(dp.begin(), dp.begin() + prev_sz);
        zeta_transform(dp_low, k);
        zeta_transform(H, k);
        for (int s = 0; s < prev_sz; ++s) {
            dp_low[s] = 1LL * dp_low[s] * H[s] % MOD;
        }
        inv_zeta_transform(dp_low, k);
        for (int s = 0; s < prev_sz; ++s) {
            dp[prev_sz + s] = dp_low[s];
        }
    }

    // 2. Bucket active large primes p > 77 by r = pi(floor(MAXV / p))
    vector<vector<int>> primes_by_r(S + 1);
    for (int p = small_primes.back() + 1; p <= MAXV; ++p) {
        if (!large_groups[p].empty()) {
            int r = pi_small[MAXV / p];
            primes_by_r[r].push_back(p);
        }
    }

    vector<int> large_dp(1, 1);
    for (int r = 0; r <= S; ++r) {
        int sz = 1 << r;
        large_dp.resize(sz, 0);

        if (primes_by_r[r].empty()) continue;

        zeta_transform(large_dp, r);
        for (int p : primes_by_r[r]) {
            auto& grp = large_groups[p];
            sort(grp.begin(), grp.end(), [](const Item& a, const Item& b) {
                return a.sub_highest < b.sub_highest;
            });

            H.assign(sz, 0);
            for (const auto& it : grp) {
                int limit = (it.sub_highest == -1) ? 1 : (1 << (it.sub_highest + 1));
                for (int s = limit - 1; s >= 0; --s) {
                    if (H[s]) {
                        int idx = s | it.sub_mask;
                        H[idx] = (H[idx] + 1LL * H[s] * it.weight) % MOD;
                    }
                }
                H[it.sub_mask] = (H[it.sub_mask] + it.weight) % MOD;
            }

            // Multiply non-empty subsets of p's group by (p - 1) / p, then add empty subset
            long long factor = 1LL * (p - 1) * modinv(p) % MOD;
            for (int s = 0; s < sz; ++s) {
                H[s] = H[s] * factor % MOD;
            }
            H[0] += 1;
            if (H[0] >= MOD) H[0] -= MOD;

            zeta_transform(H, r);
            for (int s = 0; s < sz; ++s) {
                large_dp[s] = 1LL * large_dp[s] * H[s] % MOD;
            }
        }
        inv_zeta_transform(large_dp, r);
    }

    // 3.  OR-convolution between smooth DP and large-prime DP
    int full_sz = 1 << S;
    zeta_transform(dp, S);
    zeta_transform(large_dp, S);
    for (int s = 0; s < full_sz; ++s) {
        dp[s] = 1LL * dp[s] * large_dp[s] % MOD;
    }
    inv_zeta_transform(dp, S);

    // Apply (q - 1) / q factors for each small prime in the final mask
    vector<int> phi_factor(full_sz, 1);
    for (int k = 0; k < S; ++k) {
        long long f = 1LL * (small_primes[k] - 1) * modinv(small_primes[k]) % MOD;
        int bit = 1 << k;
        for (int mask = 0; mask < bit; ++mask) {
            phi_factor[mask | bit] = phi_factor[mask] * f % MOD;
        }
    }

    long long ans = 0;
    for (int mask = 0; mask < full_sz; ++mask) {
        ans = (ans + 1LL * dp[mask] * phi_factor[mask]) % MOD;
    }

    cout << ans << '\n';
    return 0;
}

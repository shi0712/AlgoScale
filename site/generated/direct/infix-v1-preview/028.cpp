#include <bits/stdc++.h>
using namespace std;

const int MOD = 998244353;

int modpow(int a, int e) {
    long long res = 1, base = a;
    while (e) {
        if (e & 1) res = res * base % MOD;
        base = base * base % MOD;
        e >>= 1;
    }
    return (int)res;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    // Precompute inverses up to 6000
    vector<int> inv(6001);
    inv[1] = 1;
    for (int i = 2; i <= 6000; ++i) {
        inv[i] = MOD - (long long)(MOD / i) * inv[MOD % i] % MOD;
    }

    // Smallest prime factor sieve up to 6000
    vector<int> spf(6001);
    for (int i = 2; i <= 6000; ++i) spf[i] = i;
    for (int i = 2; i * i <= 6000; ++i) {
        if (spf[i] == i) {
            for (int j = i * i; j <= 6000; j += i) {
                if (spf[j] == j) spf[j] = i;
            }
        }
    }

    // Small primes <= 73
    int small_primes[21] = {2,3,5,7,11,13,17,19,23,29,31,37,41,43,47,53,59,61,67,71,73};
    int prime_to_idx[6001];
    memset(prime_to_idx, -1, sizeof(prime_to_idx));
    for (int i = 0; i < 21; ++i) prime_to_idx[small_primes[i]] = i;

    int n;
    cin >> n;
    vector<int> c(6001, 0);
    for (int i = 0; i < n; ++i) {
        int x;
        cin >> x;
        c[x]++;
    }

    // B[v] = (1+v)^{c[v]} mod MOD
    vector<int> B(6001, 1);
    for (int v = 1; v <= 6000; ++v) {
        if (c[v] == 0) continue;
        B[v] = modpow(1 + v, c[v]);
    }

    // Collect all primes that appear, and S_mask (small primes that appear)
    vector<bool> inP(6001, false);
    int S_mask = 0;
    for (int v = 1; v <= 6000; ++v) {
        if (c[v] == 0) continue;
        int x = v;
        while (x > 1) {
            int p = spf[x];
            inP[p] = true;
            if (p <= 73) {
                S_mask |= (1 << prime_to_idx[p]);
            }
            while (x % p == 0) x /= p;
        }
    }

    // Compute C and C_s
    long long C = 1, C_s = 1;
    for (int p = 2; p <= 6000; ++p) {
        if (inP[p]) {
            C = C * (1 - inv[p] + MOD) % MOD;
            if (p <= 73) {
                C_s = C_s * inv[p - 1] % MOD;
            }
        }
    }

    // Prepare G_list (no large prime) and large_list (by large prime)
    vector<pair<int,int>> G_list;
    vector<vector<pair<int,int>>> large_list(6001);
    for (int v = 1; v <= 6000; ++v) {
        if (c[v] == 0) continue;
        int x = v;
        int mask = 0;
        int large_p = 0;
        while (x > 1) {
            int p = spf[x];
            if (p <= 73) {
                mask |= (1 << prime_to_idx[p]);
            } else {
                large_p = p;
            }
            while (x % p == 0) x /= p;
        }
        if (large_p == 0) {
            G_list.push_back({mask, B[v]});
        } else {
            large_list[large_p].push_back({mask, B[v]});
        }
    }

    // Compute G'[Q] for all Q (21 bits)
    int sizeG = 1 << 21;
    vector<int> G(sizeG, 1);
    for (auto &item : G_list) {
        int mask = item.first;
        int val = item.second;
        G[mask] = (long long)G[mask] * val % MOD;
    }
    // Superset product transform over bits in S_mask
    for (int i = 0; i < 21; ++i) {
        if (!(S_mask & (1 << i))) continue;
        for (int mask = 0; mask < sizeG; ++mask) {
            if (mask & (1 << i)) {
                G[mask] = (long long)G[mask] * G[mask ^ (1 << i)] % MOD;
            }
        }
    }

    // Compute W[Q] = prod_{p in Q} (p-1)
    vector<int> W(sizeG, 1);
    for (int mask = 1; mask < sizeG; ++mask) {
        int lb = mask & -mask;
        int i = __builtin_ctz(lb);
        W[mask] = (long long)W[mask ^ lb] * (small_primes[i] - 1) % MOD;
    }

    // Compute F[k] for k = 0..21
    vector<vector<int>> F(22);
    for (int k = 0; k <= 21; ++k) {
        F[k].assign(1 << k, 1);
    }

    for (int p = 74; p <= 6000; ++p) {
        if (large_list[p].empty()) continue;
        int limit = 6000 / p;
        int k = upper_bound(small_primes, small_primes + 21, limit) - small_primes;
        int sizeH = 1 << k;
        vector<int> H(sizeH, 1);
        for (auto &item : large_list[p]) {
            int mask = item.first;
            int val = item.second;
            H[mask] = (long long)H[mask] * val % MOD;
        }
        // Superset product transform over k bits
        for (int i = 0; i < k; ++i) {
            for (int mask = 0; mask < sizeH; ++mask) {
                if (mask & (1 << i)) {
                    H[mask] = (long long)H[mask] * H[mask ^ (1 << i)] % MOD;
                }
            }
        }
        int c_p = inv[p - 1];
        for (int mask = 0; mask < sizeH; ++mask) {
            int val = H[mask] + c_p;
            if (val >= MOD) val -= MOD;
            F[k][mask] = (long long)F[k][mask] * val % MOD;
        }
    }

    // Sum over Q subset of S_mask
    long long Sum = 0;
    int notS = (~S_mask) & (sizeG - 1);
    for (int Q = 0; Q < sizeG; ++Q) {
        if (Q & notS) continue;
        long long lp = 1;
        for (int k = 0; k <= 21; ++k) {
            lp = lp * F[k][Q & ((1 << k) - 1)] % MOD;
        }
        long long term = (long long)G[Q] * W[Q] % MOD * lp % MOD;
        Sum += term;
        if (Sum >= MOD) Sum -= MOD;
    }
    Sum %= MOD;

    long long Ans = C * C_s % MOD * Sum % MOD;
    cout << Ans << '\n';

    return 0;
}

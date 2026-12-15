#include <bits/stdc++.h>
using namespace std;

static constexpr long long MOD = 998244353;

long long mod_pow(long long a, long long e) {
    long long r = 1;
    while (e > 0) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return r;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    if (!(cin >> n >> m)) return 0;
    vector<int> a(m), b(m);
    for (int i = 0; i < m; ++i) cin >> a[i];
    for (int i = 0; i < m; ++i) cin >> b[i];

    int maxN = n;
    vector<long long> fac(maxN + 1), ifac(maxN + 1), inv(maxN + 1);
    fac[0] = 1;
    for (int i = 1; i <= maxN; ++i) fac[i] = fac[i - 1] * i % MOD;
    ifac[maxN] = mod_pow(fac[maxN], MOD - 2);
    for (int i = maxN; i >= 1; --i) ifac[i - 1] = ifac[i] * i % MOD;
    inv[1] = 1;
    for (int i = 2; i <= maxN; ++i) inv[i] = MOD - (MOD / i) * inv[MOD % i] % MOD;
    // inv[0] unused
    auto C = [&](int nn, int kk) -> long long {
        if (kk < 0 || kk > nn) return 0;
        return fac[nn] * ifac[kk] % MOD * ifac[nn - kk] % MOD;
    };

    // Q(x) = product over types with b_i > 0 of F_i(x),
    // where F_i(x) = P(T_i <= -ln x) = 1 - S_i(x),
    // S_i(x) = sum_{k=0}^{b_i-1} C(a_i,k) (1-x)^k x^{a_i-k}.
    vector<long long> Q(1, 1);
    long long B = 0;
    for (int i = 0; i < m; ++i) B += b[i];

    for (int i = 0; i < m; ++i) {
        int ai = a[i], bi = b[i];
        if (bi == 0) continue;

        vector<long long> F(ai + 1, 0);
        F[0] = 1; // F = 1 - S, and S has zero constant term for bi > 0

        // Expand S(x)
        for (int k = 0; k <= bi - 1; ++k) {
            long long ck = C(ai, k);
            // (1-x)^k = sum_{r=0}^k C(k,r)(-1)^r x^r
            for (int r = 0; r <= k; ++r) {
                long long term = ck * C(k, r) % MOD;
                if (r & 1) term = (MOD - term) % MOD;
                int d = ai - k + r;
                F[d] -= term;
                if (F[d] < 0) F[d] += MOD;
            }
        }

        // Multiply Q by F
        vector<long long> nQ(Q.size() + F.size() - 1, 0);
        for (size_t x = 0; x < Q.size(); ++x) {
            if (Q[x] == 0) continue;
            long long qx = Q[x];
            for (size_t y = 0; y < F.size(); ++y) {
                if (F[y] == 0) continue;
                nQ[x + y] = (nQ[x + y] + qx * F[y]) % MOD;
            }
        }
        Q.swap(nQ);
    }

    long long ET = 0;
    for (size_t d = 1; d < Q.size(); ++d) {
        // ET = - sum_{d>=1} Q[d]/d
        long long term = Q[d] * inv[d] % MOD;
        ET -= term;
        if (ET < 0) ET += MOD;
    }

    long long sumETj = 0;
    for (int i = 0; i < m; ++i) {
        if (a[i] - b[i] == 0) continue;
        long long etj = 0;
        for (int t = a[i] - b[i] + 1; t <= a[i]; ++t) {
            etj += inv[t];
            if (etj >= MOD) etj -= MOD;
        }
        sumETj = (sumETj + (long long)(a[i] - b[i]) % MOD * etj) % MOD;
    }

    long long ans = B % MOD;
    ans = (ans + (long long)(n - B) % MOD * ET) % MOD;
    ans = (ans - sumETj) % MOD;
    if (ans < 0) ans += MOD;

    cout << ans << '\n';
    return 0;
}

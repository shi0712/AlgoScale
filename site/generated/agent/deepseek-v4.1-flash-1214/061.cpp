#include <bits/stdc++.h>
using namespace std;

static constexpr long long MOD = 998244353;

long long modpow(long long a, long long e) {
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

    int T;
    cin >> T;
    vector<pair<int, vector<int>>> tests;
    int maxN = 0;
    for (int tc = 0; tc < T; ++tc) {
        int n, m;
        cin >> n >> m;
        vector<int> a(n);
        int sum = 0;
        for (int &x : a) { cin >> x; sum += x; }
        int N = 2 * m;
        maxN = max(maxN, N);
        tests.push_back({m, a});
    }

    // Precompute factorials, inverse factorials, and odd double factorials.
    int maxM = maxN / 2;
    vector<long long> fact(maxN + 1), invfact(maxN + 1), inv(maxN + 1);
    fact[0] = 1;
    for (int i = 1; i <= maxN; ++i) fact[i] = fact[i - 1] * i % MOD;
    invfact[maxN] = modpow(fact[maxN], MOD - 2);
    for (int i = maxN; i >= 1; --i) invfact[i - 1] = invfact[i] * i % MOD;
    if (maxN >= 1) {
        inv[1] = 1;
        for (int i = 2; i <= maxN; ++i)
            inv[i] = MOD - (MOD / i) * inv[MOD % i] % MOD;
    }

    // oddfac[t] = (2t-1)!! = 1 * 3 * ... * (2t-1)
    vector<long long> oddfac(maxM + 1, 1);
    for (int t = 1; t <= maxM; ++t)
        oddfac[t] = oddfac[t - 1] * (2LL * t - 1) % MOD;

    vector<long long> invOddfac(maxM + 1, 1);
    for (int t = 0; t <= maxM; ++t)
        invOddfac[t] = modpow(oddfac[t], MOD - 2);

    for (auto &[m, a] : tests) {
        int N = 2 * m;

        // numerator[k] = sum_i C(a_i, k)
        vector<long long> numerator(N + 1, 0);
        for (int x : a) {
            long long fx = fact[x];
            for (int k = 1; k <= x; ++k) {
                long long c = fx * invfact[k] % MOD * invfact[x - k] % MOD;
                numerator[k] += c;
                if (numerator[k] >= MOD) numerator[k] -= MOD;
            }
        }

        // g[k] = 1 - sum_i C(a_i,k) / C(N,k)
        vector<long long> g(N + 1, 0);
        for (int k = 1; k <= N; ++k) {
            long long invCNk = invfact[N] * fact[k] % MOD * fact[N - k] % MOD;
            long long f = numerator[k] * invCNk % MOD;
            g[k] = (1 - f + MOD) % MOD;
        }

        // h[k]: expected remaining accumulated cost starting from ancestor-set size k
        vector<long long> h(N + 1, 0);
        h[1] = 0;
        long long invOddfacM = invOddfac[m];
        for (int k = 2; k <= N; ++k) {
            long long total = g[k];
            long long selfProb = 0;
            int lower = max(0, k - m);
            int upper = k / 2;
            long long common = fact[N - k] * invOddfacM % MOD;
            for (int r = lower; r <= upper; ++r) {
                // P(k -> k-r): number of internal marked-marked pairs is r
                long long p = fact[k] * invfact[2 * r] % MOD * invfact[k - 2 * r] % MOD; // C(k,2r)
                p = p * oddfac[r] % MOD;
                int rem = m - k + r; // number of internal pairs among unmarked = rem
                // P(N-k, k-2r) * oddfac[rem] = fact[N-k] / fact[2*rem] * oddfac[rem]
                p = p * common % MOD;
                p = p * invfact[2 * rem] % MOD;
                p = p * oddfac[rem] % MOD;
                if (r == 0) {
                    selfProb = p;
                } else {
                    total = (total + p * h[k - r]) % MOD;
                }
            }
            long long denom = (1 - selfProb + MOD) % MOD;
            h[k] = total * modpow(denom, MOD - 2) % MOD;
        }

        cout << h[N] << '\n';
    }
    return 0;
}

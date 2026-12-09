#include <iostream>
#include <vector>
#include <algorithm>

using namespace std;

constexpr long long MOD = 998244353;
constexpr int MAXN = 4000;

long long power(long long base, long long exp) {
    long long res = 1;
    base %= MOD;
    while (exp > 0) {
        if (exp & 1) res = res * base % MOD;
        base = base * base % MOD;
        exp >>= 1;
    }
    return res;
}

long long modInverse(long long n) {
    return power(n, MOD - 2);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    vector<long long> fact(MAXN + 1, 1);
    vector<long long> inv_fact(MAXN + 1, 1);
    vector<long long> pow2(MAXN + 1, 1);

    for (int i = 1; i <= MAXN; ++i) {
        fact[i] = fact[i - 1] * i % MOD;
        pow2[i] = pow2[i - 1] * 2 % MOD;
    }
    inv_fact[MAXN] = modInverse(fact[MAXN]);
    for (int i = MAXN - 1; i >= 0; --i) {
        inv_fact[i] = inv_fact[i + 1] * (i + 1) % MOD;
    }

    int T;
    if (!(cin >> T)) return 0;

    while (T--) {
        int n, m;
        cin >> n >> m;
        vector<int> a(n);
        for (int i = 0; i < n; ++i) {
            cin >> a[i];
        }

        if (n == 1) {
            cout << 0 << '\n';
            continue;
        }

        int N = 2 * m;
        vector<long long> E(m + 1, 0);
        if (m >= 2) {
            E[m] = 1;
        }

        for (int r = m; r >= 2; --r) {
            if (E[r] == 0) continue;
            long long base = fact[r] * fact[m] % MOD * fact[N - r] % MOD * inv_fact[N] % MOD;
            long long p0 = base * pow2[r] % MOD * inv_fact[r] % MOD * inv_fact[m - r] % MOD;
            long long inv_denom = modInverse((1 - p0 + MOD) % MOD);
            E[r] = E[r] * inv_denom % MOD;

            for (int j = 1; 2 * j <= r; ++j) {
                long long pj = base * pow2[r - 2 * j] % MOD
                             * inv_fact[j] % MOD
                             * inv_fact[r - 2 * j] % MOD
                             * inv_fact[m - r + j] % MOD;
                E[r - j] = (E[r - j] + E[r] * pj) % MOD;
            }
        }

        long long sum_E = 1; // Includes E[2m] = 1
        for (int r = 2; r <= m; ++r) {
            sum_E = (sum_E + E[r]) % MOD;
        }

        long long ans = sum_E; // sum_i (a_i / 2m) * sum_E = 1 * sum_E
        for (int x : a) {
            int limit = min(x, m);
            if (limit >= 2) {
                long long coeff = fact[x] * inv_fact[N] % MOD;
                long long sub = 0;
                for (int r = 2; r <= limit; ++r) {
                    long long term = E[r] * inv_fact[x - r] % MOD * fact[N - r] % MOD;
                    sub = (sub + term) % MOD;
                }
                ans = (ans - sub * coeff % MOD + MOD) % MOD;
            }
        }

        cout << ans << '\n';
    }

    return 0;
}

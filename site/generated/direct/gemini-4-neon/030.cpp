#include <iostream>
#include <vector>

using namespace std;

constexpr long long MOD = 998244353;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    if (!(cin >> n >> m)) return 0;

    vector<int> a(m), b(m);
    for (int i = 0; i < m; ++i) cin >> a[i];
    for (int i = 0; i < m; ++i) cin >> b[i];

    vector<long long> inv(n + 1, 1);
    for (int i = 2; i <= n; ++i) {
        inv[i] = (MOD - MOD / i) * inv[MOD % i] % MOD;
    }

    vector<long long> fact(n + 1, 1), inv_fact(n + 1, 1), H(n + 1, 0);
    for (int i = 1; i <= n; ++i) {
        fact[i] = fact[i - 1] * i % MOD;
        inv_fact[i] = inv_fact[i - 1] * inv[i] % MOD;
        H[i] = (H[i - 1] + inv[i]) % MOD;
    }

    auto C = [&](int N, int K) -> long long {
        if (K < 0 || K > N) return 0;
        return fact[N] * inv_fact[K] % MOD * inv_fact[N - K] % MOD;
    };

    int B = 0;
    long long sum_rem_ET = 0;
    for (int i = 0; i < m; ++i) {
        B += b[i];
        long long diffH = (H[a[i]] - H[a[i] - b[i]] + MOD) % MOD;
        sum_rem_ET = (sum_rem_ET + (long long)(a[i] - b[i]) * diffH) % MOD;
    }

    vector<long long> P = {1};
    int deg = 0;

    for (int i = 0; i < m; ++i) {
        if (b[i] == 0) continue;

        int ai = a[i], bi = b[i];
        long long base = (long long)ai * C(ai - 1, bi - 1) % MOD;

        vector<long long> newP(deg + ai + 1, 0);
        for (int k = 0; k <= deg; ++k) {
            newP[k] = P[k];
        }

        for (int j = 0; j < bi; ++j) {
            int d = ai - bi + 1 + j;
            long long val = base * C(bi - 1, j) % MOD * inv[d] % MOD;
            if (j % 2 == 0) {
                val = (MOD - val) % MOD;
            }
            for (int k = 0; k <= deg; ++k) {
                newP[k + d] = (newP[k + d] + P[k] * val) % MOD;
            }
        }

        P = move(newP);
        deg += ai;
    }

    long long ET = 0;
    for (int d = 1; d <= deg; ++d) {
        ET = (ET + P[d] * inv[d]) % MOD;
    }
    ET = (MOD - ET) % MOD;

    long long ans = (B + (long long)(n - B) * ET % MOD - sum_rem_ET + MOD) % MOD;
    cout << ans << '\n';

    return 0;
}

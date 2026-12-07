#include <bits/stdc++.h>
using namespace std;

using int64 = long long;
constexpr int64 MOD = 998244353;
constexpr int MAXN = 4000;

int64 mod_pow(int64 a, int64 e) {
    int64 r = 1;
    while (e > 0) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return r;
}

vector<int64> fact, invfact, pow2;

int64 C(int n, int k) {
    if (k < 0 || k > n) return 0;
    return fact[n] * invfact[k] % MOD * invfact[n-k] % MOD;
}

void init() {
    fact.resize(MAXN + 1);
    invfact.resize(MAXN + 1);
    pow2.resize(MAXN + 1);

    fact[0] = 1;
    for (int i = 1; i <= MAXN; ++i)
        fact[i] = fact[i-1] * i % MOD;

    invfact[MAXN] = mod_pow(fact[MAXN], MOD - 2);
    for (int i = MAXN; i >= 1; --i)
        invfact[i-1] = invfact[i] * i % MOD;

    pow2[0] = 1;
    for (int i = 1; i <= MAXN; ++i)
        pow2[i] = pow2[i-1] * 2 % MOD;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    init();

    int T;
    cin >> T;
    while (T--) {
        int n, m;
        cin >> n >> m;

        vector<int> a(n);
        for (int &x : a) cin >> x;

        if (n == 1) {
            cout << 0 << '\n';
            continue;
        }

        // The only nontrivial case with m = 1 is two singleton sets.
        if (m == 1) {
            cout << 1 << '\n';
            continue;
        }

        int N = 2 * m;

        vector<int64> cm(m + 1), cN(m + 1);
        for (int k = 0; k <= m; ++k) {
            cm[k] = C(m, k);
            cN[k] = C(N, k);
        }

        // F[k] = G[k] / C(N,k), where G[k] is the expected
        // number of visits to ancestral-set size k.
        vector<int64> F(m + 1, 0);

        int64 den = (cN[m] - cm[m] * pow2[m] % MOD + MOD) % MOD;
        F[m] = mod_pow(den, MOD - 2);

        for (int k = m - 1; k >= 2; --k) {
            int64 inner = 0;
            int lim = min(m, 2 * k);

            for (int r = k + 1; r <= lim; ++r) {
                int64 term = F[r] * C(k, r - k) % MOD;
                term = term * pow2[2 * k - r] % MOD;
                inner += term;
                if (inner >= MOD) inner -= MOD;
            }

            int64 numer = cm[k] * inner % MOD;
            den = (cN[k] - cm[k] * pow2[k] % MOD + MOD) % MOD;
            F[k] = numer * mod_pow(den, MOD - 2) % MOD;
        }

        // S[k] = sum_i C(a_i,k)
        vector<int64> S(m + 1, 0);
        for (int x : a) {
            int lim = min(x, m);
            for (int k = 2; k <= lim; ++k) {
                S[k] += C(x, k);
                if (S[k] >= MOD) S[k] -= MOD;
            }
        }

        // The k=N term contributes exactly 1 when n>1.
        int64 answer = 1;
        for (int k = 2; k <= m; ++k) {
            int64 bracket = (cN[k] - S[k] + MOD) % MOD;
            answer = (answer + F[k] * bracket) % MOD;
        }

        cout << answer << '\n';
    }

    return 0;
}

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
    cin >> n >> m;

    vector<int> a(m), b(m);
    for (int &x : a) cin >> x;
    for (int &x : b) cin >> x;

    int B = 0;
    for (int x : b) B += x;

    // Factorials, inverse factorials, modular inverses, harmonic numbers.
    vector<long long> fact(n + 1), invfact(n + 1);
    vector<long long> inv(n + 1), harmonic(n + 1);

    fact[0] = 1;
    for (int i = 1; i <= n; ++i) fact[i] = fact[i - 1] * i % MOD;

    invfact[n] = mod_pow(fact[n], MOD - 2);
    for (int i = n; i >= 1; --i) {
        invfact[i - 1] = invfact[i] * i % MOD;
    }

    for (int i = 1; i <= n; ++i) {
        inv[i] = fact[i - 1] * invfact[i] % MOD;
        harmonic[i] = (harmonic[i - 1] + inv[i]) % MOD;
    }

    /*
       Let x = e^{-t}.
       For type i, let F_i(t) = P(type i is completed by time t).
       It has the form:
           F_i(x) = 1 - sum_{r=L}^{a_i} A_r x^r
       where L = a_i - b_i + 1.
       We multiply all F_i polynomials.
    */
    vector<long long> poly(1, 1); // Product, initially 1.

    for (int i = 0; i < m; ++i) {
        if (b[i] == 0) continue;

        int aa = a[i];
        int bb = b[i];
        int L = aa - bb + 1;

        // Product L * (L+1) * ... * aa
        long long prod = fact[aa] * invfact[L - 1] % MOD;

        // Coefficients of F_i(x).
        vector<long long> coef(aa + 1, 0);

        for (int r = L; r <= aa; ++r) {
            long long A = prod * inv[r] % MOD;
            A = A * invfact[r - L] % MOD;
            A = A * invfact[aa - r] % MOD;

            if ((r - L) & 1) {
                A = (MOD - A) % MOD;
            }

            // F_i has coefficient -A at x^r.
            coef[r] = (MOD - A) % MOD;
        }

        vector<long long> next(poly.size() + aa, 0);

        for (int p = 0; p < (int)poly.size(); ++p) {
            // Constant coefficient 1.
            next[p] += poly[p];
            if (next[p] >= MOD) next[p] -= MOD;

            for (int r = L; r <= aa; ++r) {
                next[p + r] =
                    (next[p + r] + poly[p] * coef[r]) % MOD;
            }
        }

        poly.swap(next);
    }

    /*
       The integral of 1 - product(F_i(t)) over t >= 0 is
       -sum_{r>=1} poly[r] / r.
    */
    long long sum = 0;
    for (int r = 1; r < (int)poly.size(); ++r) {
        sum = (sum + poly[r] * inv[r]) % MOD;
    }
    long long integral_product = (MOD - sum) % MOD;

    long long answer = (long long)(n - B) * integral_product % MOD;

    /*
       Additional contribution for each type:
       sum_{k=1}^{b_i} E[T_{i,k}]
       = sum_{k=1}^{b_i} (H_{a_i} - H_{a_i-k}).
    */
    for (int i = 0; i < m; ++i) {
        for (int k = 1; k <= b[i]; ++k) {
            long long add = harmonic[a[i]] - harmonic[a[i] - k];
            if (add < 0) add += MOD;
            answer += add;
            if (answer >= MOD) answer -= MOD;
        }
    }

    cout << answer << '\n';
    return 0;
}

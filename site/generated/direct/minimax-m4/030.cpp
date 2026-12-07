#include <bits/stdc++.h>
using namespace std;

static constexpr int MOD = 998244353;

static inline int addmod(int x, int y) {
    x += y;
    if (x >= MOD) x -= MOD;
    return x;
}

static inline int submod(int x, int y) {
    x -= y;
    if (x < 0) x += MOD;
    return x;
}

static inline int mulmod(int x, int y) {
    return static_cast<int>(1LL * x * y % MOD);
}

static inline int negmod(int x) {
    return x == 0 ? 0 : MOD - x;
}

static int modpow(int base, int exp) {
    int result = 1;
    while (exp > 0) {
        if (exp & 1) result = mulmod(result, base);
        base = mulmod(base, base);
        exp >>= 1;
    }
    return result;
}

static vector<int> multiply(const vector<int>& x, const vector<int>& y) {
    vector<int> z(x.size() + y.size() - 1, 0);

    for (size_t i = 0; i < x.size(); ++i) {
        if (x[i] == 0) continue;
        for (size_t j = 0; j < y.size(); ++j) {
            if (y[j] == 0) continue;
            z[i + j] = static_cast<int>(
                (z[i + j] + 1LL * x[i] * y[j]) % MOD
            );
        }
    }

    return z;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    cin >> n >> m;

    vector<int> a(m), b(m);
    for (int& x : a) cin >> x;
    for (int& x : b) cin >> x;

    vector<int> fact(n + 1), invfact(n + 1);
    fact[0] = 1;
    for (int i = 1; i <= n; ++i) {
        fact[i] = mulmod(fact[i - 1], i);
    }

    invfact[n] = modpow(fact[n], MOD - 2);
    for (int i = n; i >= 1; --i) {
        invfact[i - 1] = mulmod(invfact[i], i);
    }

    auto binom = [&](int x, int y) -> int {
        if (y < 0 || y > x) return 0;
        return mulmod(
            mulmod(fact[x], invfact[y]),
            invfact[x - y]
        );
    };

    int D = 0;
    for (int i = 0; i < m; ++i) {
        D += a[i] - b[i];
    }

    // F(p) = D + sum L_i(p) - D * product P_i(p).
    vector<int> F(n + 1, 0);
    vector<int> product{1};

    for (int i = 0; i < m; ++i) {
        int ai = a[i];
        int bi = b[i];

        if (bi == 0) {
            // L = 0 and P = 1.
            continue;
        }

        vector<int> P(ai + 1, 0);
        for (int r = bi; r <= ai; ++r) {
            int value = mulmod(
                binom(ai, r),
                binom(r - 1, bi - 1)
            );
            if ((r - bi) & 1) value = negmod(value);
            P[r] = value;
        }

        vector<int> L(ai + 1, 0);
        L[0] = bi;
        L[1] = negmod(ai);

        for (int r = 2; r <= ai; ++r) {
            int value = mulmod(
                binom(ai, r),
                binom(r - 2, bi - 1)
            );
            if (value == 0) continue;
            if ((r + bi - 1) & 1) value = negmod(value);
            L[r] = value;
        }

        for (int r = 0; r <= ai; ++r) {
            F[r] = addmod(F[r], L[r]);
        }

        if (D != 0) {
            product = multiply(product, P);
        }
    }

    F[0] = addmod(F[0], D);

    if (D != 0) {
        for (size_t r = 0; r < product.size(); ++r) {
            F[r] = submod(F[r], mulmod(D, product[r]));
        }
    }

    vector<int> inverse(n + 1, 0);
    inverse[1] = 1;
    for (int i = 2; i <= n; ++i) {
        inverse[i] = static_cast<int>(
            MOD - 1LL * (MOD / i) * inverse[MOD % i] % MOD
        );
    }

    // F(1) = 0, so F(p)/(1-p) has coefficients equal to
    // prefix sums of the coefficients of F.
    int prefix = 0;
    int answer = 0;

    for (int k = 0; k < n; ++k) {
        prefix = addmod(prefix, F[k]);
        answer = addmod(answer, mulmod(prefix, inverse[k + 1]));
    }

    cout << answer << '\n';
    return 0;
}

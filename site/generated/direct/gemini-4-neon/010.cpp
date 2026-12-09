#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>

using namespace std;

constexpr int MOD = 998244353;
constexpr int MAXN = 262150;

int fact[MAXN], invfact[MAXN], inv[MAXN];

long long power(long long a, long long e) {
    long long r = 1;
    a %= MOD;
    while (e > 0) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return r;
}

void precompute() {
    fact[0] = 1;
    for (int i = 1; i < MAXN; ++i) {
        fact[i] = (long long)fact[i - 1] * i % MOD;
    }
    invfact[MAXN - 1] = (int)power(fact[MAXN - 1], MOD - 2);
    for (int i = MAXN - 1; i >= 1; --i) {
        invfact[i - 1] = (long long)invfact[i] * i % MOD;
    }
    inv[1] = 1;
    for (int i = 2; i < MAXN; ++i) {
        inv[i] = (long long)(MOD - MOD / i) * inv[MOD % i] % MOD;
    }
}

vector<int> roots = {0, 1};

void ensure_roots(int n) {
    if ((int)roots.size() >= n) return;
    int k = __builtin_ctz((unsigned)roots.size());
    roots.resize(n);
    while ((1 << k) < n) {
        long long e = power(3, (MOD - 1) >> (k + 1));
        for (int i = 1 << (k - 1); i < (1 << k); ++i) {
            roots[2 * i] = roots[i];
            roots[2 * i + 1] = (long long)roots[i] * e % MOD;
        }
        ++k;
    }
}

void ntt(vector<int>& a, bool invert) {
    int n = (int)a.size();
    ensure_roots(n);
    for (int i = 1, j = 0; i < n; ++i) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) swap(a[i], a[j]);
    }
    for (int len = 1; len < n; len <<= 1) {
        for (int i = 0; i < n; i += (len << 1)) {
            for (int j = 0; j < len; ++j) {
                int u = a[i + j];
                int v = (long long)a[i + j + len] * roots[len + j] % MOD;
                int x = u + v;
                if (x >= MOD) x -= MOD;
                int y = u - v;
                if (y < 0) y += MOD;
                a[i + j] = x;
                a[i + j + len] = y;
            }
        }
    }
    if (invert) {
        reverse(a.begin() + 1, a.end());
        long long inv_n = inv[n];
        for (int& x : a) x = (long long)x * inv_n % MOD;
    }
}

// Given P(0..d), return P(c..c+K-1) assuming c > d and c + K - 1 < MAXN
vector<int> shift_eval(const vector<int>& P, int c, int K) {
    if (K == 0) return {};
    int d = (int)P.size() - 1;
    if (d == 0) return vector<int>(K, P[0]);

    int N = 1;
    while (N < d + K) N <<= 1;

    vector<int> A(N, 0), B(N, 0);
    for (int i = 0; i <= d; ++i) {
        long long val = (long long)P[i] * invfact[i] % MOD * invfact[d - i] % MOD;
        if ((d - i) & 1) val = (val == 0 ? 0 : MOD - val);
        A[i] = (int)val;
    }
    for (int u = 0; u < d + K; ++u) {
        B[u] = inv[c - d + u];
    }

    ntt(A, false);
    ntt(B, false);
    for (int i = 0; i < N; ++i) {
        A[i] = (long long)A[i] * B[i] % MOD;
    }
    ntt(A, true);

    vector<int> res(K);
    for (int t = 0; t < K; ++t) {
        long long prod = (long long)fact[c + t] * invfact[c + t - d - 1] % MOD;
        res[t] = (long long)A[d + t] * prod % MOD;
    }
    return res;
}

// Given F1(0..d1) and F2(0..d2), return (F1 * F2)(0..d1+d2)
vector<int> combine_poly(const vector<int>& F1, const vector<int>& F2) {
    int d1 = (int)F1.size() - 1;
    int d2 = (int)F2.size() - 1;
    if (d1 == 0) return F2;
    if (d2 == 0) return F1;

    int d = d1 + d2;
    int N = 1;
    while (N < d) N <<= 1;

    vector<int> B(N, 0);
    for (int u = 0; u < d; ++u) {
        B[u] = inv[u + 1];
    }
    ntt(B, false);

    vector<int> A1(N, 0);
    for (int i = 0; i <= d1; ++i) {
        long long val = (long long)F1[i] * invfact[i] % MOD * invfact[d1 - i] % MOD;
        if ((d1 - i) & 1) val = (val == 0 ? 0 : MOD - val);
        A1[i] = (int)val;
    }
    ntt(A1, false);
    for (int i = 0; i < N; ++i) A1[i] = (long long)A1[i] * B[i] % MOD;
    ntt(A1, true);

    vector<int> A2(N, 0);
    for (int i = 0; i <= d2; ++i) {
        long long val = (long long)F2[i] * invfact[i] % MOD * invfact[d2 - i] % MOD;
        if ((d2 - i) & 1) val = (val == 0 ? 0 : MOD - val);
        A2[i] = (int)val;
    }
    ntt(A2, false);
    for (int i = 0; i < N; ++i) A2[i] = (long long)A2[i] * B[i] % MOD;
    ntt(A2, true);

    vector<int> res(d + 1);
    for (int x = 0; x <= d; ++x) {
        long long v1;
        if (x <= d1) {
            v1 = F1[x];
        } else {
            int t = x - d1 - 1;
            v1 = (long long)A1[d1 + t] * fact[x] % MOD * invfact[t] % MOD;
        }
        long long v2;
        if (x <= d2) {
            v2 = F2[x];
        } else {
            int t = x - d2 - 1;
            v2 = (long long)A2[d2 + t] * fact[x] % MOD * invfact[t] % MOD;
        }
        res[x] = (long long)v1 * v2 % MOD;
    }
    return res;
}

struct Solver {
    int n;
    vector<uint8_t> has_f;
    vector<int> g_at;
    vector<int> c_arr;
    long long sum_P = 0;

    vector<int> dc(int L, int R, const vector<int>& val, bool need_poly) {
        int len = R - L + 1;
        if (len <= 32) {
            for (int k = L; k <= R; ++k) {
                long long x = n + k - 1;
                long long cur = val[k - L];
                for (int t = k; t <= R; ++t) {
                    if (has_f[t]) {
                        cur = cur * (x + g_at[t]) % MOD;
                    }
                }
                long long pk = cur * fact[2 * n - c_arr[k]] % MOD * invfact[2 * n] % MOD;
                sum_P += pk;
                if (sum_P >= MOD) sum_P -= MOD;
            }
            if (!need_poly) return {};
            int d = 0;
            for (int t = L; t <= R; ++t) d += has_f[t];
            vector<int> poly(d + 1, 1);
            for (int t = L; t <= R; ++t) {
                if (has_f[t]) {
                    int g = g_at[t];
                    for (int x = 0; x <= d; ++x) {
                        poly[x] = (long long)poly[x] * (x + g) % MOD;
                    }
                }
            }
            return poly;
        }

        int M = (L + R) >> 1;
        vector<int> val_right(val.begin() + (M + 1 - L), val.end());
        vector<int> F_rc = dc(M + 1, R, val_right, true);

        vector<int> eval_rc = shift_eval(F_rc, n + L - 1, M - L + 1);
        vector<int> val_left(M - L + 1);
        for (int i = 0; i <= M - L; ++i) {
            val_left[i] = (long long)val[i] * eval_rc[i] % MOD;
        }

        vector<int> F_lc = dc(L, M, val_left, need_poly);
        if (!need_poly) return {};
        return combine_poly(F_lc, F_rc);
    }

    void solve_case() {
        int m;
        cin >> n >> m;
        vector<int> a(m + 1);
        for (int i = 1; i <= m; ++i) cin >> a[i];

        vector<long long> w(m + 1, 0);
        vector<int> next_occ(2 * n + 1, -1);
        for (int i = m; i >= 1; --i) {
            long long best = (i == m) ? 0 : w[i + 1] + 1;
            if (next_occ[a[i]] != -1) {
                best = max(best, w[next_occ[a[i]]] + n + 1);
            }
            w[i] = best;
            next_occ[a[i]] = i;
        }

        long long B = w[1];
        vector<uint8_t> in_D(n, 0);
        for (int x = 1; x <= 2 * n; ++x) {
            if (next_occ[x] != -1) {
                long long d = B - w[next_occ[x]];
                if (d < n) in_D[(int)d] = 1;
            }
        }

        has_f.assign(n + 1, 0);
        g_at.assign(n + 1, 0);
        c_arr.assign(n + 1, 0);

        int cnt = 0;
        for (int d = 0; d < n; ++d) {
            int k = n - d;
            if (in_D[d]) {
                ++cnt;
                has_f[k] = 1;
                g_at[k] = d - cnt + 1;
            }
            c_arr[k] = cnt;
        }

        sum_P = 0;
        vector<int> init_val(n, 1);
        dc(1, n, init_val, false);

        long long ans = (B % MOD + n + 1 - sum_P) % MOD;
        if (ans < 0) ans += MOD;
        cout << ans << '\n';
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    precompute();

    int T;
    if (cin >> T) {
        while (T--) {
            Solver solver;
            solver.solve_case();
        }
    }
    return 0;
}

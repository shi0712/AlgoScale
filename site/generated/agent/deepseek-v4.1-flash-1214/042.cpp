#include <bits/stdc++.h>
using namespace std;

static constexpr int MOD = 998244353;

inline int mod_pow(long long a, long long e) {
    long long r = 1;
    while (e) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return (int)r;
}

inline int pow_small(int a, int e) {
    if (e == 1) return a;
    long long r = 1, b = a;
    while (e) {
        if (e & 1) r = r * b % MOD;
        b = b * b % MOD;
        e >>= 1;
    }
    return (int)r;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    if (!(cin >> n >> k)) return 0;

    if (n == 1) {
        cout << (k % MOD) << '\n';
        return 0;
    }

    const int K = k;
    const int N = n;
    int maxv = max(K + 2, N + 2);

    vector<int> inv(maxv + 1, 0);
    inv[1] = 1;
    for (int i = 2; i <= maxv; ++i)
        inv[i] = MOD - (int)((long long)(MOD / i) * inv[MOD % i] % MOD);

    vector<int> fact(K + 1), invfact(K + 1);
    fact[0] = 1;
    for (int i = 1; i <= K; ++i)
        fact[i] = (int)((long long)fact[i - 1] * i % MOD);
    invfact[K] = mod_pow(fact[K], MOD - 2);
    for (int i = K; i >= 1; --i)
        invfact[i - 1] = (int)((long long)invfact[i] * i % MOD);

    int C[12][12] = {};
    for (int i = 0; i < 12; ++i) {
        C[i][0] = C[i][i] = 1;
        for (int j = 1; j < i; ++j) {
            int v = C[i - 1][j - 1] + C[i - 1][j];
            if (v >= MOD) v -= MOD;
            C[i][j] = v;
        }
    }

    // mom[p][m] stores M(p, N-p, m) = sum_{t=0}^{K-1} t^m E_t^p u_t^{N-p}
    // for currently retained (p, moment m). Null means not stored.
    vector<vector<unique_ptr<int[]>>> mom(N);
    for (int i = 0; i < N; ++i) mom[i].resize(N + 1);

    // p = 0, q = N: M(0,N,m) = sum_{t=0}^{K-1} t^m u_t^N
    // Compute moments m = 0 .. N-1 directly.
    for (int m = 0; m < N; ++m) {
        mom[0][m].reset(new int[K + 1]);
        memset(mom[0][m].get(), 0, sizeof(int) * (K + 1));
    }
    mom[0][0][0] = 1; // t = 0 term, only for m = 0
    int max_t = K / N;
    for (int t = 1; t <= max_t; ++t) {
        int deg = N * t;
        int val = pow_small(invfact[t], N);
        long long pw = 1;
        for (int m = 0; m < N; ++m) {
            mom[0][m][deg] = (int)(pw * val % MOD);
            pw = pw * t % MOD;
        }
    }

    vector<int> S(K + 1);

    for (int p = 1; p < N; ++p) {
        int q = N - p;

        // S[D] = sum_{j=1..p} (-1)^j C(p,j) M(p-j, q+j, q)
        for (int D = 0; D <= K; ++D) {
            unsigned long long acc = 0;
            for (int j = 1; j <= p; ++j) {
                int r = p - j;
                int coeff = C[p][j];
                if (j & 1) coeff = MOD - coeff; // (-1)^j
                int val = mom[r][q][D];
                acc += (unsigned long long)coeff * (unsigned int)val;
            }
            S[D] = (int)(acc % MOD);
        }

        // output moment arrays m = 0 .. q-1
        vector<unique_ptr<int[]>> out(q);
        for (int m = 0; m < q; ++m)
            out[m].reset(new int[K + 1]);

        const int invq = inv[q];
        const int p_invq = (int)((long long)p * invq % MOD);

        // pointers to lower pair moments M(p-1, q+1, m), m=0..q-1
        int* Lptr[12];
        for (int m = 0; m < q; ++m) Lptr[m] = mom[p - 1][m].get();
        int* optr[12];
        for (int m = 0; m < q; ++m) optr[m] = out[m].get();

        int bvals[12];
        for (int D = 0; D <= K; ++D) {
            const int dq_mod = (int)((long long)D * invq % MOD); // D/q

            if (D == 0) {
                for (int m = 1; m <= q; ++m) bvals[m] = 0;
            } else {
                int bm = 0; // B_0
                for (int m = 0; m < q; ++m) {
                    int prevA = optr[m][D - 1];
                    int lprev = Lptr[m][D - 1];
                    int diff = lprev - prevA;
                    if (diff < 0) diff += MOD;
                    unsigned long long val =
                        (unsigned long long)dq_mod * (unsigned int)bm +
                        (unsigned long long)p_invq * (unsigned int)diff;
                    int nb = (int)(val % MOD);
                    bvals[m + 1] = nb;
                    bm = nb;
                }
            }

            int Bq = bvals[q];
            int A0;
            if (D < q) {
                A0 = (D == 0) ? 1 : 0;
            } else {
                long long rhs = optr[0][D - q];
                rhs -= Bq;
                rhs -= S[D];
                if (q == 1 && D == K) rhs -= invfact[K - 1];
                rhs %= MOD;
                if (rhs < 0) rhs += MOD;
                int base = (int)((long long)q * inv[D] % MOD);
                int factor = pow_small(base, q);
                A0 = (int)(rhs * factor % MOD);
            }

            optr[0][D] = A0;
            if (q >= 2) {
                int coef = 1;
                for (int m = 1; m < q; ++m) {
                    coef = (int)((long long)coef * dq_mod % MOD);
                    int val = bvals[m] + (int)((long long)coef * A0 % MOD);
                    if (val >= MOD) val -= MOD;
                    optr[m][D] = val;
                }
            }
        }

        for (int m = 0; m < q; ++m)
            mom[p][m] = std::move(out[m]);

        // Free moments no longer needed by future steps.
        // After this step, keep for r<=p-1 moments 1..q-1, and for r=p moments 0..q-1.
        for (int r = 0; r < p; ++r) {
            for (int m = 0; m <= N; ++m) {
                if (mom[r][m] && (m == 0 || m >= q))
                    mom[r][m].reset();
            }
        }
    }

    // A(x) = M(N-1, 1, 0)
    int* A = mom[N - 1][0].get();

    // H(x) = sum_{t=0}^{K-1} E_t(x)^N satisfies H' = N*H - N*A, H(0)=K.
    long long h = K % MOD; // h_0
    for (int d = 0; d < K; ++d) {
        long long val = ((long long)N * h - (long long)N * A[d]) % MOD;
        if (val < 0) val += MOD;
        h = val * inv[d + 1] % MOD;
    }

    // Answer = K * N^K - K! * [x^K] H(x)
    long long ans = (long long)K * mod_pow(N, K) % MOD;
    ans -= (long long)fact[K] * h % MOD;
    ans %= MOD;
    if (ans < 0) ans += MOD;
    cout << ans << '\n';
    return 0;
}

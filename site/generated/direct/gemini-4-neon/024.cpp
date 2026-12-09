#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>

using namespace std;

constexpr uint32_t MOD = 998244353;
constexpr uint32_t PRIMITIVE_ROOT = 3;

uint32_t mod_pow(uint32_t base, uint32_t exp) {
    uint64_t res = 1;
    uint64_t b = base;
    while (exp > 0) {
        if (exp & 1) res = res * b % MOD;
        b = b * b % MOD;
        exp >>= 1;
    }
    return static_cast<uint32_t>(res);
}

struct NTT {
    vector<uint32_t> roots;
    vector<uint32_t> iroots;

    explicit NTT(int max_n) : roots(max_n), iroots(max_n) {
        roots[1] = 1;
        iroots[1] = 1;
        for (int len = 2; len < max_n; len <<= 1) {
            uint32_t w = mod_pow(PRIMITIVE_ROOT, (MOD - 1) / (2 * len));
            uint32_t iw = mod_pow(w, MOD - 2);
            roots[len] = 1;
            iroots[len] = 1;
            for (int j = 1; j < len; ++j) {
                roots[len + j] = static_cast<uint64_t>(roots[len + j - 1]) * w % MOD;
                iroots[len + j] = static_cast<uint64_t>(iroots[len + j - 1]) * iw % MOD;
            }
        }
    }

    // Gentleman-Sande DIF (produces bit-reversed output)
    void dft(vector<uint32_t>& a, int n) const {
        for (int len = n >> 1; len >= 1; len >>= 1) {
            const uint32_t* r = roots.data() + len;
            for (int i = 0; i < n; i += (len << 1)) {
                for (int j = 0; j < len; ++j) {
                    uint32_t u = a[i + j];
                    uint32_t v = a[i + j + len];
                    uint32_t s = u + v;
                    if (s >= MOD) s -= MOD;
                    uint32_t d = u >= v ? u - v : u + MOD - v;
                    a[i + j] = s;
                    a[i + j + len] = static_cast<uint64_t>(d) * r[j] % MOD;
                }
            }
        }
    }

    // Cooley-Tukey DIT (consumes bit-reversed input)
    void idft(vector<uint32_t>& a, int n) const {
        for (int len = 1; len < n; len <<= 1) {
            const uint32_t* r = iroots.data() + len;
            for (int i = 0; i < n; i += (len << 1)) {
                for (int j = 0; j < len; ++j) {
                    uint32_t u = a[i + j];
                    uint32_t v = static_cast<uint64_t>(a[i + j + len]) * r[j] % MOD;
                    uint32_t s = u + v;
                    if (s >= MOD) s -= MOD;
                    uint32_t d = u >= v ? u - v : u + MOD - v;
                    a[i + j] = s;
                    a[i + j + len] = d;
                }
            }
        }
        uint32_t inv_n = mod_pow(static_cast<uint32_t>(n), MOD - 2);
        for (int i = 0; i < n; ++i) {
            a[i] = static_cast<uint64_t>(a[i]) * inv_n % MOD;
        }
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    constexpr int MAXM = 500005;
    vector<int> freq(MAXM, 0);
    int m = 0;
    int cnt_pos = 0;

    for (int i = 0; i < n; ++i) {
        int a;
        cin >> a;
        if (a > 0) {
            m += a;
            ++cnt_pos;
            if (a + 1 < MAXM) {
                ++freq[a + 1];
            }
        }
    }

    if (cnt_pos <= 1) {
        cout << 1 << '\n';
        return 0;
    }

    int M = m / 2;
    int N = 1;
    while (N <= M) N <<= 1;

    vector<uint32_t> inv(N + 1);
    inv[1] = 1;
    for (int i = 2; i <= N; ++i) {
        inv[i] = static_cast<uint64_t>(MOD - MOD / i) * inv[MOD % i] % MOD;
    }

    // F(t) = ln(prod_{a_i > 0} (1 - t^{a_i + 1}) / (1 - t)^{cnt_pos - 1}) mod t^{M + 1}
    vector<uint32_t> F(N, 0);
    uint32_t c1_pos = static_cast<uint32_t>(cnt_pos - 1);
    for (int j = 1; j <= M; ++j) {
        F[j] = static_cast<uint64_t>(c1_pos) * inv[j] % MOD;
    }
    for (int d = 2; d <= M; ++d) {
        if (freq[d] == 0) continue;
        uint32_t cd = static_cast<uint32_t>(freq[d]);
        for (int j = 1, idx = d; idx <= M; ++j, idx += d) {
            uint32_t sub = static_cast<uint64_t>(cd) * inv[j] % MOD;
            if (F[idx] >= sub) F[idx] -= sub;
            else F[idx] += MOD - sub;
        }
    }

    // Compute G(t) = exp(F(t)) mod t^N via Newton iteration maintaining H = G^{-1}
    NTT ntt(N);
    vector<uint32_t> G(N, 0), H(N, 0);
    G[0] = 1;
    H[0] = 1;

    vector<uint32_t> A(N), B(N), C(N), D(N);
    for (int len = 1; len < N; len <<= 1) {
        int sz = len << 1;

        // A = dft(G[0..len-1], sz)
        copy(G.begin(), G.begin() + len, A.begin());
        fill(A.begin() + len, A.begin() + sz, 0);
        ntt.dft(A, sz);

        // B = G * F' mod (x^sz - 1); indices [len-1, sz-2] are exact
        for (int i = 0; i < sz - 1; ++i) {
            B[i] = static_cast<uint64_t>(F[i + 1]) * (i + 1) % MOD;
        }
        B[sz - 1] = 0;
        ntt.dft(B, sz);
        for (int i = 0; i < sz; ++i) {
            B[i] = static_cast<uint64_t>(A[i]) * B[i] % MOD;
        }
        ntt.idft(B, sz);

        // C = dft(H[0..len-1], sz)
        copy(H.begin(), H.begin() + len, C.begin());
        fill(C.begin() + len, C.begin() + sz, 0);
        ntt.dft(C, sz);

        // D = Q_tilde * H mod x^len, where x^{len-1} Q_tilde = (G F' - G') mod x^{sz-1}
        copy(B.begin() + len - 1, B.begin() + sz - 1, D.begin());
        fill(D.begin() + len, D.begin() + sz, 0);
        ntt.dft(D, sz);
        for (int i = 0; i < sz; ++i) {
            D[i] = static_cast<uint64_t>(D[i]) * C[i] % MOD;
        }
        ntt.idft(D, sz);

        // Integrate to get U_tilde, then G_new = G + x^len * (G * U_tilde mod x^len)
        for (int i = 0; i < len; ++i) {
            D[i] = static_cast<uint64_t>(D[i]) * inv[len + i] % MOD;
        }
        fill(D.begin() + len, D.begin() + sz, 0);
        ntt.dft(D, sz);
        for (int i = 0; i < sz; ++i) {
            D[i] = static_cast<uint64_t>(A[i]) * D[i] % MOD;
        }
        ntt.idft(D, sz);
        copy(D.begin(), D.begin() + len, G.begin() + len);

        // Update H = G^{-1} mod x^sz if needed for further doubling
        if (sz < N) {
            copy(G.begin(), G.begin() + sz, B.begin());
            ntt.dft(B, sz);
            for (int i = 0; i < sz; ++i) {
                B[i] = static_cast<uint64_t>(B[i]) * C[i] % MOD;
            }
            ntt.idft(B, sz);

            copy(B.begin() + len, B.begin() + sz, D.begin());
            fill(D.begin() + len, D.begin() + sz, 0);
            ntt.dft(D, sz);
            for (int i = 0; i < sz; ++i) {
                D[i] = static_cast<uint64_t>(D[i]) * C[i] % MOD;
            }
            ntt.idft(D, sz);

            for (int i = 0; i < len; ++i) {
                H[len + i] = D[i] == 0 ? 0 : MOD - D[i];
            }
        }
    }

    uint64_t ans = 0;
    uint32_t comb = 1;
    uint32_t prev_comb = 0;
    for (int k = 0; k <= M; ++k) {
        if (k > 0) {
            prev_comb = comb;
            comb = static_cast<uint64_t>(comb) * (m - k + 1) % MOD * inv[k] % MOD;
        }
        uint32_t f_lambda = comb >= prev_comb ? comb - prev_comb : comb + MOD - prev_comb;
        ans = (ans + static_cast<uint64_t>(f_lambda) * G[k]) % MOD;
    }

    cout << ans << '\n';
    return 0;
}

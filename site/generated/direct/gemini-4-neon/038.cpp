#include <bits/stdc++.h>
using namespace std;

static constexpr uint32_t P0 = 998244353;
static constexpr uint32_t P1 = 1004535809;
static constexpr uint32_t P2 = 469762049;
static constexpr int MAX_LOG = 20;
static constexpr int MAX_L = 1 << MAX_LOG;

static uint32_t mod_pow(uint64_t a, uint64_t e, uint32_t mod) {
    uint64_t r = 1;
    a %= mod;
    while (e > 0) {
        if (e & 1) r = r * a % mod;
        a = a * a % mod;
        e >>= 1;
    }
    return (uint32_t)r;
}

template <uint32_t MOD, uint32_t ROOT>
struct NTT {
    vector<uint32_t> w;       // w[half + j] = root_pw[2*half]^j
    vector<uint32_t> inv_w;   // inv_w[half + j] = inv_root_pw[2*half]^j
    vector<uint32_t> inv_zeta;
    uint32_t inv2;

    NTT() : w(MAX_L), inv_w(MAX_L), inv_zeta(MAX_L / 2) {
        inv2 = (MOD + 1) / 2;
        for (int len = 2; len <= MAX_L; len <<= 1) {
            int half = len >> 1;
            uint32_t step = mod_pow(ROOT, (MOD - 1) / len, MOD);
            uint32_t istep = mod_pow(step, MOD - 2, MOD);
            uint32_t cur = 1, icur = 1;
            for (int j = 0; j < half; ++j) {
                w[half + j] = cur;
                inv_w[half + j] = icur;
                cur = (uint64_t)cur * step % MOD;
                icur = (uint64_t)icur * istep % MOD;
            }
        }
        inv_zeta[0] = 1;
        for (int step = 1; step < MAX_L / 2; step <<= 1) {
            uint32_t mult = inv_w[2 * step + 1]; // inv_root_pw[4 * step]^1
            for (int j = 0; j < step; ++j) {
                inv_zeta[j + step] = (uint64_t)inv_zeta[j] * mult % MOD;
            }
        }
    }

    void dif(uint32_t* a, int n) const {
        for (int len = n; len >= 2; len >>= 1) {
            int half = len >> 1;
            const uint32_t* wp = w.data() + half;
            for (int i = 0; i < n; i += len) {
                uint32_t* p = a + i;
                uint32_t* q = a + i + half;
                for (int j = 0; j < half; ++j) {
                    uint32_t u = p[j];
                    uint32_t v = q[j];
                    uint32_t s = u + v;
                    if (s >= MOD) s -= MOD;
                    uint32_t d = (u >= v ? u - v : u + MOD - v);
                    p[j] = s;
                    q[j] = (uint64_t)d * wp[j] % MOD;
                }
            }
        }
    }

    void dit(uint32_t* a, int n) const {
        for (int len = 2; len <= n; len <<= 1) {
            int half = len >> 1;
            const uint32_t* iwp = inv_w.data() + half;
            for (int i = 0; i < n; i += len) {
                uint32_t* p = a + i;
                uint32_t* q = a + i + half;
                for (int j = 0; j < half; ++j) {
                    uint32_t u = p[j];
                    uint32_t v = (uint64_t)q[j] * iwp[j] % MOD;
                    uint32_t s = u + v;
                    if (s >= MOD) s -= MOD;
                    uint32_t d = (u >= v ? u - v : u + MOD - v);
                    p[j] = s;
                    q[j] = d;
                }
            }
        }
        uint32_t inv_n = mod_pow(n, MOD - 2, MOD);
        for (int i = 0; i < n; ++i) {
            a[i] = (uint64_t)a[i] * inv_n % MOD;
        }
    }
};

static NTT<P0, 3> ntt0;
static NTT<P1, 3> ntt1;
static NTT<P2, 3> ntt2;

static uint32_t inv_p0_mod_p1;
static uint32_t inv_p0p1_mod_p2;
static uint64_t p0_times_p1;

static void init_crt() {
    inv_p0_mod_p1 = mod_pow(P0, P1 - 2, P1);
    p0_times_p1 = (uint64_t)P0 * P1;
    inv_p0p1_mod_p2 = mod_pow(p0_times_p1 % P2, P2 - 2, P2);
}

static inline uint32_t crt_signed(uint32_t r0, uint32_t r1, uint32_t r2,
                                  uint32_t M, uint64_t p0p1_mod_M) {
    uint32_t v0 = r0;
    uint32_t t1 = (r1 >= v0 ? r1 - v0 : r1 + P1 - v0);
    uint32_t v1 = (uint64_t)t1 * inv_p0_mod_p1 % P1;
    uint64_t x01 = v0 + (uint64_t)v1 * P0;
    uint32_t x01_mod_p2 = (uint32_t)(x01 % P2);
    uint32_t t2 = (r2 >= x01_mod_p2 ? r2 - x01_mod_p2 : r2 + P2 - x01_mod_p2);
    uint32_t v2 = (uint64_t)t2 * inv_p0p1_mod_p2 % P2;
    uint64_t res = x01 % M;
    if (v2 > P2 / 2) {
        uint64_t neg_v2 = P2 - v2;
        uint64_t sub = (neg_v2 % M) * p0p1_mod_M % M;
        return (uint32_t)(res >= sub ? res - sub : res + M - sub);
    } else {
        uint64_t add = (v2 % M) * p0p1_mod_M % M;
        res += add;
        if (res >= M) res -= M;
        return (uint32_t)res;
    }
}

static vector<uint32_t> bufA(MAX_L), bufB(MAX_L);

static vector<uint32_t> multiply_mod(const vector<uint32_t>& a,
                                     const vector<uint32_t>& b, uint32_t M) {
    if (a.empty() || b.empty()) return {};
    int need = (int)a.size() + (int)b.size() - 1;
    int L = 1;
    while (L < need) L <<= 1;

    vector<uint32_t> r0(need), r1(need), r2(need);
    auto run_one = [&](const auto& ntt, uint32_t mod, vector<uint32_t>& out) {
        fill(bufA.begin(), bufA.begin() + L, 0);
        fill(bufB.begin(), bufB.begin() + L, 0);
        for (size_t i = 0; i < a.size(); ++i) bufA[i] = a[i] % mod;
        for (size_t i = 0; i < b.size(); ++i) bufB[i] = b[i] % mod;
        ntt.dif(bufA.data(), L);
        ntt.dif(bufB.data(), L);
        for (int i = 0; i < L; ++i) bufA[i] = (uint64_t)bufA[i] * bufB[i] % mod;
        ntt.dit(bufA.data(), L);
        for (int i = 0; i < need; ++i) out[i] = bufA[i];
    };

    run_one(ntt0, P0, r0);
    if (M == P0) return r0;
    run_one(ntt1, P1, r1);
    run_one(ntt2, P2, r2);

    uint64_t p0p1_mod_M = p0_times_p1 % M;
    vector<uint32_t> res(need);
    for (int i = 0; i < need; ++i) {
        res[i] = crt_signed(r0[i], r1[i], r2[i], M, p0p1_mod_M);
    }
    return res;
}

static void solve_case(int n, uint32_t M) {
    int max_f = 2 * n + 1;
    vector<uint32_t> fact(max_f + 1), inv_fact(max_f + 1);
    fact[0] = 1;
    for (int i = 1; i <= max_f; ++i) fact[i] = (uint64_t)fact[i - 1] * i % M;
    inv_fact[max_f] = mod_pow(fact[max_f], M - 2, M);
    for (int i = max_f; i >= 1; --i) inv_fact[i - 1] = (uint64_t)inv_fact[i] * i % M;

    auto inv_of = [&](int x) -> uint32_t {
        return (uint64_t)inv_fact[x] * fact[x - 1] % M;
    };

    // H[r] = C_r^2 mod M for r = 0..n
    vector<uint32_t> H(n + 1);
    for (int r = 0; r <= n; ++r) {
        uint64_t cat = (uint64_t)fact[2 * r] * inv_fact[r] % M * inv_fact[r + 1] % M;
        H[r] = (uint32_t)(cat * cat % M);
    }

    // Power projection: p[m] = [x^n] H(x) * (x * H(x))^m for m = 0..n
    // Compute [x^n] P(x, y) / Q(x, y) mod y^{n+1} where P = H(x), Q = 1 - y * x * H(x)
    int cur_n = n;
    int y_lim_P = 0;
    int y_lim_Q = 1;

    vector<uint32_t> P(cur_n + 1), Q(2 * (cur_n + 1), 0);
    for (int i = 0; i <= cur_n; ++i) P[i] = H[i];
    Q[0] = 1;
    for (int i = 1; i <= cur_n; ++i) {
        Q[(cur_n + 1) + i] = (H[i - 1] == 0 ? 0 : M - H[i - 1]);
    }

    uint64_t p0p1_mod_M = p0_times_p1 % M;

    while (cur_n > 0) {
        if (cur_n == 1) {
            // Q(0, y) = 1 always, so [x^1] P(x, y) * Q(-x, y) = P_1(y) - P_0(y) * Q_1(y)
            vector<uint32_t> P0_y(y_lim_P + 1), P1_y(y_lim_P + 1), Q1_y(y_lim_Q + 1);
            for (int j = 0; j <= y_lim_P; ++j) {
                P0_y[j] = P[j * 2 + 0];
                P1_y[j] = P[j * 2 + 1];
            }
            for (int j = 0; j <= y_lim_Q; ++j) {
                Q1_y[j] = Q[j * 2 + 1];
            }
            vector<uint32_t> prod = multiply_mod(P0_y, Q1_y, M);
            int new_y_lim_P = min(y_lim_P + y_lim_Q, n);
            vector<uint32_t> newP(new_y_lim_P + 1, 0);
            for (int j = 0; j <= new_y_lim_P; ++j) {
                uint32_t v = (j <= y_lim_P ? P1_y[j] : 0);
                uint32_t sub = (j < (int)prod.size() ? prod[j] : 0);
                newP[j] = (v >= sub ? v - sub : v + M - sub);
            }
            P.swap(newP);
            y_lim_P = new_y_lim_P;
            cur_n = 0;
            break;
        }

        int X = 2 * cur_n + 2;
        int X_half = cur_n + 1;
        int new_n = cur_n >> 1;
        int odd = cur_n & 1;
        int new_y_lim_P = min(y_lim_P + y_lim_Q, n);
        int new_y_lim_Q = min(2 * y_lim_Q, n);

        int need = (2 * y_lim_Q) * X + 2 * cur_n + 1;
        int L = 1;
        while (L < need) L <<= 1;
        int halfL = L >> 1;

        int szP = (new_y_lim_P + 1) * (new_n + 1);
        int szQ = (new_y_lim_Q + 1) * (new_n + 1);
        vector<uint32_t> rP0(szP), rP1(szP), rP2(szP);
        vector<uint32_t> rQ0(szQ), rQ1(szQ), rQ2(szQ);

        auto run_bm = [&](const auto& ntt, uint32_t mod,
                          vector<uint32_t>& outP, vector<uint32_t>& outQ) {
            fill(bufA.begin(), bufA.begin() + L, 0);
            fill(bufB.begin(), bufB.begin() + L, 0);
            for (int j = 0; j <= y_lim_P; ++j) {
                const uint32_t* src = P.data() + j * (cur_n + 1);
                uint32_t* dst = bufA.data() + j * X;
                for (int i = 0; i <= cur_n; ++i) dst[i] = src[i] % mod;
            }
            for (int j = 0; j <= y_lim_Q; ++j) {
                const uint32_t* src = Q.data() + j * (cur_n + 1);
                uint32_t* dst = bufB.data() + j * X;
                for (int i = 0; i <= cur_n; ++i) dst[i] = src[i] % mod;
            }
            ntt.dif(bufA.data(), L);
            ntt.dif(bufB.data(), L);

            uint32_t inv2 = ntt.inv2;
            const uint32_t* iz = ntt.inv_zeta.data();
            if (odd) {
                for (int j = 0; j < halfL; ++j) {
                    uint32_t p0 = bufA[2 * j], p1 = bufA[2 * j + 1];
                    uint32_t q0 = bufB[2 * j], q1 = bufB[2 * j + 1];
                    uint32_t a0 = (uint64_t)p0 * q1 % mod;
                    uint32_t a1 = (uint64_t)p1 * q0 % mod;
                    uint32_t d = (a0 >= a1 ? a0 - a1 : a0 + mod - a1);
                    bufA[j] = (uint64_t)d * inv2 % mod * iz[j] % mod;
                    bufB[j] = (uint64_t)q0 * q1 % mod;
                }
            } else {
                for (int j = 0; j < halfL; ++j) {
                    uint32_t p0 = bufA[2 * j], p1 = bufA[2 * j + 1];
                    uint32_t q0 = bufB[2 * j], q1 = bufB[2 * j + 1];
                    uint32_t a0 = (uint64_t)p0 * q1 % mod;
                    uint32_t a1 = (uint64_t)p1 * q0 % mod;
                    uint32_t s = a0 + a1;
                    if (s >= mod) s -= mod;
                    bufA[j] = (uint64_t)s * inv2 % mod;
                    bufB[j] = (uint64_t)q0 * q1 % mod;
                }
            }
            ntt.dit(bufA.data(), halfL);
            ntt.dit(bufB.data(), halfL);

            for (int j = 0; j <= new_y_lim_P; ++j) {
                const uint32_t* src = bufA.data() + j * X_half;
                uint32_t* dst = outP.data() + j * (new_n + 1);
                for (int i = 0; i <= new_n; ++i) dst[i] = src[i];
            }
            for (int j = 0; j <= new_y_lim_Q; ++j) {
                const uint32_t* src = bufB.data() + j * X_half;
                uint32_t* dst = outQ.data() + j * (new_n + 1);
                for (int i = 0; i <= new_n; ++i) dst[i] = src[i];
            }
        };

        run_bm(ntt0, P0, rP0, rQ0);
        if (M == P0) {
            P.swap(rP0);
            Q.swap(rQ0);
        } else {
            run_bm(ntt1, P1, rP1, rQ1);
            run_bm(ntt2, P2, rP2, rQ2);
            P.resize(szP);
            Q.resize(szQ);
            for (int idx = 0; idx < szP; ++idx) {
                P[idx] = crt_signed(rP0[idx], rP1[idx], rP2[idx], M, p0p1_mod_M);
            }
            for (int idx = 0; idx < szQ; ++idx) {
                Q[idx] = crt_signed(rQ0[idx], rQ1[idx], rQ2[idx], M, p0p1_mod_M);
            }
        }
        cur_n = new_n;
        y_lim_P = new_y_lim_P;
        y_lim_Q = new_y_lim_Q;
    }

    // f_n(m) = 1/(m+1) * C(2n, m) * P[m], then binomial inversion to get a_n(k)
    vector<uint32_t> A(n + 1), B(n + 1);
    for (int m = 0; m <= n; ++m) {
        uint64_t binom = (uint64_t)fact[2 * n] * inv_fact[m] % M * inv_fact[2 * n - m] % M;
        uint64_t fm = binom * inv_of(m + 1) % M * P[m] % M;
        A[n - m] = (uint32_t)(fm * fact[m] % M);
    }
    for (int d = 0; d <= n; ++d) {
        B[d] = (d & 1) ? (M - inv_fact[d]) % M : inv_fact[d];
    }

    vector<uint32_t> conv = multiply_mod(A, B, M);
    for (int k = 0; k <= n; ++k) {
        uint32_t ans = (uint64_t)conv[n - k] * inv_fact[k] % M;
        if (k > 0) cout << ' ';
        cout << ans;
    }
    cout << '\n';
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    init_crt();
    int t;
    if (!(cin >> t)) return 0;
    while (t--) {
        int n;
        uint32_t M;
        cin >> n >> M;
        solve_case(n, M);
    }
    return 0;
}

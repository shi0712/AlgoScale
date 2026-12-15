#include <bits/stdc++.h>
using namespace std;

using u64 = uint64_t;
using i64 = int64_t;
using u128 = __uint128_t;

static const uint32_t P1 = 998244353u;
static const uint32_t P2 = 1004535809u;
static const uint32_t P3 = 469762049u;
static const uint32_t ROOT1 = 3, ROOT2 = 3, ROOT3 = 3;

static const int MAXLOG = 18;

template<uint32_t mod, uint32_t g>
struct NTT {
    static inline vector<int> rf[MAXLOG+1], ri[MAXLOG+1];
    static inline int invlen[MAXLOG+1];
    static inline bool inited = false;

    static uint32_t modpow(uint32_t a, uint64_t e) {
        uint64_t r = 1, x = a;
        while (e) {
            if (e & 1) r = r * x % mod;
            x = x * x % mod;
            e >>= 1;
        }
        return (uint32_t)r;
    }

    static void init() {
        if (inited) return;
        inited = true;
        for (int k = 1; k <= MAXLOG; ++k) {
            int len = 1 << k;
            int half = len >> 1;
            rf[k].resize(half);
            ri[k].resize(half);
            uint32_t w = modpow(g, (mod - 1) / len);
            uint32_t wi = modpow(w, mod - 2);
            rf[k][0] = 1;
            ri[k][0] = 1;
            for (int j = 1; j < half; ++j) {
                rf[k][j] = (uint32_t)((uint64_t)rf[k][j-1] * w % mod);
                ri[k][j] = (uint32_t)((uint64_t)ri[k][j-1] * wi % mod);
            }
            invlen[k] = (int)modpow((uint32_t)len, (uint64_t)(mod - 2));
        }
    }

    static void transform(vector<int>& a, bool invert) {
        int n = (int)a.size();
        if (n == 1) return;
        int lg = __builtin_ctz((unsigned)n);
        for (int i = 1, j = 0; i < n; ++i) {
            int bit = n >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) swap(a[i], a[j]);
        }
        for (int k = 1; k <= lg; ++k) {
            int len = 1 << k;
            int half = len >> 1;
            const int* ws = invert ? ri[k].data() : rf[k].data();
            for (int i = 0; i < n; i += len) {
                int* p = a.data() + i;
                int* q = p + half;
                for (int j = 0; j < half; ++j) {
                    int u = p[j];
                    int v = (int)((uint64_t)q[j] * ws[j] % mod);
                    int x = u + v;
                    if (x >= (int)mod) x -= (int)mod;
                    int y = u - v;
                    if (y < 0) y += (int)mod;
                    p[j] = x;
                    q[j] = y;
                }
            }
        }
        if (invert) {
            int invn = invlen[lg];
            for (int i = 0; i < n; ++i) {
                a[i] = (int)((uint64_t)a[i] * invn % mod);
            }
        }
    }
};

static inline void ntt_forward(int pi, vector<int>& a) {
    if (pi == 0) NTT<P1,ROOT1>::transform(a, false);
    else if (pi == 1) NTT<P2,ROOT2>::transform(a, false);
    else NTT<P3,ROOT3>::transform(a, false);
}
static inline void ntt_inverse(int pi, vector<int>& a) {
    if (pi == 0) NTT<P1,ROOT1>::transform(a, true);
    else if (pi == 1) NTT<P2,ROOT2>::transform(a, true);
    else NTT<P3,ROOT3>::transform(a, true);
}

static uint32_t MODM;

static inline uint32_t powmod_M(uint32_t a, uint64_t e) {
    uint64_t r = 1, x = a;
    while (e) {
        if (e & 1) r = r * x % MODM;
        x = x * x % MODM;
        e >>= 1;
    }
    return (uint32_t)r;
}

static uint64_t INV_P1_MOD_P2;
static uint64_t INV_P1P2_MOD_P3;
static uint64_t P1_MOD_M, P1P2_MOD_M, P1_MOD_P3;

static void init_crt() {
    NTT<P1,ROOT1>::init();
    NTT<P2,ROOT2>::init();
    NTT<P3,ROOT3>::init();
    auto mp = [](uint32_t a, uint32_t mod) -> uint64_t {
        uint64_t r = 1, x = a, e = mod - 2, m = mod;
        while (e) {
            if (e & 1) r = r * x % m;
            x = x * x % m;
            e >>= 1;
        }
        return r;
    };
    INV_P1_MOD_P2 = mp((uint32_t)(P1 % P2), P2);
    uint64_t p1p2_mod_p3 = (uint64_t)(P1 % P3) * (P2 % P3) % P3;
    INV_P1P2_MOD_P3 = mp((uint32_t)p1p2_mod_p3, P3);
    P1_MOD_M = P1 % MODM;
    P1P2_MOD_M = (uint64_t)(P1 % MODM) * (P2 % MODM) % MODM;
    P1_MOD_P3 = P1 % P3;
}

static inline int crt3(uint32_t r1, uint32_t r2, uint32_t r3) {
    uint64_t t1 = ((r2 + (uint64_t)P2 - (r1 % P2)) % P2) * INV_P1_MOD_P2 % P2;
    uint64_t x12p3 = (r1 % P3 + P1_MOD_P3 * (t1 % P3)) % P3;
    uint64_t t2 = ((r3 + (uint64_t)P3 - x12p3) % P3) * INV_P1P2_MOD_P3 % P3;
    uint64_t res = r1 % MODM;
    res += P1_MOD_M * (t1 % MODM) % MODM;
    if (res >= MODM) res -= MODM;
    res += P1P2_MOD_M * (t2 % MODM) % MODM;
    res %= MODM;
    return (int)res;
}

static vector<int> conv_naive(const vector<int>& a, const vector<int>& b, int need) {
    int n = (int)a.size(), m = (int)b.size();
    int outn = min(need, n + m - 1);
    vector<int> c(outn, 0);
    for (int s = 0; s < outn; ++s) {
        int lo = max(0, s - (m - 1));
        int hi = min(n - 1, s);
        u128 sum = 0;
        for (int i = lo; i <= hi; ++i) {
            sum += (uint64_t)a[i] * (uint64_t)b[s - i];
        }
        c[s] = (int)(sum % MODM);
    }
    return c;
}

// convolution of a and b modulo MODM, truncated to 'need' coefficients (need<=0 means full)
static vector<int> convolution(const vector<int>& a, const vector<int>& b, int need = -1) {
    if (a.empty() || b.empty()) return {};
    int n = (int)a.size(), m = (int)b.size();
    int full = n + m - 1;
    if (need <= 0) need = full;
    if (need > full) need = full;
    if (min(n, m) <= 24 || (long long)n * m <= 2500) {
        return conv_naive(a, b, need);
    }
    int L = 1;
    while (L < n + m - 1) L <<= 1;
    vector<int> f1(L, 0), f2(L, 0);
    vector<int> h1(L, 0), h2(L, 0), h3(L, 0);
    uint32_t p[3] = {P1, P2, P3};
    vector<int> out(need);
    // We process one prime at a time to save memory.
    for (int pi = 0; pi < 3; ++pi) {
        uint32_t mod = p[pi];
        fill(f1.begin(), f1.end(), 0);
        fill(f2.begin(), f2.end(), 0);
        for (int i = 0; i < n; ++i) f1[i] = (int)((uint32_t)a[i] % mod);
        for (int i = 0; i < m; ++i) f2[i] = (int)((uint32_t)b[i] % mod);
        ntt_forward(pi, f1);
        ntt_forward(pi, f2);
        for (int i = 0; i < L; ++i) f1[i] = (int)((uint64_t)f1[i] * f2[i] % mod);
        ntt_inverse(pi, f1);
        if (pi == 0) for (int i = 0; i < need; ++i) h1[i] = f1[i];
        else if (pi == 1) for (int i = 0; i < need; ++i) h2[i] = f1[i];
        else for (int i = 0; i < need; ++i) h3[i] = f1[i];
    }
    for (int i = 0; i < need; ++i) {
        out[i] = crt3((uint32_t)h1[i], (uint32_t)h2[i], (uint32_t)h3[i]);
    }
    return out;
}

// FPS operations
static vector<int> inv_series_fixed(const vector<int>& a, int n) {
    vector<int> r(1, (int)powmod_M((uint32_t)a[0], (uint64_t)MODM - 2));
    int m = 1;
    while (m < n) {
        int m2 = min(2 * m, n);
        vector<int> at(m2, 0);
        int alim = min((int)a.size(), m2);
        for (int i = 0; i < alim; ++i) at[i] = a[i];
        vector<int> t = convolution(at, r, m2);
        t.resize(m2, 0);
        for (int i = 0; i < m2; ++i) {
            int v = t[i];
            t[i] = (v == 0 ? 0 : (int)(MODM - (uint32_t)v));
        }
        // t = 2 - a*r
        int v0 = t[0] + 2;
        if (v0 >= (int)MODM) v0 -= (int)MODM;
        if (v0 >= (int)MODM) v0 -= (int)MODM;
        t[0] = v0;
        r = convolution(r, t, m2);
        r.resize(m2, 0);
        m = m2;
    }
    return r;
}

static vector<int> inv_numbers; // modular inverses 1..max

static vector<int> poly_log(const vector<int>& a, int n) {
    if (n == 1) return vector<int>(1, 0);
    vector<int> der(n - 1, 0);
    for (int i = 1; i < n && i < (int)a.size(); ++i) {
        der[i-1] = (int)((uint64_t)a[i] * (uint32_t)i % MODM);
    }
    vector<int> ia = inv_series_fixed(a, n);
    vector<int> q = convolution(der, ia, n - 1);
    q.resize(n - 1, 0);
    vector<int> res(n, 0);
    for (int i = 1; i < n; ++i) {
        res[i] = (int)((uint64_t)q[i-1] * (uint32_t)inv_numbers[i] % MODM);
    }
    return res;
}

static vector<int> poly_exp(const vector<int>& a, int n) {
    vector<int> r(1, 1);
    int m = 1;
    while (m < n) {
        int m2 = min(2 * m, n);
        vector<int> lg = poly_log(r, m2);
        vector<int> diff(m2, 0);
        for (int i = 0; i < m2; ++i) {
            int ai = (i < (int)a.size() ? a[i] : 0);
            int v = ai - lg[i];
            if (v < 0) v += (int)MODM;
            diff[i] = v;
        }
        diff[0]++;
        if (diff[0] >= (int)MODM) diff[0] -= (int)MODM;
        r = convolution(r, diff, m2);
        r.resize(m2, 0);
        m = m2;
    }
    return r;
}

// CDQ solver for linear recurrence D_k
struct CDQSolver {
    struct CacheEntry {
        int L;
        array<array<vector<int>,3>,3> hat; // [prime][kernel kind]
    };
    int K, m0;
    const vector<int>* S;
    vector<int> Kp, Kq, Kr;
    vector<int> D, acc;
    unordered_map<int, CacheEntry> cache;
    static const int BASE = 64;

    CacheEntry& get_cache(int s) {
        auto it = cache.find(s);
        if (it != cache.end()) return it->second;
        CacheEntry ce;
        int a = s / 2; // mid-l for even/odd split floor
        int needlen = a + s - 1;
        int L = 1;
        while (L < needlen) L <<= 1;
        ce.L = L;
        const vector<int>* kers[3] = {&Kp, &Kq, &Kr};
        uint32_t primes[3] = {P1, P2, P3};
        for (int pi = 0; pi < 3; ++pi) {
            uint32_t mod = primes[pi];
            for (int ki = 0; ki < 3; ++ki) {
                vector<int> v(L, 0);
                const vector<int>& ker = *kers[ki];
                for (int d = 0; d < s; ++d) {
                    v[d] = (int)((uint32_t)ker[d] % mod);
                }
                ntt_forward(pi, v);
                ce.hat[pi][ki] = std::move(v);
            }
        }
        auto res = cache.emplace(s, std::move(ce));
        return res.first->second;
    }

    void update(int l, int mid, int r) {
        int s = r - l;
        int a = mid - l;
        CacheEntry& ce = get_cache(s);
        int L = ce.L;
        vector<int> res1(s - a), res2(s - a), res3(s - a);
        vector<int> f1(L), f2(L), f3(L);
        uint32_t primes[3] = {P1, P2, P3};
        for (int pi = 0; pi < 3; ++pi) {
            uint32_t mod = primes[pi];
            fill(f1.begin(), f1.end(), 0);
            fill(f2.begin(), f2.end(), 0);
            fill(f3.begin(), f3.end(), 0);
            for (int u = 0; u < a; ++u) {
                int idx = l + u;
                int di = D[idx];
                int ei = (int)((uint64_t)(uint32_t)idx * (uint32_t)di % MODM);
                int fi = (int)((uint64_t)(uint32_t)((uint64_t)idx * (uint64_t)(idx - 1) % MODM) * (uint32_t)di % MODM);
                f1[u] = (int)((uint32_t)di % mod);
                f2[u] = (int)((uint32_t)ei % mod);
                f3[u] = (int)((uint32_t)fi % mod);
            }
            ntt_forward(pi, f1);
            ntt_forward(pi, f2);
            ntt_forward(pi, f3);
            const vector<int>& hp = ce.hat[pi][0];
            const vector<int>& hq = ce.hat[pi][1];
            const vector<int>& hr = ce.hat[pi][2];
            for (int i = 0; i < L; ++i) {
                uint64_t v = (uint64_t)f1[i] * hp[i] + (uint64_t)f2[i] * hq[i] + (uint64_t)f3[i] * hr[i];
                // reduce mod prime; v < 3*(1e9)^2 fits uint64
                f1[i] = (int)(v % mod);
            }
            ntt_inverse(pi, f1);
            if (pi == 0) for (int t = a; t < s; ++t) res1[t - a] = f1[t];
            else if (pi == 1) for (int t = a; t < s; ++t) res2[t - a] = f1[t];
            else for (int t = a; t < s; ++t) res3[t - a] = f1[t];
        }
        int cnt = s - a;
        for (int j = 0; j < cnt; ++j) {
            int add = crt3((uint32_t)res1[j], (uint32_t)res2[j], (uint32_t)res3[j]);
            int idx = mid + j;
            int nv = acc[idx] + add;
            if (nv >= (int)MODM) nv -= (int)MODM;
            acc[idx] = nv;
        }
    }

    void solve_rec(int l, int r) {
        if (r - l <= BASE) {
            for (int k = l; k < r; ++k) {
                int val = (*S)[k] - acc[k];
                if (val < 0) val += (int)MODM;
                int invk = inv_numbers[m0 + k];
                int d = (int)((uint64_t)val * invk % MODM * (uint32_t)invk % MODM);
                D[k] = d;
                if (k + 1 < r) {
                    int ei = (int)((uint64_t)(uint32_t)k * (uint32_t)d % MODM);
                    int fi = (int)((uint64_t)(uint32_t)((uint64_t)k * (uint64_t)(k - 1) % MODM) * (uint32_t)d % MODM);
                    for (int t = k + 1; t < r; ++t) {
                        int dd = t - k;
                        uint64_t add = (uint64_t)d * (uint32_t)Kp[dd] + (uint64_t)ei * (uint32_t)Kq[dd] + (uint64_t)fi * (uint32_t)Kr[dd];
                        int nv = acc[t] + (int)(add % MODM);
                        if (nv >= (int)MODM) nv -= (int)MODM;
                        acc[t] = nv;
                    }
                }
            }
            return;
        }
        int mid = (l + r) >> 1;
        solve_rec(l, mid);
        update(l, mid, r);
        solve_rec(mid, r);
    }

    vector<int> run(const vector<int>& S_, const vector<int>& kp, const vector<int>& kq, const vector<int>& kr, int K_, int m_start) {
        K = K_;
        S = &S_;
        Kp = kp; Kq = kq; Kr = kr;
        m0 = m_start;
        D.assign(K, 0);
        acc.assign(K, 0);
        cache.clear();
        cache.reserve(64);
        if (K > 0) solve_rec(0, K);
        return D;
    }
};

// Compute g(t) = compositional inverse of F(x)=xG(x), mod t^P (degrees 0..P-1)
static vector<int> compute_g(int P) {
    vector<int> g = {0, 1};
    int m = 2;
    while (m < P) {
        int L = min(2 * m - 1, P);
        int K = L - m;
        vector<int> p(L, 0), pp(L, 0);
        for (int i = 0; i + 1 < m; ++i) p[i] = (int)((uint64_t)(i + 1) * (uint32_t)g[i + 1] % MODM);
        for (int i = 0; i + 2 < m; ++i) pp[i] = (int)((uint64_t)(i + 2) * (uint64_t)(i + 1) % MODM * (uint32_t)g[i + 2] % MODM);
        vector<int> gpad(L, 0);
        for (int i = 0; i < m && i < L; ++i) gpad[i] = g[i];
        int lenE = L - 1;
        vector<int> g2 = convolution(gpad, gpad, lenE);
        g2.resize(lenE, 0);
        vector<int> A(lenE, 0);
        for (int i = 0; i < lenE; ++i) {
            int gv = (i < (int)gpad.size() ? gpad[i] : 0);
            int v = gv - (int)((uint64_t)16 * (uint32_t)g2[i] % MODM);
            if (v < 0) v += (int)MODM;
            A[i] = v;
        }
        vector<int> App = convolution(A, pp, lenE);
        App.resize(lenE, 0);
        vector<int> p2 = convolution(p, p, lenE);
        p2.resize(lenE, 0);
        vector<int> p3 = convolution(p2, p, lenE);
        p3.resize(lenE, 0);
        vector<int> E(lenE, 0);
        for (int i = 0; i < lenE; ++i) {
            int64_t t = (int64_t)App[i] - p2[i] + p3[i];
            if (i >= 1) t += 4LL * p3[i - 1];
            t %= (int64_t)MODM;
            if (t < 0) t += MODM;
            E[i] = (int)t;
        }
        vector<int> S(K, 0);
        for (int k = 0; k < K; ++k) {
            int idx = m - 1 + k;
            int ev = (idx < lenE ? E[idx] : 0);
            S[k] = (ev == 0 ? 0 : (int)(MODM - (uint32_t)ev));
        }
        // U,B,C length K
        vector<int> U(K, 0), B(K, 0), C(K, 0);
        for (int i = 0; i < K; ++i) {
            U[i] = (i + 1 < lenE ? A[i + 1] : 0);
            int64_t val = -2LL * (i < (int)p.size() ? p[i] : 0) + 3LL * (i < (int)p2.size() ? p2[i] : 0);
            if (i >= 1) val += 12LL * (i - 1 < (int)p2.size() ? p2[i - 1] : 0);
            val %= (int64_t)MODM;
            if (val < 0) val += MODM;
            B[i] = (int)val;
        }
        vector<int> gpp = convolution(gpad, pp, K);
        gpp.resize(K, 0);
        for (int i = 0; i < K; ++i) {
            int ppv = (i < (int)pp.size() ? pp[i] : 0);
            int64_t val = (int64_t)ppv - 32LL * gpp[i];
            val %= (int64_t)MODM;
            if (val < 0) val += MODM;
            C[i] = (int)val;
        }
        vector<int> PP(K, 0);
        uint64_t mm1 = (uint64_t)m * (m - 1) % MODM;
        for (int i = 0; i < K; ++i) {
            uint64_t val = mm1 * (uint32_t)U[i] % MODM;
            val = (val + (uint64_t)m * (uint32_t)B[i]) % MODM;
            if (i >= 1) {
                val += C[i - 1];
                if (val >= MODM) val -= MODM;
            }
            PP[i] = (int)val;
        }
        vector<int> Q(K + 1, 0);
        for (int i = 1; i <= K; ++i) {
            uint64_t val = (uint64_t)(2LL * m % (int64_t)MODM) * (uint32_t)U[i - 1] % MODM;
            val += B[i - 1];
            if (val >= MODM) val -= MODM;
            Q[i] = (int)val;
        }
        vector<int> R(K + 2, 0);
        for (int i = 2; i <= K + 1; ++i) R[i] = U[i - 2];
        vector<int> kp(K, 0), kq(K, 0), kr(K, 0);
        for (int d = 1; d < K; ++d) {
            kp[d] = PP[d];
            kq[d] = Q[d + 1];
            kr[d] = R[d + 2];
        }
        CDQSolver solver;
        vector<int> D = solver.run(S, kp, kq, kr, K, m);
        g.resize(L, 0);
        for (int k = 0; k < K; ++k) g[m + k] = D[k];
        m = L;
    }
    g.resize(P);
    return g;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int t;
    cin >> t;
    vector<pair<int,uint32_t>> cases(t);
    for (int i = 0; i < t; ++i) {
        int n; uint32_t M;
        cin >> n >> M;
        cases[i] = {n, M};
    }
    for (int ci = 0; ci < t; ++ci) {
        int n = cases[ci].first;
        MODM = cases[ci].second;
        init_crt();
        int N = n + 1;          // number of coefficients Q needed, also n+1
        int P = n + 2;          // precision for g: degrees 0..n+1

        // inverses 1..max(2n+2, N)
        int maxInv = max(P + 2, N + 2);
        inv_numbers.assign(maxInv + 1, 0);
        inv_numbers[1] = 1;
        for (int i = 2; i <= maxInv; ++i) {
            inv_numbers[i] = (int)(MODM - (uint64_t)(MODM / (uint32_t)i) * (uint32_t)inv_numbers[MODM % (uint32_t)i] % MODM);
            if (inv_numbers[i] >= (int)MODM) inv_numbers[i] -= (int)MODM;
        }

        // factorials up to 2n
        int maxF = 2 * n + 2;
        vector<int> fact(maxF + 1), invfact(maxF + 1);
        fact[0] = 1;
        for (int i = 1; i <= maxF; ++i) {
            fact[i] = (int)((uint64_t)fact[i-1] * (uint32_t)i % MODM);
        }
        invfact[maxF] = (int)powmod_M((uint32_t)fact[maxF], (uint64_t)MODM - 2);
        for (int i = maxF; i >= 1; --i) {
            invfact[i-1] = (int)((uint64_t)invfact[i] * (uint32_t)i % MODM);
        }

        vector<int> g = compute_g(P);
        // h = g/t, length N (degrees 0..n)
        vector<int> h(N, 0);
        for (int i = 0; i < N; ++i) h[i] = g[i + 1];

        vector<int> logh = poly_log(h, N);
        uint32_t negN = (uint32_t)((MODM - (uint32_t)(N % (int)MODM)) % MODM);
        for (int i = 0; i < N; ++i) {
            logh[i] = (int)((uint64_t)logh[i] * negN % MODM);
        }
        vector<int> Q = poly_exp(logh, N);

        // B_{n,k} = binom(2n,k)/(n+1) * [t^{n-k}] Q
        vector<int> B(N, 0);
        int invN = inv_numbers[N];
        uint64_t f2n = fact[2 * n];
        for (int k = 0; k <= n; ++k) {
            uint64_t comb = f2n * (uint32_t)invfact[k] % MODM * (uint32_t)invfact[2 * n - k] % MODM;
            uint64_t val = comb * (uint32_t)invN % MODM * (uint32_t)Q[n - k] % MODM;
            B[k] = (int)val;
        }
        // binomial inversion via convolution
        vector<int> Crev(N, 0), F(N, 0);
        for (int j = 0; j <= n; ++j) {
            int cj = (int)((uint64_t)fact[j] * (uint32_t)B[j] % MODM);
            Crev[n - j] = cj;
            int f = invfact[j];
            if (j & 1) f = (f == 0 ? 0 : (int)(MODM - (uint32_t)f));
            F[j] = f;
        }
        vector<int> conv = convolution(Crev, F, N);
        conv.resize(N, 0);
        vector<int> ans(N, 0);
        for (int k = 0; k <= n; ++k) {
            int s = conv[n - k];
            ans[k] = (int)((uint64_t)s * (uint32_t)invfact[k] % MODM);
        }
        for (int k = 0; k <= n; ++k) {
            if (k) cout << ' ';
            cout << ans[k];
        }
        cout << '\n';
    }
    return 0;
}

#include <bits/stdc++.h>
using namespace std;

static constexpr int P1 = 998244353;
static constexpr int P2 = 1004535809;
static constexpr int P3 = 469762049;
static constexpr int MAX_LOG = 19;
static constexpr int BASE_BLOCK = 64;

static vector<int> revbit[MAX_LOG + 1];

template<int MOD>
static int mod_pow_t(long long a, long long e) {
    long long r = 1;
    while (e > 0) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return (int)r;
}

static long long mod_pow_ll(long long a, long long e, long long mod) {
    long long r = 1;
    while (e > 0) {
        if (e & 1) r = (long long)((__int128)r * a % mod);
        a = (long long)((__int128)a * a % mod);
        e >>= 1;
    }
    return r;
}

template<int MOD>
struct NTTData {
    static inline vector<int> rootsF[MAX_LOG + 1];
    static inline vector<int> rootsI[MAX_LOG + 1];
    static inline int invLen[MAX_LOG + 1];
    static inline bool initialized = false;

    static void init() {
        if (initialized) return;
        initialized = true;
        invLen[0] = 1;
        for (int s = 1; s <= MAX_LOG; ++s) {
            int len = 1 << s;
            int half = len >> 1;
            int wf = mod_pow_t<MOD>(3, (MOD - 1) / len);
            int wi = mod_pow_t<MOD>(wf, MOD - 2);

            rootsF[s].resize(half);
            rootsI[s].resize(half);

            long long cur = 1;
            for (int j = 0; j < half; ++j) {
                rootsF[s][j] = (int)cur;
                cur = cur * wf % MOD;
            }
            cur = 1;
            for (int j = 0; j < half; ++j) {
                rootsI[s][j] = (int)cur;
                cur = cur * wi % MOD;
            }
            invLen[s] = mod_pow_t<MOD>(len, MOD - 2);
        }
    }
};

template<int MOD>
static void ntt(vector<int>& a, bool invert) {
    NTTData<MOD>::init();
    int n = (int)a.size();
    int lg = __builtin_ctz((unsigned)n);

    const vector<int>& rv = revbit[lg];
    for (int i = 0; i < n; ++i) {
        if (i < rv[i]) swap(a[i], a[rv[i]]);
    }

    for (int s = 1; s <= lg; ++s) {
        int len = 1 << s;
        int half = len >> 1;
        const vector<int>& roots = invert ? NTTData<MOD>::rootsI[s]
                                          : NTTData<MOD>::rootsF[s];

        for (int base = 0; base < n; base += len) {
            for (int j = 0; j < half; ++j) {
                int u = a[base + j];
                int v = (int)((long long)a[base + j + half] * roots[j] % MOD);

                int x = u + v;
                if (x >= MOD) x -= MOD;
                int y = u - v;
                if (y < 0) y += MOD;

                a[base + j] = x;
                a[base + j + half] = y;
            }
        }
    }

    if (invert) {
        int invn = NTTData<MOD>::invLen[lg];
        for (int& x : a) x = (int)((long long)x * invn % MOD);
    }
}

static inline void ntt_by_idx(int idx, vector<int>& a, bool invert) {
    if (idx == 0) ntt<P1>(a, invert);
    else if (idx == 1) ntt<P2>(a, invert);
    else ntt<P3>(a, invert);
}

static long long INV_P1_MOD_P2;
static long long INV_P12_MOD_P3;
static long long P12_VALUE;

static inline int crt3_mod(long long r1, long long r2, long long r3, long long M) {
    long long diff = r2 - r1;
    if (diff < 0) diff += P2;
    long long t1 = (long long)((__int128)diff * INV_P1_MOD_P2 % P2);

    long long x12_p3 = (r1 % P3 + (long long)(P1 % P3) * (t1 % P3)) % P3;
    long long diff3 = r3 - x12_p3;
    if (diff3 < 0) diff3 += P3;
    long long t2 = (long long)((__int128)diff3 * INV_P12_MOD_P3 % P3);

    __int128 x = (__int128)r1
               + (__int128)P1 * t1
               + (__int128)P12_VALUE * t2;
    return (int)(x % M);
}

template<int MOD>
static void convolution_prime(const vector<int>& a,
                              const vector<int>& b,
                              int L, int want,
                              vector<int>& out) {
    vector<int> fa(L, 0), fb(L, 0);
    for (int i = 0; i < (int)a.size(); ++i) fa[i] = a[i] % MOD;
    for (int i = 0; i < (int)b.size(); ++i) fb[i] = b[i] % MOD;

    ntt<MOD>(fa, false);
    ntt<MOD>(fb, false);
    for (int i = 0; i < L; ++i) {
        fa[i] = (int)((long long)fa[i] * fb[i] % MOD);
    }
    ntt<MOD>(fa, true);

    out.resize(want);
    for (int i = 0; i < want; ++i) out[i] = fa[i];
}

static vector<int> convolution_mod(const vector<int>& a,
                                   const vector<int>& b,
                                   long long M,
                                   int want) {
    int need = (int)a.size() + (int)b.size() - 1;
    want = min(want, need);

    if ((long long)a.size() * (long long)b.size() <= 4096) {
        vector<int> res(want, 0);
        for (int i = 0; i < (int)a.size(); ++i) {
            int maxj = min((int)b.size() - 1, want - 1 - i);
            for (int j = 0; j <= maxj; ++j) {
                long long add = (long long)a[i] * b[j] % M;
                int v = res[i + j] + (int)add;
                if (v >= (int)M) v -= (int)M;
                res[i + j] = v;
            }
        }
        return res;
    }

    int L = 1;
    while (L < need) L <<= 1;

    vector<int> r1, r2, r3;
    convolution_prime<P1>(a, b, L, want, r1);
    convolution_prime<P2>(a, b, L, want, r2);
    convolution_prime<P3>(a, b, L, want, r3);

    vector<int> res(want);
    for (int i = 0; i < want; ++i) {
        res[i] = crt3_mod(r1[i], r2[i], r3[i], M);
    }
    return res;
}

struct MainUni {
    bool done = false;
    // [prime][sequence: 0=u, 1=U2, 2=G, 3=L]
    array<array<vector<int>, 4>, 3> tr;
};

struct FUni {
    bool done = false;
    array<vector<int>, 3> tr;
};

class Solver {
public:
    int n;
    int nmax;
    int expN;
    int S;
    int MM;

    vector<int> G, u, Larr;
    vector<int> U2, U3;
    vector<int> accGu, accGL;
    vector<int> Ccoef, Acoef, Bcoef;
    vector<int> invv;

    vector<int> F, accF;

    vector<MainUni> mainUni;
    vector<FUni> fUni;

    vector<int> buf[8];
    vector<int> resBuf[4][3];
    vector<int> resF[3];

    Solver(int n_, int mod_) : n(n_), MM(mod_) {
        nmax = n;
        expN = n + 1;
        S = 1;
        while (S < n + 1) S <<= 1;

        auto init_vec = [&](vector<int>& v) { v.assign(n + 1, 0); };
        init_vec(G); init_vec(u); init_vec(Larr);
        init_vec(U2); init_vec(U3);
        init_vec(accGu); init_vec(accGL);
        init_vec(Ccoef); init_vec(Acoef); init_vec(Bcoef);
        init_vec(F); init_vec(accF);

        invv.assign(n + 2, 0);
        invv[1] = 1;
        for (int i = 2; i <= n + 1; ++i) {
            invv[i] = (int)(MM - (long long)(MM / i) * invv[MM % i] % MM);
            if (invv[i] == MM) invv[i] = 0;
        }

        mainUni.resize(MAX_LOG + 1);
        fUni.resize(MAX_LOG + 1);
    }

    inline int addm(int a, int b) const {
        int s = a + b;
        if (s >= MM) s -= MM;
        return s;
    }

    inline int subm(int a, int b) const {
        int s = a - b;
        if (s < 0) s += MM;
        return s;
    }

    inline int mulm(int a, int b) const {
        return (int)((long long)a * b % MM);
    }

    void initialize_zero_index() {
        G[0] = 1;
        u[0] = 0;
        Larr[0] = 1;

        U2[0] = 0;
        U3[0] = 0;

        Ccoef[0] = 1;
        Acoef[0] = 0;
        Bcoef[0] = 0;

        F[0] = 1;
    }

    void ensure_main_uni(int lg) {
        if (mainUni[lg].done) return;
        int seg = 1 << lg;

        const vector<int>* seqs[4] = { &u, &U2, &G, &Larr };

        for (int pi = 0; pi < 3; ++pi) {
            int pmod = (pi == 0 ? P1 : (pi == 1 ? P2 : P3));
            for (int s = 0; s < 4; ++s) {
                vector<int>& dst = mainUni[lg].tr[pi][s];
                dst.resize(seg);
                const vector<int>& src = *seqs[s];
                for (int i = 0; i < seg; ++i) {
                    dst[i] = src[i] % pmod;
                }
                ntt_by_idx(pi, dst, false);
            }
        }
        mainUni[lg].done = true;
    }

    void ensure_f_uni(int lg) {
        if (fUni[lg].done) return;
        int seg = 1 << lg;

        for (int pi = 0; pi < 3; ++pi) {
            int pmod = (pi == 0 ? P1 : (pi == 1 ? P2 : P3));
            vector<int>& dst = fUni[lg].tr[pi];
            dst.resize(seg);
            for (int i = 0; i < seg; ++i) {
                int val = (i <= nmax ? u[i] : 0);
                dst[i] = val % pmod;
            }
            ntt_by_idx(pi, dst, false);
        }
        fUni[lg].done = true;
    }

    template<int MOD>
    void process_main_prime(int pi, int l, int seg, int lg, int targetCount) {
        const vector<int>* seqs[4] = { &u, &U2, &G, &Larr };

        for (int s = 0; s < 8; ++s) buf[s].resize(seg);

        if (l == 0) {
            int half = seg >> 1;
            for (int s = 0; s < 4; ++s) {
                const vector<int>& src = *seqs[s];
                for (int i = 0; i < half; ++i) {
                    buf[s][i] = src[i] % MOD;
                }
                for (int i = half; i < seg; ++i) buf[s][i] = 0;
            }
        } else {
            int half = seg >> 1;
            for (int s = 0; s < 4; ++s) {
                const vector<int>& src = *seqs[s];
                for (int i = 0; i < half; ++i) {
                    buf[s][i] = src[l + i] % MOD;
                }
                for (int i = half; i < seg; ++i) buf[s][i] = 0;
            }
        }

        for (int s = 0; s < 4; ++s) ntt<MOD>(buf[s], false);

        if (l == 0) {
            for (int i = 0; i < seg; ++i) {
                long long v0 = buf[0][i];
                long long v1 = buf[1][i];
                long long v2 = buf[2][i];
                long long v3 = buf[3][i];

                buf[4][i] = (int)(v0 * v0 % MOD);
                buf[5][i] = (int)(v1 * v0 % MOD);
                buf[6][i] = (int)(v2 * v0 % MOD);
                buf[7][i] = (int)(v2 * v3 % MOD);
            }
        } else {
            const auto& un0 = mainUni[lg].tr[pi][0];
            const auto& un1 = mainUni[lg].tr[pi][1];
            const auto& un2 = mainUni[lg].tr[pi][2];
            const auto& un3 = mainUni[lg].tr[pi][3];

            for (int i = 0; i < seg; ++i) {
                long long v0 = buf[0][i];
                long long v1 = buf[1][i];
                long long v2 = buf[2][i];
                long long v3 = buf[3][i];

                long long w0 = 2LL * v0 % MOD * un0[i] % MOD;
                long long w1 = ((long long)v1 * un0[i]
                              + (long long)un1[i] * v0) % MOD;
                long long w2 = ((long long)v2 * un0[i]
                              + (long long)un2[i] * v0) % MOD;
                long long w3 = ((long long)v2 * un3[i]
                              + (long long)un2[i] * v3) % MOD;

                buf[4][i] = (int)w0;
                buf[5][i] = (int)w1;
                buf[6][i] = (int)w2;
                buf[7][i] = (int)w3;
            }
        }

        for (int s = 4; s < 8; ++s) ntt<MOD>(buf[s], true);

        int start = seg >> 1;
        for (int prod = 0; prod < 4; ++prod) {
            resBuf[prod][pi].resize(targetCount);
            for (int t = 0; t < targetCount; ++t) {
                resBuf[prod][pi][t] = buf[4 + prod][start + t];
            }
        }
    }

    void update_main(int l, int seg) {
        int mid = l + (seg >> 1);
        int end = min(l + seg, nmax + 1);
        int targetCount = end - mid;
        if (targetCount <= 0) return;

        int lg = __builtin_ctz((unsigned)seg);
        if (l > 0) ensure_main_uni(lg);

        process_main_prime<P1>(0, l, seg, lg, targetCount);
        process_main_prime<P2>(1, l, seg, lg, targetCount);
        process_main_prime<P3>(2, l, seg, lg, targetCount);

        for (int t = 0; t < targetCount; ++t) {
            int k = mid + t;
            int v0 = crt3_mod(resBuf[0][0][t], resBuf[0][1][t], resBuf[0][2][t], MM);
            int v1 = crt3_mod(resBuf[1][0][t], resBuf[1][1][t], resBuf[1][2][t], MM);
            int v2 = crt3_mod(resBuf[2][0][t], resBuf[2][1][t], resBuf[2][2][t], MM);
            int v3 = crt3_mod(resBuf[3][0][t], resBuf[3][1][t], resBuf[3][2][t], MM);

            U2[k] = addm(U2[k], v0);
            U3[k] = addm(U3[k], v1);
            accGu[k] = addm(accGu[k], v2);
            accGL[k] = addm(accGL[k], v3);
        }
    }

    void process_base_main(int l, int end) {
        for (int idx = l; idx < end; ++idx) {
            if (idx == 0) continue;

            int u2n = U2[idx];
            int u3n = U3[idx];
            int ag = accGu[idx];
            int agl = accGL[idx];

            long long R0 = 3LL * u2n - u3n
                         + 4LL * Ccoef[idx - 1]
                         + 16LL * Acoef[idx - 1]
                         + 32LL * Bcoef[idx - 1]
                         - agl;
            R0 %= MM;
            if (R0 < 0) R0 += MM;

            long long rhs = (R0 + (long long)(idx + 2) * ag) % MM;
            int invDen = invv[idx + 1];
            int g = (int)(rhs * invDen % MM * invDen % MM);

            long long vv = (long long)idx * g - ag;
            vv %= MM;
            if (vv < 0) vv += MM;
            int v = (int)vv;

            G[idx] = g;
            u[idx] = v;
            Larr[idx] = (int)((long long)(idx - 1) * v % MM);
            if (Larr[idx] < 0) Larr[idx] += MM;

            long long cval = -3LL * v + 3LL * u2n - u3n;
            cval %= MM; if (cval < 0) cval += MM;
            Ccoef[idx] = (int)cval;

            long long aval = (long long)(idx - 1) * v + 3LL * u2n - 2LL * u3n;
            aval %= MM; if (aval < 0) aval += MM;
            Acoef[idx] = (int)aval;

            long long bval = (long long)v - 2LL * u2n + u3n;
            bval %= MM; if (bval < 0) bval += MM;
            Bcoef[idx] = (int)bval;

            int jmax = min(idx, end - 1 - idx);
            for (int j = 1; j <= jmax; ++j) {
                int k = idx + j;

                // U2 = u * u
                int addU2;
                if (j < idx) {
                    addU2 = (int)(2LL * u[idx] * u[j] % MM);
                } else {
                    addU2 = mulm(u[idx], u[idx]);
                }
                U2[k] = addm(U2[k], addU2);

                // U3 = U2 * u
                long long addU3 = (long long)U2[idx] * u[j];
                if (j < idx) addU3 += (long long)U2[j] * u[idx];
                addU3 %= MM;
                U3[k] = addm(U3[k], (int)addU3);

                // accGu = G * u
                long long addGu = (long long)G[idx] * u[j];
                if (j < idx) addGu += (long long)G[j] * u[idx];
                addGu %= MM;
                accGu[k] = addm(accGu[k], (int)addGu);

                // accGL = G * L
                long long addGL = (long long)G[idx] * Larr[j];
                if (j < idx) addGL += (long long)G[j] * Larr[idx];
                addGL %= MM;
                accGL[k] = addm(accGL[k], (int)addGL);
            }
        }
    }

    void cdq_main(int l, int r) {
        if (l > nmax) return;
        if (r - l <= BASE_BLOCK) {
            int end = min(r, nmax + 1);
            process_base_main(l, end);
            return;
        }

        int mid = (l + r) >> 1;
        cdq_main(l, mid);
        if (mid <= nmax) {
            update_main(l, r - l);
            cdq_main(mid, r);
        }
    }

    template<int MOD>
    void process_f_prime(int pi, int l, int seg, int lg, int targetCount) {
        for (int s = 0; s < 3; ++s) buf[s].resize(seg);
        // use buf[0] and buf[4]
        if ((int)buf[4].size() < seg) buf[4].resize(seg);
        else buf[4].resize(seg);

        int half = seg >> 1;
        for (int i = 0; i < half; ++i) {
            int val = F[l + i];
            if (l == 0 && i == 0) val = 0; // exclude F[0], handled explicitly
            buf[0][i] = val % MOD;
        }
        for (int i = half; i < seg; ++i) buf[0][i] = 0;

        ntt<MOD>(buf[0], false);

        const vector<int>& uni = fUni[lg].tr[pi];
        for (int i = 0; i < seg; ++i) {
            buf[4][i] = (int)((long long)buf[0][i] * uni[i] % MOD);
        }

        ntt<MOD>(buf[4], true);

        resF[pi].resize(targetCount);
        int start = seg >> 1;
        for (int t = 0; t < targetCount; ++t) {
            resF[pi][t] = buf[4][start + t];
        }
    }

    void update_f(int l, int seg) {
        int mid = l + (seg >> 1);
        int end = min(l + seg, nmax + 1);
        int targetCount = end - mid;
        if (targetCount <= 0) return;

        int lg = __builtin_ctz((unsigned)seg);
        ensure_f_uni(lg);

        process_f_prime<P1>(0, l, seg, lg, targetCount);
        process_f_prime<P2>(1, l, seg, lg, targetCount);
        process_f_prime<P3>(2, l, seg, lg, targetCount);

        for (int t = 0; t < targetCount; ++t) {
            int k = mid + t;
            int val = crt3_mod(resF[0][t], resF[1][t], resF[2][t], MM);
            accF[k] = addm(accF[k], val);
        }
    }

    void process_base_f(int l, int end) {
        for (int idx = l; idx < end; ++idx) {
            if (idx == 0) continue;

            int total = addm(accF[idx], u[idx]);
            F[idx] = (int)((long long)expN * invv[idx] % MM * total % MM);

            for (int j = 1; idx + j < end; ++j) {
                int add = mulm(F[idx], u[j]);
                accF[idx + j] = addm(accF[idx + j], add);
            }
        }
    }

    void cdq_f(int l, int r) {
        if (l > nmax) return;
        if (r - l <= BASE_BLOCK) {
            int end = min(r, nmax + 1);
            process_base_f(l, end);
            return;
        }

        int mid = (l + r) >> 1;
        cdq_f(l, mid);
        if (mid <= nmax) {
            update_f(l, r - l);
            cdq_f(mid, r);
        }
    }

    vector<int> solve() {
        initialize_zero_index();

        cdq_main(0, S);

        // Compute F = G^(n+1)
        F[0] = 1;
        fill(accF.begin(), accF.end(), 0);
        cdq_f(0, S);

        // Prepare factorials
        vector<int> fact(n + 1), invfact(n + 1);
        fact[0] = 1;
        for (int i = 1; i <= n; ++i) {
            fact[i] = (int)((long long)fact[i - 1] * i % MM);
        }
        invfact[0] = 1;
        for (int i = 1; i <= n; ++i) {
            invfact[i] = (int)((long long)invfact[i - 1] * invv[i] % MM);
        }

        // Compute B_j
        vector<int> B(n + 1);
        int invN = invv[n + 1];
        int invn = invv[n];

        int Cprev = 0; // binom(2n, j-1)
        int Ccur = 1;  // binom(2n, j)

        for (int j = 0; j <= n; ++j) {
            long long term = (long long)(Ccur + 2LL * Cprev) % MM;
            term = term * (n - j) % MM;
            term = term * invv[j + 1] % MM;
            term += Cprev;
            term %= MM;
            int factor = (int)(term * invn % MM);

            int rIndex = j + 1;
            int m = n - j;
            int ar = (int)((long long)rIndex * invN % MM * F[m] % MM);

            B[j] = (int)((long long)factor * ar % MM);

            if (j < n) {
                int nextCur = (int)((long long)Ccur * (2 * n - j) % MM * invv[j + 1] % MM);
                Cprev = Ccur;
                Ccur = nextCur;
            }
        }

        // Binomial inversion:
        // A_k = sum_{j>=k} (-1)^(j-k) C(j,k) B_j
        vector<int> Xrev(n + 1), Y(n + 1);
        for (int a = 0; a <= n; ++a) {
            int j = n - a;
            Xrev[a] = (int)((long long)B[j] * fact[j] % MM);
        }
        for (int m = 0; m <= n; ++m) {
            int v = invfact[m];
            if (m & 1) v = (v == 0 ? 0 : MM - v);
            Y[m] = v;
        }

        vector<int> conv = convolution_mod(Xrev, Y, MM, n + 1);

        vector<int> ans(n + 1);
        for (int k = 0; k <= n; ++k) {
            ans[k] = (int)((long long)conv[n - k] * invfact[k] % MM);
        }
        return ans;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    // Precompute bit reversals
    revbit[0].assign(1, 0);
    for (int lg = 1; lg <= MAX_LOG; ++lg) {
        int len = 1 << lg;
        revbit[lg].resize(len);
        revbit[lg][0] = 0;
        for (int i = 1; i < len; ++i) {
            revbit[lg][i] = (revbit[lg][i >> 1] >> 1)
                          | ((i & 1) << (lg - 1));
        }
    }

    NTTData<P1>::init();
    NTTData<P2>::init();
    NTTData<P3>::init();

    INV_P1_MOD_P2 = mod_pow_ll(P1, P2 - 2, P2);
    P12_VALUE = (long long)P1 * P2;
    INV_P12_MOD_P3 = mod_pow_ll(P12_VALUE % P3, P3 - 2, P3);

    int T;
    cin >> T;
    while (T--) {
        int n, M;
        cin >> n >> M;

        Solver solver(n, M);
        vector<int> ans = solver.solve();

        for (int i = 0; i <= n; ++i) {
            if (i) cout << ' ';
            cout << ans[i];
        }
        cout << '\n';
    }
    return 0;
}

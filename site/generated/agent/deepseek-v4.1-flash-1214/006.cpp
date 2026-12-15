#include <bits/stdc++.h>
using namespace std;

using u32 = uint32_t;
using u64 = uint64_t;

static const int WLOG[11] = {0, 0, 8, 7, 3, 7, 6, 3, 7, 2, 5};

int binom_tab[6][6];

static void init_binom() {
    memset(binom_tab, 0, sizeof(binom_tab));
    for (int p = 2; p <= 5; p += 3) {
        for (int n = 0; n < p; ++n) {
            binom_tab[n][0] = 1;
            for (int k = 1; k <= n; ++k) {
                long long v = 1;
                for (int i = 0; i < k; ++i) v = v * (n - i) / (i + 1);
                binom_tab[n][k] = (int)(v % p);
            }
        }
    }
}

static inline int binom_small(int p, int n, int k) {
    // p is 2 or 5, 0 <= n,k < p
    if (k > n) return 0;
    if (p == 2) return (k == 0 || k == n) ? 1 : 0;
    static const int C5[5][5] = {
        {1,0,0,0,0},
        {1,1,0,0,0},
        {1,2,1,0,0},
        {1,3,3,1,0},
        {1,4,1,4,1}
    };
    return C5[n][k];
}

// Lucas C(N,K) mod p, p=2 or 5
static int lucas_comb(u64 N, u64 K, int p) {
    int res = 1;
    while (K > 0) {
        int nd = (int)(N % p);
        int kd = (int)(K % p);
        if (kd > nd) return 0;
        res = res * binom_small(p, nd, kd) % p;
        N /= p;
        K /= p;
    }
    return res;
}

// digits of x in base p, least significant first
static vector<int> base_digits(u64 x, int p) {
    vector<int> d;
    if (x == 0) { d.push_back(0); return d; }
    while (x) { d.push_back((int)(x % p)); x /= p; }
    return d;
}

// For x in [0, p^k), product over i=0..k-1 of C(digit_i(x), c_digits[i]) mod p
// c_digits has exactly k entries.
static vector<uint8_t> build_lucas_array(int p, int k, const vector<int>& c_digits) {
    vector<uint8_t> arr(1, 1);
    size_t pw = 1;
    for (int i = 0; i < k; ++i) {
        int ci = c_digits[i];
        vector<uint8_t> nxt(pw * p, 0);
        for (int d = 0; d < p; ++d) {
            int fac = binom_small(p, d, ci);
            if (!fac) continue;
            size_t base = (size_t)d * pw;
            if (fac == 1) {
                for (size_t j = 0; j < pw; ++j) nxt[base + j] = arr[j];
            } else {
                for (size_t j = 0; j < pw; ++j) {
                    nxt[base + j] = (uint8_t)((int)arr[j] * fac % p);
                }
            }
        }
        arr.swap(nxt);
        pw *= p;
    }
    return arr;
}

struct ModSolver {
    int p;
    u64 c;
    int L;
    u64 M;
    int h, hb;
    int A, B;
    u64 c_low, c_high;
    vector<uint8_t> WL;
    vector<uint8_t> carry;
    vector<uint8_t> WH;
    int totalW;

    // Per-D precomputed arrays
    vector<int> pref; // size 2B+1
    vector<int> uz;   // size B
    int db;
    u64 Dmod;

    ModSolver(int p_, u64 c_) : p(p_), c(c_) {
        vector<int> cd = base_digits(c, p);
        L = (int)cd.size();
        M = 1;
        for (int i = 0; i < L; ++i) M *= (u64)p;

        // count nonzero coefficients for this p
        int wp[11];
        for (int d = 0; d <= 10; ++d) wp[d] = WLOG[d] % p;
        int koff = 0;
        for (int e = 1; e <= 10; ++e) {
            if (((wp[e] - wp[e - 1]) % p + p) % p != 0) ++koff;
        }
        int c0 = (int)((wp[0] - wp[10] + p) % p); // coefficient of floor(x/D)
        if (c0 != 0) ++koff;
        if (koff == 0) koff = 1;

        // choose split h (0..L)
        u64 powp[64];
        powp[0] = 1;
        for (int i = 1; i <= L; ++i) powp[i] = powp[i - 1] * (u64)p;
        int best_h = 0;
        u64 best_cost = ULLONG_MAX;
        for (int hh = 0; hh <= L; ++hh) {
            u64 AA = powp[hh];
            u64 BB = powp[L - hh];
            // avoid huge memory; cost naturally avoids it
            u64 cost = 2 * BB + (u64)koff * AA;
            if (cost < best_cost) {
                best_cost = cost;
                best_h = hh;
            }
        }
        h = best_h;
        hb = L - h;
        A = (int)powp[h];
        B = (int)powp[hb];

        c_low = c % (u64)A;
        c_high = c / (u64)A; // < B

        vector<int> dl = base_digits(c_low, p);
        dl.resize(h, 0);
        if ((int)dl.size() > h) dl.resize(h);
        vector<int> dh = base_digits(c_high, p);
        dh.resize(hb, 0);
        if ((int)dh.size() > hb) dh.resize(hb);

        vector<uint8_t> lowtab = build_lucas_array(p, h, dl);
        vector<uint8_t> hightab = build_lucas_array(p, hb, dh);

        WL.resize(A);
        carry.resize(A);
        for (int lo = 0; lo < A; ++lo) {
            u64 v = (u64)lo + c_low;
            int idx = (int)(v % (u64)A);
            WL[lo] = lowtab[idx];
            carry[lo] = (v >= (u64)A) ? 1 : 0;
        }
        WH.resize(B);
        for (int z = 0; z < B; ++z) {
            u64 v = ((u64)z + c_high) % (u64)B;
            WH[z] = hightab[(size_t)v];
        }

        // total sum over one period M
        int tw = 1;
        for (int i = 0; i < L; ++i) {
            int s = 0;
            int ci = cd[i];
            for (int d = 0; d < p; ++d) {
                s += binom_small(p, d, ci);
            }
            s %= p;
            tw = tw * s % p;
        }
        totalW = tw;

        pref.assign(2 * B + 1, 0);
        uz.assign(B, 0);
    }

    void prepare_step(u64 D) {
        Dmod = D % M;
        db = (int)(Dmod % (u64)B);
        int inv = 0;
        if (B == 1) {
            inv = 0;
        } else {
            // inverse of db modulo B (gcd=1 because B is power of 2/5 and D is power of 11)
            // extended Euclid
            long long a = db, m = B;
            long long x0 = 1, x1 = 0;
            while (m) {
                long long q = a / m;
                long long t = a % m; a = m; m = t;
                t = x0 - q * x1; x0 = x1; x1 = t;
            }
            x0 %= B;
            if (x0 < 0) x0 += B;
            inv = (int)x0;
        }
        // uz[z] = z * inv mod B
        if (B == 1) {
            uz[0] = 0;
        } else if (p == 2) {
            int mask = B - 1;
            for (int z = 0; z < B; ++z) uz[z] = (int)(((long long)z * inv) & mask);
        } else {
            for (int z = 0; z < B; ++z) uz[z] = (int)(((long long)z * inv) % B);
        }
        // pref over doubled V
        int cur = 0;
        int acc = 0;
        pref[0] = 0;
        int total = 2 * B;
        for (int k = 0; k < total; ++k) {
            acc += WH[cur];
            if (acc >= p) acc -= p;
            pref[k + 1] = acc;
            cur += db;
            if (cur >= B) cur -= B;
        }
    }

    // sum_{q=0}^{length-1} W((X0 - q*D) mod M), where length <= M, already prepared for D
    int ap_sum(u32 X0, u64 length) const {
        if (length == 0) return 0;
        u64 Qh = length / (u64)A;
        u64 Qr = length % (u64)A;
        int smax = (int)min<u64>((u64)A, length);
        u32 cur = X0;
        int res = 0;
        for (int s = 0; s < smax; ++s) {
            u32 hi = cur / (u32)A;
            u32 lo = cur - hi * (u32)A;
            int wl = WL[lo];
            if (wl) {
                int z = (int)hi + (int)carry[lo];
                if (z >= B) z -= B;
                u64 T = Qh + ((u64)s < Qr ? 1 : 0);
                int window;
                if (B == 1) {
                    window = (int)((long long)WH[0] * (T % p) % p);
                } else {
                    int u = uz[z];
                    int end = u + B;
                    int start = end - (int)T + 1;
                    window = pref[end + 1] - pref[start];
                    if (window < 0) window += p;
                }
                res += wl * window;
                res %= p;
            }
            u32 dm = (u32)Dmod;
            if (cur >= dm) cur -= dm;
            else cur = cur + (u32)M - dm;
        }
        return res;
    }

    // sum_{q=1}^{Q} W(Aval - q*D) mod p
    int sum_floor_W(u64 Aval, u64 D) {
        u64 Q = Aval / D;
        if (Q == 0) return 0;
        u64 full = Q / M;
        u64 rem = Q % M;
        int res = (int)((full % (u64)p) * (u64)totalW % (u64)p);
        if (rem > 0) {
            prepare_step(D);
            // Xfirst = Aval - D
            u32 avalmod = (u32)(Aval % M);
            u32 x0 = (avalmod >= (u32)Dmod) ? (avalmod - (u32)Dmod)
                                            : (u32)((u64)avalmod + M - Dmod);
            int red = ap_sum(x0, rem);
            res += red;
            if (res >= p) res -= p;
        }
        return res;
    }

    int solve(u64 n) {
        int wp[11];
        for (int d = 0; d <= 10; ++d) wp[d] = WLOG[d] % p;

        // Compute W(n) = C(n+c, c) mod p
        int Wn = lucas_comb(n + c, c, p);
        int total = 0;
        const int K = 18;
        if (wp[0] != 0) {
            total = (int)((long long)(K % p) * wp[0] % p * Wn % p);
        }

        u64 pow11 = 1; // 11^{r-1}
        for (int r = 1; r <= K; ++r) {
            u64 D = pow11 * 11ULL;
            // offsets e=1..10: C = (11-e)*pow11, coeff = wp[e]-wp[e-1]
            for (int e = 1; e <= 10; ++e) {
                int coef = wp[e] - wp[e - 1];
                coef %= p;
                if (coef < 0) coef += p;
                if (coef == 0) continue;
                u64 C = (u64)(11 - e) * pow11;
                u64 Aval = n + C;
                int val = sum_floor_W(Aval, D);
                total = (total + (long long)coef * val) % p;
            }
            // C=0 coefficient -(wp[10]-wp[0]) = wp[0]-wp[10]
            int c0 = (wp[0] - wp[10]) % p;
            if (c0 < 0) c0 += p;
            if (c0 != 0) {
                int val = sum_floor_W(n, D);
                total = (total + (long long)c0 * val) % p;
            }
            pow11 *= 11ULL;
        }
        return total;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    init_binom();

    int T;
    if (!(cin >> T)) return 0;
    while (T--) {
        u64 n, c;
        cin >> n >> c;
        ModSolver s2(2, c);
        int e2 = s2.solve(n);
        ModSolver s5(5, c);
        int e5 = s5.solve(n);

        int E = e5;
        if ((E & 1) != e2) E += 5;
        // answer = 2^E mod 11
        int ans = 1;
        for (int i = 0; i < E; ++i) ans = ans * 2 % 11;
        cout << ans << '\n';
    }
    return 0;
}

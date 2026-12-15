#include <bits/stdc++.h>
using namespace std;

static const int MOD = 998244353;
static const int PRIMITIVE_ROOT = 3;

int mod_pow(long long a, long long e) {
    long long r = 1;
    while (e) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return (int)r;
}

int fft_max_log;
vector<int> roots_fwd, roots_inv; // not used maybe

// ACL-style radix-4 NTT (no bit-reversal explicitly)
int ntt_root[25], ntt_iroot[25];
int ntt_rate2[25], ntt_irate2[25];
int ntt_rate3[25], ntt_irate3[25];

void init_ntt_tables() {
    const int rank2 = 23;
    ntt_root[rank2] = mod_pow(PRIMITIVE_ROOT, (MOD - 1) >> rank2);
    ntt_iroot[rank2] = mod_pow(ntt_root[rank2], MOD - 2);
    for (int i = rank2 - 1; i >= 0; --i) {
        ntt_root[i] = (long long)ntt_root[i + 1] * ntt_root[i + 1] % MOD;
        ntt_iroot[i] = (long long)ntt_iroot[i + 1] * ntt_iroot[i + 1] % MOD;
    }
    {
        long long prod = 1, iprod = 1;
        for (int i = 0; i <= rank2 - 2; ++i) {
            ntt_rate2[i] = (long long)ntt_root[i + 2] * prod % MOD;
            ntt_irate2[i] = (long long)ntt_iroot[i + 2] * iprod % MOD;
            prod = prod * ntt_iroot[i + 2] % MOD;
            iprod = iprod * ntt_root[i + 2] % MOD;
        }
    }
    {
        long long prod = 1, iprod = 1;
        for (int i = 0; i <= rank2 - 3; ++i) {
            ntt_rate3[i] = (long long)ntt_root[i + 3] * prod % MOD;
            ntt_irate3[i] = (long long)ntt_iroot[i + 3] * iprod % MOD;
            prod = prod * ntt_iroot[i + 3] % MOD;
            iprod = iprod * ntt_root[i + 3] % MOD;
        }
    }
}

inline int addmod(int a, int b) {
    int s = a + b;
    if (s >= MOD) s -= MOD;
    return s;
}
inline int submod(int a, int b) {
    int s = a - b;
    if (s < 0) s += MOD;
    return s;
}

void butterfly(vector<int>& a) {
    int n = (int)a.size();
    int h = __builtin_ctz((unsigned)n);
    int len = 0;
    while (len < h) {
        if (h - len == 1) {
            int p = 1 << (h - len - 1);
            int rot = 1;
            int blocks = 1 << len;
            for (int s = 0; s < blocks; ++s) {
                int offset = s << (h - len);
                int* base = &a[offset];
                for (int i = 0; i < p; ++i) {
                    int l = base[i];
                    int r = (long long)base[i + p] * rot % MOD;
                    base[i] = addmod(l, r);
                    base[i + p] = submod(l, r);
                }
                if (s + 1 != blocks)
                    rot = (long long)rot * ntt_rate2[__builtin_ctz(~(unsigned)s)] % MOD;
            }
            ++len;
        } else {
            int p = 1 << (h - len - 2);
            int rot = 1;
            int imag = ntt_root[2];
            int blocks = 1 << len;
            for (int s = 0; s < blocks; ++s) {
                int rot2 = (long long)rot * rot % MOD;
                int rot3 = (long long)rot2 * rot % MOD;
                int offset = s << (h - len);
                int* base = &a[offset];
                for (int i = 0; i < p; ++i) {
                    int x0 = base[i];
                    int x1 = (long long)base[i + p] * rot % MOD;
                    int x2 = (long long)base[i + 2 * p] * rot2 % MOD;
                    int x3 = (long long)base[i + 3 * p] * rot3 % MOD;
                    int s02 = addmod(x0, x2);
                    int d02 = submod(x0, x2);
                    int s13 = addmod(x1, x3);
                    int d13 = submod(x1, x3);
                    int ti = (long long)d13 * imag % MOD;
                    base[i] = addmod(s02, s13);
                    base[i + p] = submod(s02, s13);
                    base[i + 2 * p] = addmod(d02, ti);
                    base[i + 3 * p] = submod(d02, ti);
                }
                if (s + 1 != blocks)
                    rot = (long long)rot * ntt_rate3[__builtin_ctz(~(unsigned)s)] % MOD;
            }
            len += 2;
        }
    }
}

void butterfly_inv(vector<int>& a) {
    int n = (int)a.size();
    int h = __builtin_ctz((unsigned)n);
    int len = h;
    while (len) {
        if (len == 1) {
            int p = 1 << (h - len);
            int irot = 1;
            int blocks = 1 << (len - 1);
            for (int s = 0; s < blocks; ++s) {
                int offset = s << (h - len + 1);
                int* base = &a[offset];
                for (int i = 0; i < p; ++i) {
                    int l = base[i];
                    int r = base[i + p];
                    base[i] = addmod(l, r);
                    base[i + p] = (long long)submod(l, r) * irot % MOD;
                }
                if (s + 1 != blocks)
                    irot = (long long)irot * ntt_irate2[__builtin_ctz(~(unsigned)s)] % MOD;
            }
            --len;
        } else {
            int p = 1 << (h - len);
            int irot = 1;
            int iimag = ntt_iroot[2];
            int blocks = 1 << (len - 2);
            for (int s = 0; s < blocks; ++s) {
                int irot2 = (long long)irot * irot % MOD;
                int irot3 = (long long)irot2 * irot % MOD;
                int offset = s << (h - len + 2);
                int* base = &a[offset];
                for (int i = 0; i < p; ++i) {
                    int b0 = base[i];
                    int b1 = base[i + p];
                    int b2 = base[i + 2 * p];
                    int b3 = base[i + 3 * p];
                    int s01 = addmod(b0, b1);
                    int d01 = submod(b0, b1);
                    int s23 = addmod(b2, b3);
                    int d23 = submod(b2, b3);
                    int ti = (long long)d23 * iimag % MOD;
                    base[i] = addmod(s01, s23);
                    base[i + p] = (long long)addmod(d01, ti) * irot % MOD;
                    base[i + 2 * p] = (long long)submod(s01, s23) * irot2 % MOD;
                    base[i + 3 * p] = (long long)submod(d01, ti) * irot3 % MOD;
                }
                if (s + 1 != blocks)
                    irot = (long long)irot * ntt_irate3[__builtin_ctz(~(unsigned)s)] % MOD;
            }
            len -= 2;
        }
    }
    int inv_n = mod_pow(n, MOD - 2);
    for (int &x : a) x = (long long)x * inv_n % MOD;
}

int n;
uint64_t K;
int lowbit_pos;
vector<uint64_t> A, B;
vector<int> factv, invfactv;

void init_fact(int N) {
    factv.resize(N + 1);
    invfactv.resize(N + 1);
    factv[0] = 1;
    for (int i = 1; i <= N; ++i) factv[i] = (long long)factv[i-1] * i % MOD;
    invfactv[N] = mod_pow(factv[N], MOD - 2);
    for (int i = N; i >= 1; --i) invfactv[i-1] = (long long)invfactv[i] * i % MOD;
}

// K_{a,b} matching polynomial
vector<int> complete_poly(int a, int b) {
    int d = min(a, b);
    vector<int> r(d + 1);
    long long common = (long long)factv[a] * factv[b] % MOD;
    for (int x = 0; x <= d; ++x) {
        long long val = common * invfactv[a - x] % MOD * invfactv[b - x] % MOD * invfactv[x] % MOD;
        r[x] = (int)val;
    }
    return r;
}

vector<vector<int>> bhatCache;
vector<char> bhatReady;

const vector<int>& get_bhat(int N) {
    int lg = __builtin_ctz(N);
    if (!bhatReady[lg]) {
        vector<int> v(N, 0);
        int lim = min(N / 2, n);
        for (int i = 0; i <= lim; ++i) v[i] = invfactv[i];
        butterfly(v);
        bhatCache[lg] = move(v);
        bhatReady[lg] = 1;
    }
    return bhatCache[lg];
}

vector<int> convolve_product(const vector<int>& a, const vector<int>& b) {
    int as = (int)a.size(), bs = (int)b.size();
    if (as == 1) {
        int c = a[0];
        if (c == 1) return b;
        vector<int> r = b;
        for (int &x : r) x = (long long)x * c % MOD;
        return r;
    }
    if (bs == 1) {
        int c = b[0];
        if (c == 1) return a;
        vector<int> r = a;
        for (int &x : r) x = (long long)x * c % MOD;
        return r;
    }
    int reslen = as + bs - 1;
    if ((long long)as * bs <= 4096 || min(as, bs) <= 16) {
        vector<int> res(reslen, 0);
        for (int i = 0; i < as; ++i) {
            long long ai = a[i];
            for (int j = 0; j < bs; ++j) {
                res[i + j] = (res[i + j] + ai * b[j]) % MOD;
            }
        }
        return res;
    }
    int N = 1;
    while (N < reslen) N <<= 1;
    vector<int> fa(N, 0), fb(N, 0);
    copy(a.begin(), a.end(), fa.begin());
    copy(b.begin(), b.end(), fb.begin());
    butterfly(fa);
    butterfly(fb);
    for (int i = 0; i < N; ++i) fa[i] = (long long)fa[i] * fb[i] % MOD;
    butterfly_inv(fa);
    fa.resize(reslen);
    return fa;
}

// Given matching polynomial p of G on sides (a,b), return matching polynomial of complement of G
vector<int> complement_transform(const vector<int>& p, int a, int b) {
    int d = min(a, b);
    if (d == 0) {
        return vector<int>{p[0]};
    }
    if (p.size() == 1) {
        vector<int> r = complete_poly(a, b);
        if (p[0] != 1) {
            for (int &x : r) x = (long long)x * p[0] % MOD;
        }
        return r;
    }
    int lenP = min((int)p.size(), d + 1);
    // naive for small d
    if (d <= 100) {
        vector<int> aa(lenP);
        for (int i = 0; i < lenP; ++i) {
            long long val = (long long)p[i] * factv[a - i] % MOD * factv[b - i] % MOD;
            if (i & 1) val = (MOD - val) % MOD;
            aa[i] = (int)val;
        }
        vector<int> q(d + 1);
        for (int x = 0; x <= d; ++x) {
            __int128 s = 0;
            int up = min(x, lenP - 1);
            for (int i = 0; i <= up; ++i) {
                s += (long long)aa[i] * invfactv[x - i];
            }
            long long val = (long long)(s % MOD) * invfactv[a - x] % MOD * invfactv[b - x] % MOD;
            q[x] = (int)val;
        }
        return q;
    }
    int N = 1;
    while (N <= 2 * d) N <<= 1;
    vector<int> fa(N, 0);
    for (int i = 0; i < lenP; ++i) {
        long long val = (long long)p[i] * factv[a - i] % MOD * factv[b - i] % MOD;
        if (i & 1) val = (MOD - val) % MOD;
        fa[i] = (int)val;
    }
    butterfly(fa);
    const vector<int>& fb = get_bhat(N);
    for (int i = 0; i < N; ++i) fa[i] = (long long)fa[i] * fb[i] % MOD;
    butterfly_inv(fa);
    vector<int> q(d + 1);
    for (int x = 0; x <= d; ++x) {
        long long val = (long long)fa[x] * invfactv[a - x] % MOD * invfactv[b - x] % MOD;
        q[x] = (int)val;
    }
    return q;
}

// rec returns P (wantQ=false) or Q=T(P) (wantQ=true)
// on ranges A[al,ar), B[bl,br), processing bits t..0 with equality on higher bits.
vector<int> rec(int al, int ar, int bl, int br, int t, bool wantQ) {
    int a = ar - al, b = br - bl;
    if (a == 0 || b == 0) return vector<int>{1};
    if (t < lowbit_pos) {
        // remaining threshold is 0 -> complete bipartite graph
        if (!wantQ) return complete_poly(a, b);
        else return vector<int>{1};
    }
    if (a == 1 || b == 1) {
        long long e = 0;
        if (a == 1) {
            uint64_t av = A[al];
            for (int j = bl; j < br; ++j) {
                if ((av ^ B[j]) >= K) ++e;
            }
        } else {
            uint64_t bv = B[bl];
            for (int i = al; i < ar; ++i) {
                if ((A[i] ^ bv) >= K) ++e;
            }
        }
        long long total = (long long)a * b % MOD;
        if (!wantQ) {
            return vector<int>{1, (int)(e % MOD)};
        } else {
            long long q1 = (total - e) % MOD;
            if (q1 < 0) q1 += MOD;
            return vector<int>{1, (int)q1};
        }
    }
    // find split point by bit t in sorted ranges
    int lo = al, hi = ar;
    while (lo < hi) {
        int mid = (lo + hi) >> 1;
        if (((A[mid] >> t) & 1ULL) == 0) lo = mid + 1;
        else hi = mid;
    }
    int am = lo;
    lo = bl; hi = br;
    while (lo < hi) {
        int mid = (lo + hi) >> 1;
        if (((B[mid] >> t) & 1ULL) == 0) lo = mid + 1;
        else hi = mid;
    }
    int bm = lo;

    int a0 = am - al, a1 = ar - am;
    int b0 = bm - bl, b1 = br - bm;
    int kbit = (int)((K >> t) & 1ULL);

    if ((a0 == 0 || a1 == 0) && (b0 == 0 || b1 == 0)) {
        int xa = (a1 > 0) ? 1 : 0;
        int xb = (b1 > 0) ? 1 : 0;
        int xorbit = xa ^ xb;
        if (xorbit == kbit) {
            return rec(al, ar, bl, br, t - 1, wantQ);
        } else if (xorbit > kbit) {
            if (!wantQ) return complete_poly(a, b);
            else return vector<int>{1};
        } else {
            if (!wantQ) return vector<int>{1};
            else return complete_poly(a, b);
        }
    }

    if (kbit == 1) {
        // disjoint union: (A0,B1) and (A1,B0)
        vector<int> P0 = rec(al, am, bm, br, t - 1, false);
        vector<int> P1 = rec(am, ar, bl, bm, t - 1, false);
        vector<int> P = convolve_product(P0, P1);
        if (!wantQ) return P;
        return complement_transform(P, a, b);
    } else {
        // join: internal (A0,B0),(A1,B1), cross complete
        vector<int> Q0 = rec(al, am, bl, bm, t - 1, true);
        vector<int> Q1 = rec(am, ar, bm, br, t - 1, true);
        vector<int> Q = convolve_product(Q0, Q1);
        if (wantQ) return Q;
        return complement_transform(Q, a, b);
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    cin >> n >> K;
    A.resize(n); B.resize(n);
    for (int i = 0; i < n; ++i) cin >> A[i];
    for (int i = 0; i < n; ++i) cin >> B[i];
    sort(A.begin(), A.end());
    sort(B.begin(), B.end());

    init_ntt_tables();
    init_fact(n);

    int maxN = 1;
    while (maxN <= 2 * n) maxN <<= 1;
    fft_max_log = 0;
    while ((1 << fft_max_log) < maxN) ++fft_max_log;
    bhatCache.resize(fft_max_log + 1);
    bhatReady.assign(fft_max_log + 1, 0);

    if (K == 0) lowbit_pos = 60;
    else lowbit_pos = __builtin_ctzll(K);

    vector<int> ans;
    if (K == 0) {
        ans = complete_poly(n, n);
    } else {
        ans = rec(0, n, 0, n, 59, false);
    }
    for (int x = 1; x <= n; ++x) {
        int val = (x < (int)ans.size()) ? ans[x] : 0;
        if (x > 1) cout << ' ';
        cout << val;
    }
    cout << '\n';
    return 0;
}

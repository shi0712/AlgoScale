#include <bits/stdc++.h>
using namespace std;
typedef uint64_t u64;
typedef unsigned __int128 u128;

static const int W = 16;          // 1024-bit mantissa, ~308 decimal digits
static const int BIL = 13;        // exact small big-int limbs (up to ~250 digits)

struct BigF {
    u64 a[W];
    int sign;      // 0, +1, -1
    long long exp; // value = sign * M * 2^exp, M in [2^(64W-1), 2^(64W))

    BigF() : sign(0), exp(0) { memset(a, 0, sizeof(a)); }

    static BigF zero() { return BigF(); }

    void normalize() {
        int h = -1;
        for (int i = W - 1; i >= 0; --i) if (a[i]) { h = i; break; }
        if (h < 0) { sign = 0; exp = 0; memset(a, 0, sizeof(a)); return; }
        if (sign == 0) sign = 1;
        int bits = 63 - __builtin_clzll(a[h]);
        int shift = 64 * (W - 1 - h) + (63 - bits);
        if (shift > 0) {
            int ws = shift / 64, bs = shift % 64;
            u64 tmp[W] = {0};
            for (int i = 0; i < W; ++i) {
                if (!a[i]) continue;
                int ni = i + ws;
                if (ni < W) {
                    tmp[ni] |= (bs ? (a[i] << bs) : a[i]);
                    if (bs && ni + 1 < W) tmp[ni + 1] |= (a[i] >> (64 - bs));
                }
            }
            memcpy(a, tmp, sizeof(a));
            exp -= shift;
        }
    }

    static BigF fromULL(u64 v) {
        BigF r;
        r.a[0] = v;
        r.sign = v ? 1 : 0;
        r.exp = 0;
        r.normalize();
        return r;
    }
};

struct BI {
    int len;
    u64 d[BIL];
    BI() : len(0) { memset(d, 0, sizeof(d)); }
};

static BI biFromULL(u64 v) {
    BI r;
    if (v) { r.d[0] = v; r.len = 1; }
    return r;
}
static BI biAdd(const BI &x, const BI &y) {
    BI r;
    int L = max(x.len, y.len);
    u64 carry = 0;
    for (int i = 0; i < L; ++i) {
        u128 s = (u128)(i < x.len ? x.d[i] : 0) + (i < y.len ? y.d[i] : 0) + carry;
        r.d[i] = (u64)s;
        carry = (u64)(s >> 64);
    }
    r.len = L;
    if (carry) r.d[r.len++] = carry;
    return r;
}
static BI biMul(const BI &x, const BI &y) {
    BI r;
    if (x.len == 0 || y.len == 0) return r;
    u64 tmp[2 * BIL + 2] = {0};
    for (int i = 0; i < x.len; ++i) {
        if (!x.d[i]) continue;
        u128 carry = 0;
        for (int j = 0; j < y.len; ++j) {
            u128 cur = (u128)x.d[i] * y.d[j] + tmp[i + j] + carry;
            tmp[i + j] = (u64)cur;
            carry = cur >> 64;
        }
        tmp[i + y.len] = (u64)carry;
    }
    int h = 2 * BIL - 1;
    while (h > 0 && tmp[h] == 0) --h;
    if (h >= BIL) h = BIL - 1; // safety (never reached for this problem's ranges)
    r.len = h + 1;
    for (int i = 0; i <= h; ++i) r.d[i] = tmp[i];
    return r;
}

static BigF toBigF(const BI &b) {
    BigF r;
    for (int i = 0; i < b.len && i < W; ++i) r.a[i] = b.d[i];
    r.sign = b.len ? 1 : 0;
    r.exp = 0;
    r.normalize();
    return r;
}

static void shiftRightArr(u64 *x, long long sh) {
    if (sh <= 0) return;
    if (sh >= 64LL * W) { memset(x, 0, sizeof(u64) * W); return; }
    int ws = (int)(sh / 64), bs = (int)(sh % 64);
    u64 tmp[W] = {0};
    for (int i = 0; i < W; ++i) {
        int si = i + ws;
        if (si < W) {
            u64 v = x[si] >> bs;
            if (bs && si + 1 < W) v |= x[si + 1] << (64 - bs);
            tmp[i] = v;
        }
    }
    memcpy(x, tmp, sizeof(tmp));
}

static int cmpArr(const u64 *x, const u64 *y) {
    for (int i = W - 1; i >= 0; --i) {
        if (x[i] != y[i]) return x[i] > y[i] ? 1 : -1;
    }
    return 0;
}

static BigF bfNeg(const BigF &x) {
    BigF r = x;
    r.sign = -r.sign;
    return r;
}

static BigF bfAdd(const BigF &A, const BigF &B) {
    if (A.sign == 0) return B;
    if (B.sign == 0) return A;
    long long e = max(A.exp, B.exp);
    u64 x[W], y[W];
    memcpy(x, A.a, sizeof(x));
    memcpy(y, B.a, sizeof(y));
    shiftRightArr(x, e - A.exp);
    shiftRightArr(y, e - B.exp);
    if (A.sign == B.sign) {
        u64 out[W];
        u64 carry = 0;
        for (int i = 0; i < W; ++i) {
            u128 s = (u128)x[i] + y[i] + carry;
            out[i] = (u64)s;
            carry = (u64)(s >> 64);
        }
        BigF R;
        R.sign = A.sign;
        R.exp = e;
        if (carry) {
            u64 tmp[W];
            for (int i = W - 1; i >= 0; --i) {
                u64 hi = (i == W - 1) ? 1ULL : (out[i + 1] & 1ULL);
                tmp[i] = (out[i] >> 1) | (hi << 63);
            }
            memcpy(R.a, tmp, sizeof(tmp));
            R.exp = e + 1;
        } else {
            memcpy(R.a, out, sizeof(out));
        }
        R.normalize();
        return R;
    } else {
        int c = cmpArr(x, y);
        if (c == 0) return BigF();
        const u64 *big = x, *sml = y;
        int sgn = A.sign;
        if (c < 0) { swap(big, sml); sgn = B.sign; }
        u64 out[W];
        u64 borrow = 0;
        for (int i = 0; i < W; ++i) {
            u128 dd = (u128)big[i] - sml[i] - borrow;
            out[i] = (u64)dd;
            borrow = (dd >> 64) ? 1 : 0;
        }
        BigF R;
        memcpy(R.a, out, sizeof(out));
        R.sign = sgn;
        R.exp = e;
        R.normalize();
        return R;
    }
}

// build BigF from product array prod[0..nlimbs-1] (unsigned integer) times 2^exp
static BigF fromProd(const u64 *prod, int nlimbs, long long exp) {
    int h = nlimbs - 1;
    while (h > 0 && prod[h] == 0) --h;
    if (prod[h] == 0) return BigF();
    BigF R;
    R.sign = 1;
    int off = h - (W - 1);
    if (off >= 0) {
        for (int i = 0; i < W; ++i) R.a[i] = prod[off + i];
        R.exp = exp + 64LL * off;
    } else {
        memset(R.a, 0, sizeof(R.a));
        for (int i = 0; i <= h; ++i) R.a[i - off] = prod[i];
        R.exp = exp - 64LL * (-off);
    }
    R.normalize();
    return R;
}

static BigF bfMul(const BigF &A, const BigF &B) {
    if (A.sign == 0 || B.sign == 0) return BigF();
    u64 prod[2 * W] = {0};
    for (int i = 0; i < W; ++i) {
        if (!A.a[i]) continue;
        u128 carry = 0;
        for (int j = 0; j < W; ++j) {
            u128 cur = (u128)A.a[i] * B.a[j] + prod[i + j] + carry;
            prod[i + j] = (u64)cur;
            carry = cur >> 64;
        }
        prod[i + W] = (u64)carry;
    }
    BigF R = fromProd(prod, 2 * W, A.exp + B.exp);
    R.sign = A.sign * B.sign;
    return R;
}

static BigF bfMulSmall(const BigF &A, u64 v) {
    if (A.sign == 0 || v == 0) return BigF();
    u64 prod[W + 2] = {0};
    u128 carry = 0;
    for (int i = 0; i < W; ++i) {
        u128 cur = (u128)A.a[i] * v + carry;
        prod[i] = (u64)cur;
        carry = cur >> 64;
    }
    prod[W] = (u64)carry;
    BigF R = fromProd(prod, W + 1, A.exp);
    R.sign = A.sign;
    return R;
}

static BigF bfDivSmall(const BigF &A, u64 d) {
    if (A.sign == 0) return A;
    if (d == 1) return A;
    BigF R;
    R.sign = A.sign;
    R.exp = A.exp;
    u64 rem = 0;
    for (int i = W - 1; i >= 0; --i) {
        u128 cur = ((u128)rem << 64) | A.a[i];
        R.a[i] = (u64)(cur / d);
        rem = (u64)(cur % d);
    }
    R.normalize();
    return R;
}

static BigF bfMulBI(const BigF &A, const BI &B) {
    if (A.sign == 0 || B.len == 0) return BigF();
    int L = B.len;
    u64 prod[W + BIL + 4] = {0};
    int NP = W + BIL + 4;
    for (int i = 0; i < W; ++i) {
        if (!A.a[i]) continue;
        u128 carry = 0;
        for (int j = 0; j < L; ++j) {
            u128 cur = (u128)A.a[i] * B.d[j] + prod[i + j] + carry;
            prod[i + j] = (u64)cur;
            carry = cur >> 64;
        }
        u128 cur = (u128)prod[i + L] + (u64)carry;
        prod[i + L] = (u64)cur;
        if (cur >> 64) {
            int k = i + L + 1;
            while (k < NP && prod[k] == (u64)-1) { prod[k] = 0; ++k; }
            if (k < NP) prod[k]++;
        }
    }
    BigF R = fromProd(prod, NP, A.exp);
    R.sign = A.sign;
    return R;
}

static long double bfToLD(const BigF &x) {
    if (x.sign == 0) return 0.0L;
    long double m = ldexpl((long double)x.a[W - 1], 64) + (long double)x.a[W - 2];
    long long e = x.exp + 64LL * (W - 2);
    long double v = m;
    while (e > 100000) { v = ldexpl(v, 100000); e -= 100000; }
    while (e < -100000) { v = ldexpl(v, -100000); e += 100000; }
    v = ldexpl(v, (int)e);
    return x.sign > 0 ? v : -v;
}

// ---------------- main logic ----------------

static const int CUT = 90;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n;
    long long m;
    if (!(cin >> n >> m)) return 0;

    // binomial table (exact) up to n
    vector<vector<BI>> Cb(n + 1, vector<BI>(n + 1));
    for (int i = 0; i <= n; ++i) {
        Cb[i][0] = biFromULL(1);
        Cb[i][i] = biFromULL(1);
        for (int j = 1; j < i; ++j) Cb[i][j] = biAdd(Cb[i - 1][j - 1], Cb[i - 1][j]);
    }

    vector<BigF> G(n + 1);

    auto computeSeriesFull = [&](int u) -> BigF {
        long long X = m + u;
        long long Q = m / u;
        long long r = m - u * Q;
        int K = n + 1;
        vector<BigF> e(K + 1);
        e[0] = bfDivSmall(BigF::fromULL(1), (u64)u);
        for (int k = 1; k <= K; ++k) {
            BigF s;
            int imax = min(k, u - 1);
            for (int i = 1; i <= imax; ++i) {
                s = bfAdd(s, bfMulBI(e[k - i], Cb[u][i + 1]));
            }
            e[k] = bfDivSmall(bfNeg(s), (u64)u);
        }
        vector<BigF> bx(K + 1);
        bx[0] = BigF::fromULL(1);
        for (int j = 1; j <= K; ++j) {
            bx[j] = bfDivSmall(bfMulSmall(bx[j - 1], (u64)(X - j + 1)), (u64)j);
        }
        BigF tot;
        for (int k = 0; k <= K; ++k) {
            int j = K - k;
            BigF b;
            if (j <= r) b = toBigF(Cb[(int)r][j]);
            BigF diff = bfAdd(bx[j], bfNeg(b));
            tot = bfAdd(tot, bfMul(diff, e[k]));
        }
        return tot;
    };

    auto computeSeriesTrunc = [&](int u) -> BigF {
        if (u == 1) {
            long long X = m + 1;
            BigF cur = BigF::fromULL(1);
            for (int j = 1; j <= n + 1; ++j)
                cur = bfDivSmall(bfMulSmall(cur, (u64)(X - j + 1)), (u64)j);
            return cur;
        }
        long long X = m + u;
        double Ru = 2.0 * sin(M_PI / (double)u);
        double log10invR = -log10(Ru);
        double log10u = log10((double)u);
        double logratio = 0.0;
        int K = 0;
        while (true) {
            double bound = logratio + (double)K * log10invR + log10u;
            if (K >= n + 2 || bound < -260.0) break;
            long long num = (long long)(n + 1 - K);
            long long den = X - (long long)(n + 1 - K) + 1;
            logratio += log10((double)num / (double)den);
            ++K;
        }
        vector<BigF> e;
        e.reserve(K + 1);
        e.push_back(bfDivSmall(BigF::fromULL(1), (u64)u));
        for (int k = 1; k < K; ++k) {
            BigF s;
            int imax = min(k, u - 1);
            for (int i = 1; i <= imax; ++i)
                s = bfAdd(s, bfMulBI(e[k - i], Cb[u][i + 1]));
            e.push_back(bfDivSmall(bfNeg(s), (u64)u));
        }
        BigF cur = BigF::fromULL(1);
        for (int j = 1; j <= n + 1; ++j)
            cur = bfDivSmall(bfMulSmall(cur, (u64)(X - j + 1)), (u64)j);
        BigF tot;
        for (int k = 0; k < K; ++k) {
            int j = n + 1 - k;
            tot = bfAdd(tot, bfMul(cur, e[k]));
            if (j > 0) cur = bfDivSmall(bfMulSmall(cur, (u64)j), (u64)(X - j + 1));
        }
        return tot;
    };

    if (n <= CUT) {
        for (int u = 1; u <= n; ++u) G[u] = computeSeriesFull(u);
    } else {
        long long TH = 4LL * n * n;
        if (m <= TH) {
            vector<BigF> B((size_t)m + 1);
            B[n] = BigF::fromULL(1);
            for (long long X = n + 1; X <= m; ++X) {
                B[X] = bfDivSmall(bfMulSmall(B[X - 1], (u64)X), (u64)(X - n));
            }
            for (int u = 1; u <= n; ++u) {
                BigF s;
                for (long long q = 0; q * u <= m; ++q) {
                    s = bfAdd(s, B[m - q * u]);
                }
                G[u] = s;
            }
        } else {
            for (int u = 1; u <= n; ++u) G[u] = computeSeriesTrunc(u);
        }
    }

    // outer combination
    vector<BigF> T(n + 1);
    for (int s = 1; s <= n; ++s) {
        BigF sum;
        for (int u = s; u <= n; ++u) {
            if (Cb[u - 1][s - 1].len == 0) continue;
            BI coef = biMul(Cb[u - 1][s - 1], Cb[n][u]);
            BigF val = bfMulBI(G[u], coef);
            if ((u - s) & 1) sum = bfAdd(sum, bfNeg(val));
            else sum = bfAdd(sum, val);
        }
        T[s] = sum;
    }
    vector<BigF> suf(n + 2);
    for (int s = n; s >= 1; --s) suf[s] = bfAdd(suf[s + 1], T[s]);

    // denominator C = binom(m,n)
    BigF Den = BigF::fromULL(1);
    for (int j = 1; j <= n; ++j) {
        Den = bfDivSmall(bfMulSmall(Den, (u64)(m - n + j)), (u64)j);
    }
    long long tC = Den.exp + 64LL * W; // Den * 2^{-tC} in [0.5,1)
    BigF Dsc = Den;
    Dsc.exp -= tC;
    long double dval = bfToLD(Dsc);

    cout << setprecision(12) << fixed;
    for (int i = 1; i <= n; ++i) {
        BigF num = suf[n - i + 1];
        num.exp -= tC;
        long double nval = bfToLD(num);
        long double ans = nval / dval;
        if (fabsl(ans) < 5e-13L) ans = 0;
        cout << (double)ans << "\n";
    }
    return 0;
}

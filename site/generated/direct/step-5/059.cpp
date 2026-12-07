#include <bits/stdc++.h>
using namespace std;

using u64 = uint64_t;
using u128 = __uint128_t;

// High-precision floating-point integer.
// value = mantissa * 2^(64*e), with the highest limb always at LIM-1.
// 9 limbs give 576 bits (~173 decimal digits), enough to handle the
// cancellation in the final alternating sums.
static constexpr int LIM = 9;

struct Big {
    u64 a[LIM]{};
    int e = 0;
    int sgn = 0;

    Big() = default;

    static Big one() {
        Big r;
        r.a[LIM - 1] = 1;
        r.e = -(LIM - 1);
        r.sgn = 1;
        return r;
    }

    bool zero() const {
        return sgn == 0;
    }

    static Big fromTemp(const u64* v, int sz, int exp, int sign) {
        Big r;
        int hi = sz - 1;
        while (hi >= 0 && v[hi] == 0) --hi;
        if (hi < 0) return r;

        if (hi >= LIM) {
            int sh = hi - (LIM - 1);
            for (int i = 0; i < LIM; ++i) r.a[i] = v[i + sh];
            r.e = exp + sh;

            // Round using the highest discarded limb.
            if (sh > 0 && (v[sh - 1] >> 63)) {
                int i = 0;
                while (i < LIM && r.a[i] == ~0ULL) {
                    r.a[i] = 0;
                    ++i;
                }
                if (i == LIM) {
                    memset(r.a, 0, sizeof(r.a));
                    r.a[LIM - 1] = 1;
                    ++r.e;
                } else {
                    ++r.a[i];
                }
            }
        } else {
            int sh = (LIM - 1) - hi;
            for (int i = LIM - 1; i >= 0; --i) {
                r.a[i] = (i >= sh ? v[i - sh] : 0);
            }
            r.e = exp - sh;
        }

        r.sgn = sign;
        return r;
    }

    int cmpMag(const Big& o) const {
        if (e != o.e) return e < o.e ? -1 : 1;
        for (int i = LIM - 1; i >= 0; --i) {
            if (a[i] != o.a[i]) return a[i] < o.a[i] ? -1 : 1;
        }
        return 0;
    }

    Big add(const Big& o) const {
        if (zero()) return o;
        if (o.zero()) return *this;

        int cmp = cmpMag(o);
        if (llabs(e - o.e) >= LIM) {
            return cmp > 0 ? *this : o;
        }

        if (sgn == o.sgn) {
            int ce = min(e, o.e);
            int dx = e - ce;
            int dy = o.e - ce;

            u64 ta[2 * LIM + 1]{};
            u64 tb[2 * LIM + 1]{};

            for (int i = 0; i < LIM; ++i) {
                ta[i + dx] = a[i];
                tb[i + dy] = o.a[i];
            }

            u128 carry = 0;
            for (int i = 0; i < 2 * LIM + 1; ++i) {
                u128 cur = (u128)ta[i] + tb[i] + carry;
                ta[i] = (u64)cur;
                carry = cur >> 64;
            }
            return fromTemp(ta, 2 * LIM + 1, ce, sgn);
        }

        if (cmp == 0) return Big();

        const Big* A = this;
        const Big* B = &o;
        if (cmp < 0) swap(A, B);

        int ce = min(A->e, B->e);
        int dx = A->e - ce;
        int dy = B->e - ce;

        u64 ta[2 * LIM + 1]{};
        u64 tb[2 * LIM + 1]{};

        for (int i = 0; i < LIM; ++i) {
            ta[i + dx] = A->a[i];
            tb[i + dy] = B->a[i];
        }

        u128 borrow = 0;
        for (int i = 0; i < 2 * LIM + 1; ++i) {
            u128 sub = (u128)tb[i] + borrow;
            if ((u128)ta[i] >= sub) {
                ta[i] = (u64)((u128)ta[i] - sub);
                borrow = 0;
            } else {
                ta[i] = (u64)(((u128)1 << 64) + (u128)ta[i] - sub);
                borrow = 1;
            }
        }

        return fromTemp(ta, 2 * LIM + 1, ce, A->sgn);
    }

    Big mulSmall(u64 k) const {
        if (zero() || k == 0) return Big();
        if (k == 1) return *this;

        u64 tmp[LIM + 1];
        u128 carry = 0;
        for (int i = 0; i < LIM; ++i) {
            u128 cur = (u128)a[i] * k + carry;
            tmp[i] = (u64)cur;
            carry = cur >> 64;
        }
        tmp[LIM] = (u64)carry;
        return fromTemp(tmp, LIM + 1, e, sgn);
    }

    Big divSmall(u64 k) const {
        if (zero() || k == 1) return *this;

        Big r = *this;
        u128 rem = 0;
        for (int i = LIM - 1; i >= 0; --i) {
            u128 cur = (rem << 64) | r.a[i];
            u64 q = (u64)(cur / k);
            r.a[i] = q;
            rem = cur - (u128)q * k;
        }

        int hi = LIM - 1;
        while (hi >= 0 && r.a[hi] == 0) --hi;
        if (hi < 0) return Big();

        int sh = (LIM - 1) - hi;
        for (int i = LIM - 1; i >= 0; --i) {
            r.a[i] = (i >= sh ? r.a[i - sh] : 0);
        }
        r.e -= sh;
        return r;
    }

    Big mul(const Big& o) const {
        if (zero() || o.zero()) return Big();

        u64 tmp[2 * LIM]{};
        for (int i = 0; i < LIM; ++i) {
            u128 carry = 0;
            for (int j = 0; j < LIM; ++j) {
                u128 cur = (u128)a[i] * o.a[j] + tmp[i + j] + carry;
                tmp[i + j] = (u64)cur;
                carry = cur >> 64;
            }
            tmp[i + LIM] = (u64)carry;
        }
        return fromTemp(tmp, 2 * LIM, e + o.e, sgn * o.sgn);
    }

    long double toLD() const {
        if (zero()) return 0.0L;

        long double mant = 0.0L;
        for (int i = LIM - 1; i >= LIM - 3; --i) {
            mant = ldexpl(mant, 64) + (long double)a[i];
        }
        return (long double)sgn * ldexpl(mant, 64 * (e + LIM - 3));
    }
};

// Computes x*A + y*B for positive x,y and small positive A,B.
static Big linearComb(const Big& x, u64 A, const Big& y, u64 B) {
    if (x.zero()) return y.mulSmall(B);
    if (y.zero()) return x.mulSmall(A);
    if (A == 0) return y.mulSmall(B);
    if (B == 0) return x.mulSmall(A);

    int ce = min(x.e, y.e);
    int dx = x.e - ce;
    int dy = y.e - ce;

    if (dx >= LIM) return x.mulSmall(A);
    if (dy >= LIM) return y.mulSmall(B);

    u64 tmp[2 * LIM + 1]{};

    auto addMul = [&](int shift, const u64* limb, u64 k) {
        u64 carry = 0;
        for (int i = 0; i < LIM; ++i) {
            u128 cur = (u128)limb[i] * k + tmp[i + shift] + carry;
            tmp[i + shift] = (u64)cur;
            carry = cur >> 64;
        }

        int pos = LIM + shift;
        while (carry != 0 && pos < 2 * LIM + 1) {
            u128 cur = (u128)tmp[pos] + carry;
            tmp[pos] = (u64)cur;
            carry = cur >> 64;
            ++pos;
        }
    };

    addMul(dx, x.a, A);
    addMul(dy, y.a, B);
    return Big::fromTemp(tmp, 2 * LIM + 1, ce, 1);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    long long m;
    cin >> n >> m;

    const long long N = m - n;

    cout << fixed << setprecision(12);

    if (N == 0) {
        for (int i = 1; i <= n; ++i) {
            cout << (long double)i << '\n';
        }
        return 0;
    }

    // Binomial coefficients.
    vector<vector<Big>> choose(n + 1, vector<Big>(n + 1));
    for (int i = 0; i <= n; ++i) {
        choose[i][0] = choose[i][i] = Big::one();
        for (int j = 1; j < i; ++j) {
            choose[i][j] = choose[i - 1][j - 1].add(choose[i - 1][j]);
        }
    }

    // U[j] = n! * sum_{s=1}^{floor(N/j)} C(N-j*s+n, n).
    vector<Big> U(n + 1);

    for (int j = 1; j <= n; ++j) {
        long long q = N / j;
        long long r = N % j;

        if (q == 0) continue;

        if (q <= n) {
            Big sum;
            for (long long v = 0; v < q; ++v) {
                Big term = Big::one();
                u64 jv = (u64)j * (u64)v;
                for (int t = 1; t <= n; ++t) {
                    term = term.mulSmall((u64)(r + t) + jv);
                }
                sum = sum.add(term);
            }
            U[j] = sum;
        } else {
            // A(v) = product_{t=1}^n (r+t+j*v)
            //      = sum_h D[h] * C(v,h).
            vector<Big> D(n + 1);
            D[0] = Big::one();

            for (int t = 1; t <= n; ++t) {
                u64 base = (u64)(r + t);
                for (int h = t; h >= 1; --h) {
                    u64 jh = (u64)j * (u64)h;
                    D[h] = linearComb(D[h], base + jh, D[h - 1], jh);
                }
                D[0] = D[0].mulSmall(base);
            }

            // sum_{v=0}^{q-1} C(v,h) = C(q,h+1).
            Big sum;
            Big comb = Big::one();
            for (int h = 0; h <= n; ++h) {
                comb = comb.mulSmall((u64)(q - h)).divSmall((u64)(h + 1));
                sum = sum.add(D[h].mul(comb));
            }
            U[j] = sum;
        }
    }

    // den = n! * C(m,n) = product_{t=1}^n (m-n+t).
    Big den = Big::one();
    for (int t = 1; t <= n; ++t) {
        den = den.mulSmall((u64)(m - n + t));
    }
    const long double denLD = den.toLD();

    for (int i = 1; i <= n; ++i) {
        int L = n - i + 1;
        Big V;

        if (L == 1) {
            V = U[1].mulSmall((u64)n);
        } else {
            for (int j = L; j <= n; ++j) {
                Big coeff = choose[n][j].mul(choose[j - 2][L - 2]);
                Big term = U[j].mul(coeff);

                if ((j - L) & 1) {
                    term.sgn = -term.sgn;
                }
                V = V.add(term);
            }
        }

        long double extra = V.toLD() / denLD;
        if (extra < 0.0L && extra > -1e-10L) extra = 0.0L;

        cout << (long double)i + extra << '\n';
    }

    return 0;
}

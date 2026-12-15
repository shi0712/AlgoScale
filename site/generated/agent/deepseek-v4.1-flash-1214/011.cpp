#include <bits/stdc++.h>
using namespace std;

using u64 = unsigned long long;
using u128 = __uint128_t;
using i128 = __int128_t;
using ld = long double;

static u64 N, KK, A, B;

/*
   For 1 <= i < j <= n let d = j - i, S = i + j.
   W := a * (length) = a*(j^2 - i^2) + 2*b*(j-i) = d * (a*S + 2*b) = a*d^2 + 2*a*d*i + 2*b*d
   Fixed d (1 <= d <= n-1): values are  base_d + step_d * i, i = 1 .. n-d,
   with base_d = a*d^2 + 2*b*d and step_d = 2*a*d.
   We need the K-th smallest W, then print W/a reduced.
*/

// minimum W for a given d (i = 1)
static inline i128 fmin_d(u64 d) {
    i128 dd = (i128)d;
    return (i128)A * dd * dd + 2 * ((i128)A + (i128)B) * dd;
}

// largest d in [0, N-1] with fmin_d(d) <= X
static u64 calcD(u128 X) {
    u64 hiD = N - 1;
    if (fmin_d(hiD) <= (i128)X) return hiD;
    u64 lo = 0, hi = hiD;
    while (lo + 1 < hi) {
        u64 mid = lo + (hi - lo) / 2;
        if (fmin_d(mid) <= (i128)X) lo = mid;
        else hi = mid;
    }
    return lo;
}

// h(d) = X + a*d^2 - 2*b*d - 2*a*d*n >= 0  <=>  the count for this d is clamped at (n-d)
static inline i128 hval(u64 d, u128 X) {
    i128 dd = (i128)d;
    return (i128)X + (i128)A * dd * dd - 2 * (i128)B * dd - 2 * (i128)A * dd * (i128)N;
}

// largest d in [0, Dp] with hval(d) >= 0 ; h is decreasing on [1, Dp] (Dp <= n-1 < n <= n + b/a)
static u64 calcDC(u64 Dp, u128 X) {
    if (Dp == 0) return 0;
    if (hval(1, X) < 0) return 0;
    if (hval(Dp, X) >= 0) return Dp;
    u64 lo = 1, hi = Dp;
    while (lo + 1 < hi) {
        u64 mid = lo + (hi - lo) / 2;
        if (hval(mid, X) >= 0) lo = mid;
        else hi = mid;
    }
    return lo;
}

// number of pairs (i<j) with W <= X
static u128 countLE(u128 X) {
    u64 Dp = calcD(X);
    if (Dp == 0) return 0;
    u64 dc = calcDC(Dp, X);
    u128 res = (u128)dc * (u128)N - (u128)dc * (u128)(dc + 1) / 2;
    if (dc == Dp) return res;
    if (X < ((u128)1 << 64)) {
        u64 x = (u64)X;
        u64 d0 = dc + 1;
        u64 ad2 = (u64)A * d0 * d0 + 2 * (u64)B * d0;
        u64 div = 2 * (u64)A * d0;
        u64 inc = (u64)A * (2 * d0 + 1) + 2 * (u64)B;
        u64 step2 = 2 * (u64)A;
        u64 acc = 0;
        for (u64 d = d0; d <= Dp; ++d) {
            acc += (x - ad2) / div;
            if (acc >= ((u64)1 << 62)) { res += (u128)acc; acc = 0; }
            ad2 += inc;
            inc += step2;
            div += step2;
        }
        res += (u128)acc;
    } else {
        u128 d0 = dc + 1;
        u128 ad2 = (u128)A * d0 * d0 + 2 * (u128)B * d0;
        u128 div = 2 * (u128)A * d0;
        u128 inc = (u128)A * (2 * d0 + 1) + 2 * (u128)B;
        u128 step2 = 2 * (u128)A;
        u128 acc = 0;
        for (u64 d = dc + 1; d <= Dp; ++d) {
            acc += (X - ad2) / div;
            if (acc >= ((u128)1 << 62)) { res += acc; acc = 0; }
            ad2 += inc;
            inc += step2;
            div += step2;
        }
        res += acc;
    }
    return res;
}

static ld harmonic(ld m) {
    if (m <= 0) return 0;
    if (m < 64) {
        ld s = 0;
        int mm = (int)m;
        for (int i = 1; i <= mm; ++i) s += 1.0L / (ld)i;
        return s;
    }
    ld inv = 1.0L / m;
    ld inv2 = inv * inv;
    return logl(m) + 0.57721566490153286060651209008240243104215933593992L
           + 0.5L * inv - inv2 / 12.0L + inv2 * inv2 / 120.0L
           - inv2 * inv2 * inv2 / 252.0L;
}

// Smooth upper bound on F(X):  R(X) = clamped part + sum of exact real terms,
// satisfying   R(X) - (Dp - dc) < F(X) <= R(X).
static ld smoothR(u128 X, u64 &DpOut, u64 &dcOut) {
    u64 Dp = calcD(X);
    if (Dp == 0) { DpOut = 0; dcOut = 0; return 0; }
    u64 dc = calcDC(Dp, X);
    DpOut = Dp; dcOut = dc;
    ld res = (ld)dc * (ld)N - (ld)dc * ((ld)dc + 1.0L) / 2.0L;
    if (dc == Dp) return res;
    ld hdiff;
    if (Dp - dc <= 2000) {
        hdiff = 0;
        for (u64 d = dc + 1; d <= Dp; ++d) hdiff += 1.0L / (ld)d;
    } else {
        hdiff = harmonic((ld)Dp) - harmonic((ld)dc);
    }
    ld xl = (ld)X;
    ld al = (ld)A;
    res += xl / (2.0L * al) * hdiff;
    res -= 0.25L * ((ld)Dp * ((ld)Dp + 1.0L) - (ld)dc * ((ld)dc + 1.0L));
    res -= ((ld)B / al) * ((ld)Dp - (ld)dc);
    return res;
}

static ld smoothRAny(u128 X) {
    u64 Dp, dc;
    return smoothR(X, Dp, dc);
}

// Enumerate all W with lo < W <= hi and pick the idx-th smallest (1-based).
// gap = F(hi) - F(lo) is the exact number of such values.
template <class T>
static u128 enumCore(T lo, T hi, u64 Dp, size_t gap, size_t idx) {
    vector<T> vals;
    vals.reserve(gap);
    u128 base = (u128)A + 2 * (u128)B;             // base_1 = a*1 + 2*b
    u128 step = 2 * (u128)A;                        // step_1 = 2*a
    u128 incBase = 3 * (u128)A + 2 * (u128)B;       // base_2 - base_1
    u128 twoA = 2 * (u128)A;
    for (u64 d = 1; d <= Dp; ++d) {
        T b = (T)base, s = (T)step;
        T cap = (T)(N - d);
        T iMax = (hi - b) / s;
        if (iMax > cap) iMax = cap;
        T iMin = 1;
        if (lo >= b) iMin = (lo - b) / s + 1;
        for (T i = iMin; i <= iMax; ++i) vals.push_back((T)(b + s * i));
        base += incBase;
        incBase += twoA;
        step += twoA;
    }
    if (vals.size() < idx) {  // should never happen
        return (u128)hi;
    }
    nth_element(vals.begin(), vals.begin() + (idx - 1), vals.end());
    return (u128)vals[idx - 1];
}

static void printU128(u128 v) {
    if (v == 0) { putchar('0'); return; }
    char buf[64];
    int p = 0;
    while (v > 0) { buf[p++] = char('0' + (int)(v % 10)); v /= 10; }
    while (p) putchar(buf[--p]);
}

static u64 gcd64(u64 a, u64 b) { while (b) { u64 t = a % b; a = b; b = t; } return a; }

// returns the K-th smallest W, and sets q so that W/A reduced is p/q
static u128 solveOne(u64 n, u64 k, u64 a, u64 b, u64 &qOut) {
    N = n; KK = k; A = a; B = b;
    if (N < 2) { qOut = 1; return 0; }
    if (KK < 1) KK = 1;

    ld targetK = (ld)KK;

    // Phase 1: rigorous bracket using the smooth model (cheap, no exact counting).
    // okHi(X): guarantees F(X) >= K.
    //   if dc == Dp: F(X) == R(X) exactly (integer)
    //   else:        F(X) > R(X) - (Dp-dc)
    auto okHi = [&](u128 X) -> bool {
        u64 Dp, dc;
        ld r = smoothR(X, Dp, dc);
        if (Dp == dc) return r >= targetK - 0.25L;
        return r - (ld)(Dp - dc) >= targetK + 0.25L;
    };
    u128 hi = 1;
    for (int it = 0; it < 300 && !okHi(hi); ++it) hi *= 2;
    // lo: largest X <= hi with smoothR(X) < K => F(lo) < K
    u128 lo;
    {
        u128 l = 0, r = hi;
        while (l + 1 < r) {
            u128 mid = l + (r - l) / 2;
            if (smoothRAny(mid) < targetK - 0.25L) l = mid;
            else r = mid;
        }
        lo = l;
    }

    // Phase 2: exact verification of the bracket.
    u128 flo = countLE(lo);
    while (flo >= (u128)KK) {
        if (lo == 0) break;
        u128 w = hi - lo;
        if (w < 4) w = 4;
        lo = (lo > w) ? (lo - w) : 0;
        flo = countLE(lo);
    }
    u128 fhi = countLE(hi);
    while (fhi < (u128)KK) {
        u128 w = hi - lo;
        if (w < 4) w = 4;
        hi += 2 * w + 4;
        fhi = countLE(hi);
    }

    // Phase 3: shrink until the number of values inside the bracket is small.
    // Uses the smooth model (Newton-like step) for wide brackets, exact linear
    // interpolation for narrow ones, with a bisection safeguard.
    const u128 THRESH = 200000;
    bool forceBisect = false;
    ld E = smoothRAny(lo) - (ld)flo;   // measured residual R(lo) - F(lo)
    while (hi - lo > 1 && fhi - flo > THRESH) {
        u128 cand = 0;
        bool got = false;
        if (!forceBisect) {
            if (fhi - flo > (u128)1000000) {
                // smooth Newton step: want R(X) ~= K + E
                ld target = targetK + E;
                if (smoothRAny(lo) < target && smoothRAny(hi) >= target) {
                    u128 l = lo, r = hi;
                    while (l + 1 < r) {
                        u128 mid = l + (r - l) / 2;
                        if (smoothRAny(mid) >= target) r = mid;
                        else l = mid;
                    }
                    if (r > lo && r < hi) { cand = r; got = true; }
                }
            }
            if (!got) {
                u128 w = hi - lo;
                u128 num = w * ((u128)KK - flo);
                u128 den = fhi - flo;
                cand = lo + num / den;
                if (cand > lo && cand < hi) got = true;
            }
        }
        if (!got) cand = lo + (hi - lo) / 2;
        u128 oldGap = fhi - flo;
        u128 fc = countLE(cand);
        if (fc >= (u128)KK) { hi = cand; fhi = fc; }
        else { lo = cand; flo = fc; }
        E = smoothRAny(cand) - (ld)fc;
        u128 newGap = fhi - flo;
        forceBisect = (newGap * 4 > oldGap * 3);
    }

    u128 ans;
    if (hi - lo <= 1) {
        ans = hi;
    } else {
        size_t gap = (size_t)(fhi - flo);
        size_t idx = (size_t)((u128)KK - flo);
        u64 Dp = calcD(hi);
        if (hi < ((u128)1 << 64))
            ans = enumCore<u64>((u64)lo, (u64)hi, Dp, gap, idx);
        else
            ans = enumCore<u128>(lo, hi, Dp, gap, idx);
    }

    // reduce ans / A
    u64 rem = (u64)(ans % (u128)A);
    u64 gg = gcd64(A, rem);
    qOut = A / gg;
    return ans / (u128)gg;
}

int main() {
    unsigned long long n, k, a, b;
    if (scanf("%llu %llu %llu %llu", &n, &k, &a, &b) != 4) return 0;
    u64 q = 1;
    u128 p = solveOne(n, k, a, b, q);
    printU128(p);
    putchar(' ');
    printf("%llu\n", q);
    return 0;
}

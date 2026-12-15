#include <bits/stdc++.h>
using namespace std;

using u64 = unsigned long long;
using u128 = __uint128_t;

// ---------------------------------------------------------------------------
// Minimal unsigned 256-bit integer (only what is needed for exact comparisons
// of products h*s + w*x*x <= UB*x*s, whose values can reach ~1e54).
// ---------------------------------------------------------------------------
struct U256 {
    u64 a, b, c, d; // little-endian limbs
    static U256 fromU128(u128 x) { return {(u64)x, (u64)(x >> 64), 0, 0}; }
};

// (v <= 2^128-1) * z  -> 256-bit result (fits in 256 bits)
static inline U256 mul128_64(u128 v, u64 z) {
    u64 vlo = (u64)v, vhi = (u64)(v >> 64);
    u128 p0 = (u128)vlo * z;
    u128 p1 = (u128)vhi * z;
    u64 a = (u64)p0;
    u128 t = (u128)(u64)(p0 >> 64) + (u64)p1;
    u64 b = (u64)t;
    u64 c = (u64)(p1 >> 64) + (u64)(t >> 64);
    return {a, b, c, 0};
}

static inline U256 add256(U256 x, U256 y) {
    U256 r;
    u128 s = (u128)x.a + y.a;        r.a = (u64)s;
    s = (u128)x.b + y.b + (u64)(s >> 64); r.b = (u64)s;
    s = (u128)x.c + y.c + (u64)(s >> 64); r.c = (u64)s;
    s = (u128)x.d + y.d + (u64)(s >> 64); r.d = (u64)s;
    return r;
}

static inline bool leq256(U256 x, U256 y) {
    if (x.d != y.d) return x.d < y.d;
    if (x.c != y.c) return x.c < y.c;
    if (x.b != y.b) return x.b < y.b;
    return x.a <= y.a;
}

static inline U256 mul3(u64 x, u64 y, u64 z) {
    return mul128_64((u128)x * y, z);
}

static inline u64 cdiv(u64 a, u64 b) {
    return a / b + (a % b != 0);
}

// ---------------------------------------------------------------------------
// We minimise the number of pieces (horizontal pieces + vertical pieces);
// the answer in cuts is that value minus 2.
//
// Four equivalent parameterisations are used:
//   x : maximum horizontal piece length, domain [1, min(h,s)]
//   y : maximum vertical   piece length, domain [1, min(w,s)]
//   a : number of horizontal pieces,     domain [max(1,ceil(h/s)), h]
//   b : number of vertical   pieces,     domain [max(1,ceil(w/s)), w]
//
// For every parameterisation we have a convex continuous lower bound LB(u)
// with the same minimum V = 2*sqrt(h*w/s).  If a feasible cost UB is known,
// every optimal parameter satisfies LB(u) <= UB, so it lies in one interval
// around the (integer) minimiser of LB.  We compute all four intervals exactly
// and enumerate the smallest one.
// ---------------------------------------------------------------------------
struct Solver {
    u64 h, w, s;
    u64 Xmax, Ymax, Amin, Bmin;

    Solver(u64 h_, u64 w_, u64 s_) : h(h_), w(w_), s(s_) {
        Xmax = min(h, s);
        Ymax = min(w, s);
        Amin = max<u64>(1, cdiv(h, s));
        Bmin = max<u64>(1, cdiv(w, s));
    }

    u64 cost_x(u64 x) const {
        u64 y = min(w, s / x);
        return cdiv(h, x) + cdiv(w, y);
    }
    u64 cost_y(u64 y) const {
        u64 x = min(h, s / y);
        return cdiv(w, y) + cdiv(h, x);
    }
    u64 cost_a(u64 a) const {
        u64 x = cdiv(h, a);
        u64 m = min(w, s / x);
        return a + cdiv(w, m);
    }
    u64 cost_b(u64 b) const {
        u64 y = cdiv(w, b);
        u64 m = min(h, s / y);
        return b + cdiv(h, m);
    }

    // --- lower bound checks LB(u) <= UB, done exactly with 256-bit integers ---
    // LB_x(x) = h/x + w*x/s
    bool lb_x_le(u64 x, u64 UB) const {
        U256 lhs = add256(U256::fromU128((u128)h * s), mul3(w, x, x));
        U256 rhs = mul3(UB, x, s);
        return leq256(lhs, rhs);
    }
    // LB_y(y) = w/y + h*y/s
    bool lb_y_le(u64 y, u64 UB) const {
        U256 lhs = add256(U256::fromU128((u128)w * s), mul3(h, y, y));
        U256 rhs = mul3(UB, y, s);
        return leq256(lhs, rhs);
    }
    // LB_p(p) = p + h*w/(s*p)  (for p = a or b)
    bool lb_p_le(u64 p, u64 UB) const {
        U256 lhs = add256(mul3(p, p, s), U256::fromU128((u128)h * w));
        U256 rhs = mul3(UB, p, s);
        return leq256(lhs, rhs);
    }

    // --- "is LB(u+1) <= LB(u)" (convexity -> monotone differences) ---
    bool lb_x_dec(u64 x) const {
        // h*s >= w*x*(x+1)
        return leq256(mul3(w, x, x + 1), U256::fromU128((u128)h * s));
    }
    bool lb_y_dec(u64 y) const {
        return leq256(mul3(h, y, y + 1), U256::fromU128((u128)w * s));
    }
    bool lb_p_dec(u64 u) const {
        // s*u*(u+1) <= h*w
        return leq256(mul3(s, u, u + 1), U256::fromU128((u128)h * w));
    }

    template <class Fdec, class Fle>
    pair<u64, u64> window(u64 lo, u64 hi, Fdec dec, Fle le, u64 UB) const {
        // integer minimiser m of the convex lower bound on [lo, hi]
        u64 m;
        if (lo == hi) {
            m = lo;
        } else {
            u64 l = lo, r = hi - 1, ans = hi;
            while (l <= r) {
                u64 mid = l + (r - l) / 2;
                if (dec(mid)) {
                    l = mid + 1;
                } else {
                    ans = mid;
                    if (mid == 0) break;
                    r = mid - 1;
                }
            }
            m = ans;
        }
        // left boundary: smallest u in [lo, m] with LB(u) <= UB
        u64 left;
        {
            u64 l = lo, r = m, ans = m;
            while (l <= r) {
                u64 mid = l + (r - l) / 2;
                if (le(mid, UB)) {
                    ans = mid;
                    if (mid == 0) break;
                    r = mid - 1;
                } else {
                    l = mid + 1;
                }
            }
            left = ans;
        }
        // right boundary: largest u in [m, hi] with LB(u) <= UB
        u64 right;
        {
            u64 l = m, r = hi, ans = m;
            while (l <= r) {
                u64 mid = l + (r - l) / 2;
                if (le(mid, UB)) {
                    ans = mid;
                    l = mid + 1;
                } else {
                    if (mid == 0) break;
                    r = mid - 1;
                }
            }
            right = ans;
        }
        return {left, right};
    }

    // returns minimum number of pieces (answer in cuts is this - 2)
    u64 solve() const {
        if ((u128)h * w <= s) return 2; // no cuts needed

        u64 UB = ULLONG_MAX;
        auto relaxx = [&](u64 x) { if (x >= 1 && x <= Xmax) UB = min(UB, cost_x(x)); };
        auto relaxy = [&](u64 y) { if (y >= 1 && y <= Ymax) UB = min(UB, cost_y(y)); };
        auto relaxa = [&](u64 a) { if (a >= Amin && a <= h) UB = min(UB, cost_a(a)); };
        auto relaxb = [&](u64 b) { if (b >= Bmin && b <= w) UB = min(UB, cost_b(b)); };

        long double lh = h, lw = w, ls = s;
        auto clampld = [&](long double v, u64 lo, u64 hi) -> u64 {
            if (v < (long double)lo) return lo;
            if (v > (long double)hi) return hi;
            return (u64)v;
        };

        { // candidates around continuous optimum for x
            long double x0 = sqrtl(lh * ls / lw);
            u64 xc = clampld(x0, 1, Xmax);
            for (long long d = -4; d <= 4; ++d) {
                long long v = (long long)xc + d;
                if (v >= 1 && v <= (long long)Xmax) relaxx((u64)v);
            }
            u64 sw = s / w;
            for (long long d = -2; d <= 3; ++d) {
                long long v = (long long)sw + d;
                if (v >= 1 && v <= (long long)Xmax) relaxx((u64)v);
            }
            relaxx(1);
            relaxx(Xmax);
        }
        { // candidates around continuous optimum for y
            long double y0 = sqrtl(lw * ls / lh);
            u64 yc = clampld(y0, 1, Ymax);
            for (long long d = -4; d <= 4; ++d) {
                long long v = (long long)yc + d;
                if (v >= 1 && v <= (long long)Ymax) relaxy((u64)v);
            }
            u64 sw = s / h;
            for (long long d = -2; d <= 3; ++d) {
                long long v = (long long)sw + d;
                if (v >= 1 && v <= (long long)Ymax) relaxy((u64)v);
            }
            relaxy(1);
            relaxy(Ymax);
        }
        { // candidates around continuous optimum for a
            long double a0 = sqrtl(lh * lw / ls);
            u64 ac = clampld(a0, Amin, h);
            for (long long d = -4; d <= 4; ++d) {
                long long v = (long long)ac + d;
                if (v >= (long long)Amin && v <= (long long)h) relaxa((u64)v);
            }
            relaxa(Amin);
            relaxa(h);
        }
        { // candidates around continuous optimum for b
            long double b0 = sqrtl(lh * lw / ls);
            u64 bc = clampld(b0, Bmin, w);
            for (long long d = -4; d <= 4; ++d) {
                long long v = (long long)bc + d;
                if (v >= (long long)Bmin && v <= (long long)w) relaxb((u64)v);
            }
            relaxb(Bmin);
            relaxb(w);
        }

        auto wx = window(1, Xmax, [&](u64 u) { return lb_x_dec(u); },
                         [&](u64 u, u64 U) { return lb_x_le(u, U); }, UB);
        auto wy = window(1, Ymax, [&](u64 u) { return lb_y_dec(u); },
                         [&](u64 u, u64 U) { return lb_y_le(u, U); }, UB);
        auto wa = window(Amin, h, [&](u64 u) { return lb_p_dec(u); },
                         [&](u64 u, u64 U) { return lb_p_le(u, U); }, UB);
        auto wb = window(Bmin, w, [&](u64 u) { return lb_p_dec(u); },
                         [&](u64 u, u64 U) { return lb_p_le(u, U); }, UB);

        struct Cand { int type; u64 L, R, sz; };
        Cand cands[4] = {
            {0, wx.first, wx.second, wx.second - wx.first + 1},
            {1, wy.first, wy.second, wy.second - wy.first + 1},
            {2, wa.first, wa.second, wa.second - wa.first + 1},
            {3, wb.first, wb.second, wb.second - wb.first + 1},
        };
        int bi = 0;
        for (int i = 1; i < 4; ++i)
            if (cands[i].sz < cands[bi].sz) bi = i;

        u64 ans = UB;
        const Cand &C = cands[bi];
        if (C.type == 0) {
            for (u64 x = C.L; x <= C.R; ++x) ans = min(ans, cost_x(x));
        } else if (C.type == 1) {
            for (u64 y = C.L; y <= C.R; ++y) ans = min(ans, cost_y(y));
        } else if (C.type == 2) {
            for (u64 a = C.L; a <= C.R; ++a) ans = min(ans, cost_a(a));
        } else {
            for (u64 b = C.L; b <= C.R; ++b) ans = min(ans, cost_b(b));
        }
        return ans;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int t;
    if (!(cin >> t)) return 0;
    while (t--) {
        u64 h, w, s;
        cin >> h >> w >> s;
        Solver sol(h, w, s);
        u64 pieces = sol.solve();
        cout << (pieces - 2) << '\n';
    }
    return 0;
}

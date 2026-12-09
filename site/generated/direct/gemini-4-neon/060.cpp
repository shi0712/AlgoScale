#include <algorithm>
#include <cstdint>
#include <iostream>
#include <limits>

using namespace std;

using u64 = uint64_t;
using i64 = int64_t;
using u128 = unsigned __int128;

static u64 isqrt128(u128 n) {
    if (n == 0) return 0;
    u64 lo = 1;
    u64 hi = (n >= (u128)numeric_limits<u64>::max())
                 ? numeric_limits<u64>::max()
                 : (u64)n;
    while (lo < hi) {
        u64 mid = lo + (hi - lo + 1) / 2;
        if ((u128)mid * mid <= n) {
            lo = mid;
        } else {
            hi = mid - 1;
        }
    }
    return lo;
}

static u64 solve_case(u64 h, u64 w, u64 s) {
    if (h > w) swap(h, w);
    if ((u128)h * w <= s) return 0;

    u64 hm1 = h - 1;
    u64 wm1 = w - 1;
    u64 max_x = min(h, s);

    auto eval_x = [&](u64 x) -> u64 {
        u64 y = s / x;
        return (hm1 / x + 1) + (wm1 / y + 1);
    };

    // Case x0 <= 1: optimal x is in [1, min(3, h, s)]
    if ((u128)h * s <= w) {
        u64 best = eval_x(1);
        for (u64 x = 2; x <= min<u64>(3, max_x); ++x) {
            best = min(best, eval_x(x));
        }
        return best - 2;
    }

    // Main case: 1 < x0 < min(h, s), x0 <= sqrt(s)
    u64 x0 = isqrt128((u128)h * s / w);
    u64 best = eval_x(x0);
    if (x0 + 1 <= max_x) best = min(best, eval_x(x0 + 1));
    if (x0 > 1) best = min(best, eval_x(x0 - 1));

    u64 T = best - 1;

    // Exact test for g(x) = h/x + w*x/s <= T without overflow
    auto g_le = [&](u64 x, u64 lim) -> bool {
        u64 q1 = h / x;
        u64 r1 = h % x;
        u128 wx = (u128)w * x;
        u128 q2 = wx / s;
        u64 r2 = (u64)(wx % s);
        if (q2 > lim) return false;
        u128 q = (u128)q1 + q2;
        if (q > lim) return false;
        if (q == lim) return r1 == 0 && r2 == 0;
        if (q + 2 <= lim) return true;
        // q == lim - 1
        return (u128)r1 * s + (u128)r2 * x <= (u128)x * s;
    };

    // Find exact [xL, xR] where g(x) <= T
    bool ok0 = g_le(x0, T);
    bool ok1 = (x0 + 1 <= max_x) && g_le(x0 + 1, T);
    if (!ok0 && !ok1) return best - 2;

    u64 xL, xR;
    if (ok0) {
        u64 lo = 1, hi = x0;
        while (lo < hi) {
            u64 mid = lo + (hi - lo) / 2;
            if (g_le(mid, T)) hi = mid;
            else lo = mid + 1;
        }
        xL = lo;
    } else {
        xL = x0 + 1;
    }

    if (ok1) {
        u64 lo = x0 + 1, hi = max_x;
        while (lo < hi) {
            u64 mid = lo + (hi - lo + 1) / 2;
            if (g_le(mid, T)) lo = mid;
            else hi = mid - 1;
        }
        xR = lo;
    } else {
        xR = x0;
    }

    // Find [aL, aR] where a * (T - a) >= ceil(h * w / s)
    u128 P = ((u128)h * w + s - 1) / s;
    u128 T2 = (u128)T * T;
    if (T2 < 4 * P) return best - 2;

    u64 d = isqrt128(T2 - 4 * P);
    u64 aL = (T > d + 1) ? (T - d - 1) / 2 : 1;
    u64 aR = (T + d + 2) / 2;
    aL = max<u64>(1, aL);
    aR = min<u64>(h, aR);
    if (T >= 1) aR = min<u64>(aR, T - 1);
    else return best - 2;
    if (aL > aR) return best - 2;

    u64 x_len = xR - xL + 1;
    u64 a_len = aR - aL + 1;

    if (x_len <= a_len) {
        // Iterate over x in [xL, xR]
        bool inc_y = (u128)(s / xL - s / xR) <= (u128)8 * x_len;
        bool inc_a = (u128)(hm1 / xL - hm1 / xR) <= (u128)8 * x_len;

        if (inc_y && inc_a) {
            u64 y = s / xL;
            i64 ry = (i64)(s % xL);
            u64 qh = hm1 / xL;
            i64 rh = (i64)(hm1 % xL);
            for (u64 x = xL; ; ++x) {
                u64 a = qh + 1;
                if (a < best && (u128)y * (best - 1 - a) >= w) {
                    best = a + wm1 / y + 1;
                }
                if (x == xR) break;
                u64 nx = x + 1;
                ry -= (i64)y;
                while (ry < 0) {
                    --y;
                    ry += (i64)nx;
                }
                rh -= (i64)qh;
                while (rh < 0) {
                    --qh;
                    rh += (i64)nx;
                }
            }
        } else if (inc_y) {
            u64 y = s / xL;
            i64 ry = (i64)(s % xL);
            for (u64 x = xL; ; ++x) {
                u64 a = hm1 / x + 1;
                if (a < best && (u128)y * (best - 1 - a) >= w) {
                    best = a + wm1 / y + 1;
                }
                if (x == xR) break;
                u64 nx = x + 1;
                ry -= (i64)y;
                while (ry < 0) {
                    --y;
                    ry += (i64)nx;
                }
            }
        } else {
            for (u64 x = xL; x <= xR; ++x) {
                u64 y = s / x;
                u64 a = hm1 / x + 1;
                if (a < best && (u128)y * (best - 1 - a) >= w) {
                    best = a + wm1 / y + 1;
                }
            }
        }
    } else {
        // Iterate over a in [aL, aR]
        u64 b_start = best - 1 - aL;
        u64 b_end = best - 1 - aR;
        bool inc_x = (u128)(hm1 / aL - hm1 / aR) <= (u128)8 * a_len;
        bool inc_y = (u128)(wm1 / b_end - wm1 / b_start) <= (u128)8 * a_len;

        if (inc_x && inc_y) {
            u64 qx = hm1 / aL;
            i64 rx = (i64)(hm1 % aL);
            u64 b = b_start;
            u64 qy = wm1 / b;
            i64 ry = (i64)(wm1 % b);
            for (u64 a = aL; ; ) {
                u64 x = qx + 1;
                u64 y_need = qy + 1;
                if ((u128)x * y_need <= s) {
                    best = a + wm1 / (s / x) + 1;
                    if (a + 2 >= best) break;
                    aR = min(aR, best - 2);
                    b = best - 1 - a;
                    qy = wm1 / b;
                    ry = (i64)(wm1 % b);
                }
                if (a == aR) break;
                ++a;
                --b;
                rx -= (i64)qx;
                while (rx < 0) {
                    --qx;
                    rx += (i64)a;
                }
                ry += (i64)qy;
                while (ry >= (i64)b) {
                    ++qy;
                    ry -= (i64)b;
                }
            }
        } else {
            for (u64 a = aL; a <= aR; ++a) {
                if (a + 1 >= best) break;
                u64 b = best - 1 - a;
                u64 x = hm1 / a + 1;
                u64 y_need = wm1 / b + 1;
                if ((u128)x * y_need <= s) {
                    best = a + wm1 / (s / x) + 1;
                    if (a + 2 >= best) break;
                    aR = min(aR, best - 2);
                }
            }
        }
    }

    return best - 2;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int t;
    if (!(cin >> t)) return 0;
    while (t--) {
        u64 h, w, s;
        cin >> h >> w >> s;
        cout << solve_case(h, w, s) << '\n';
    }
    return 0;
}

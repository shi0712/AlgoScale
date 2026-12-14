#include <bits/stdc++.h>
using namespace std;

using int64 = long long;
using i128 = __int128_t;

static inline int64 ceil_div(int64 a, int64 b) {
    return a / b + (a % b != 0);
}

// F(y) = ceil(B/y) + ceil(A / floor(S/y))
static inline int64 evaluate(int64 y, int64 A, int64 B, int64 S) {
    int64 x = S / y; // >= 1 because y <= S
    return ceil_div(B, y) + ceil_div(A, x);
}

// Checks whether L(y) = B/y + A*y/S < U exactly.
static inline bool continuous_less(int64 y, int64 U,
                                   int64 A, int64 B, int64 S) {
    int64 q1 = B / y;
    int64 r1 = B % y;

    i128 ay = (i128)A * y;
    i128 q2 = ay / S;
    i128 r2 = ay % S;

    i128 qsum = (i128)q1 + q2;

    if (qsum >= (i128)U) return false;

    // Both fractional parts are strictly less than 1.
    if (qsum <= (i128)U - 2) return true;

    // Here qsum == U - 1.
    // Need r1/y + r2/S < 1.
    i128 lhs = (i128)r1 * S + r2 * y;
    i128 rhs = (i128)y * S;
    return lhs < rhs;
}

// Smallest integer k such that k*k >= x, where x <= 4e36.
static int64 ceil_sqrt_i128(i128 x) {
    int64 lo = 0;
    int64 hi = 2000000000000000000LL; // 2e18

    while (lo < hi) {
        int64 mid = lo + (hi - lo) / 2;
        if ((i128)mid * mid >= x) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }
    return lo;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int t;
    cin >> t;

    while (t--) {
        int64 h, w, s;
        cin >> h >> w >> s;

        // Zero cuts are enough.
        if ((i128)h * w <= (i128)s) {
            cout << 0 << '\n';
            continue;
        }

        // The problem is symmetric in the two dimensions.
        int64 A = max(h, w);
        int64 B = min(h, w);
        int64 S = s;

        // Now S < A * B.
        int64 limit = min(B, S);

        // Continuous optimum for the cap y of the smaller dimension.
        long double y0 = sqrtl((long double)B * (long double)S /
                               (long double)A);

        int64 start;
        if (y0 < 1.0L) {
            start = 1;
        } else if (y0 > (long double)limit) {
            start = limit;
        } else {
            start = (int64)floorl(y0 + 0.5L);
            start = max<int64>(1, min<int64>(limit, start));
        }

        // Initial upper bound from a few nearby integer points.
        int64 best = LLONG_MAX;
        for (int d = -2; d <= 2; ++d) {
            int64 y = start + d;
            if (1 <= y && y <= limit) {
                best = min(best, evaluate(y, A, B, S));
            }
        }

        // Universal lower bound: r*c >= A*B/S, hence
        // r+c >= 2*sqrt(A*B/S).
        i128 fourAB = (i128)4 * A * B;
        i128 C = (fourAB + S - 1) / S;
        int64 lower_bound = ceil_sqrt_i128(C);

        if (best == lower_bound) {
            cout << best - 2 << '\n';
            continue;
        }

        // Find any integer y whose continuous lower bound is < best.
        int64 pivot = -1;
        for (int d = -2; d <= 2; ++d) {
            int64 y = start + d;
            if (1 <= y && y <= limit &&
                continuous_less(y, best, A, B, S)) {
                pivot = y;
                break;
            }
        }

        if (pivot == -1) {
            cout << best - 2 << '\n';
            continue;
        }

        // Find the leftmost integer with L(y) < best.
        int64 lo = 1, hi = pivot;
        while (lo < hi) {
            int64 mid = lo + (hi - lo) / 2;
            if (continuous_less(mid, best, A, B, S)) {
                hi = mid;
            } else {
                lo = mid + 1;
            }
        }
        int64 left = lo;

        // Find the rightmost integer with L(y) < best.
        lo = pivot;
        hi = limit;
        while (lo < hi) {
            int64 mid = lo + (hi - lo + 1) / 2;
            if (continuous_less(mid, best, A, B, S)) {
                lo = mid;
            } else {
                hi = mid - 1;
            }
        }
        int64 right = lo;

        // Scan constant blocks of F(y).
        int64 y = left;
        while (y <= right) {
            int64 val = evaluate(y, A, B, S);
            if (val < best) {
                best = val;
                if (best == lower_bound) break;
            }

            int64 x = S / y;              // floor(S/y)
            int64 v = ceil_div(B, y);     // ceil(B/y)

            // Largest y' with floor(S/y') == x.
            int64 max_by_floor = S / x;

            // Largest y' with ceil(B/y') == v.
            int64 max_by_ceil;
            if (v <= 1) {
                max_by_ceil = right;
            } else {
                max_by_ceil = ceil_div(B, v - 1) - 1;
            }

            int64 block_end = min(right, min(max_by_floor, max_by_ceil));
            if (block_end < y) block_end = y;

            y = block_end + 1;
        }

        // Total pieces = best, total cuts = best - 2.
        cout << best - 2 << '\n';
    }

    return 0;
}

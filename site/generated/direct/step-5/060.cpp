#include <bits/stdc++.h>
using namespace std;

using int64 = long long;
using i128 = __int128_t;

static constexpr int64 INF = 4000000000000000000LL;

static int64 ceilDiv(int64 a, int64 b) {
    return a / b + (a % b != 0);
}

static int64 isqrt128(i128 n) {
    long double x = sqrtl((long double)n);
    unsigned long long r = (unsigned long long)x;

    while ((i128)(r + 1) * (r + 1) <= n) ++r;
    while ((i128)r * r > n) --r;
    return (int64)r;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int t;
    cin >> t;

    while (t--) {
        int64 h, w, s;
        cin >> h >> w >> s;

        if ((i128)h * w <= s) {
            cout << 0 << '\n';
            continue;
        }

        // Use the orientation h >= w.
        if (h < w) swap(h, w);

        // In this case horizontal strips of height at most s are optimal.
        if ((i128)h >= (i128)w * s) {
            cout << ceilDiv(h, s) + w - 2 << '\n';
            continue;
        }

        const int64 Q = isqrt128(s);  // floor(sqrt(s))
        const i128 R = (i128)h * w;

        // Lower bound for F = a + b:
        // F >= 2*sqrt(h*w/s).
        const i128 fourR = 4 * R;
        const i128 C = (fourR + s - 1) / s;
        const int64 lowerBound = isqrt128(C);

        auto evalA = [&](int64 a) -> int64 {
            if (a < 1 || a > h) return INF;
            int64 x = ceilDiv(h, a);  // maximum row height
            if (x > s) return INF;
            int64 q = s / x;         // maximum column width
            int64 b = ceilDiv(w, q);
            return a + b;
        };

        auto evalQ = [&](int64 q) -> int64 {
            if (q < 1 || q > s) return INF;
            int64 x = s / q;
            int64 a = ceilDiv(h, x);
            int64 b = ceilDiv(w, q);
            return a + b;
        };

        int64 best = INF;

        // Candidates near the continuous optimum in terms of row count.
        long double a0 = sqrtl((long double)R / (long double)s);
        int64 af = (int64)a0;
        af = max<int64>(1, min<int64>(h, af));

        // Candidates near the continuous optimum in terms of q.
        long double q0 = sqrtl((long double)w * (long double)s /
                               (long double)h);
        int64 qf = (int64)q0;
        qf = max<int64>(1, min<int64>(Q, qf));

        for (int d = -2; d <= 2; ++d) {
            int64 a = af + d;
            if (1 <= a && a <= h) best = min(best, evalA(a));

            int64 q = qf + d;
            if (1 <= q && q <= Q) best = min(best, evalQ(q));
        }

        best = min({
            best,
            evalA(1),
            evalA(h),
            evalQ(1),
            evalQ(Q),
            ceilDiv(h, Q) + ceilDiv(w, Q)
        });

        if (best == lowerBound) {
            cout << best - 2 << '\n';
            continue;
        }

        // Search only for solutions strictly better than the current best.
        const int64 K = best - 1;
        if (K < lowerBound) {
            cout << best - 2 << '\n';
            continue;
        }

        // Interval 1:
        // q <= floor(sqrt(s)) and h*q/s + w/q <= K.
        bool hasQ = false;
        int64 ql = 1, qr = 0;

        {
            const i128 Ks = (i128)K * s;
            const i128 ws = (i128)w * s;

            auto predQ = [&](int64 q) -> bool {
                i128 D = Ks - (i128)h * q;
                if (D < 0) return false;
                // D*q >= ws, written without overflow.
                return D >= (ws + q - 1) / q;
            };

            i128 vv = Ks / (2 * (i128)h);
            if (vv < 1) vv = 1;
            if (vv > Q) vv = Q;
            int64 v = (int64)vv;

            int64 truePoint = -1;
            array<int64, 4> candidates = {
                v, min(Q, v + 1), 1, Q
            };
            for (int64 q : candidates) {
                if (predQ(q)) {
                    truePoint = q;
                    break;
                }
            }

            if (truePoint != -1) {
                if (predQ(1)) {
                    ql = 1;
                } else {
                    int64 lo = 1, hi = truePoint;
                    while (lo < hi) {
                        int64 mid = lo + (hi - lo) / 2;
                        if (predQ(mid)) hi = mid;
                        else lo = mid + 1;
                    }
                    ql = lo;
                }

                if (predQ(Q)) {
                    qr = Q;
                } else {
                    int64 lo = truePoint, hi = Q;
                    while (lo < hi) {
                        int64 mid = lo + (hi - lo + 1) / 2;
                        if (predQ(mid)) lo = mid;
                        else hi = mid - 1;
                    }
                    qr = lo;
                }

                hasQ = (ql <= qr);
            }
        }

        // Interval 2:
        // a + b <= K implies a*(K-a) >= ceil(h*w/s).
        bool hasA = false;
        int64 al = 1, ar = 0;

        {
            const int64 upper = min(K - 1, h);
            const i128 P = (R + s - 1) / s;  // ceil(h*w/s)

            auto predA = [&](int64 a) -> bool {
                return (i128)a * (K - a) >= P;
            };

            if (upper >= 1) {
                int64 v = K / 2;
                v = max<int64>(1, min<int64>(upper, v));

                int64 truePoint = -1;
                array<int64, 4> candidates = {
                    v, min(upper, v + 1), 1, upper
                };
                for (int64 a : candidates) {
                    if (predA(a)) {
                        truePoint = a;
                        break;
                    }
                }

                if (truePoint != -1) {
                    if (predA(1)) {
                        al = 1;
                    } else {
                        int64 lo = 1, hi = truePoint;
                        while (lo < hi) {
                            int64 mid = lo + (hi - lo) / 2;
                            if (predA(mid)) hi = mid;
                            else lo = mid + 1;
                        }
                        al = lo;
                    }

                    if (predA(upper)) {
                        ar = upper;
                    } else {
                        int64 lo = truePoint, hi = upper;
                        while (lo < hi) {
                            int64 mid = lo + (hi - lo + 1) / 2;
                            if (predA(mid)) lo = mid;
                            else hi = mid - 1;
                        }
                        ar = lo;
                    }

                    hasA = (al <= ar);
                }
            }
        }

        // Enumerate the smaller candidate interval.
        if (hasQ && (!hasA || (qr - ql) <= (ar - al))) {
            for (int64 q = ql; q <= qr; ++q) {
                best = min(best, evalQ(q));
                if (best == lowerBound) break;
            }
        } else if (hasA) {
            for (int64 a = al; a <= ar; ++a) {
                best = min(best, evalA(a));
                if (best == lowerBound) break;
            }
        }

        cout << best - 2 << '\n';
    }

    return 0;
}

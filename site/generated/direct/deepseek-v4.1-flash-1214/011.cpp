#include <bits/stdc++.h>
using namespace std;

using u64 = unsigned long long;
using u128 = __uint128_t;

static string toString(u128 x) {
    if (x == 0) return "0";
    string s;
    while (x > 0) {
        s.push_back(char('0' + x % 10));
        x /= 10;
    }
    reverse(s.begin(), s.end());
    return s;
}

struct Solver {
    u64 n, k, a, b;
    u128 totalPairs;
    u128 maxValue;

    // Minimum value in row d: pair (i = 1, j = 1 + d)
    u128 minValue(u64 d) const {
        return (u128)a * d * d + (u128)(2ULL * a + 2ULL * b) * d;
    }

    // Maximum value in row d: pair (i = n - d, j = n)
    u128 maxRowValue(u64 d) const {
        u128 inside = (u128)a * ((u128)2 * n - d) + (u128)2 * b;
        return (u128)d * inside;
    }

    // Largest d in [0, n-1] with minValue(d) <= X
    u64 findDmax(u128 X) const {
        u64 lo = 0, hi = n - 1;
        while (lo < hi) {
            u64 mid = lo + (hi - lo + 1) / 2;
            if (minValue(mid) <= X) lo = mid;
            else hi = mid - 1;
        }
        return lo;
    }

    // Largest d in [0, n-1] with maxRowValue(d) <= X
    u64 findSmax(u128 X) const {
        u64 lo = 0, hi = n - 1;
        while (lo < hi) {
            u64 mid = lo + (hi - lo + 1) / 2;
            if (maxRowValue(mid) <= X) lo = mid;
            else hi = mid - 1;
        }
        return lo;
    }

    // Smallest d in [1, n-1] with maxRowValue(d) >= X.
    // Returns n if none exists.
    u64 findP(u128 X) const {
        if (maxRowValue(n - 1) < X) return n;
        u64 lo = 1, hi = n - 1;
        while (lo < hi) {
            u64 mid = lo + (hi - lo) / 2;
            if (maxRowValue(mid) >= X) hi = mid;
            else lo = mid + 1;
        }
        return lo;
    }

    struct CountResult {
        u128 count = 0;
        u64 S = 0, D = 0;
        vector<u64> T;
    };

    // Exact count of pairs with N <= X.
    CountResult countExact(u128 X, bool storeT) const {
        CountResult res;
        res.S = findSmax(X);
        res.D = findDmax(X);

        u64 S = res.S, D = res.D;

        // Saturated rows: all n-d values are <= X
        u128 count = (u128)S * n - (u128)S * (S + 1) / 2;

        u64 len = (D > S ? D - S : 0);
        if (storeT && len > 0) {
            res.T.reserve((size_t)len);
        }

        if (S < D) {
            u64 d = S + 1;
            u128 term = (u128)a * d * d + (u128)2 * b * d;
            u64 den = 2ULL * a * d;

            for (; d <= D; ++d) {
                u128 num = X - term;
                // T_d = floor((X - a*d^2 - 2*b*d) / (2*a*d))
                u64 t = (u64)(num / (u128)den);
                count += (u128)t;
                if (storeT) res.T.push_back(t);

                if (d < D) {
                    term += (u128)a * ((u128)2 * d + 1) + (u128)2 * b;
                    den += 2ULL * a;
                }
            }
        }

        res.count = count;
        return res;
    }

    static long double harmonic(u64 N) {
        if (N == 0) return 0.0L;
        if (N < 100) {
            long double s = 0.0L;
            for (u64 i = 1; i <= N; ++i) s += 1.0L / (long double)i;
            return s;
        }
        long double x = (long double)N;
        static const long double gamma =
            0.577215664901532860606512090082402431L;
        long double x2 = x * x;
        return logl(x) + gamma + 0.5L / x - 1.0L / (12.0L * x2)
               + 1.0L / (120.0L * x2 * x2);
    }

    // Continuous approximation to the exact count, corrected by half of
    // the number of unsaturated rows.
    long double continuousF(long double X) const {
        // D: largest d with (a*d^2 + (2a+2b)*d) <= X
        u64 lo = 0, hi = n - 1;
        while (lo < hi) {
            u64 mid = lo + (hi - lo + 1) / 2;
            long double val =
                (long double)a * (long double)mid * (long double)mid
                + (long double)(2ULL * a + 2ULL * b) * (long double)mid;
            if (val <= X) lo = mid;
            else hi = mid - 1;
        }
        u64 D = lo;
        if (D == 0) return 0.0L;

        // S: largest d with d * (a*(2n-d) + 2b) <= X
        lo = 0;
        hi = n - 1;
        while (lo < hi) {
            u64 mid = lo + (hi - lo + 1) / 2;
            long double val =
                (long double)mid *
                ((long double)a * (2.0L * (long double)n - (long double)mid)
                 + (long double)(2ULL * b));
            if (val <= X) lo = mid;
            else hi = mid - 1;
        }
        u64 S = lo;
        if (S > D) S = D;

        long double sat =
            (long double)S * (long double)n
            - (long double)S * ((long double)S + 1.0L) / 2.0L;

        u64 mInt = D - S;
        if (mInt == 0) return sat;

        long double m = (long double)mInt;
        long double hdiff = harmonic(D) - harmonic(S);
        long double sumD =
            m * ((long double)D + (long double)S + 1.0L) / 4.0L;

        long double cnt =
            sat
            + (X / (2.0L * (long double)a)) * hdiff
            - sumD
            - ((long double)b / (long double)a) * m;

        return cnt - m / 2.0L;
    }

    u128 toU128(long double x) const {
        if (!(x > 0.0L)) return 0;
        if (x >= (long double)maxValue) return maxValue;
        return (u128)x;
    }

    // Returns X where continuousF(X) first reaches target.
    u128 findRootContinuous(long double target) const {
        if (target <= 0.0L) return 0;
        if (target > (long double)totalPairs) return maxValue;

        long double lo = 0.0L;
        long double hi = (long double)maxValue;

        for (int it = 0; it < 120; ++it) {
            long double mid = (lo + hi) * 0.5L;
            if (mid == lo || mid == hi) break;
            if (continuousF(mid) >= target) hi = mid;
            else lo = mid;
        }
        return toU128(hi);
    }

    template<class OffT>
    bool collectAndSelect(u128 base, u128 R, bool fromUpper,
                          u64 rank, u64 S0, u64 D0,
                          const vector<u64>& storedT, u128& answer) const {
        u64 P = findP(base);
        if (P >= n) return false;

        u64 endD;
        if (fromUpper) {
            endD = D0;
        } else {
            endD = findDmax(R);
        }
        if (P > endD) return false;

        vector<OffT> cand;

        u128 est = (u128)rank + (u128)(D0 - S0) + 1000;
        size_t cap = (sizeof(OffT) == 8 ? 25000000ULL : 8000000ULL);
        size_t reserveN = (est > (u128)cap ? cap : (size_t)est);
        cand.reserve(reserveN);

        for (u64 d = P; d <= endD; ++d) {
            u64 T0 = 0;
            if (d <= S0) {
                T0 = n - d;
            } else if (d <= D0) {
                T0 = storedT[(size_t)(d - S0 - 1)];
            }

            u128 step = (u128)2 * a * d;

            if (fromUpper) {
                if (T0 == 0) continue;

                u64 i = T0;
                u128 inside = (u128)2 * a * i + (u128)a * d + (u128)2 * b;
                u128 val = (u128)d * inside;

                while (true) {
                    if (val < base) break;
                    cand.push_back((OffT)(val - base));
                    if (i == 1) break;
                    --i;
                    val -= step;
                }
            } else {
                // Need the first value strictly greater than X0 = base - 1.
                u64 i = T0 + 1;
                u64 maxI = n - d;
                if (i > maxI) continue;

                u128 inside = (u128)2 * a * i + (u128)a * d + (u128)2 * b;
                u128 val = (u128)d * inside;

                while (i <= maxI && val <= R) {
                    if (val >= base) {
                        cand.push_back((OffT)(val - base));
                    }
                    ++i;
                    val += step;
                }
            }
        }

        if ((u128)cand.size() < (u128)rank) return false;

        if (fromUpper) {
            // rank-th largest
            nth_element(cand.begin(), cand.begin() + (size_t)(rank - 1),
                        cand.end(),
                        [](const OffT& x, const OffT& y) { return x > y; });
        } else {
            // rank-th smallest
            nth_element(cand.begin(), cand.begin() + (size_t)(rank - 1),
                        cand.end());
        }

        answer = base + (u128)cand[(size_t)(rank - 1)];
        return true;
    }

    u128 solve() {
        totalPairs = (u128)n * (n - 1) / 2;
        maxValue = maxRowValue(n - 1);

        // Smallest value
        if (k == 1) {
            return minValue(1);
        }

        // Largest value
        if ((u128)k == totalPairs) {
            return maxValue;
        }

        u128 Xcur = findRootContinuous((long double)k);
        u128 low = 0;
        u128 high = maxValue;

        CountResult best;
        bool have = false;
        bool storeMode = true;

        for (int it = 0; it < 12; ++it) {
            CountResult res = countExact(Xcur, storeMode);

            if (res.count >= (u128)k) {
                if (Xcur < high) high = Xcur;
            } else {
                if (Xcur > low) low = Xcur;
            }

            u64 m = res.D - res.S;
            u128 diff = (res.count > (u128)k
                         ? res.count - (u128)k
                         : (u128)k - res.count);
            u128 limit = (u128)m + 2000;

            if (diff <= limit) {
                if (!storeMode) {
                    res = countExact(Xcur, true);
                }
                best = std::move(res);
                have = true;
                break;
            }

            long double delta =
                (long double)k - (long double)res.count;

            u128 newX = 0;
            bool ok = false;

            if (res.D > res.S) {
                long double dens =
                    (harmonic(res.D) - harmonic(res.S))
                    / (2.0L * (long double)a);

                if (dens > 1e-40L) {
                    long double nx =
                        (long double)Xcur + delta / dens;
                    if (nx >= 0.0L && nx <= (long double)maxValue) {
                        newX = toU128(nx);
                        ok = true;
                    }
                }
            }

            if (ok) {
                if (res.count >= (u128)k)
                    ok = (newX < Xcur && newX > low);
                else
                    ok = (newX > Xcur && newX < high);
            }

            if (!ok) {
                newX = findRootContinuous((long double)k + delta);
                if (res.count >= (u128)k)
                    ok = (newX < Xcur && newX > low);
                else
                    ok = (newX > Xcur && newX < high);
            }

            if (!ok) {
                if (low < high) {
                    newX = (low + high) / 2;
                    ok = (newX != Xcur);
                }
            }

            if (!ok) break;

            Xcur = newX;
            storeMode = false;

            (void)it;
        }

        if (!have) {
            best = countExact(Xcur, true);
        }

        u128 C0 = best.count;
        u64 S0 = best.S;
        u64 D0 = best.D;
        vector<u64> storedT = std::move(best.T);
        u64 m0 = D0 - S0;

        u128 answer = 0;
        bool done = false;

        if (C0 >= (u128)k) {
            // The answer is the r-th largest value <= Xcur.
            u64 r = (u64)(C0 - (u128)k + 1);

            long double safety = (long double)m0 / 2.0L + 20.0L;

            for (int attempt = 0; attempt < 14 && !done; ++attempt) {
                // We want C(L-1) <= k-1.
                long double target =
                    (long double)k - 1.0L - safety;

                u128 y = findRootContinuous(target);
                u128 yAdj = (y > 2 ? y - 2 : 0);
                u128 L = yAdj + 1;
                if (L > Xcur) L = Xcur;
                if (L == 0) L = 1;

                u128 width = (Xcur >= L ? Xcur - L : 0);
                bool ok;
                if (width <= (u128)ULLONG_MAX) {
                    ok = collectAndSelect<u64>(
                        L, Xcur, true, r, S0, D0, storedT, answer);
                } else {
                    ok = collectAndSelect<u128>(
                        L, Xcur, true, r, S0, D0, storedT, answer);
                }

                if (ok) {
                    done = true;
                    break;
                }

                safety = safety * 2.0L + (long double)r + 100.0L;
            }

            if (!done) {
                // Final guaranteed fallback.
                u128 L = 1;
                u128 width = Xcur - 1;
                if (width <= (u128)ULLONG_MAX)
                    collectAndSelect<u64>(
                        L, Xcur, true, r, S0, D0, storedT, answer);
                else
                    collectAndSelect<u128>(
                        L, Xcur, true, r, S0, D0, storedT, answer);
            }
        } else {
            // The answer is the r-th smallest value > Xcur.
            u64 r = (u64)((u128)k - C0);
            u128 base = Xcur + 1;

            long double safety = (long double)m0 / 2.0L + 20.0L;

            for (int attempt = 0; attempt < 14 && !done; ++attempt) {
                // We want C(R) >= k.
                long double target =
                    (long double)k + safety;

                u128 R = findRootContinuous(target);
                R += 2;
                if (R > maxValue) R = maxValue;
                if (R < base) R = base;

                u128 width = R - base;
                bool ok;
                if (width <= (u128)ULLONG_MAX) {
                    ok = collectAndSelect<u64>(
                        base, R, false, r, S0, D0, storedT, answer);
                } else {
                    ok = collectAndSelect<u128>(
                        base, R, false, r, S0, D0, storedT, answer);
                }

                if (ok) {
                    done = true;
                    break;
                }

                safety = safety * 2.0L + (long double)r + 100.0L;
            }

            if (!done) {
                u128 R = maxValue;
                u128 width = R - base;
                if (width <= (u128)ULLONG_MAX)
                    collectAndSelect<u64>(
                        base, R, false, r, S0, D0, storedT, answer);
                else
                    collectAndSelect<u128>(
                        base, R, false, r, S0, D0, storedT, answer);
            }
        }

        return answer;
    }

    void output() {
        u128 N = solve();

        u64 rem = (u64)(N % (u128)a);
        u64 g = std::gcd(rem, a);

        u128 p = N / (u128)g;
        u64 q = a / g;

        cout << toString(p) << ' ' << q << '\n';
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    Solver solver;
    cin >> solver.n >> solver.k >> solver.a >> solver.b;
    solver.output();

    return 0;
}

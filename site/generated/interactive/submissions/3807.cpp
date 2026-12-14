#include <bits/stdc++.h>
using namespace std;

using int64 = long long;
using i128 = __int128_t;

static int64 queryRange(int64 l, int64 r) {
    cout << "? " << l << ' ' << r << '\n' << flush;
    int64 x;
    cin >> x;
    if (x < 0) exit(0);
    return x;
}

static i128 tri(int64 x) {
    return (i128)x * (x - 1) / 2;
}

static int64 isqrt128(i128 x) {
    if (x <= 0) return 0;
    long double d = sqrt((long double)x);
    int64 r = (int64)d;
    while ((i128)(r + 1) * (r + 1) <= x) ++r;
    while ((i128)r * r > x) --r;
    return r;
}

// Largest t >= 1 such that T(t) <= v.
static int64 triInv(int64 v) {
    if (v <= 0) return 1;
    i128 disc = 1 + (i128)8 * v;
    int64 s = isqrt128(disc);
    int64 t = (1 + s) / 2;
    if (t < 1) t = 1;
    while (tri(t + 1) <= (i128)v) ++t;
    while (t > 1 && tri(t) > (i128)v) --t;
    return t;
}

// Smallest t >= 1 such that T(t) >= v.
static int64 triCeil(int64 v) {
    if (v <= 0) return 1;
    int64 t = triInv(v);
    if (tri(t) < (i128)v) ++t;
    return t;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int64 n;
    cin >> n;

    // Total number of inversions.
    int64 S = queryRange(1, n);

    // Any valid configuration has i >= 1 and i + 1 <= n - 2.
    // Also use S to get a safe lower bound on p + q.
    int64 r = triCeil(S - 1);
    int64 lo = 1;                      // prefix [1, lo] has zero inversions
    int64 hi = min(n - 2, n - r);      // prefix [1, hi] has positive inversions

    // Find the smallest x with f(1, x) > 0. It equals i + 1.
    while (hi - lo > 1) {
        int64 mid = lo + (hi - lo) / 2;
        int64 v = queryRange(1, mid);

        if (v == 0) {
            lo = mid;
            continue;
        }

        // Positive answer: the threshold i+1 is at most mid.
        hi = min(hi, mid);

        if (v < S) {
            int64 t = triInv(v);
            if (tri(t) == (i128)v) {
                // Either mid is inside the first block (i = mid-t+1),
                // or inside the second block with T(p)+T(y)=T(t).
                // In both cases i is in [mid-2t+1, mid-t+1].
                lo = max(lo, max<int64>(1, mid - 2 * t + 1));
                hi = min(hi, mid - t + 2);
            } else {
                // Must be inside the second block, with T(p)+T(y)=v
                // and p+y > t, where T(t)<v<T(t+1).
                int64 p0 = t;
                lo = max(lo, max<int64>(1, mid - 2 * p0 + 1));
                hi = min(hi, mid - p0);
            }
        }
    }

    int64 i = hi - 1;
    int64 M = n - i + 1; // available positions from i through n

    // Largest P with T(P) <= S. Necessarily p <= P < p+q.
    int64 P = triInv(S);

    int64 p = -1;

    // If the entire possible range of p is small, check whether it is forced.
    const int64 SMALL_LIMIT = 200000;
    int64 maxPossibleP = min(P, M - 2);
    if (maxPossibleP <= SMALL_LIMIT) {
        vector<int64> candidates;
        for (int64 cp = 2; cp <= maxPossibleP; ++cp) {
            i128 rem = (i128)S - tri(cp);
            if (rem < 1) continue;
            int64 cq = triInv((int64)rem);
            if (cq < 2 || tri(cq) != rem) continue;
            if (cp + cq > M) continue;

            bool seen = false;
            for (int64 x : candidates) {
                if (x == cp) {
                    seen = true;
                    break;
                }
            }
            if (!seen) {
                candidates.push_back(cp);
                if (candidates.size() >= 2) break;
            }
        }
        if (candidates.size() == 1) p = candidates[0];
    }

    if (p == -1) {
        // Query length P from i. It is always valid since P < p+q <= M.
        int64 v = queryRange(i, i + P - 1);

        if (v == (int64)tri(P)) {
            p = P;
        } else {
            // The interval ends inside the second block.
            // If y = P - p, then p + y = P and T(p) + T(y) = v.
            i128 product = tri(P) - (i128)v;
            i128 disc = (i128)P * P - 4 * product;
            int64 root = isqrt128(disc);

            vector<int64> cand;

            auto addCandidate = [&](int64 cp) {
                if (cp < 2) return;
                int64 cy = P - cp;
                if (cy < 1) return;

                i128 rem = (i128)S - tri(cp);
                if (rem < 0) return;

                int64 cq = triInv((int64)rem);
                if (cq < 2 || tri(cq) != rem) return;

                // Current query ends strictly before the end of the second block.
                if (cy >= cq) return;
                if (cp + cq > M) return;

                for (int64 x : cand) {
                    if (x == cp) return;
                }
                cand.push_back(cp);
            };

            if ((i128)root * root == disc && ((P - root) & 1LL) == 0) {
                int64 r1 = (P - root) / 2;
                int64 r2 = (P + root) / 2;
                addCandidate(r1);
                addCandidate(r2);
            }

            if (cand.size() == 1) {
                p = cand[0];
            } else if (cand.size() >= 2) {
                int64 a = cand[0];
                int64 b = cand[1];
                int64 larger = max(a, b);

                int64 v2 = queryRange(i, i + larger - 1);
                if (v2 == (int64)tri(larger)) {
                    p = larger;
                } else {
                    p = min(a, b);
                }
            }
        }
    }

    // Recover q from T(q) = S - T(p).
    i128 remQ = (i128)S - tri(p);
    int64 q = triInv((int64)remQ);

    int64 j = i + p;
    int64 k = j + q - 1;

    cout << "! " << i << ' ' << j << ' ' << k << '\n' << flush;
    return 0;
}

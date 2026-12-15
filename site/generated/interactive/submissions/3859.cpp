#include <bits/stdc++.h>
using namespace std;

static const long double LBOX = 100000.0L;

long double readLength() {
    long double v;
    if (scanf("%Lf", &v) != 1) {
        exit(0);
    }
    return v;
}

long double doQuery(long long x1, long long y1, long long x2, long long y2) {
    printf("query %lld %lld %lld %lld\n", x1, y1, x2, y2);
    fflush(stdout);
    return readLength();
}

int main() {
    // Horizontal scan lines: y = 199*k, k = 1..502.
    // They cover every possible integer center y in [100, 99900]
    // for the worst case r = 100.  Order from the middle outwards,
    // which is good for larger radii too.
    vector<long long> ys;
    ys.reserve(502);
    for (int k = 1; k <= 502; ++k) {
        ys.push_back(199LL * k);
    }
    sort(ys.begin(), ys.end(), [](long long a, long long b) {
        long long da = llabs(a - 50000LL);
        long long db = llabs(b - 50000LL);
        if (da != db) return da < db;
        return a < b;
    });

    long long hitY = -1;
    long double hitLen = 0;
    vector<long long> missed;
    for (long long y : ys) {
        long double len = doQuery(0, y, 100000, y);
        if (len > 10.0L) {
            hitY = y;
            hitLen = len;
            break;
        }
        missed.push_back(y);
    }
    // The covering argument guarantees a positive hit.
    if (hitY == -1) {
        // Should never happen for valid input.
        return 0;
    }

    // A = r^2 - (cy - hitY)^2 is an exact integer.
    long long A1 = llroundl((hitLen / 2.0L) * (hitLen / 2.0L));

    // Try to determine (cy, r) uniquely from A1 and the missed lines.
    vector<pair<long long,long long>> cand; // (cy, r)
    {
        for (long long u = 1; u * u <= A1; ++u) {
            if (A1 % u != 0) continue;
            long long v = A1 / u;
            if (((u + v) & 1LL) != 0) continue;
            long long rr = (u + v) / 2;
            long long ad = (v - u) / 2;
            if (rr < 100 || rr > 50000) continue;
            for (int sgn = 0; sgn < (ad == 0 ? 1 : 2); ++sgn) {
                long long d = (sgn == 0 ? ad : -ad);
                long long cyy = hitY + d;
                if (rr > cyy || cyy > 100000LL - rr) continue;
                bool ok = true;
                for (long long yp : missed) {
                    if (llabs(cyy - yp) < rr) { ok = false; break; }
                }
                if (ok) {
                    bool dup = false;
                    for (auto &pr : cand) {
                        if (pr.first == cyy && pr.second == rr) { dup = true; break; }
                    }
                    if (!dup) cand.push_back({cyy, rr});
                }
            }
        }
    }

    long long cy, r;
    if (cand.size() == 1) {
        cy = cand[0].first;
        r = cand[0].second;
    } else {
        // Query the neighboring horizontal line hitY + 1.
        long double len2 = doQuery(0, hitY + 1, 100000, hitY + 1);
        if (len2 > 10.0L) {
            long long A2 = llroundl((len2 / 2.0L) * (len2 / 2.0L));
            // A2 = A1 + 2*d1 - 1, where d1 = cy - hitY.
            long long d1 = (A2 - A1 + 1) / 2;
            cy = hitY + d1;
            long long r2 = A1 + d1 * d1;
            r = llroundl(sqrtl((long double)r2));
            while (r * r < r2) ++r;
            while (r * r > r2) --r;
        } else {
            // hitY + 1 is tangent, so cy - (hitY + 1) = -r.
            r = (A1 + 1) / 2;
            cy = hitY + 1 - r;
        }
    }

    // Find cx.
    long long cx;
    if (2 * r == 100000LL) {
        cx = 50000;
    } else {
        // Tilted line through (0, y1t) and (100000, y2t), lying above the
        // center line with offsets about r/2 and r.
        long long u0 = r / 2;
        long long u1 = r;
        long long y1t = cy + u0;
        long long y2t = cy + u1;
        long double len3 = doQuery(0, y1t, 100000, y2t);

        long double m = (long double)(y2t - y1t) / LBOX;
        long double half = len3 / 2.0L;
        long double d2 = (long double)r * (long double)r - half * half;
        if (d2 < 0) d2 = 0;
        long double d = sqrtl(d2);
        // Perpendicular distance d = (u0 + m * cx) / sqrt(1 + m^2).
        long double u = d * sqrtl(1.0L + m * m);
        long double cxReal = (u - (long double)u0) / m;
        cx = llroundl(cxReal);
        if (cx < r) cx = r;
        if (cx > 100000LL - r) cx = 100000LL - r;
    }

    printf("answer %lld %lld %lld\n", cx, cy, r);
    fflush(stdout);
    return 0;
}

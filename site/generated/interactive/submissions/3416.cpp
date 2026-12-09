#include <bits/stdc++.h>

using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    constexpr long long BOX = 100000;

    auto ask = [&](long long x1, long long y1, long long x2, long long y2) -> long double {
        cout << "query " << x1 << ' ' << y1 << ' ' << x2 << ' ' << y2 << '\n';
        cout.flush();
        long double res;
        if (!(cin >> res) || res < -0.5L) {
            exit(0);
        }
        return res;
    };

    // 502 evenly spaced horizontal lines covering every integer y0 in [100, 99900]
    // with distance at most 99 from the nearest line.
    constexpr int N = 502;
    vector<long long> ys(N);
    for (int i = 0; i < N; ++i) {
        ys[i] = 199 + (static_cast<long long>(i) * 99602 + 250) / 501;
    }

    // Query in largest-gap-first (dyadic) order to hit large/medium disks immediately.
    struct Interval {
        int l, r;
        bool operator<(const Interval& other) const {
            int len1 = r - l;
            int len2 = other.r - other.l;
            if (len1 != len2) return len1 < len2;
            return l > other.l;
        }
    };

    priority_queue<Interval> pq;
    pq.push({0, N - 1});

    long long y1 = -1;
    long double L1 = 0.0L;

    while (!pq.empty()) {
        auto [l, r] = pq.top();
        pq.pop();
        int m = l + (r - l) / 2;
        long double len = ask(0, ys[m], BOX, ys[m]);
        if (len > 1.0L) {
            y1 = ys[m];
            L1 = len;
            break;
        }
        if (l <= m - 1) pq.push({l, m - 1});
        if (m + 1 <= r) pq.push({m + 1, r});
    }

    if (y1 == -1) {
        return 0;
    }

    // Determine exact y0 and r using one adjacent horizontal line y2 = y1 + 1.
    long long y2 = y1 + 1;
    long double L2 = ask(0, y2, BOX, y2);

    long long y0 = 0;
    long long r = 0;

    if (L2 > 1.0L) {
        long double y0_est = static_cast<long double>(y1) + 0.5L + (L2 * L2 - L1 * L1) / 8.0L;
        y0 = llround(y0_est);
        long double dy = static_cast<long double>(y0 - y1);
        long double r_est = sqrt(dy * dy + (L1 * L1) / 4.0L);
        r = llround(r_est);
    } else {
        // y1 hit and y1 + 1 missed => y1 + 1 = y0 + r, so y1 - y0 = r - 1.
        long double r_est = ((L1 * L1) / 4.0L + 1.0L) / 2.0L;
        r = llround(r_est);
        y0 = y1 + 1 - r;
    }

    r = clamp(r, 100LL, 50000LL);
    y0 = clamp(y0, r, BOX - r);

    // Determine exact x0 using at most one slanted line segment.
    long long x0 = 50000;
    if (r < 50000) {
        constexpr long double PHI_INV = 0.61803398874989484820L;
        long long c = llround(PHI_INV * static_cast<long double>(r));
        c = clamp(c, 1LL, r - 1);

        long double L3 = ask(0, y0 + c, BOX, y0 + r);
        long double dy = static_cast<long double>(r - c);
        long double W = static_cast<long double>(BOX);
        long double rad_sq = static_cast<long double>(r) * static_cast<long double>(r);
        long double d_sq = rad_sq - (L3 * L3) / 4.0L;
        long double d = sqrt(max(0.0L, d_sq));
        long double x0_est = (d * hypot(W, dy) - W * static_cast<long double>(c)) / dy;
        x0 = llround(x0_est);
        x0 = clamp(x0, r, BOX - r);
    }

    cout << "answer " << x0 << ' ' << y0 << ' ' << r << '\n';
    cout.flush();
    return 0;
}

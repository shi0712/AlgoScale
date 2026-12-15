#include <bits/stdc++.h>
using namespace std;

using i128 = __int128_t;
using u128 = __uint128_t;

struct Point {
    long long x, y;
    bool operator<(const Point& o) const {
        if (x != o.x) return x < o.x;
        return y < o.y;
    }
    bool operator==(const Point& o) const { return x == o.x && y == o.y; }
};

static long long cross(const Point& a, const Point& b, const Point& c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

static long long signed_area2(const vector<Point>& p) {
    long long s = 0;
    int n = (int)p.size();
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n;
        s += p[i].x * p[j].y - p[i].y * p[j].x;
    }
    return s;
}

static inline i128 abs128(i128 x) { return x < 0 ? -x : x; }
static i128 gcd128(i128 a, i128 b) {
    a = abs128(a); b = abs128(b);
    while (b != 0) { i128 r = a % b; a = b; b = r; }
    return a;
}

// -------- 256-bit unsigned product comparison for 128-bit values --------
struct U256 {
    uint64_t w[4];
};
static U256 mul128(u128 a, u128 b) {
    uint64_t A[2] = { (uint64_t)a, (uint64_t)(a >> 64) };
    uint64_t B[2] = { (uint64_t)b, (uint64_t)(b >> 64) };
    U256 r{};
    r.w[0] = r.w[1] = r.w[2] = r.w[3] = 0;
    for (int i = 0; i < 2; i++) {
        u128 carry = 0;
        for (int j = 0; j < 2; j++) {
            u128 cur = (u128)A[i] * B[j] + r.w[i+j] + carry;
            r.w[i+j] = (uint64_t)cur;
            carry = cur >> 64;
        }
        int k = i + 2;
        while (carry && k < 4) {
            u128 cur = (u128)r.w[k] + (uint64_t)carry;
            r.w[k] = (uint64_t)cur;
            carry = cur >> 64;
            k++;
        }
    }
    return r;
}
static int cmp256(const U256& a, const U256& b) {
    for (int i = 3; i >= 0; i--) {
        if (a.w[i] != b.w[i]) return a.w[i] < b.w[i] ? -1 : 1;
    }
    return 0;
}
// compare a.n/a.d vs b.n/b.d, all nonnegative
static int cmpRat128(i128 an, i128 ad, i128 bn, i128 bd) {
    U256 l = mul128((u128)an, (u128)bd);
    U256 r = mul128((u128)bn, (u128)ad);
    return cmp256(l, r);
}

// -------- Exact rational for small n (__int128) --------
struct R128 {
    i128 n, d; // d > 0, reduced, n >= 0
    R128() : n(0), d(1) {}
    R128(i128 nn, i128 dd) { set(nn, dd); }
    void set(i128 nn, i128 dd) {
        if (dd < 0) { nn = -nn; dd = -dd; }
        if (nn == 0) { n = 0; d = 1; return; }
        i128 g = gcd128(nn, dd);
        n = nn / g; d = dd / g;
    }
};
static R128 r128Add(const R128& a, const R128& b) {
    return R128(a.n * b.d + b.n * a.d, a.d * b.d);
}
static R128 r128Sub(const R128& a, const R128& b) {
    return R128(a.n * b.d - b.n * a.d, a.d * b.d);
}
static bool r128Eq(const R128& a, const R128& b) {
    return cmpRat128(a.n, a.d, b.n, b.d) == 0;
}
static bool r128Less(const R128& a, const R128& b) {
    return cmpRat128(a.n, a.d, b.n, b.d) < 0;
}

// -------- Exact rational for one-interior (fits int64) --------
struct R64 {
    long long n, d;
    R64() : n(0), d(1) {}
    R64(long long nn, long long dd) {
        if (dd < 0) { nn = -nn; dd = -dd; }
        if (nn == 0) { n = 0; d = 1; return; }
        long long g = std::gcd(llabs(nn), dd);
        n = nn / g; d = dd / g;
    }
};
static R64 makeR64(i128 nn, i128 dd) {
    if (dd < 0) { nn = -nn; dd = -dd; }
    if (nn == 0) return R64(0, 1);
    i128 g = gcd128(nn, dd);
    nn /= g; dd /= g;
    return R64((long long)nn, (long long)dd);
}
static R64 r64Add(const R64& a, const R64& b) {
    return makeR64((i128)a.n * b.d + (i128)b.n * a.d,
                   (i128)a.d * b.d);
}
static R64 r64Sub(const R64& a, const R64& b) {
    return makeR64((i128)a.n * b.d - (i128)b.n * a.d,
                   (i128)a.d * b.d);
}
static bool r64Less(const R64& a, const R64& b) {
    return (i128)a.n * b.d < (i128)b.n * a.d;
}
static bool r64Eq(const R64& a, const R64& b) {
    return (i128)a.n * b.d == (i128)b.n * a.d;
}

// -------- Parsing --------
static i128 parseI128(const string& s) {
    int i = 0;
    bool neg = false;
    if (i < (int)s.size() && s[i] == '-') { neg = true; i++; }
    u128 v = 0;
    for (; i < (int)s.size(); i++) {
        if (s[i] >= '0' && s[i] <= '9') v = v * 10 + (unsigned)(s[i] - '0');
    }
    i128 res = (i128)v;
    return neg ? -res : res;
}

static long double pow10ld[1005];
static void initPow10() {
    pow10ld[0] = 1.0L;
    for (int i = 1; i < 1005; i++) pow10ld[i] = pow10ld[i-1] * 10.0L;
}
struct Sci {
    long double m;
    int e;
    bool neg;
};
static Sci parseSci(const string& s) {
    int i = 0, n = (int)s.size();
    bool neg = false;
    if (i < n && (s[i] == '-' || s[i] == '+')) { neg = (s[i] == '-'); i++; }
    while (i < n && s[i] == '0') i++;
    if (i == n) return {0.0L, 0, false};
    int start = i;
    int totalDigits = n - start;
    int take = min(totalDigits, 19);
    long double mant = 0.0L;
    for (int t = 0; t < take; t++) {
        mant = mant * 10.0L + (long double)(s[start + t] - '0');
    }
    return {mant, totalDigits - take, neg};
}
static long double ratioLD(const string& sr, const string& ss) {
    Sci a = parseSci(sr), b = parseSci(ss);
    if (a.m == 0.0L) return 0.0L;
    long double val = a.m / b.m;
    int diff = a.e - b.e;
    if (diff >= 0) {
        if (diff < 1005) val *= pow10ld[diff];
        else val *= 1e400L;
    } else {
        if (-diff < 1005) val /= pow10ld[-diff];
        else val /= 1e400L;
    }
    if (a.neg != b.neg) val = -val;
    return val;
}

// -------- Interaction --------
struct RawResp {
    string sr, ss;
};
static RawResp doQuery(int p, int q) {
    cout << "? " << p << " " << q << endl;
    string sr, ss;
    if (!(cin >> sr >> ss)) exit(0);
    return {sr, ss};
}

static void finish(long long area2) {
    long long a2 = llabs(area2);
    long long g = std::gcd(a2, 2LL);
    cout << "! " << (a2 / g) << " " << (2 / g) << endl;
    exit(0);
}

// -------- Geometry --------
static vector<Point> convexHull(vector<Point> v) {
    sort(v.begin(), v.end());
    v.erase(unique(v.begin(), v.end()), v.end());
    int n = (int)v.size();
    if (n <= 1) return v;
    vector<Point> lo, up;
    for (int i = 0; i < n; i++) {
        while (lo.size() >= 2 && cross(lo[lo.size()-2], lo.back(), v[i]) <= 0)
            lo.pop_back();
        lo.push_back(v[i]);
    }
    for (int i = n - 1; i >= 0; i--) {
        while (up.size() >= 2 && cross(up[up.size()-2], up.back(), v[i]) <= 0)
            up.pop_back();
        up.push_back(v[i]);
    }
    lo.pop_back();
    up.pop_back();
    lo.insert(lo.end(), up.begin(), up.end());
    return lo;
}

static bool onSegment(const Point& a, const Point& b, const Point& p) {
    if (cross(a, b, p) != 0) return false;
    return min(a.x, b.x) <= p.x && p.x <= max(a.x, b.x) &&
           min(a.y, b.y) <= p.y && p.y <= max(a.y, b.y);
}

// -------- One interior point optimizer --------
static R64 sliceEdgesR64(const vector<pair<Point,Point>>& edges, long long px, long long qx) {
    R64 ys[8];
    int cnt = 0;
    for (auto& e : edges) {
        const Point& a = e.first;
        const Point& b = e.second;
        long long ax2 = 2 * a.x, bx2 = 2 * b.x;
        long long lo = min(ax2, bx2), hi = max(ax2, bx2);
        if (!(lo < px && px < hi)) continue;
        long long dx = b.x - a.x;
        long long dy = b.y - a.y;
        i128 num = (i128)a.y * qx * dx + (i128)dy * (px - (i128)a.x * qx);
        i128 den = (i128)qx * dx;
        R64 r = makeR64(num, den);
        if (cnt < 8) ys[cnt++] = r;
    }
    if (cnt < 2) return R64(0, 1);
    sort(ys, ys + cnt, [](const R64& a, const R64& b) { return r64Less(a, b); });
    R64 res(0, 1);
    for (int i = 0; i + 1 < cnt; i += 2) {
        res = r64Add(res, r64Sub(ys[i+1], ys[i]));
    }
    return res;
}

static void solveOneInterior(const vector<Point>& pts, vector<Point> hull, Point P) {
    int h = (int)hull.size();
    if (signed_area2(hull) < 0) reverse(hull.begin(), hull.end());
    long long hullArea2 = llabs(signed_area2(hull));

    vector<long long> xs;
    xs.reserve(pts.size());
    for (auto& p : pts) xs.push_back(p.x);
    sort(xs.begin(), xs.end());
    xs.erase(unique(xs.begin(), xs.end()), xs.end());
    int k = (int)xs.size();
    if (k <= 1) finish(0);

    vector<R64> hullSlice(k - 1);
    vector<pair<Point,Point>> hedges;
    hedges.reserve(h);
    for (int i = 0; i < h; i++) hedges.push_back({hull[i], hull[(i+1)%h]});
    for (int g = 0; g < k - 1; g++) {
        long long px = xs[g] + xs[g+1];
        hullSlice[g] = sliceEdgesR64(hedges, px, 2);
    }

    vector<long long> area2(h);
    vector<vector<R64>> val(h, vector<R64>(k - 1));
    vector<pair<Point,Point>> tedges(3);
    for (int j = 0; j < h; j++) {
        Point A = hull[j], B = hull[(j+1)%h];
        long long tri2 = cross(A, B, P);
        if (tri2 < 0) tri2 = -tri2;
        area2[j] = hullArea2 - tri2;
        tedges[0] = {A, B};
        tedges[1] = {B, P};
        tedges[2] = {P, A};
        for (int g = 0; g < k - 1; g++) {
            long long px = xs[g] + xs[g+1];
            R64 tri = sliceEdgesR64(tedges, px, 2);
            val[j][g] = r64Sub(hullSlice[g], tri);
        }
    }

    vector<int> active(h);
    iota(active.begin(), active.end(), 0);
    vector<char> queried(k - 1, false);

    while (true) {
        bool same = true;
        long long baseArea = area2[active[0]];
        for (int id : active) if (area2[id] != baseArea) { same = false; break; }
        if (same) finish(baseArea);

        int bestG = -1;
        long long bestScore1 = LLONG_MAX, bestScore2 = LLONG_MAX;
        vector<int> order = active;
        for (int g = 0; g < k - 1; g++) {
            if (queried[g]) continue;
            sort(order.begin(), order.end(), [&](int a, int b) {
                return r64Less(val[a][g], val[b][g]);
            });
            long long maxAreas = 0, maxGroup = 0;
            int i = 0;
            while (i < (int)order.size()) {
                int j = i + 1;
                while (j < (int)order.size() && r64Eq(val[order[i]][g], val[order[j]][g])) j++;
                long long groupSize = j - i;
                vector<long long> ars;
                ars.reserve(groupSize);
                for (int t = i; t < j; t++) ars.push_back(area2[order[t]]);
                sort(ars.begin(), ars.end());
                long long distinct = unique(ars.begin(), ars.end()) - ars.begin();
                maxAreas = max(maxAreas, distinct);
                maxGroup = max(maxGroup, groupSize);
                i = j;
            }
            if (maxAreas < bestScore1 || (maxAreas == bestScore1 && maxGroup < bestScore2)) {
                bestScore1 = maxAreas;
                bestScore2 = maxGroup;
                bestG = g;
            }
        }
        if (bestG == -1) finish(baseArea);

        long long p = xs[bestG] + xs[bestG+1];
        long long q = 2;
        long long gg = std::gcd(llabs(p), q);
        p /= gg; q /= gg;
        RawResp rr = doQuery((int)p, (int)q);
        long long rn = (long long)parseI128(rr.sr);
        long long rd = (long long)parseI128(rr.ss);
        vector<int> nxt;
        for (int id : active) {
            const R64& v = val[id][bestG];
            if ((i128)rn * v.d == (i128)v.n * rd) nxt.push_back(id);
        }
        active.swap(nxt);
        queried[bestG] = true;
        if (active.empty()) exit(0);
    }
}

// -------- Small n exhaustive optimizer --------
static bool noDuplicates(const vector<Point>& pts) {
    int n = (int)pts.size();
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            if (pts[i] == pts[j]) return false;
    return true;
}

static bool segTouch(const Point& a, const Point& b, const Point& c, const Point& d) {
    long long o1 = cross(a, b, c);
    long long o2 = cross(a, b, d);
    long long o3 = cross(c, d, a);
    long long o4 = cross(c, d, b);
    if (((o1 > 0) != (o2 > 0)) && o1 != 0 && o2 != 0 &&
        ((o3 > 0) != (o4 > 0)) && o3 != 0 && o4 != 0) return true;
    if (o1 == 0 && onSegment(a, b, c)) return true;
    if (o2 == 0 && onSegment(a, b, d)) return true;
    if (o3 == 0 && onSegment(c, d, a)) return true;
    if (o4 == 0 && onSegment(c, d, b)) return true;
    return false;
}

static bool isSimplePolygon(const vector<Point>& pts, const vector<int>& perm) {
    int n = (int)perm.size();
    for (int i = 0; i < n; i++) {
        Point a = pts[perm[i]];
        Point b = pts[perm[(i+1)%n]];
        for (int j = i + 1; j < n; j++) {
            Point c = pts[perm[j]];
            Point d = pts[perm[(j+1)%n]];
            bool adj = ((i + 1) % n == j) || ((j + 1) % n == i);
            if (adj) {
                // Adjacent edges share one endpoint. They are invalid only if
                // they overlap along the same ray from the shared endpoint.
                Point s, p, q;
                if ((i + 1) % n == j) { s = b; p = a; q = d; }
                else { s = a; p = b; q = c; }
                long long cr = cross(s, p, q);
                if (cr == 0) {
                    long long dot = (p.x - s.x) * (q.x - s.x) + (p.y - s.y) * (q.y - s.y);
                    if (dot > 0) return false;
                }
            } else {
                if (segTouch(a, b, c, d)) return false;
            }
        }
    }
    return true;
}

static R128 slicePolygonR128(const vector<Point>& poly, long long px, long long qx) {
    int n = (int)poly.size();
    R128 ys[16];
    int cnt = 0;
    for (int i = 0; i < n; i++) {
        const Point& a = poly[i];
        const Point& b = poly[(i+1)%n];
        long long ax2 = 2 * a.x, bx2 = 2 * b.x;
        long long lo = min(ax2, bx2), hi = max(ax2, bx2);
        if (!(lo < px && px < hi)) continue;
        long long dx = b.x - a.x;
        long long dy = b.y - a.y;
        // y = a.y + dy * (px/qx - a.x) / dx
        i128 num = (i128)a.y * qx * dx + (i128)dy * (px - (i128)a.x * qx);
        i128 den = (i128)qx * dx;
        if (cnt < 16) ys[cnt++] = R128(num, den);
    }
    if (cnt < 2) return R128(0, 1);
    sort(ys, ys + cnt, [](const R128& a, const R128& b) { return r128Less(a, b); });
    R128 res(0, 1);
    for (int i = 0; i + 1 < cnt; i += 2) {
        res = r128Add(res, r128Sub(ys[i+1], ys[i]));
    }
    return res;
}

static void solveSmallN(const vector<Point>& pts) {
    int n = (int)pts.size();
    vector<long long> xs;
    for (auto& p : pts) xs.push_back(p.x);
    sort(xs.begin(), xs.end());
    xs.erase(unique(xs.begin(), xs.end()), xs.end());
    int k = (int)xs.size();
    if (k <= 1) finish(0);

    struct Cand {
        long long area2;
        vector<R128> vals;
    };
    vector<Cand> cands;

    vector<int> perm(n - 1);
    iota(perm.begin(), perm.end(), 1);
    do {
        if (perm.front() > perm.back()) continue;
        vector<int> cyc;
        cyc.reserve(n);
        cyc.push_back(0);
        for (int v : perm) cyc.push_back(v);
        if (!isSimplePolygon(pts, cyc)) continue;
        vector<Point> poly(n);
        for (int i = 0; i < n; i++) poly[i] = pts[cyc[i]];
        long long a2 = llabs(signed_area2(poly));
        Cand c;
        c.area2 = a2;
        c.vals.resize(k - 1);
        for (int g = 0; g < k - 1; g++) {
            long long px = xs[g] + xs[g+1];
            c.vals[g] = slicePolygonR128(poly, px, 2);
        }
        cands.push_back(std::move(c));
    } while (next_permutation(perm.begin(), perm.end()));

    if (cands.empty()) finish(0);

    vector<int> active(cands.size());
    iota(active.begin(), active.end(), 0);
    vector<char> queried(k - 1, false);

    while (true) {
        bool same = true;
        long long baseArea = cands[active[0]].area2;
        for (int id : active) if (cands[id].area2 != baseArea) { same = false; break; }
        if (same) finish(baseArea);

        int bestG = -1;
        long long bestScore1 = LLONG_MAX, bestScore2 = LLONG_MAX;
        vector<int> order = active;
        for (int g = 0; g < k - 1; g++) {
            if (queried[g]) continue;
            sort(order.begin(), order.end(), [&](int a, int b) {
                return r128Less(cands[a].vals[g], cands[b].vals[g]);
            });
            long long maxAreas = 0, maxGroup = 0;
            int i = 0;
            while (i < (int)order.size()) {
                int j = i + 1;
                while (j < (int)order.size() && r128Eq(cands[order[i]].vals[g], cands[order[j]].vals[g])) j++;
                long long groupSize = j - i;
                vector<long long> ars;
                ars.reserve(groupSize);
                for (int t = i; t < j; t++) ars.push_back(cands[order[t]].area2);
                sort(ars.begin(), ars.end());
                long long distinct = unique(ars.begin(), ars.end()) - ars.begin();
                maxAreas = max(maxAreas, distinct);
                maxGroup = max(maxGroup, groupSize);
                i = j;
            }
            if (maxAreas < bestScore1 || (maxAreas == bestScore1 && maxGroup < bestScore2)) {
                bestScore1 = maxAreas;
                bestScore2 = maxGroup;
                bestG = g;
            }
        }
        if (bestG == -1) finish(baseArea);
        long long p = xs[bestG] + xs[bestG+1];
        long long q = 2;
        long long gg = std::gcd(llabs(p), q);
        p /= gg; q /= gg;
        RawResp rr = doQuery((int)p, (int)q);
        R128 resp(parseI128(rr.sr), parseI128(rr.ss));
        vector<int> nxt;
        for (int id : active) {
            if (r128Eq(resp, cands[id].vals[bestG])) nxt.push_back(id);
        }
        active.swap(nxt);
        queried[bestG] = true;
        if (active.empty()) exit(0);
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    initPow10();

    int n;
    if (!(cin >> n)) return 0;
    vector<Point> pts(n);
    for (int i = 0; i < n; i++) cin >> pts[i].x >> pts[i].y;

    if (n == 3) {
        long long a2 = llabs(cross(pts[0], pts[1], pts[2]));
        finish(a2);
    }

    vector<Point> hull = convexHull(pts);
    if ((int)hull.size() < 3) finish(0);

    int boundaryCount = 0;
    vector<char> onB(n, false);
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < (int)hull.size(); j++) {
            if (onSegment(hull[j], hull[(j+1)%hull.size()], pts[i])) {
                onB[i] = true;
                break;
            }
        }
        if (onB[i]) boundaryCount++;
    }

    if (boundaryCount == n) {
        long long a2 = llabs(signed_area2(hull));
        finish(a2);
    }

    if ((int)hull.size() == n - 1 && boundaryCount == n - 1) {
        Point P;
        bool found = false;
        for (int i = 0; i < n; i++) if (!onB[i]) { P = pts[i]; found = true; break; }
        if (found) solveOneInterior(pts, hull, P);
    }

    if (n <= 9 && noDuplicates(pts)) {
        solveSmallN(pts);
    }

    // General strategy
    vector<long long> xs;
    xs.reserve(n);
    for (auto& p : pts) xs.push_back(p.x);
    sort(xs.begin(), xs.end());
    vector<long long> c;
    vector<int> mult;
    for (long long x : xs) {
        if (c.empty() || c.back() != x) { c.push_back(x); mult.push_back(1); }
        else mult.back()++;
    }
    int k = (int)c.size();
    if (k <= 1) finish(0);

    const int INF = 1e9;
    vector<array<int,2>> dp(k, {INF, INF});
    vector<array<int,2>> par(k, {-1, -1});

    auto allowed = [&](int idx, int state) -> bool {
        int m = mult[idx];
        if (idx == 0 || idx == k - 1) {
            if (m == 1) return state == 1;
            return true;
        } else {
            if (m == 1) return true;
            return state == 0;
        }
    };
    auto unaryCost = [&](int idx, int state) -> int {
        int m = mult[idx];
        if (idx == 0 || idx == k - 1) {
            if (m == 1) return 0;
            return state == 1 ? 1 : 0;
        } else {
            if (m == 1) return state == 1 ? 1 : 0;
            return 0;
        }
    };

    for (int s = 0; s < 2; s++) {
        if (allowed(0, s)) dp[0][s] = unaryCost(0, s);
    }
    for (int i = 0; i < k - 1; i++) {
        for (int s1 = 0; s1 < 2; s1++) {
            if (dp[i][s1] >= INF) continue;
            for (int s2 = 0; s2 < 2; s2++) {
                if (!allowed(i+1, s2)) continue;
                int cost = dp[i][s1] + unaryCost(i+1, s2) + ((s1 && s2) ? 0 : 1);
                if (cost < dp[i+1][s2]) {
                    dp[i+1][s2] = cost;
                    par[i+1][s2] = s1;
                }
            }
        }
    }
    int bestS = dp[k-1][0] <= dp[k-1][1] ? 0 : 1;
    vector<int> chosen(k, 0);
    chosen[k-1] = bestS;
    for (int i = k - 1; i >= 1; i--) chosen[i-1] = par[i][chosen[i]];

    vector<long double> knotVal(k, 0.0L);
    for (int i = 0; i < k; i++) {
        if (!chosen[i]) continue;
        if ((i == 0 || i == k - 1) && mult[i] == 1) {
            knotVal[i] = 0.0L;
        } else {
            RawResp rr = doQuery((int)c[i], 1);
            knotVal[i] = ratioLD(rr.sr, rr.ss);
        }
    }

    long double total = 0.0L;
    for (int i = 0; i < k - 1; i++) {
        long long width = c[i+1] - c[i];
        if (chosen[i] && chosen[i+1]) {
            total += (long double)width * (knotVal[i] + knotVal[i+1]) * 0.5L;
        } else {
            long long p = c[i] + c[i+1];
            long long q = 2;
            long long gg = std::gcd(llabs(p), q);
            p /= gg; q /= gg;
            RawResp rr = doQuery((int)p, (int)q);
            long double v = ratioLD(rr.sr, rr.ss);
            total += (long double)width * v;
        }
    }
    long long area2 = llroundl(total * 2.0L);
    finish(area2);
    return 0;
}

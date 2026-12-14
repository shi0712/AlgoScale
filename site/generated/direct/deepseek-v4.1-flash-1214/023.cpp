#include <bits/stdc++.h>
using namespace std;

using ld = long double;

struct Point {
    long long x, y;
};

static inline long long cross3(const Point& a, const Point& b, const Point& c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

/* ---------------- Delaunay triangulation (divide and conquer, quad-edge) ---------------- */

struct QuadEdge {
    QuadEdge* rot;
    QuadEdge* onext;
    int org;
    bool dead;
};

struct EdgePool {
    static constexpr int GROUPS_PER_CHUNK = 8192;

    vector<QuadEdge*> chunks;
    size_t groups_used = 0;

    QuadEdge* alloc4() {
        size_t id = groups_used++;
        size_t ci = id / GROUPS_PER_CHUNK;
        size_t off = id % GROUPS_PER_CHUNK;

        if (ci >= chunks.size()) {
            chunks.push_back(new QuadEdge[GROUPS_PER_CHUNK * 4]);
        }
        return chunks[ci] + off * 4;
    }

    ~EdgePool() {
        for (QuadEdge* p : chunks) delete[] p;
    }
};

struct Delaunay {
    const vector<Point>& p;
    EdgePool pool;
    vector<QuadEdge*> bases;

    explicit Delaunay(const vector<Point>& pts) : p(pts) {
        bases.reserve(pts.size() * 4);
    }

    static QuadEdge* sym(QuadEdge* e) {
        return e->rot->rot;
    }

    static int dest(QuadEdge* e) {
        return sym(e)->org;
    }

    static QuadEdge* o_prev(QuadEdge* e) {
        return e->rot->onext->rot;
    }

    static QuadEdge* l_next(QuadEdge* e) {
        QuadEdge* invrot = e->rot->rot->rot;
        return invrot->onext->rot;
    }

    static QuadEdge* r_prev(QuadEdge* e) {
        return sym(e)->onext;
    }

    QuadEdge* make_edge(int from, int to) {
        QuadEdge* q = pool.alloc4();

        for (int i = 0; i < 4; ++i) {
            q[i].rot = &q[(i + 1) & 3];
            q[i].onext = nullptr;
            q[i].org = -1;
            q[i].dead = false;
        }

        q[0].onext = &q[0];
        q[1].onext = &q[3];
        q[2].onext = &q[2];
        q[3].onext = &q[1];

        q[0].org = from;
        q[2].org = to;

        bases.push_back(q);
        return q;
    }

    static void splice(QuadEdge* a, QuadEdge* b) {
        QuadEdge* alpha = a->onext->rot;
        QuadEdge* beta = b->onext->rot;
        swap(a->onext, b->onext);
        swap(alpha->onext, beta->onext);
    }

    QuadEdge* connect(QuadEdge* a, QuadEdge* b) {
        QuadEdge* e = make_edge(dest(a), b->org);
        splice(e, l_next(a));
        splice(sym(e), b);
        return e;
    }

    static void delete_edge(QuadEdge* e) {
        splice(e, o_prev(e));
        splice(sym(e), o_prev(sym(e)));
        e->dead = true;
        sym(e)->dead = true;
    }

    bool left_of(int pidx, QuadEdge* e) const {
        return cross3(p[e->org], p[dest(e)], p[pidx]) > 0;
    }

    bool right_of(int pidx, QuadEdge* e) const {
        return cross3(p[e->org], p[dest(e)], p[pidx]) < 0;
    }

    // > 0 iff d is strictly inside the circumcircle of a,b,c
    int in_circle(int ia, int ib, int ic, int id) const {
        const Point& a = p[ia];
        const Point& b = p[ib];
        const Point& c = p[ic];
        const Point& d = p[id];

        long long ori = cross3(a, b, c);
        if (ori == 0) return 0;

        long long ax = a.x - d.x, ay = a.y - d.y;
        long long bx = b.x - d.x, by = b.y - d.y;
        long long cx = c.x - d.x, cy = c.y - d.y;

        __int128 asq = (__int128)ax * ax + (__int128)ay * ay;
        __int128 bsq = (__int128)bx * bx + (__int128)by * by;
        __int128 csq = (__int128)cx * cx + (__int128)cy * cy;

        __int128 bc = (__int128)bx * cy - (__int128)by * cx;
        __int128 ac = (__int128)ax * cy - (__int128)ay * cx;
        __int128 ab = (__int128)ax * by - (__int128)ay * bx;

        __int128 det = asq * bc - bsq * ac + csq * ab;

        int sgn = (det > 0) - (det < 0);
        return (ori > 0) ? sgn : -sgn;
    }

    pair<QuadEdge*, QuadEdge*> build(int l, int r) {
        int sz = r - l;

        if (sz == 2) {
            QuadEdge* a = make_edge(l, l + 1);
            return {a, sym(a)};
        }

        if (sz == 3) {
            QuadEdge* a = make_edge(l, l + 1);
            QuadEdge* b = make_edge(l + 1, l + 2);
            splice(sym(a), b);

            long long cr = cross3(p[l], p[l + 1], p[l + 2]);
            if (cr > 0) {
                connect(b, a);
                return {a, sym(b)};
            } else if (cr < 0) {
                QuadEdge* c = connect(b, a);
                return {sym(c), c};
            } else {
                return {a, sym(b)};
            }
        }

        int m = (l + r) / 2;
        auto [ldo, ldi] = build(l, m);
        auto [rdi, rdo] = build(m, r);

        while (true) {
            if (left_of(rdi->org, ldi)) {
                ldi = l_next(ldi);
            } else if (right_of(ldi->org, rdi)) {
                rdi = r_prev(rdi);
            } else {
                break;
            }
        }

        QuadEdge* basel = connect(sym(rdi), ldi);

        if (ldi->org == ldo->org) ldo = sym(basel);
        if (rdi->org == rdo->org) rdo = basel;

        while (true) {
            QuadEdge* lcand = sym(basel)->onext;
            if (right_of(dest(lcand), basel)) {
                while (in_circle(dest(basel), basel->org,
                                 dest(lcand), dest(lcand->onext)) > 0) {
                    QuadEdge* t = lcand->onext;
                    delete_edge(lcand);
                    lcand = t;
                }
            }

            QuadEdge* rcand = o_prev(basel);
            if (right_of(dest(rcand), basel)) {
                while (in_circle(dest(basel), basel->org,
                                 dest(rcand), dest(o_prev(rcand))) > 0) {
                    QuadEdge* t = o_prev(rcand);
                    delete_edge(rcand);
                    rcand = t;
                }
            }

            bool vl = right_of(dest(lcand), basel);
            bool vr = right_of(dest(rcand), basel);

            if (!vl && !vr) break;

            if (!vl || (vr && in_circle(dest(lcand), lcand->org,
                                        rcand->org, dest(rcand)) > 0)) {
                basel = connect(rcand, sym(basel));
            } else {
                basel = connect(sym(basel), sym(lcand));
            }
        }

        return {ldo, rdo};
    }

    void run() {
        build(0, (int)p.size());
    }
};

/* ---------------- Half-plane intersection ---------------- */

struct Pt {
    ld x, y;
};

struct Line {
    // a*x + b*y <= c, (a,b) normalized
    ld a, b, c;
    // exact integer direction (-B, A)
    long long dx, dy;
};

static constexpr ld EPS = 1e-12L;

Line makeLine(ld A, ld B, ld C) {
    ld norm = hypotl(A, B);
    Line l;
    l.a = A / norm;
    l.b = B / norm;
    l.c = C / norm;
    l.dx = (long long)(-B);
    l.dy = (long long)A;
    return l;
}

static inline int dirHalf(const Line& l) {
    return (l.dy > 0 || (l.dy == 0 && l.dx >= 0)) ? 0 : 1;
}

static inline __int128 dirCross(const Line& u, const Line& v) {
    return (__int128)u.dx * v.dy - (__int128)u.dy * v.dx;
}

struct AngleLess {
    bool operator()(const Line& u, const Line& v) const {
        int hu = dirHalf(u), hv = dirHalf(v);
        if (hu != hv) return hu < hv;
        return dirCross(u, v) > 0;
    }
};

static inline bool sameDir(const Line& u, const Line& v) {
    return dirHalf(u) == dirHalf(v) && dirCross(u, v) == 0;
}

static inline bool inside(const Line& l, const Pt& p) {
    return l.a * p.x + l.b * p.y - l.c <= EPS;
}

static bool lineIntersect(const Line& l1, const Line& l2, Pt& p) {
    ld det = l1.a * l2.b - l2.a * l1.b;
    if (fabsl(det) < 1e-24L) return false;

    p.x = (l1.c * l2.b - l2.c * l1.b) / det;
    p.y = (l1.a * l2.c - l2.a * l1.c) / det;
    return true;
}

// 0 = definitely empty, -1 = need fallback, otherwise unused
static int parallelStatus(const Line& u, const Line& v) {
    if (dirCross(u, v) != 0) return -1;

    __int128 dot = (__int128)u.dx * v.dx + (__int128)u.dy * v.dy;
    if (dot > 0) return -1; // same direction, should have been deduplicated

    // Opposite directions: n*x <= cu and -n*x <= cv
    // Infeasible iff cu + cv < 0.
    if (u.c + v.c < -1e-11L) return 0;
    return -1;
}

// Returns:
//  0: intersection is empty / has zero area
//  1: polygon produced
// -1: fallback needed
int halfPlaneIntersection(vector<Line>& lines, bool alreadySorted, vector<Pt>& poly) {
    poly.clear();

    if (!alreadySorted) {
        sort(lines.begin(), lines.end(), AngleLess());
    }

    // Deduplicate parallel half-planes with the same direction.
    int m = 0;
    for (int i = 0; i < (int)lines.size(); ++i) {
        if (m > 0 && sameDir(lines[m - 1], lines[i])) {
            if (lines[i].c < lines[m - 1].c) lines[m - 1] = lines[i];
        } else {
            lines[m++] = lines[i];
        }
    }
    lines.resize(m);

    if (m < 3) return 0;

    vector<int> dq(m + 1);
    int head = 0, tail = 0;

    for (int i = 0; i < m; ++i) {
        const Line& cur = lines[i];

        while (tail - head >= 2) {
            Pt p;
            const Line& A = lines[dq[tail - 2]];
            const Line& B = lines[dq[tail - 1]];
            if (!lineIntersect(A, B, p)) {
                int st = parallelStatus(A, B);
                if (st == 0) return 0;
                return -1;
            }
            if (inside(cur, p)) break;
            --tail;
        }

        while (tail - head >= 2) {
            Pt p;
            const Line& A = lines[dq[head]];
            const Line& B = lines[dq[head + 1]];
            if (!lineIntersect(A, B, p)) {
                int st = parallelStatus(A, B);
                if (st == 0) return 0;
                return -1;
            }
            if (inside(cur, p)) break;
            ++head;
        }

        if (tail - head > 0) {
            const Line& B = lines[dq[tail - 1]];
            if (dirCross(B, cur) == 0) {
                int st = parallelStatus(B, cur);
                if (st == 0) return 0;
                return -1;
            }
        }

        dq[tail++] = i;
    }

    while (tail - head >= 3) {
        Pt p;
        const Line& A = lines[dq[tail - 2]];
        const Line& B = lines[dq[tail - 1]];
        if (!lineIntersect(A, B, p)) {
            int st = parallelStatus(A, B);
            if (st == 0) return 0;
            return -1;
        }
        if (inside(lines[dq[head]], p)) break;
        --tail;
    }

    while (tail - head >= 3) {
        Pt p;
        const Line& A = lines[dq[head]];
        const Line& B = lines[dq[head + 1]];
        if (!lineIntersect(A, B, p)) {
            int st = parallelStatus(A, B);
            if (st == 0) return 0;
            return -1;
        }
        if (inside(lines[dq[tail - 1]], p)) break;
        ++head;
    }

    int cnt = tail - head;
    if (cnt < 3) return 0;

    poly.reserve(cnt);
    for (int i = 0; i < cnt; ++i) {
        const Line& A = lines[dq[head + i]];
        const Line& B = lines[dq[head + (i + 1) % cnt]];
        Pt p;
        if (!lineIntersect(A, B, p)) {
            int st = parallelStatus(A, B);
            if (st == 0) return 0;
            return -1;
        }
        poly.push_back(p);
    }

    // Cheap sanity check: centroid must be inside every half-plane.
    Pt cen{0, 0};
    for (const Pt& v : poly) {
        cen.x += v.x;
        cen.y += v.y;
    }
    cen.x /= (ld)poly.size();
    cen.y /= (ld)poly.size();

    for (const Line& l : lines) {
        if (l.a * cen.x + l.b * cen.y - l.c > 1e-8L) return -1;
    }

    return 1;
}

vector<Pt> clipSequential(const vector<Line>& lines, const array<Pt, 4>& rect) {
    vector<Pt> poly(rect.begin(), rect.end());
    vector<Pt> nxt;
    poly.reserve(lines.size() + 8);
    nxt.reserve(lines.size() + 8);

    for (const Line& l : lines) {
        if (poly.empty()) break;

        nxt.clear();

        auto addPoint = [&](const Pt& p) {
            if (nxt.empty()) {
                nxt.push_back(p);
            } else {
                ld dx = nxt.back().x - p.x;
                ld dy = nxt.back().y - p.y;
                if (dx * dx + dy * dy > 1e-24L) nxt.push_back(p);
            }
        };

        int m = (int)poly.size();
        for (int i = 0; i < m; ++i) {
            const Pt& P = poly[i];
            const Pt& Q = poly[(i + 1) % m];

            ld vp = l.a * P.x + l.b * P.y - l.c;
            ld vq = l.a * Q.x + l.b * Q.y - l.c;

            bool inP = vp <= EPS;
            bool inQ = vq <= EPS;

            if (inP && inQ) {
                addPoint(Q);
            } else if (inP && !inQ) {
                ld den = vp - vq;
                ld t = (fabsl(den) < 1e-30L) ? 0.0L : vp / den;
                t = max((ld)0, min((ld)1, t));
                Pt R{P.x + (Q.x - P.x) * t, P.y + (Q.y - P.y) * t};
                addPoint(R);
            } else if (!inP && inQ) {
                ld den = vp - vq;
                ld t = (fabsl(den) < 1e-30L) ? 0.0L : vp / den;
                t = max((ld)0, min((ld)1, t));
                Pt R{P.x + (Q.x - P.x) * t, P.y + (Q.y - P.y) * t};
                addPoint(R);
                addPoint(Q);
            }
        }

        if (nxt.size() >= 2) {
            ld dx = nxt.front().x - nxt.back().x;
            ld dy = nxt.front().y - nxt.back().y;
            if (dx * dx + dy * dy <= 1e-24L) nxt.pop_back();
        }

        poly.swap(nxt);
    }

    return poly;
}

static constexpr int SMALL_CELL_THRESHOLD = 32;

vector<Pt> solveCell(vector<Line>& lines, bool alreadySorted,
                     const array<Pt, 4>& rect) {
    if ((int)lines.size() <= SMALL_CELL_THRESHOLD) {
        return clipSequential(lines, rect);
    }

    vector<Pt> poly;
    int status = halfPlaneIntersection(lines, alreadySorted, poly);
    if (status == 0) return {};
    if (status == 1) return poly;

    return clipSequential(lines, rect);
}

/* ---------------- Integrals ---------------- */

ld integrateSquaredDistance(const vector<Pt>& poly, ld sx, ld sy) {
    if (poly.size() < 3) return 0;

    ld result = 0;
    const Pt& p0 = poly[0];

    for (size_t i = 1; i + 1 < poly.size(); ++i) {
        const Pt& p1 = poly[i];
        const Pt& p2 = poly[i + 1];

        ld cr = (p1.x - p0.x) * (p2.y - p0.y)
              - (p1.y - p0.y) * (p2.x - p0.x);
        ld area = fabsl(cr) * 0.5L;
        if (area == 0) continue;

        ld w0x = p0.x - sx, w0y = p0.y - sy;
        ld w1x = p1.x - sx, w1y = p1.y - sy;
        ld w2x = p2.x - sx, w2y = p2.y - sy;

        ld f0 = w0x * w0x + w0y * w0y;
        ld f1 = w1x * w1x + w1y * w1y;
        ld f2 = w2x * w2x + w2y * w2y;

        ld sumx = w0x + w1x + w2x;
        ld sumy = w0y + w1y + w2y;

        result += area / 12.0L * (f0 + f1 + f2 + sumx * sumx + sumy * sumy);
    }

    return result;
}

/* ---------------- Convex hull ---------------- */

vector<int> convexHull(const vector<Point>& p) {
    int n = (int)p.size();
    if (n <= 2) {
        vector<int> h(n);
        iota(h.begin(), h.end(), 0);
        return h;
    }

    vector<int> H(2 * n);
    int k = 0;

    for (int i = 0; i < n; ++i) {
        while (k >= 2 && cross3(p[H[k - 2]], p[H[k - 1]], p[i]) <= 0) --k;
        H[k++] = i;
    }

    for (int i = n - 2, t = k + 1; i >= 0; --i) {
        while (k >= t && cross3(p[H[k - 2]], p[H[k - 1]], p[i]) <= 0) --k;
        H[k++] = i;
    }

    if (k > 1) --k;
    H.resize(k);
    return H;
}

/* ---------------- Main ---------------- */

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    ld xl, yl, xr, yr;
    cin >> xl >> yl >> xr >> yr;

    int n;
    cin >> n;

    vector<Point> pts(n);
    for (int i = 0; i < n; ++i) {
        cin >> pts[i].x >> pts[i].y;
    }

    sort(pts.begin(), pts.end(), [](const Point& a, const Point& b) {
        if (a.x != b.x) return a.x < b.x;
        return a.y < b.y;
    });

    array<Pt, 4> rect = {{
        {xl, yl},
        {xr, yl},
        {xr, yr},
        {xl, yr}
    }};

    // Sorted counter-clockwise by line direction.
    vector<Line> rectLines(4);
    rectLines[0] = makeLine(0, -1, -yl); // y >= yl
    rectLines[1] = makeLine(1, 0, xr);   // x <= xr
    rectLines[2] = makeLine(0, 1, yr);   // y <= yr
    rectLines[3] = makeLine(-1, 0, -xl); // x >= xl

    /* Delaunay triangulation -> Voronoi neighbor graph. */
    Delaunay dt(pts);
    dt.run();

    vector<pair<int, int>> edges;
    edges.reserve(dt.bases.size());

    for (QuadEdge* q : dt.bases) {
        if (q->dead) continue;
        int u = q->org;
        int v = Delaunay::dest(q);
        if (u != v) edges.emplace_back(u, v);
    }

    vector<int> deg(n, 0);
    for (auto [u, v] : edges) {
        ++deg[u];
        ++deg[v];
    }

    vector<int> start(n + 1, 0);
    for (int i = 0; i < n; ++i) start[i + 1] = start[i] + deg[i];

    vector<int> cur = start;
    vector<int> adj(2 * (int)edges.size());

    for (auto [u, v] : edges) {
        adj[cur[u]++] = v;
        adj[cur[v]++] = u;
    }

    /* Integral of nearest squared distance. */
    ld nearestIntegral = 0;
    vector<Line> lines;
    lines.reserve(64);

    for (int i = 0; i < n; ++i) {
        lines.clear();

        for (const Line& l : rectLines) lines.push_back(l);

        const Point& s = pts[i];
        long long s2 = s.x * s.x + s.y * s.y;

        for (int k = start[i]; k < start[i + 1]; ++k) {
            int j = adj[k];
            if (j == i) continue;

            const Point& q = pts[j];
            long long q2 = q.x * q.x + q.y * q.y;

            // s is closer than q:
            // 2*p·(q-s) <= |q|^2 - |s|^2
            long long A = 2LL * (q.x - s.x);
            long long B = 2LL * (q.y - s.y);
            long long C = q2 - s2;

            lines.push_back(makeLine((ld)A, (ld)B, (ld)C));
        }

        vector<Pt> cell = solveCell(lines, false, rect);
        nearestIntegral += integrateSquaredDistance(cell, (ld)s.x, (ld)s.y);
    }

    /* Integral of farthest squared distance, using convex hull only. */
    vector<int> hull = convexHull(pts);
    int h = (int)hull.size();

    ld farthestIntegral = 0;

    vector<Line> hullCons;
    vector<Line> rotCons;

    for (int pos = 0; pos < h; ++pos) {
        int si = hull[pos];
        const Point& s = pts[si];
        long long s2 = s.x * s.x + s.y * s.y;

        hullCons.clear();
        hullCons.reserve(max(0, h - 1));

        for (int step = 1; step < h; ++step) {
            int qidx = hull[(pos + step) % h];
            const Point& q = pts[qidx];
            long long q2 = q.x * q.x + q.y * q.y;

            // s is farther than q:
            // -2*p·(q-s) <= |s|^2 - |q|^2
            long long A = -2LL * (q.x - s.x);
            long long B = -2LL * (q.y - s.y);
            long long C = s2 - q2;

            hullCons.push_back(makeLine((ld)A, (ld)B, (ld)C));
        }

        lines.clear();

        if ((int)(hullCons.size() + 4) <= SMALL_CELL_THRESHOLD) {
            for (const Line& l : rectLines) lines.push_back(l);
            for (const Line& l : hullCons) lines.push_back(l);

            vector<Pt> cell = solveCell(lines, false, rect);
            farthestIntegral += integrateSquaredDistance(cell, (ld)s.x, (ld)s.y);
        } else {
            int m = (int)hullCons.size();

            // The directions of constraints in hull order are cyclically sorted.
            int minIdx = 0;
            AngleLess cmp;
            for (int i = 1; i < m; ++i) {
                if (cmp(hullCons[i], hullCons[minIdx])) minIdx = i;
            }

            rotCons.resize(m);
            for (int i = 0; i < m; ++i) {
                rotCons[i] = hullCons[(minIdx + i) % m];
            }

            lines.reserve(m + 4);
            merge(rotCons.begin(), rotCons.end(),
                  rectLines.begin(), rectLines.end(),
                  back_inserter(lines), AngleLess());

            vector<Pt> cell = solveCell(lines, true, rect);
            farthestIntegral += integrateSquaredDistance(cell, (ld)s.x, (ld)s.y);
        }
    }

    ld diff = farthestIntegral - nearestIntegral;
    if (diff < 0 && diff > -1e-7L) diff = 0;

    ld rectArea = (xr - xl) * (yr - yl);
    ld answer = acosl(-1.0L) * diff / rectArea;

    cout << fixed << setprecision(18) << answer << '\n';
    return 0;
}

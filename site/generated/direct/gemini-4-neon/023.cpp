#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <utility>
#include <vector>

using namespace std;

using ll = long long;
using i128 = __int128_t;
using ld = long double;

struct Pt {
    ll x, y;
    bool operator<(const Pt& o) const {
        return x != o.x ? x < o.x : y < o.y;
    }
};

struct PtD {
    ld x, y;
};

static inline ll cross(const Pt& a, const Pt& b, const Pt& c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

static inline i128 inCircle(const Pt& a, const Pt& b, const Pt& c, const Pt& d) {
    ll ax = a.x - d.x, ay = a.y - d.y;
    ll bx = b.x - d.x, by = b.y - d.y;
    ll cx = c.x - d.x, cy = c.y - d.y;
    i128 a2 = (i128)ax * ax + (i128)ay * ay;
    i128 b2 = (i128)bx * bx + (i128)by * by;
    i128 c2 = (i128)cx * cx + (i128)cy * cy;
    return a2 * ((i128)bx * cy - (i128)by * cx)
         + b2 * ((i128)cx * ay - (i128)cy * ax)
         + c2 * ((i128)ax * by - (i128)ay * bx);
}

static inline PtD circumcenter(const Pt& a, const Pt& b, const Pt& c) {
    ll bx = b.x - a.x, by = b.y - a.y;
    ll cx = c.x - a.x, cy = c.y - a.y;
    ll d = 2 * (bx * cy - by * cx);
    ll b2 = bx * bx + by * by;
    ll c2 = cx * cx + cy * cy;
    ld ux = (ld)(b2 * cy - c2 * by) / (ld)d;
    ld uy = (ld)(bx * c2 - cx * b2) / (ld)d;
    return {a.x + ux, a.y + uy};
}

// -----------------------------------------------------------------------------
// Green's Theorem Integration Helpers
// -----------------------------------------------------------------------------

static inline ld contribBoundary(ld ax, ld ay, ld bx, ld by, const Pt& p) {
    ld area2 = ax * by - ay * bx;
    ld avg_f = -2.0L * p.x * (ax + bx) / 3.0L
               -2.0L * p.y * (ay + by) / 3.0L
               + (ld)(p.x * p.x + p.y * p.y);
    return 0.5L * area2 * avg_f;
}

static ld W_global, H_global;
static ll W_ll, H_ll;

// Adds contribution of a Voronoi edge with site pi on the RIGHT and pj on the LEFT.
// Parameterized as M + s * d, where M = (pi + pj) / 2.
static ld voronoiEdgeContrib(const Pt& pi, const Pt& pj, bool is_max,
                             bool has_s1, ld s1, bool has_s2, ld s2) {
    // Discard edges collinear with or outside vertical/horizontal rectangle boundaries.
    if (pi.y == pj.y) {
        if (pi.x + pj.x <= 0 || pi.x + pj.x >= 2 * W_ll) return 0.0L;
    }
    if (pi.x == pj.x) {
        if (pi.y + pj.y <= 0 || pi.y + pj.y >= 2 * H_ll) return 0.0L;
    }

    ld mx = 0.5L * (pi.x + pj.x);
    ld my = 0.5L * (pi.y + pj.y);
    ll dx = is_max ? -(pj.y - pi.y) : (pj.y - pi.y);
    ll dy = is_max ? (pj.x - pi.x) : -(pj.x - pi.x);

    ld t0 = has_s1 ? s1 : -1e30L;
    ld t1 = has_s2 ? s2 : 1e30L;
    if (t0 >= t1) return 0.0L;

    if (dx != 0) {
        ld a = (0.0L - mx) / (ld)dx;
        ld b = (W_global - mx) / (ld)dx;
        if (a > b) swap(a, b);
        t0 = max(t0, a);
        t1 = min(t1, b);
        if (t0 >= t1) return 0.0L;
    }
    if (dy != 0) {
        ld a = (0.0L - my) / (ld)dy;
        ld b = (H_global - my) / (ld)dy;
        if (a > b) swap(a, b);
        t0 = max(t0, a);
        t1 = min(t1, b);
        if (t0 >= t1) return 0.0L;
    }

    ld diff = (ld)(pj.x * pj.x + pj.y * pj.y) - (ld)(pi.x * pi.x + pi.y * pi.y);
    return (is_max ? 1.0L : -1.0L) * (t1 - t0) * diff * diff / 12.0L;
}

static inline ld paramOnBisector(const PtD& o, const Pt& pi, const Pt& pj, bool is_max) {
    ld mx = 0.5L * (pi.x + pj.x);
    ld my = 0.5L * (pi.y + pj.y);
    ll dx = is_max ? -(pj.y - pi.y) : (pj.y - pi.y);
    ll dy = is_max ? (pj.x - pi.x) : -(pj.x - pi.x);
    return ((o.x - mx) * (ld)dx + (o.y - my) * (ld)dy) / ((ld)dx * dx + (ld)dy * dy);
}

// -----------------------------------------------------------------------------
// 1D Convex Hull Trick for Boundary Edges of the Rectangle
// -----------------------------------------------------------------------------

struct Line1D {
    ll m, b;
    ll tie_key;
    int id;
};

struct Seg1D {
    ld a, b;
    int id;
};

static vector<Seg1D> computeLowerEnvelope(vector<Line1D>& lines, ld lo, ld hi) {
    // Sort by decreasing slope, then increasing intercept, then increasing tie_key.
    sort(lines.begin(), lines.end(), [](const Line1D& u, const Line1D& v) {
        if (u.m != v.m) return u.m > v.m;
        if (u.b != v.b) return u.b < v.b;
        return u.tie_key < v.tie_key;
    });

    vector<Line1D> hull;
    hull.reserve(lines.size());
    for (const auto& ln : lines) {
        if (!hull.empty() && hull.back().m == ln.m) continue;
        while (hull.size() >= 2) {
            const auto& l1 = hull[hull.size() - 2];
            const auto& l2 = hull[hull.size() - 1];
            // Pop l2 if intersect(l1, l2) >= intersect(l2, ln)
            if ((i128)(l2.b - l1.b) * (l2.m - ln.m) >= (i128)(ln.b - l2.b) * (l1.m - l2.m)) {
                hull.pop_back();
            } else {
                break;
            }
        }
        hull.push_back(ln);
    }

    int k = (int)hull.size();
    vector<Seg1D> res;
    res.reserve(k);
    for (int i = 0; i < k; ++i) {
        ld L = (i == 0) ? lo : (ld)(hull[i].b - hull[i - 1].b) / (ld)(hull[i - 1].m - hull[i].m);
        ld R = (i + 1 == k) ? hi : (ld)(hull[i + 1].b - hull[i].b) / (ld)(hull[i].m - hull[i + 1].m);
        L = max(L, lo);
        R = min(R, hi);
        if (L < R) res.push_back({L, R, hull[i].id});
    }
    return res;
}

// -----------------------------------------------------------------------------
// Guibas-Stolfi Divide & Conquer Delaunay Triangulation (for NPVD)
// -----------------------------------------------------------------------------

struct Q {
    Q *rot, *o;
    int p = -1;
    int tri = -1;
    bool mark = false;
    Q* r() { return rot->rot; }
    Q* prev() { return rot->o->rot; }
    Q* next() { return r()->prev(); }
};

struct Delaunay {
    const vector<Pt>& pts;
    vector<Q> pool;
    int pool_idx = 0;
    Q* H = nullptr;

    Delaunay(const vector<Pt>& pts_) : pts(pts_) {
        pool.resize(4 * (3 * pts.size() + 20));
    }

    Q* makeEdge(int orig, int dest) {
        Q* q[4];
        if (H) {
            q[0] = H;
            H = H->o;
            q[1] = q[0]->rot;
            q[2] = q[1]->rot;
            q[3] = q[2]->rot;
        } else {
            for (int i = 0; i < 4; ++i) q[i] = &pool[pool_idx++];
            for (int i = 0; i < 4; ++i) q[i]->rot = q[(i + 1) & 3];
        }
        q[0]->o = q[0]; q[2]->o = q[2];
        q[1]->o = q[3]; q[3]->o = q[1];
        q[0]->p = orig; q[2]->p = dest;
        q[0]->tri = q[2]->tri = -1;
        q[0]->mark = q[2]->mark = false;
        return q[0];
    }

    void splice(Q* a, Q* b) {
        swap(a->o->rot->o, b->o->rot->o);
        swap(a->o, b->o);
    }

    Q* connect(Q* a, Q* b) {
        Q* q = makeEdge(a->r()->p, b->p);
        splice(q, a->next());
        splice(q->r(), b);
        return q;
    }

    void kill(Q* e) {
        splice(e, e->prev());
        splice(e->r(), e->r()->prev());
        e->o = H;
        H = e;
    }

    bool leftOf(int p, Q* e) const {
        return cross(pts[e->p], pts[e->r()->p], pts[p]) > 0;
    }

    bool rightOf(int p, Q* e) const {
        return cross(pts[e->p], pts[e->r()->p], pts[p]) < 0;
    }

    pair<Q*, Q*> rec(int l, int r) {
        int sz = r - l;
        if (sz == 2) {
            Q* a = makeEdge(l, l + 1);
            return {a, a->r()};
        }
        if (sz == 3) {
            Q* a = makeEdge(l, l + 1);
            Q* b = makeEdge(l + 1, l + 2);
            splice(a->r(), b);
            ll c = cross(pts[l], pts[l + 1], pts[l + 2]);
            if (c == 0) return {a, b->r()};
            Q* e = connect(b, a);
            if (c > 0) return {a, b->r()};
            return {e->r(), e};
        }

        int mid = (l + r) >> 1;
        auto [ldo, ldi] = rec(l, mid);
        auto [rdi, rdo] = rec(mid, r);

        while (true) {
            if (leftOf(rdi->p, ldi)) ldi = ldi->next();
            else if (rightOf(ldi->p, rdi)) rdi = rdi->r()->o;
            else break;
        }

        Q* base = connect(rdi->r(), ldi);
        if (ldi->p == ldo->p) ldo = base->r();
        if (rdi->p == rdo->p) rdo = base;

        auto valid = [&](Q* e) {
            return rightOf(e->r()->p, base);
        };

        while (true) {
            Q* lcand = base->r()->o;
            while (valid(lcand) && inCircle(pts[base->r()->p], pts[base->p], pts[lcand->r()->p], pts[lcand->o->r()->p]) > 0) {
                Q* t = lcand->o;
                kill(lcand);
                lcand = t;
            }
            Q* rcand = base->prev();
            while (valid(rcand) && inCircle(pts[base->r()->p], pts[base->p], pts[rcand->r()->p], pts[rcand->prev()->r()->p]) > 0) {
                Q* t = rcand->prev();
                kill(rcand);
                rcand = t;
            }
            bool lv = valid(lcand), rv = valid(rcand);
            if (!lv && !rv) break;
            if (!lv || (rv && inCircle(pts[lcand->r()->p], pts[lcand->p], pts[rcand->p], pts[rcand->r()->p]) > 0)) {
                base = connect(rcand, base->r());
            } else {
                base = connect(base->r(), lcand->r());
            }
        }
        return {ldo, rdo};
    }

    ld integrateInteriorNPVD() {
        auto [le, re] = rec(0, (int)pts.size());

        // Collect all directed primal edges via BFS.
        vector<Q*> edges;
        edges.reserve(6 * pts.size());
        auto push_edge = [&](Q* e) {
            if (!e->mark) {
                e->mark = true;
                edges.push_back(e);
            }
        };
        push_edge(le);
        for (size_t i = 0; i < edges.size(); ++i) {
            Q* e = edges[i];
            push_edge(e->o);
            push_edge(e->r());
        }

        // Mark exterior face (left of le->r()) with tri = -2.
        Q* cur = le->r();
        do {
            cur->tri = -2;
            cur = cur->next();
        } while (cur != le->r());

        // Assign triangle IDs and circumcenters to all interior CCW faces.
        vector<PtD> cc;
        cc.reserve(2 * pts.size());
        for (Q* e : edges) {
            if (e->tri != -1) continue;
            Q* e2 = e->next();
            Q* e3 = e2->next();
            int tid = (int)cc.size();
            e->tri = e2->tri = e3->tri = tid;
            cc.push_back(circumcenter(pts[e->p], pts[e2->p], pts[e3->p]));
        }

        // Sum contributions over all undirected primal edges.
        ld total = 0.0L;
        for (Q* e : edges) {
            Q* sym = e->r();
            if (e > sym) continue; // Process each undirected edge once.

            int t1 = e->tri;
            int t2 = sym->tri;
            if (t1 >= 0 && t2 >= 0) {
                const Pt& u = pts[e->p];
                const Pt& v = pts[sym->p];
                ld s1 = paramOnBisector(cc[t1], u, v, false);
                ld s2 = paramOnBisector(cc[t2], u, v, false);
                total += voronoiEdgeContrib(u, v, false, true, s1, true, s2);
            } else {
                Q* hull_e = (t1 >= 0) ? e : sym;
                int t = hull_e->tri;
                const Pt& u = pts[hull_e->p];
                const Pt& v = pts[hull_e->r()->p];
                ld s1 = paramOnBisector(cc[t], u, v, false);
                total += voronoiEdgeContrib(u, v, false, true, s1, false, 0.0L);
            }
        }
        return total;
    }
};

// -----------------------------------------------------------------------------
// Chew's Randomized O(m) Farthest-Point Delaunay Triangulation (for FPVD)
// -----------------------------------------------------------------------------

struct FPDT {
    struct Tri {
        int v[3];
        int adj[3];
    };

    static vector<Pt> strictConvexHull(const vector<Pt>& pts) {
        int n = (int)pts.size();
        vector<Pt> h;
        h.reserve(n + 1);
        for (int i = 0; i < n; ++i) {
            while (h.size() >= 2 && cross(h[h.size() - 2], h.back(), pts[i]) <= 0) {
                h.pop_back();
            }
            h.push_back(pts[i]);
        }
        size_t lower_sz = h.size();
        for (int i = n - 2; i >= 0; --i) {
            while (h.size() > lower_sz && cross(h[h.size() - 2], h.back(), pts[i]) <= 0) {
                h.pop_back();
            }
            h.push_back(pts[i]);
        }
        h.pop_back();
        return h;
    }

    static ld integrateInteriorFPVD(const vector<Pt>& hull) {
        int m = (int)hull.size();
        vector<int> ord(m);
        iota(ord.begin(), ord.end(), 0);
        mt19937 rng(0x9E3779B9u);
        shuffle(ord.begin(), ord.end(), rng);

        vector<int> prv(m), nxt(m), rec_prv(m), rec_nxt(m);
        for (int i = 0; i < m; ++i) {
            prv[i] = (i == 0) ? (m - 1) : (i - 1);
            nxt[i] = (i + 1 == m) ? 0 : (i + 1);
        }
        for (int k = m - 1; k >= 3; --k) {
            int v = ord[k];
            rec_prv[v] = prv[v];
            rec_nxt[v] = nxt[v];
            nxt[prv[v]] = nxt[v];
            prv[nxt[v]] = prv[v];
        }

        int init[3] = {ord[0], ord[1], ord[2]};
        sort(init, init + 3);

        vector<Tri> tris;
        tris.reserve(m - 2);
        tris.push_back({{init[0], init[1], init[2]}, {-1, -1, -1}});

        vector<int> boundary_tri(m, -1);
        boundary_tri[init[0]] = 0;
        boundary_tri[init[1]] = 0;
        boundary_tri[init[2]] = 0;

        auto replaceNeighbor = [&](int t, int old_n, int new_n) {
            if (t == -1) return;
            for (int e = 0; e < 3; ++e) {
                if (tris[t].adj[e] == old_n) {
                    tris[t].adj[e] = new_n;
                    return;
                }
            }
        };

        vector<int> st;
        st.reserve(64);

        for (int k = 3; k < m; ++k) {
            int v = ord[k];
            int u = rec_prv[v];
            int w = rec_nxt[v];
            int t_opp = boundary_tri[u];

            int e_opp = -1;
            for (int e = 0; e < 3; ++e) {
                if (tris[t_opp].v[e] == u) {
                    e_opp = e;
                    break;
                }
            }

            int t_new = (int)tris.size();
            tris.push_back({{u, v, w}, {-1, -1, t_opp}});
            tris[t_opp].adj[e_opp] = t_new;
            boundary_tri[u] = t_new;
            boundary_tri[v] = t_new;

            st.clear();
            st.push_back(t_new);

            while (!st.empty()) {
                int t = st.back();
                st.pop_back();

                int i = (tris[t].v[0] == v) ? 0 : (tris[t].v[1] == v ? 1 : 2);
                int e_ab = (i + 1) % 3;
                int t2 = tris[t].adj[e_ab];
                if (t2 == -1) continue;

                int a = tris[t].v[e_ab];
                int b = tris[t].v[(i + 2) % 3];

                int j = (tris[t2].adj[0] == t) ? 0 : (tris[t2].adj[1] == t ? 1 : 2);
                int d = tris[t2].v[(j + 2) % 3];

                // Flip if v lies strictly outside the circumcircle of CCW triangle (b, a, d).
                if (inCircle(hull[b], hull[a], hull[d], hull[v]) < 0) {
                    int n_va = tris[t].adj[i];
                    int n_bv = tris[t].adj[(i + 2) % 3];
                    int n_ad = tris[t2].adj[(j + 1) % 3];
                    int n_db = tris[t2].adj[(j + 2) % 3];

                    tris[t] = {{v, a, d}, {n_va, n_ad, t2}};
                    tris[t2] = {{v, d, b}, {t, n_db, n_bv}};

                    if (n_ad != -1) replaceNeighbor(n_ad, t2, t);
                    else boundary_tri[a] = t;

                    if (n_bv != -1) replaceNeighbor(n_bv, t, t2);
                    else boundary_tri[b] = t2;

                    st.push_back(t);
                    st.push_back(t2);
                }
            }
        }

        int num_tris = (int)tris.size();
        vector<PtD> cc(num_tris);
        for (int t = 0; t < num_tris; ++t) {
            cc[t] = circumcenter(hull[tris[t].v[0]], hull[tris[t].v[1]], hull[tris[t].v[2]]);
        }

        ld total = 0.0L;
        for (int t = 0; t < num_tris; ++t) {
            for (int e = 0; e < 3; ++e) {
                int t2 = tris[t].adj[e];
                const Pt& u = hull[tris[t].v[e]];
                const Pt& v = hull[tris[t].v[(e + 1) % 3]];
                if (t2 == -1) {
                    ld s1 = paramOnBisector(cc[t], u, v, true);
                    total += voronoiEdgeContrib(u, v, true, true, s1, false, 0.0L);
                } else if (t < t2) {
                    ld s1 = paramOnBisector(cc[t], u, v, true);
                    ld s2 = paramOnBisector(cc[t2], u, v, true);
                    total += voronoiEdgeContrib(u, v, true, true, s1, true, s2);
                }
            }
        }
        return total;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    ll xl, yl, xr, yr;
    if (!(cin >> xl >> yl >> xr >> yr)) return 0;
    int n;
    cin >> n;

    W_ll = xr - xl;
    H_ll = yr - yl;
    W_global = (ld)W_ll;
    H_global = (ld)H_ll;

    vector<Pt> pts(n);
    for (int i = 0; i < n; ++i) {
        cin >> pts[i].x >> pts[i].y;
        pts[i].x -= xl;
        pts[i].y -= yl;
    }
    sort(pts.begin(), pts.end());

    ld int_min = 0.0L;
    ld int_max = 0.0L;

    // 1. Boundary contributions on Right edge (x = W, y in [0, H])
    {
        vector<Line1D> lines_min(n), lines_max(n);
        for (int i = 0; i < n; ++i) {
            ll m = -2 * pts[i].y;
            ll b = pts[i].x * pts[i].x + pts[i].y * pts[i].y - 2 * pts[i].x * W_ll;
            lines_min[i] = {m, b, pts[i].x, i};
            lines_max[i] = {-m, -b, -pts[i].x, i};
        }
        for (const auto& seg : computeLowerEnvelope(lines_min, 0.0L, H_global)) {
            int_min += contribBoundary(W_global, seg.a, W_global, seg.b, pts[seg.id]);
        }
        for (const auto& seg : computeLowerEnvelope(lines_max, 0.0L, H_global)) {
            int_max += contribBoundary(W_global, seg.a, W_global, seg.b, pts[seg.id]);
        }
    }

    // 2. Boundary contributions on Top edge (y = H, x in [0, W], directed right-to-left)
    {
        vector<Line1D> lines_min(n), lines_max(n);
        for (int i = 0; i < n; ++i) {
            ll m = -2 * pts[i].x;
            ll b = pts[i].x * pts[i].x + pts[i].y * pts[i].y - 2 * pts[i].y * H_ll;
            lines_min[i] = {m, b, pts[i].y, i};
            lines_max[i] = {-m, -b, -pts[i].y, i};
        }
        for (const auto& seg : computeLowerEnvelope(lines_min, 0.0L, W_global)) {
            int_min += contribBoundary(seg.b, H_global, seg.a, H_global, pts[seg.id]);
        }
        for (const auto& seg : computeLowerEnvelope(lines_max, 0.0L, W_global)) {
            int_max += contribBoundary(seg.b, H_global, seg.a, H_global, pts[seg.id]);
        }
    }

    // 3. Interior Voronoi edge contributions
    bool all_collinear = true;
    for (int i = 2; i < n; ++i) {
        if (cross(pts[0], pts[1], pts[i]) != 0) {
            all_collinear = false;
            break;
        }
    }

    if (all_collinear) {
        for (int i = 0; i + 1 < n; ++i) {
            int_min += voronoiEdgeContrib(pts[i], pts[i + 1], false, false, 0.0L, false, 0.0L);
        }
        int_max += voronoiEdgeContrib(pts[0], pts[n - 1], true, false, 0.0L, false, 0.0L);
    } else {
        Delaunay dt(pts);
        int_min += dt.integrateInteriorNPVD();

        vector<Pt> hull = FPDT::strictConvexHull(pts);
        int_max += FPDT::integrateInteriorFPVD(hull);
    }

    const ld PI = acosl(-1.0L);
    ld ans = PI * (int_max - int_min) / (W_global * H_global);
    cout << fixed << setprecision(12) << ans << '\n';
    return 0;
}

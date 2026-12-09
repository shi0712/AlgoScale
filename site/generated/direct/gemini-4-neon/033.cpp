#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <set>
#include <utility>
#include <vector>

using namespace std;

using i64 = long long;
using i128 = __int128_t;

constexpr double PI = 3.141592653589793238462643383279502884;

struct Pt {
    i64 x, y;
};

static vector<Pt> pts;

inline i64 cross(int a, int b, int c) {
    return (pts[b].x - pts[a].x) * (pts[c].y - pts[a].y) -
           (pts[b].y - pts[a].y) * (pts[c].x - pts[a].x);
}

inline bool in_circle(int a, int b, int c, int d) {
    i128 ax = pts[a].x - pts[d].x, ay = pts[a].y - pts[d].y;
    i128 bx = pts[b].x - pts[d].x, by = pts[b].y - pts[d].y;
    i128 cx = pts[c].x - pts[d].x, cy = pts[c].y - pts[d].y;
    i128 a2 = ax * ax + ay * ay;
    i128 b2 = bx * bx + by * by;
    i128 c2 = cx * cx + cy * cy;
    i128 det = a2 * (bx * cy - by * cx)
             - b2 * (ax * cy - ay * cx)
             + c2 * (ax * by - ay * bx);
    return det > 0;
}

// ---------- Guibas-Stolfi Divide & Conquer Delaunay Triangulation ----------

struct Quad {
    Quad* rot;
    Quad* o;
    int p;
    uint8_t idx;
    bool mark;

    inline Quad* r() const { return rot->rot; }
    inline Quad* prev() const { return rot->o->rot; }
    inline int dest() const { return r()->p; }
};

struct QuadEdge {
    Quad q[4];
};

static vector<QuadEdge> qe_pool;
static vector<QuadEdge*> qe_free;

static Quad* make_edge(int orig, int dest) {
    QuadEdge* qe;
    if (!qe_free.empty()) {
        qe = qe_free.back();
        qe_free.pop_back();
    } else {
        qe_pool.emplace_back();
        qe = &qe_pool.back();
    }
    Quad* r = qe->q;
    for (int i = 0; i < 4; ++i) {
        r[i].rot = &r[(i + 1) & 3];
        r[i].o = (i & 1) ? &r[i ^ 2] : &r[i];
        r[i].p = -1;
        r[i].idx = static_cast<uint8_t>(i);
        r[i].mark = false;
    }
    r[0].p = orig;
    r[2].p = dest;
    return &r[0];
}

inline void splice(Quad* a, Quad* b) {
    swap(a->o->rot->o, b->o->rot->o);
    swap(a->o, b->o);
}

static Quad* connect(Quad* a, Quad* b) {
    Quad* q = make_edge(a->dest(), b->p);
    splice(q, a->r()->prev());
    splice(q->r(), b);
    return q;
}

static void kill_edge(Quad* e) {
    splice(e, e->prev());
    splice(e->r(), e->r()->prev());
    Quad* base = e - e->idx;
    qe_free.push_back(reinterpret_cast<QuadEdge*>(base));
}

static vector<int> ord;

static pair<Quad*, Quad*> build_delaunay(int l, int r) {
    int cnt = r - l;
    if (cnt == 2) {
        Quad* a = make_edge(ord[l], ord[l + 1]);
        return {a, a->r()};
    }
    if (cnt == 3) {
        Quad* a = make_edge(ord[l], ord[l + 1]);
        Quad* b = make_edge(ord[l + 1], ord[l + 2]);
        splice(a->r(), b);
        i64 s = cross(ord[l], ord[l + 1], ord[l + 2]);
        if (s > 0) {
            connect(b, a);
            return {a, b->r()};
        } else if (s < 0) {
            Quad* c = connect(b, a);
            return {c->r(), c};
        } else {
            return {a, b->r()};
        }
    }

    int mid = (l + r) >> 1;
    auto [L, A] = build_delaunay(l, mid);
    auto [B, R] = build_delaunay(mid, r);

    while (true) {
        if (cross(A->p, A->dest(), B->p) > 0) {
            A = A->r()->prev();
        } else if (cross(B->p, B->dest(), A->p) < 0) {
            B = B->r()->o;
        } else {
            break;
        }
    }

    Quad* base = connect(B->r(), A);
    if (A->p == L->p) L = base->r();
    if (B->p == R->p) R = base;

    auto valid = [&](Quad* e) -> bool {
        return cross(base->p, base->dest(), e->dest()) < 0;
    };

    while (true) {
        Quad* lc = base->r()->o;
        if (valid(lc)) {
            while (lc->o != base->r() &&
                   in_circle(base->dest(), base->p, lc->dest(), lc->o->dest())) {
                Quad* t = lc->o;
                kill_edge(lc);
                lc = t;
            }
        }
        Quad* rc = base->prev();
        if (valid(rc)) {
            while (rc->prev() != base &&
                   in_circle(base->dest(), base->p, rc->dest(), rc->prev()->dest())) {
                Quad* t = rc->prev();
                kill_edge(rc);
                rc = t;
            }
        }

        bool vl = valid(lc);
        bool vr = valid(rc);
        if (!vl && !vr) break;

        if (!vl || (vr && in_circle(base->dest(), base->p, lc->dest(), rc->dest()))) {
            base = connect(rc, base->r());
        } else {
            base = connect(base->r(), lc->r());
        }
    }

    return {L, R};
}

// ---------- Exact Point-in-Polygon for Voronoi Vertices ----------

struct PolyEdgeExact {
    i64 x1, y1, x2, y2; // x1 < x2
    bool left_to_right;
};

struct VoronoiVertex {
    i64 nx, ny, den; // (nx / den, ny / den), den > 0
    double rad;
};

static vector<PolyEdgeExact> pip_edges;
static i64 pip_cur_nx, pip_cur_ny, pip_cur_den;

struct PipCmp {
    bool operator()(int a, int b) const {
        if (a == b) return false;
        if (a == -1) {
            const auto& e = pip_edges[b];
            i64 dx = e.x2 - e.x1, dy = e.y2 - e.y1;
            i128 lhs = (i128)pip_cur_ny * dx;
            i128 rhs = (i128)e.y1 * pip_cur_den * dx + (i128)dy * (pip_cur_nx - (i128)e.x1 * pip_cur_den);
            return lhs < rhs;
        }
        if (b == -1) {
            const auto& e = pip_edges[a];
            i64 dx = e.x2 - e.x1, dy = e.y2 - e.y1;
            i128 lhs = (i128)e.y1 * pip_cur_den * dx + (i128)dy * (pip_cur_nx - (i128)e.x1 * pip_cur_den);
            i128 rhs = (i128)pip_cur_ny * dx;
            return lhs < rhs;
        }
        const auto& e1 = pip_edges[a];
        const auto& e2 = pip_edges[b];
        i64 dx1 = e1.x2 - e1.x1, dy1 = e1.y2 - e1.y1;
        i64 dx2 = e2.x2 - e2.x1, dy2 = e2.y2 - e2.y1;
        // During edge insert, pip_cur_den == 1 and x = pip_cur_nx
        i128 lhs = ((i128)e1.y1 * dx1 + (i128)dy1 * (pip_cur_nx - e1.x1)) * dx2;
        i128 rhs = ((i128)e2.y1 * dx2 + (i128)dy2 * (pip_cur_nx - e2.x1)) * dx1;
        if (lhs != rhs) return lhs < rhs;
        i128 s1 = (i128)dy1 * dx2;
        i128 s2 = (i128)dy2 * dx1;
        if (s1 != s2) return s1 < s2;
        return a < b;
    }
};

struct PipEvent {
    i64 num, den; // den > 0
    int type;     // 0 = delete, 1 = insert, 2 = query
    int id;
};

static double compute_max_interior_voronoi(int n, const vector<VoronoiVertex>& vverts) {
    pip_edges.clear();
    pip_edges.reserve(n);
    vector<PipEvent> events;
    events.reserve(2 * n + vverts.size());

    for (int i = 0; i < n; ++i) {
        Pt u = pts[i];
        Pt v = pts[(i + 1) % n];
        if (u.x == v.x) continue;
        int id = static_cast<int>(pip_edges.size());
        if (u.x < v.x) {
            pip_edges.push_back({u.x, u.y, v.x, v.y, true});
            events.push_back({u.x, 1, 1, id});
            events.push_back({v.x, 1, 0, id});
        } else {
            pip_edges.push_back({v.x, v.y, u.x, u.y, false});
            events.push_back({v.x, 1, 1, id});
            events.push_back({u.x, 1, 0, id});
        }
    }

    for (int i = 0; i < static_cast<int>(vverts.size()); ++i) {
        events.push_back({vverts[i].nx, vverts[i].den, 2, i});
    }

    sort(events.begin(), events.end(), [](const PipEvent& a, const PipEvent& b) {
        i128 lhs = (i128)a.num * b.den;
        i128 rhs = (i128)b.num * a.den;
        if (lhs != rhs) return lhs < rhs;
        return a.type < b.type;
    });

    set<int, PipCmp> active;
    vector<set<int, PipCmp>::iterator> it_of(pip_edges.size());
    double best = 0.0;

    for (const auto& ev : events) {
        pip_cur_nx = ev.num;
        pip_cur_den = ev.den;
        if (ev.type == 0) {
            active.erase(it_of[ev.id]);
        } else if (ev.type == 1) {
            auto [it, ok] = active.insert(ev.id);
            it_of[ev.id] = it;
        } else {
            pip_cur_ny = vverts[ev.id].ny;
            auto it = active.lower_bound(-1);
            if (it != active.begin()) {
                int below = *prev(it);
                if (pip_edges[below].left_to_right) {
                    best = max(best, vverts[ev.id].rad);
                }
            }
        }
    }
    return best;
}

// ---------- Boundary Check: Does partial P intersect partial U(r)? ----------

struct Neighbor {
    double dist;
    double ang;
};

struct RotSeg {
    double x1, y1, x2, y2; // x1 < x2
    double slope;
    double len;
};

struct Arc {
    double cx, cy;
    double xL, xR;
    double a1, a2; // [a1, a2] in [0, PI] if is_top, else in [-PI, 0]
    bool is_top;
};

static vector<RotSeg> active_segs;
static vector<Arc> active_arcs;
static int num_active_segs = 0;
static double sweep_x = 0.0;
static double sweep_r = 0.0;
static double sweep_r2 = 0.0;

inline double eval_y(int id, double x) {
    if (id < num_active_segs) {
        const auto& s = active_segs[id];
        return s.y1 + s.slope * (x - s.x1);
    }
    const auto& a = active_arcs[id - num_active_segs];
    double dx = x - a.cx;
    double rem = sweep_r2 - dx * dx;
    double dy = rem > 0.0 ? sqrt(rem) : 0.0;
    return a.is_top ? (a.cy + dy) : (a.cy - dy);
}

inline double eval_dy(int id, double x) {
    if (id < num_active_segs) {
        return active_segs[id].slope;
    }
    const auto& a = active_arcs[id - num_active_segs];
    double dx = x - a.cx;
    double rem = sweep_r2 - dx * dx;
    if (rem <= 1e-18) {
        return a.is_top ? 1e100 : -1e100;
    }
    double inv = 1.0 / sqrt(rem);
    return a.is_top ? (-dx * inv) : (dx * inv);
}

struct SweepCmp {
    bool operator()(int a, int b) const {
        if (a == b) return false;
        double ya = eval_y(a, sweep_x);
        double yb = eval_y(b, sweep_x);
        if (fabs(ya - yb) > 1e-10) return ya < yb;
        double dya = eval_dy(a, sweep_x);
        double dyb = eval_dy(b, sweep_x);
        if (fabs(dya - dyb) > 1e-10) return dya < dyb;
        return a < b;
    }
};

static bool seg_arc_intersect(const RotSeg& s, const Arc& a, double r2) {
    if (max(s.x1, a.xL) > min(s.x2, a.xR) + 1e-9) return false;
    double dx = s.x2 - s.x1;
    double dy = s.y2 - s.y1;
    double fx = s.x1 - a.cx;
    double fy = s.y1 - a.cy;
    double A = dx * dx + dy * dy;
    double B = fx * dx + fy * dy;
    double C = fx * fx + fy * fy - r2;
    double disc = B * B - A * C;
    if (disc < 0.0) return false;
    double sq = sqrt(disc);
    double invA = 1.0 / A;
    for (int sgn : {-1, 1}) {
        double t = (-B + sgn * sq) * invA;
        if (t < -1e-11 || t > 1.0 + 1e-11) continue;
        double qx = s.x1 + t * dx;
        double qy = s.y1 + t * dy;
        double ang = atan2(qy - a.cy, qx - a.cx);
        if (a.is_top) {
            if (ang < -PI + 1e-9) ang = PI;
        } else {
            if (ang > PI - 1e-9) ang = -PI;
        }
        if (ang >= a.a1 - 1e-10 && ang <= a.a2 + 1e-10) {
            return true;
        }
    }
    return false;
}

inline bool check_pair(int a, int b) {
    bool a_seg = (a < num_active_segs);
    bool b_seg = (b < num_active_segs);
    if (a_seg == b_seg) return false;
    if (!a_seg) swap(a, b);
    return seg_arc_intersect(active_segs[a], active_arcs[b - num_active_segs], sweep_r2);
}

struct SweepEvent {
    double x;
    int type; // 0 = delete, 1 = insert
    int id;
};

static bool boundary_uncovered(
    double r,
    int n,
    const vector<double>& rx,
    const vector<double>& ry,
    const vector<RotSeg>& all_segs,
    const vector<vector<Neighbor>>& adj
) {
    active_segs.clear();
    double min_x = 1e30, max_x = -1e30, min_y = 1e30, max_y = -1e30;
    double two_r = 2.0 * r;
    for (const auto& s : all_segs) {
        if (s.len > two_r - 1e-12) {
            active_segs.push_back(s);
            min_x = min(min_x, s.x1);
            max_x = max(max_x, s.x2);
            min_y = min(min_y, min(s.y1, s.y2));
            max_y = max(max_y, max(s.y1, s.y2));
        }
    }
    num_active_segs = static_cast<int>(active_segs.size());
    if (num_active_segs == 0) return false;

    active_arcs.clear();
    vector<pair<double, double>> excl;

    auto push_arc = [&](double cx, double cy, double a1, double a2, bool is_top) {
        double xL, xR;
        if (is_top) {
            xL = cx + r * cos(a2);
            xR = cx + r * cos(a1);
        } else {
            xL = cx + r * cos(a1);
            xR = cx + r * cos(a2);
        }
        if (xR <= xL) xR = nextafter(xL, 1e30);
        if (xR < min_x - 1e-9 || xL > max_x + 1e-9) return;
        double y1 = cy + r * sin(a1);
        double y2 = cy + r * sin(a2);
        double y_lo = min(y1, y2);
        double y_hi = max(y1, y2);
        if (is_top && a1 <= PI * 0.5 && a2 >= PI * 0.5) y_hi = cy + r;
        if (!is_top && a1 <= -PI * 0.5 && a2 >= -PI * 0.5) y_lo = cy - r;
        if (y_hi < min_y - 1e-9 || y_lo > max_y + 1e-9) return;
        active_arcs.push_back({cx, cy, xL, xR, a1, a2, is_top});
    };

    for (int u = 0; u < n; ++u) {
        double cx = rx[u], cy = ry[u];
        if (cx + r < min_x - 1e-9 || cx - r > max_x + 1e-9 ||
            cy + r < min_y - 1e-9 || cy - r > max_y + 1e-9) {
            continue;
        }
        excl.clear();
        for (const auto& nb : adj[u]) {
            if (nb.dist >= two_r - 1e-12) continue;
            double ratio = nb.dist / two_r;
            if (ratio > 1.0) ratio = 1.0;
            double alpha = acos(ratio);
            double l = nb.ang - alpha;
            double h = nb.ang + alpha;
            if (l < -PI) {
                excl.emplace_back(l + 2.0 * PI, PI);
                excl.emplace_back(-PI, h);
            } else if (h > PI) {
                excl.emplace_back(l, PI);
                excl.emplace_back(-PI, h - 2.0 * PI);
            } else {
                excl.emplace_back(l, h);
            }
        }
        sort(excl.begin(), excl.end());
        double cur = -PI;
        auto emit_interval = [&](double a1, double a2) {
            if (a2 - a1 <= 1e-12) return;
            if (a1 < -1e-12 && a2 > 1e-12) {
                push_arc(cx, cy, a1, 0.0, false);
                push_arc(cx, cy, 0.0, a2, true);
            } else if (a2 <= 1e-12) {
                push_arc(cx, cy, a1, min(a2, 0.0), false);
            } else {
                push_arc(cx, cy, max(a1, 0.0), a2, true);
            }
        };
        for (const auto& iv : excl) {
            if (iv.first > cur + 1e-12) {
                emit_interval(cur, iv.first);
            }
            if (iv.second > cur) cur = iv.second;
        }
        if (PI > cur + 1e-12) {
            emit_interval(cur, PI);
        }
    }

    int num_arcs = static_cast<int>(active_arcs.size());
    if (num_arcs == 0) return false;

    int total_curves = num_active_segs + num_arcs;
    vector<SweepEvent> events;
    events.reserve(2 * total_curves);
    for (int i = 0; i < num_active_segs; ++i) {
        events.push_back({active_segs[i].x1, 1, i});
        events.push_back({active_segs[i].x2, 0, i});
    }
    for (int i = 0; i < num_arcs; ++i) {
        int id = num_active_segs + i;
        events.push_back({active_arcs[i].xL, 1, id});
        events.push_back({active_arcs[i].xR, 0, id});
    }

    sort(events.begin(), events.end(), [](const SweepEvent& a, const SweepEvent& b) {
        if (a.x != b.x) return a.x < b.x;
        return a.type < b.type;
    });

    sweep_r = r;
    sweep_r2 = r * r;
    set<int, SweepCmp> active;
    vector<set<int, SweepCmp>::iterator> it_of(total_curves);

    for (const auto& ev : events) {
        sweep_x = ev.x;
        if (ev.type == 1) {
            auto [it, ok] = active.insert(ev.id);
            it_of[ev.id] = it;
            if (it != active.begin()) {
                if (check_pair(*prev(it), ev.id)) return true;
            }
            auto nxt = next(it);
            if (nxt != active.end()) {
                if (check_pair(ev.id, *nxt)) return true;
            }
        } else {
            auto it = it_of[ev.id];
            bool has_prev = (it != active.begin());
            auto nxt = next(it);
            bool has_next = (nxt != active.end());
            int p_id = has_prev ? *prev(it) : -1;
            int n_id = has_next ? *nxt : -1;
            active.erase(it);
            if (has_prev && has_next) {
                if (check_pair(p_id, n_id)) return true;
            }
        }
    }

    return false;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    pts.resize(n);
    for (int i = 0; i < n; ++i) {
        cin >> pts[i].x >> pts[i].y;
    }

    // 1. Build Delaunay triangulation
    ord.resize(n);
    for (int i = 0; i < n; ++i) ord[i] = i;
    sort(ord.begin(), ord.end(), [](int a, int b) {
        if (pts[a].x != pts[b].x) return pts[a].x < pts[b].x;
        return pts[a].y < pts[b].y;
    });

    qe_pool.reserve(3 * n + 64);
    auto [L, R] = build_delaunay(0, n);

    // Traverse all half-edges to collect Delaunay neighbors and Voronoi vertices
    vector<Quad*> st;
    st.reserve(6 * n);
    L->mark = true;
    st.push_back(L);

    vector<vector<int>> del_adj(n);
    vector<VoronoiVertex> vverts;
    vverts.reserve(2 * n);

    while (!st.empty()) {
        Quad* e = st.back();
        st.pop_back();
        del_adj[e->p].push_back(e->dest());

        Quad* e1 = e->r()->prev();
        Quad* e2 = e1->r()->prev();
        if (e2->r()->prev() == e) {
            int a = e->p, b = e1->p, c = e2->p;
            if (a < b && a < c && cross(a, b, c) > 0) {
                i64 bx = pts[b].x - pts[a].x, by = pts[b].y - pts[a].y;
                i64 cx = pts[c].x - pts[a].x, cy = pts[c].y - pts[a].y;
                i64 den = 2 * (bx * cy - by * cx);
                i64 b2 = bx * bx + by * by;
                i64 c2 = cx * cx + cy * cy;
                i64 nwx = b2 * cy - c2 * by;
                i64 nwy = bx * c2 - cx * b2;
                i64 nx = pts[a].x * den + nwx;
                i64 ny = pts[a].y * den + nwy;
                double rad = hypot(static_cast<double>(nwx), static_cast<double>(nwy)) /
                             static_cast<double>(den);
                vverts.push_back({nx, ny, den, rad});
            }
        }

        Quad* nexts[3] = {e->o, e->r(), e1};
        for (Quad* q : nexts) {
            if (!q->mark) {
                q->mark = true;
                st.push_back(q);
            }
        }
    }

    // 2. Maximum circumradius of Voronoi vertices inside P
    double lo = compute_max_interior_voronoi(n, vverts);

    // 3. Upper bound: half the longest polygon edge
    double max_edge_len = 0.0;
    for (int i = 0; i < n; ++i) {
        int j = (i + 1) % n;
        double len = hypot(static_cast<double>(pts[j].x - pts[i].x),
                           static_cast<double>(pts[j].y - pts[i].y));
        if (len > max_edge_len) max_edge_len = len;
    }
    double hi = max(lo, 0.5 * max_edge_len);

    if (hi - lo <= 1e-8 * max(1.0, lo)) {
        cout << fixed << setprecision(10) << lo << '\n';
        return 0;
    }

    // 4. Rotate coordinates so no polygon edge is vertical
    double theta = 0.37123456789;
    vector<double> rx(n), ry(n);
    while (true) {
        double cs = cos(theta), sn = sin(theta);
        bool ok = true;
        for (int i = 0; i < n; ++i) {
            rx[i] = pts[i].x * cs - pts[i].y * sn;
            ry[i] = pts[i].x * sn + pts[i].y * cs;
        }
        for (int i = 0; i < n; ++i) {
            int j = (i + 1) % n;
            if (fabs(rx[i] - rx[j]) < 1e-4) {
                ok = false;
                break;
            }
        }
        if (ok) break;
        theta += 0.1234567;
    }

    vector<RotSeg> all_segs;
    all_segs.reserve(n);
    for (int i = 0; i < n; ++i) {
        int j = (i + 1) % n;
        double x1 = rx[i], y1 = ry[i], x2 = rx[j], y2 = ry[j];
        if (x1 > x2) {
            swap(x1, x2);
            swap(y1, y2);
        }
        double len = hypot(x2 - x1, y2 - y1);
        all_segs.push_back({x1, y1, x2, y2, (y2 - y1) / (x2 - x1), len});
    }

    vector<vector<Neighbor>> adj(n);
    for (int u = 0; u < n; ++u) {
        adj[u].reserve(del_adj[u].size());
        for (int v : del_adj[u]) {
            double dx = rx[v] - rx[u];
            double dy = ry[v] - ry[u];
            adj[u].push_back({hypot(dx, dy), atan2(dy, dx)});
        }
    }

    // Quick check if lo already covers the boundary
    double test_lo = lo + 1e-8 * max(1.0, lo);
    if (test_lo < hi && !boundary_uncovered(test_lo, n, rx, ry, all_segs, adj)) {
        cout << fixed << setprecision(10) << lo << '\n';
        return 0;
    }

    // 5. Binary search for the boundary radius
    while (hi - lo > 1e-8 * max(1.0, lo)) {
        double mid = 0.5 * (lo + hi);
        if (boundary_uncovered(mid, n, rx, ry, all_segs, adj)) {
            lo = mid;
        } else {
            hi = mid;
        }
    }

    cout << fixed << setprecision(10) << 0.5 * (lo + hi) << '\n';
    return 0;
}

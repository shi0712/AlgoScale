#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using i128 = __int128_t;
using u128 = __uint128_t;

struct Pt { ll x, y; };

static inline i128 cross128(ll ax, ll ay, ll bx, ll by) {
    return (i128)ax * by - (i128)ay * bx;
}
static inline i128 orient(const Pt& a, const Pt& b, const Pt& c) {
    return (i128)(b.x - a.x) * (c.y - a.y) - (i128)(b.y - a.y) * (c.x - a.x);
}
static inline i128 inCircleLL(const Pt& a, const Pt& b, const Pt& c, const Pt& d) {
    i128 ax = (i128)a.x - d.x, ay = (i128)a.y - d.y;
    i128 bx = (i128)b.x - d.x, by = (i128)b.y - d.y;
    i128 cx = (i128)c.x - d.x, cy = (i128)c.y - d.y;
    i128 as = ax * ax + ay * ay;
    i128 bs = bx * bx + by * by;
    i128 cs = cx * cx + cy * cy;
    return ax * (by * cs - bs * cy)
         - ay * (bx * cs - bs * cx)
         + as * (bx * cy - by * cx);
}

/* ---------- 256-bit unsigned helpers for incircle with super triangle ---------- */
struct U256 {
    uint64_t w[4];
};
static inline U256 u256_zero() { U256 r{}; return r; }
static inline bool u256_is_zero(const U256& a) {
    return (a.w[0] | a.w[1] | a.w[2] | a.w[3]) == 0;
}
static inline int u256_cmp(const U256& a, const U256& b) {
    for (int i = 3; i >= 0; --i) {
        if (a.w[i] != b.w[i]) return a.w[i] < b.w[i] ? -1 : 1;
    }
    return 0;
}
static inline U256 u256_add(const U256& a, const U256& b) {
    U256 r;
    unsigned __int128 carry = 0;
    for (int i = 0; i < 4; ++i) {
        unsigned __int128 cur = (unsigned __int128)a.w[i] + b.w[i] + carry;
        r.w[i] = (uint64_t)cur;
        carry = cur >> 64;
    }
    return r;
}
// correct u256_sub
static inline U256 u256_sub2(const U256& a, const U256& b) {
    U256 r;
    uint64_t borrow = 0;
    for (int i = 0; i < 4; ++i) {
        uint64_t ai = a.w[i];
        uint64_t bi = b.w[i];
        uint64_t t = ai - bi;
        uint64_t b1 = (ai < bi);
        uint64_t t2 = t - borrow;
        uint64_t b2 = (t < borrow);
        r.w[i] = t2;
        borrow = b1 | b2;
    }
    return r;
}
static inline U256 u256_mul(const U256& a, const U256& b) {
    U256 r{}; // low 256 bits
    for (int i = 0; i < 4; ++i) {
        if (!a.w[i]) continue;
        unsigned __int128 carry = 0;
        for (int j = 0; i + j < 4; ++j) {
            unsigned __int128 cur = (unsigned __int128)a.w[i] * b.w[j]
                                  + r.w[i + j] + carry;
            r.w[i + j] = (uint64_t)cur;
            carry = cur >> 64;
        }
    }
    return r;
}
static inline U256 u256_from_u128(u128 v) {
    U256 r{};
    r.w[0] = (uint64_t)v;
    r.w[1] = (uint64_t)(v >> 64);
    return r;
}
struct SBig {
    bool neg = false;
    U256 mag{};
};
static inline void big_add_term(SBig& acc, bool neg, const U256& mag) {
    if (u256_is_zero(mag)) return;
    if (u256_is_zero(acc.mag)) {
        acc.neg = neg;
        acc.mag = mag;
        return;
    }
    if (acc.neg == neg) {
        acc.mag = u256_add(acc.mag, mag);
    } else {
        int c = u256_cmp(acc.mag, mag);
        if (c >= 0) {
            acc.mag = u256_sub2(acc.mag, mag);
            if (c == 0) acc.neg = false;
        } else {
            acc.mag = u256_sub2(mag, acc.mag);
            acc.neg = neg;
        }
    }
}
static inline U256 abs_i128(i128 v) {
    if (v < 0) v = -v;
    return u256_from_u128((u128)v);
}
static inline U256 abs_ll(ll v) {
    if (v < 0) v = -v;
    return u256_from_u128((u128)(unsigned long long)v);
}
static inline U256 mul3(const U256& a, const U256& b, const U256& c) {
    return u256_mul(u256_mul(a, b), c);
}
static int inCircleBig(const Pt& a, const Pt& b, const Pt& c, const Pt& d) {
    ll ax = a.x - d.x, ay = a.y - d.y;
    ll bx = b.x - d.x, by = b.y - d.y;
    ll cx = c.x - d.x, cy = c.y - d.y;
    i128 ax2 = (i128)ax * ax, ay2 = (i128)ay * ay;
    i128 bx2 = (i128)bx * bx, by2 = (i128)by * by;
    i128 cx2 = (i128)cx * cx, cy2 = (i128)cy * cy;
    i128 as = ax2 + ay2, bs = bx2 + by2, cs = cx2 + cy2;
    U256 Ax = abs_ll(ax), Ay = abs_ll(ay);
    U256 Bx = abs_ll(bx), By = abs_ll(by);
    U256 Cx = abs_ll(cx), Cy = abs_ll(cy);
    U256 As = abs_i128(as), Bs = abs_i128(bs), Cs = abs_i128(cs);
    bool sax = ax < 0, say = ay < 0;
    bool sbx = bx < 0, sby = by < 0;
    bool scx = cx < 0, scy = cy < 0;
    SBig acc;
    // + ax*by*cs
    big_add_term(acc, sax ^ sby, mul3(Ax, By, Cs));
    // - ax*bs*cy
    big_add_term(acc, sax ^ scy ^ true, mul3(Ax, Bs, Cy));
    // - ay*bx*cs
    big_add_term(acc, say ^ sbx ^ true, mul3(Ay, Bx, Cs));
    // + ay*bs*cx
    big_add_term(acc, say ^ scx, mul3(Ay, Bs, Cx));
    // + as*bx*cy
    big_add_term(acc, sbx ^ scy, mul3(As, Bx, Cy));
    // - as*by*cx
    big_add_term(acc, sby ^ scx ^ true, mul3(As, By, Cx));
    if (u256_is_zero(acc.mag)) return 0;
    return acc.neg ? -1 : 1;
}

/* ---------- nearest Delaunay via Bowyer-Watson + history DAG ---------- */
struct BWTri {
    int v[3];
    int nb[3];
    int headChild;
    bool alive;
    int seen;
};
struct DelaunayBuilder {
    vector<Pt> P;
    int nReal;
    vector<BWTri> tris;
    vector<int> linkChild, linkNext;
    int stamp = 0;

    int addTri(int a, int b, int c) {
        BWTri t;
        t.v[0] = a; t.v[1] = b; t.v[2] = c;
        t.nb[0] = t.nb[1] = t.nb[2] = -1;
        t.headChild = -1;
        t.alive = true;
        t.seen = 0;
        tris.push_back(t);
        return (int)tris.size() - 1;
    }
    inline int findEdge(int t, int u, int v) const {
        for (int i = 0; i < 3; ++i)
            if (tris[t].v[i] == u && tris[t].v[(i + 1) % 3] == v) return i;
        return -1;
    }
    inline void addChild(int parent, int child) {
        linkChild.push_back(child);
        linkNext.push_back(tris[parent].headChild);
        tris[parent].headChild = (int)linkChild.size() - 1;
    }
    inline bool inCirc(int t, const Pt& p) const {
        int a = tris[t].v[0], b = tris[t].v[1], c = tris[t].v[2];
        if (a < nReal && b < nReal && c < nReal)
            return inCircleLL(P[a], P[b], P[c], p) > 0;
        return inCircleBig(P[a], P[b], P[c], p) > 0;
    }
    inline bool pointInTri(int t, const Pt& p) const {
        int a = tris[t].v[0], b = tris[t].v[1], c = tris[t].v[2];
        return orient(P[a], P[b], p) >= 0 &&
               orient(P[b], P[c], p) >= 0 &&
               orient(P[c], P[a], p) >= 0;
    }
    int locate(const Pt& p) {
        int cur = 0;
        while (!tris[cur].alive) {
            int found = -1;
            for (int lk = tris[cur].headChild; lk != -1; lk = linkNext[lk]) {
                int ch = linkChild[lk];
                if (pointInTri(ch, p)) { found = ch; break; }
            }
            if (found == -1) {
                // should never happen
                // fallback: scan all alive triangles (very rare)
                for (int i = 0; i < (int)tris.size(); ++i)
                    if (tris[i].alive && pointInTri(i, p)) { found = i; break; }
                if (found == -1) { cerr << "locate fail\n"; exit(1); }
            }
            cur = found;
        }
        return cur;
    }

    void build(const vector<Pt>& pts) {
        nReal = (int)pts.size();
        P = pts;
        const ll M = 1000000000000000LL; // 1e15
        P.push_back(Pt{-M, -M});
        P.push_back(Pt{ M, -M});
        P.push_back(Pt{ 0,  M});
        int N = nReal + 3;
        tris.clear();
        linkChild.clear(); linkNext.clear();
        tris.reserve((size_t)nReal * 4 + 16);
        linkChild.reserve((size_t)nReal * 20);
        linkNext.reserve((size_t)nReal * 20);
        int root = addTri(nReal, nReal + 1, nReal + 2);
        (void)root;

        vector<int> order(nReal);
        iota(order.begin(), order.end(), 0);
        mt19937 rng(712367821);
        shuffle(order.begin(), order.end(), rng);

        vector<int> edgeAt(N, -1);
        vector<int> touched;
        vector<int> cavity, st, boundaryB, boundaryU, boundaryV, boundaryNb, newIds;

        for (int idx = 0; idx < nReal; ++idx) {
            int pi = order[idx];
            const Pt& p = P[pi];
            int loc = locate(p);
            if (!inCirc(loc, p)) {
                // p is inside loc, so must be strictly in circumcircle
                // unless degenerate; still cavity should work
            }
            ++stamp;
            cavity.clear();
            st.clear();
            tris[loc].seen = stamp;
            st.push_back(loc);
            while (!st.empty()) {
                int t = st.back(); st.pop_back();
                cavity.push_back(t);
                for (int e = 0; e < 3; ++e) {
                    int nb = tris[t].nb[e];
                    if (nb != -1 && tris[nb].alive && tris[nb].seen != stamp) {
                        if (inCirc(nb, p)) {
                            tris[nb].seen = stamp;
                            st.push_back(nb);
                        }
                    }
                }
            }
            // collect boundary edges
            boundaryB.clear(); boundaryU.clear(); boundaryV.clear(); boundaryNb.clear();
            touched.clear();
            for (int t : cavity) {
                for (int e = 0; e < 3; ++e) {
                    int nb = tris[t].nb[e];
                    if (nb == -1 || tris[nb].seen != stamp) {
                        int u = tris[t].v[e];
                        int v = tris[t].v[(e + 1) % 3];
                        boundaryU.push_back(u);
                        boundaryV.push_back(v);
                        boundaryNb.push_back(nb);
                    }
                }
            }
            int k = (int)boundaryU.size();
            newIds.resize(k);
            for (int j = 0; j < k; ++j) {
                int u = boundaryU[j], v = boundaryV[j];
                int nt = addTri(u, v, pi);
                newIds[j] = nt;
                int nb = boundaryNb[j];
                tris[nt].nb[0] = nb;
                if (nb != -1) {
                    int f = findEdge(nb, v, u);
                    tris[nb].nb[f] = nt;
                }
                // record boundary edge origin -> index
                edgeAt[u] = j;
                touched.push_back(u);
            }
            // link fan edges
            for (int j = 0; j < k; ++j) {
                int v = boundaryV[j];
                int jn = edgeAt[v];
                if (jn < 0) { cerr << "boundary cycle fail\n"; exit(1); }
                int nt = newIds[j], ntn = newIds[jn];
                tris[nt].nb[1] = ntn;   // edge v -> p
                tris[ntn].nb[2] = nt;   // edge p -> v
            }
            for (int u : touched) edgeAt[u] = -1;
            // mark old dead and add history links
            for (int t : cavity) tris[t].alive = false;
            for (int t : cavity) {
                for (int nt : newIds) addChild(t, nt);
            }
        }
    }
};

/* ---------- convex hull (strict, CCW) ---------- */
vector<Pt> convexHull(vector<Pt> pts) {
    sort(pts.begin(), pts.end(), [](const Pt& a, const Pt& b) {
        return a.x < b.x || (a.x == b.x && a.y < b.y);
    });
    pts.erase(unique(pts.begin(), pts.end(), [](const Pt& a, const Pt& b) {
        return a.x == b.x && a.y == b.y;
    }), pts.end());
    int m = (int)pts.size();
    if (m <= 1) return pts;
    vector<Pt> h;
    h.reserve(2 * m);
    for (int i = 0; i < m; ++i) {
        while (h.size() >= 2 && orient(h[h.size() - 2], h.back(), pts[i]) <= 0)
            h.pop_back();
        h.push_back(pts[i]);
    }
    size_t lower = h.size();
    for (int i = m - 2; i >= 0; --i) {
        while (h.size() > lower && orient(h[h.size() - 2], h.back(), pts[i]) <= 0)
            h.pop_back();
        h.push_back(pts[i]);
    }
    h.pop_back();
    return h;
}

/* ---------- farthest Delaunay by incremental flips on convex hull ---------- */
struct FTri { int v[3]; int nb[3]; bool alive; };

vector<vector<int>> farthestNeighbors(const vector<Pt>& H) {
    int m = (int)H.size();
    vector<vector<int>> adj(m);
    if (m <= 1) return adj;
    if (m == 2) {
        adj[0].push_back(1);
        adj[1].push_back(0);
        return adj;
    }
    vector<FTri> tris;
    tris.reserve((size_t)m * 4 + 16);
    auto newTri = [&](int a, int b, int c) {
        FTri t; t.v[0]=a; t.v[1]=b; t.v[2]=c;
        t.nb[0]=t.nb[1]=t.nb[2]=-1; t.alive=true;
        tris.push_back(t);
        return (int)tris.size()-1;
    };
    auto findEdge = [&](int t, int u, int v) {
        for (int i = 0; i < 3; ++i)
            if (tris[t].v[i] == u && tris[t].v[(i+1)%3] == v) return i;
        return -1;
    };
    auto linkEdge = [&](int t, int u, int v, int o) {
        int e = findEdge(t, u, v);
        tris[t].nb[e] = o;
        if (o != -1) {
            int f = findEdge(o, v, u);
            tris[o].nb[f] = t;
        }
    };
    mt19937 rng(987654321);
    vector<int> order(m);
    iota(order.begin(), order.end(), 0);
    shuffle(order.begin(), order.end(), rng);
    set<int> S;
    vector<int> nxt(m, -1), hullTri(m, -1), hullE(m, -1);
    for (int idx = 0; idx < m; ++idx) {
        int p = order[idx];
        if (idx < 3) {
            S.insert(p);
            if (idx == 2) {
                vector<int> v(S.begin(), S.end());
                int a=v[0], b=v[1], c=v[2];
                int t = newTri(a,b,c);
                nxt[a]=b; nxt[b]=c; nxt[c]=a;
                hullTri[a]=hullTri[b]=hullTri[c]=t;
                hullE[a]=0; hullE[b]=1; hullE[c]=2;
            }
            continue;
        }
        auto itSucc = S.lower_bound(p);
        int succ = (itSucc == S.end() ? *S.begin() : *itSucc);
        int pred = (itSucc == S.begin() ? *prev(S.end()) : *prev(itSucc));
        S.insert(p);
        int oldT = hullTri[pred];
        int t = newTri(pred, p, succ);
        linkEdge(t, succ, pred, oldT);
        nxt[pred] = p; nxt[p] = succ;
        hullTri[pred] = t; hullE[pred] = findEdge(t, pred, p);
        hullTri[p] = t; hullE[p] = findEdge(t, p, succ);
        vector<pair<int,int>> st;
        st.push_back({t,0}); st.push_back({t,1}); st.push_back({t,2});
        while (!st.empty()) {
            auto [ti, ei] = st.back(); st.pop_back();
            if (!tris[ti].alive) continue;
            int u = tris[ti].v[ei], v = tris[ti].v[(ei+1)%3];
            int tj = tris[ti].nb[ei];
            if (tj == -1) continue;
            int fj = findEdge(tj, v, u);
            int c = tris[ti].v[(ei+2)%3];
            int d = tris[tj].v[(fj+2)%3];
            if (inCircleLL(H[u], H[v], H[c], H[d]) < 0) {
                int nb_bc = tris[ti].nb[(ei+1)%3];
                int nb_ca = tris[ti].nb[(ei+2)%3];
                int nb_ad = tris[tj].nb[(fj+1)%3];
                int nb_db = tris[tj].nb[(fj+2)%3];
                tris[ti].alive = false; tris[tj].alive = false;
                int n1 = newTri(u, d, c);
                int n2 = newTri(v, c, d);
                linkEdge(n1, u, d, nb_ad);
                linkEdge(n2, d, v, nb_db);
                linkEdge(n2, v, c, nb_bc);
                linkEdge(n1, d, c, n2);
                linkEdge(n1, c, u, nb_ca);
                for (int nid : {n1, n2}) {
                    for (int e = 0; e < 3; ++e) {
                        if (tris[nid].nb[e] == -1) {
                            int o = tris[nid].v[e], de = tris[nid].v[(e+1)%3];
                            if (nxt[o] == de && S.count(o)) {
                                hullTri[o] = nid; hullE[o] = e;
                            }
                        }
                    }
                }
                for (int nid : {n1, n2})
                    for (int e = 0; e < 3; ++e)
                        if (tris[nid].nb[e] != -1) st.push_back({nid, e});
            }
        }
    }
    for (int ti = 0; ti < (int)tris.size(); ++ti) {
        if (!tris[ti].alive) continue;
        int a=tris[ti].v[0], b=tris[ti].v[1], c=tris[ti].v[2];
        adj[a].push_back(b); adj[b].push_back(a);
        adj[b].push_back(c); adj[c].push_back(b);
        adj[c].push_back(a); adj[a].push_back(c);
    }
    for (int i = 0; i < m; ++i) {
        sort(adj[i].begin(), adj[i].end());
        adj[i].erase(unique(adj[i].begin(), adj[i].end()), adj[i].end());
    }
    return adj;
}

/* ---------- half-plane intersection for one cell ---------- */
struct Line {
    ll A, B, C; // A*x + B*y <= C
    long double off;
};
static inline ll dirX(const Line& l) { return -l.B; }
static inline ll dirY(const Line& l) { return l.A; }
static inline int halfDir(ll dx, ll dy) {
    return (dy > 0 || (dy == 0 && dx > 0)) ? 0 : 1;
}
static inline bool sameDir(const Line& a, const Line& b) {
    ll ax = -a.B, ay = a.A, bx = -b.B, by = b.A;
    if (halfDir(ax, ay) != halfDir(bx, by)) return false;
    return cross128(ax, ay, bx, by) == 0;
}
static inline bool lineInside(const Line& l, long double x, long double y) {
    long double v = (long double)l.A * x + (long double)l.B * y - (long double)l.C;
    long double sc = fabsl((long double)l.A * x) + fabsl((long double)l.B * y) + fabsl((long double)l.C) + 1.0L;
    return v <= 1e-13L * sc;
}
static inline bool intersectLines(const Line& l1, const Line& l2, long double& x, long double& y) {
    i128 det = (i128)l1.A * l2.B - (i128)l2.A * l1.B;
    if (det == 0) return false;
    i128 nx = (i128)l1.C * l2.B - (i128)l2.C * l1.B;
    i128 ny = (i128)l1.A * l2.C - (i128)l2.A * l1.C;
    x = (long double)nx / (long double)det;
    y = (long double)ny / (long double)det;
    return true;
}
// returns polygon vertices CCW in poly
void buildCellPolygon(vector<Line>& lines, vector<pair<long double,long double>>& poly,
                      ll xl, ll yl, ll xr, ll yr) {
    int n = (int)lines.size();
    for (auto& l : lines) {
        long double nn = sqrtl((long double)l.A * l.A + (long double)l.B * l.B);
        l.off = (long double)l.C / nn;
    }
    sort(lines.begin(), lines.end(), [](const Line& a, const Line& b) {
        ll ax = -a.B, ay = a.A, bx = -b.B, by = b.A;
        int ha = halfDir(ax, ay), hb = halfDir(bx, by);
        if (ha != hb) return ha < hb;
        i128 cr = cross128(ax, ay, bx, by);
        if (cr != 0) return cr > 0;
        if (a.off != b.off) return a.off < b.off;
        return false;
    });
    // deduplicate same direction, keep first (tightest)
    vector<Line> uniq;
    uniq.reserve(n);
    for (int i = 0; i < n; ++i) {
        if (!uniq.empty() && sameDir(uniq.back(), lines[i])) continue;
        uniq.push_back(lines[i]);
    }
    lines.swap(uniq);
    n = (int)lines.size();
    // HPI deque
    vector<Line> dq;
    dq.reserve(n);
    bool ok = true;
    auto outside = [&](const Line& l, long double x, long double y) {
        return !lineInside(l, x, y);
    };
    for (int i = 0; i < n; ++i) {
        const Line& l = lines[i];
        while ((int)dq.size() >= 2) {
            long double x, y;
            if (!intersectLines(dq[dq.size()-2], dq.back(), x, y)) {
                // opposite parallel adjacent -> use fallback
                ok = false; break;
            }
            if (outside(l, x, y)) dq.pop_back(); else break;
        }
        if (!ok) break;
        while ((int)dq.size() >= 2) {
            long double x, y;
            if (!intersectLines(dq[0], dq[1], x, y)) { ok = false; break; }
            if (outside(l, x, y)) dq.erase(dq.begin()); else break;
        }
        if (!ok) break;
        dq.push_back(l);
    }
    if (ok) {
        while ((int)dq.size() >= 3) {
            long double x, y;
            if (!intersectLines(dq[dq.size()-2], dq.back(), x, y)) { ok = false; break; }
            if (outside(dq.front(), x, y)) dq.pop_back(); else break;
        }
        while (ok && (int)dq.size() >= 3) {
            long double x, y;
            if (!intersectLines(dq[0], dq[1], x, y)) { ok = false; break; }
            if (outside(dq.back(), x, y)) dq.erase(dq.begin()); else break;
        }
    }
    poly.clear();
    if (ok && (int)dq.size() >= 3) {
        int k = (int)dq.size();
        bool good = true;
        for (int i = 0; i < k; ++i) {
            long double x, y;
            if (!intersectLines(dq[i], dq[(i+1)%k], x, y)) { good = false; break; }
            poly.push_back({x, y});
        }
        if (!good) ok = false;
    } else ok = false;
    if (!ok || poly.size() < 3) {
        // fallback: clip the actual rectangle by all lines (Sutherland-Hodgman)
        poly.clear();
        poly.push_back({(long double)xl, (long double)yl});
        poly.push_back({(long double)xr, (long double)yl});
        poly.push_back({(long double)xr, (long double)yr});
        poly.push_back({(long double)xl, (long double)yr});
        for (const Line& l : lines) {
            vector<pair<long double,long double>> np;
            int m = (int)poly.size();
            if (m == 0) break;
            for (int i = 0; i < m; ++i) {
                auto a = poly[i], b = poly[(i+1)%m];
                bool ina = lineInside(l, a.first, a.second);
                bool inb = lineInside(l, b.first, b.second);
                if (ina) np.push_back(a);
                if (ina != inb) {
                    long double va = (long double)l.A * a.first + (long double)l.B * a.second - (long double)l.C;
                    long double vb = (long double)l.A * b.first + (long double)l.B * b.second - (long double)l.C;
                    long double t = va / (va - vb);
                    np.push_back({a.first + (b.first - a.first) * t,
                                  a.second + (b.second - a.second) * t});
                }
            }
            poly.swap(np);
        }
    }
}

// integrate (x-qx)^2 + (y-qy)^2 over polygon (returns signed? ensure CCW positive)
long double integrateCell(const vector<pair<long double,long double>>& poly, const Pt& q) {
    int n = (int)poly.size();
    if (n < 3) return 0;
    long double area = 0, Ix = 0, Iy = 0, Ixx = 0, Iyy = 0;
    for (int i = 0; i < n; ++i) {
        long double x1 = poly[i].first, y1 = poly[i].second;
        long double x2 = poly[(i+1)%n].first, y2 = poly[(i+1)%n].second;
        long double cr = x1 * y2 - x2 * y1;
        area += cr;
        Ix += (x1 + x2) * cr;
        Iy += (y1 + y2) * cr;
        Ixx += (x1*x1 + x1*x2 + x2*x2) * cr;
        Iyy += (y1*y1 + y1*y2 + y2*y2) * cr;
    }
    area /= 2.0L;
    Ix /= 6.0L;
    Iy /= 6.0L;
    Ixx /= 12.0L;
    Iyy /= 12.0L;
    long double qx = q.x, qy = q.y;
    long double q2 = qx*qx + qy*qy;
    long double res = Ixx + Iyy - 2.0L*qx*Ix - 2.0L*qy*Iy + q2*area;
    if (area < 0) {
        // formulas all negated if CW; res should be negated to positive integral
        res = -res;
    }
    return res;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    long long xl, yl, xr, yr;
    if (!(cin >> xl >> yl >> xr >> yr)) return 0;
    int n; cin >> n;
    vector<Pt> pts(n);
    for (int i = 0; i < n; ++i) cin >> pts[i].x >> pts[i].y;

    // Build nearest Delaunay
    DelaunayBuilder db;
    db.build(pts);

    int N = n + 3;
    vector<vector<int>> nadj(n);
    for (int ti = 0; ti < (int)db.tris.size(); ++ti) {
        if (!db.tris[ti].alive) continue;
        int v[3] = {db.tris[ti].v[0], db.tris[ti].v[1], db.tris[ti].v[2]};
        for (int e = 0; e < 3; ++e) {
            int u = v[e], w = v[(e+1)%3];
            if (u < n && w < n && u < w) {
                nadj[u].push_back(w);
                nadj[w].push_back(u);
            }
        }
    }
    for (int i = 0; i < n; ++i) {
        sort(nadj[i].begin(), nadj[i].end());
        nadj[i].erase(unique(nadj[i].begin(), nadj[i].end()), nadj[i].end());
    }

    // Convex hull for farthest
    vector<Pt> H = convexHull(pts);
    int h = (int)H.size();
    vector<vector<int>> fadj = farthestNeighbors(H);

    // rectangle lines base
    Line rectL[4] = {
        {-1, 0, -xl, 0}, // x >= xl
        { 1, 0,  xr, 0}, // x <= xr
        { 0,-1, -yl, 0}, // y >= yl
        { 0, 1,  yr, 0}  // y <= yr
    };

    vector<Line> lines;
    vector<pair<long double,long double>> poly;

    long double nearestInt = 0;
    for (int i = 0; i < n; ++i) {
        lines.clear();
        lines.reserve(nadj[i].size() + 4);
        for (int r = 0; r < 4; ++r) lines.push_back(rectL[r]);
        ll xi = pts[i].x, yi = pts[i].y;
        ll qi2 = xi*xi + yi*yi;
        for (int j : nadj[i]) {
            ll xj = pts[j].x, yj = pts[j].y;
            ll qj2 = xj*xj + yj*yj;
            // |p-qi|^2 <= |p-qj|^2  => 2 p.(qj-qi) <= qj2-qi2
            lines.push_back({2*(xj-xi), 2*(yj-yi), qj2 - qi2, 0});
        }
        buildCellPolygon(lines, poly, xl, yl, xr, yr);
        if (poly.size() >= 3) nearestInt += integrateCell(poly, pts[i]);
    }

    long double farthestInt = 0;
    for (int i = 0; i < h; ++i) {
        lines.clear();
        lines.reserve(fadj[i].size() + 4);
        for (int r = 0; r < 4; ++r) lines.push_back(rectL[r]);
        ll xi = H[i].x, yi = H[i].y;
        ll qi2 = xi*xi + yi*yi;
        for (int j : fadj[i]) {
            ll xj = H[j].x, yj = H[j].y;
            ll qj2 = xj*xj + yj*yj;
            // farthest cell of i: |p-Hi|^2 >= |p-Hj|^2
            // => 2 p.(Hi-Hj) <= Hi2-Hj2
            lines.push_back({2*(xi-xj), 2*(yi-yj), qi2 - qj2, 0});
        }
        buildCellPolygon(lines, poly, xl, yl, xr, yr);
        if (poly.size() >= 3) farthestInt += integrateCell(poly, H[i]);
    }

    long double rectArea = (long double)(xr - xl) * (long double)(yr - yl);
    const long double PI = acosl(-1.0L);
    long double ans = PI * (farthestInt - nearestInt) / rectArea;
    cout << fixed << setprecision(15) << ans << "\n";
    return 0;
}

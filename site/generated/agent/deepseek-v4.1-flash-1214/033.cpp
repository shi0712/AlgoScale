#include <bits/stdc++.h>
using namespace std;

using ll = long long;
using i128 = __int128_t;
using ld = long double;

struct Pt {
    ll x, y;
};

static inline i128 cross(const Pt& a, const Pt& b, const Pt& c) {
    return (i128)(b.x - a.x) * (c.y - a.y) - (i128)(b.y - a.y) * (c.x - a.x);
}

static inline bool inCircle(const Pt& a, const Pt& b, const Pt& c, const Pt& d) {
    // a,b,c must be CCW. Returns true if d is strictly inside circumcircle.
    i128 ax = (i128)a.x - d.x, ay = (i128)a.y - d.y;
    i128 bx = (i128)b.x - d.x, by = (i128)b.y - d.y;
    i128 cx = (i128)c.x - d.x, cy = (i128)c.y - d.y;
    i128 al = ax*ax + ay*ay;
    i128 bl = bx*bx + by*by;
    i128 cl = cx*cx + cy*cy;
    i128 det = al * (bx*cy - by*cx)
             + bl * (cx*ay - cy*ax)
             + cl * (ax*by - ay*bx);
    return det > 0;
}

// ---------------- Bowyer-Watson Delaunay ----------------
struct Delaunay {
    struct Tri {
        int v[3];
        int nb[3];
        int childStart;
        int childCount;
        bool alive;
    };
    vector<Pt> P; // sites + 3 super
    vector<Tri> tris;
    vector<int> vis, badStamp;
    int stamp = 0;
    int rootHint = 0;

    Delaunay(const vector<Pt>& pts) {
        P = pts;
        int n = (int)pts.size();
        ll M = 1000000LL;
        P.push_back({-M, -M});
        P.push_back({ M, -M});
        P.push_back({0, M});
        int s0 = n, s1 = n+1, s2 = n+2;
        // Ensure CCW of super triangle: (-M,-M),(M,-M),(0,M)
        tris.reserve(max(16, 12*n + 20));
        Tri init;
        init.v[0]=s0; init.v[1]=s1; init.v[2]=s2;
        init.nb[0]=init.nb[1]=init.nb[2]=-1;
        init.childStart=-1; init.childCount=0;
        init.alive=true;
        tris.push_back(init);
        vis.assign(4, 0);
        badStamp.assign(4, 0);
        stamp = 0;
        rootHint = 0;

        vector<int> ord(n);
        iota(ord.begin(), ord.end(), 0);
        mt19937 rng(712367821);
        shuffle(ord.begin(), ord.end(), rng);

        // temp arrays for cavity boundary cycle
        vector<int> nxtV(n+3, -1), edgeAt(n+3, -1);
        vector<int> touchedU;
        vector<int> q;
        struct BEdge { int u, v, nb, sideNb; };
        vector<BEdge> boundary;
        vector<int> badList;
        vector<int> newIdx;

        for (int idx : ord) {
            const Pt pt = P[idx];
            // locate containing triangle using history DAG
            int t = 0;
            while (tris[t].childCount > 0) {
                int st = tris[t].childStart;
                int cnt = tris[t].childCount;
                int found = -1;
                for (int j=st; j<st+cnt; j++) {
                    const Tri& tr = tris[j];
                    if (cross(P[tr.v[0]], P[tr.v[1]], pt) >= 0 &&
                        cross(P[tr.v[1]], P[tr.v[2]], pt) >= 0 &&
                        cross(P[tr.v[2]], P[tr.v[0]], pt) >= 0) {
                        found = j;
                        break;
                    }
                }
                if (found == -1) {
                    // Should not happen; fall back to any child containing by relaxed test
                    for (int j=st; j<st+cnt; j++) {
                        const Tri& tr = tris[j];
                        if (cross(P[tr.v[0]], P[tr.v[1]], pt) >= 0 &&
                            cross(P[tr.v[1]], P[tr.v[2]], pt) >= 0 &&
                            cross(P[tr.v[2]], P[tr.v[0]], pt) >= 0) {
                            found = j; break;
                        }
                    }
                    if (found == -1) found = st;
                }
                t = found;
            }

            ++stamp;
            if (stamp == INT_MAX) {
                fill(vis.begin(), vis.end(), 0);
                fill(badStamp.begin(), badStamp.end(), 0);
                stamp = 1;
            }
            q.clear(); badList.clear();
            q.push_back(t); vis[t] = stamp;
            size_t head=0;
            while (head < q.size()) {
                int cur = q[head++];
                if (cur < 0 || cur >= (int)tris.size() || !tris[cur].alive) continue;
                Tri& tr = tris[cur];
                if (!inCircle(P[tr.v[0]], P[tr.v[1]], P[tr.v[2]], pt)) continue;
                badStamp[cur] = stamp;
                badList.push_back(cur);
                for (int i=0;i<3;i++) {
                    int nb = tr.nb[i];
                    if (nb != -1 && vis[nb] != stamp) {
                        vis[nb] = stamp;
                        q.push_back(nb);
                    }
                }
            }
            // collect boundary edges
            boundary.clear();
            touchedU.clear();
            bool cycleOK = true;
            for (int bt : badList) {
                Tri& tr = tris[bt];
                for (int i=0;i<3;i++) {
                    int nb = tr.nb[i];
                    if (nb == -1 || badStamp[nb] != stamp) {
                        int u = tr.v[i], v = tr.v[(i+1)%3];
                        int sideNb = -1;
                        if (nb != -1) {
                            // find side in nb whose directed edge is v->u
                            for (int k=0;k<3;k++) {
                                if (tris[nb].v[k] == v && tris[nb].v[(k+1)%3] == u) {
                                    sideNb = k; break;
                                }
                            }
                            if (sideNb == -1) {
                                // fallback search by endpoints ignoring orientation
                                for (int k=0;k<3;k++) {
                                    int a=tris[nb].v[k], b=tris[nb].v[(k+1)%3];
                                    if ((a==v && b==u) || (a==u && b==v)) { sideNb=k; break; }
                                }
                            }
                        }
                        boundary.push_back({u, v, nb, sideNb});
                        if (nxtV[u] == -1) touchedU.push_back(u);
                        if (nxtV[u] != -1) cycleOK = false;
                        nxtV[u] = v;
                        edgeAt[u] = (int)boundary.size()-1;
                    }
                }
            }
            // Build ordered cycle
            vector<int> ordEdges;
            ordEdges.reserve(boundary.size());
            if (!boundary.empty()) {
                if (cycleOK) {
                    int startU = boundary[0].u;
                    int curU = startU;
                    size_t B = boundary.size();
                    for (size_t cnt=0; cnt<B; cnt++) {
                        int ei = edgeAt[curU];
                        if (ei == -1) { cycleOK=false; break; }
                        ordEdges.push_back(ei);
                        curU = boundary[ei].v;
                    }
                    if (curU != startU || (int)ordEdges.size() != (int)B) cycleOK=false;
                }
                if (!cycleOK) {
                    // General fallback: follow via vertex -> edge map; may handle multiple cycles?
                    // Rebuild simple greedy by matching end to start.
                    vector<char> used(boundary.size(), 0);
                    int start = 0;
                    int cur = start;
                    for (size_t cnt=0; cnt<boundary.size(); cnt++) {
                        int u = boundary[cur].u, v = boundary[cur].v;
                        if (used[cur]) break;
                        used[cur]=1; ordEdges.push_back(cur);
                        int nxt = -1;
                        for (size_t j=0;j<boundary.size();j++) if (!used[j] && boundary[j].u == v) { nxt=(int)j; break; }
                        if (nxt == -1) break;
                        cur = nxt;
                    }
                }
            }
            // reset nxtV touched
            for (int u : touchedU) { nxtV[u] = -1; edgeAt[u] = -1; }
            // also reset vertices that were set but not touched? touched includes every u set.
            // Deactivate bad triangles
            for (int bt : badList) tris[bt].alive = false;

            size_t B = ordEdges.size();
            newIdx.resize(B);
            // create new triangles
            for (size_t j=0;j<B;j++) {
                BEdge &be = boundary[ordEdges[j]];
                Tri nt;
                nt.v[0] = be.u; nt.v[1] = be.v; nt.v[2] = idx;
                nt.nb[0] = be.nb; nt.nb[1] = -1; nt.nb[2] = -1;
                nt.childStart = -1; nt.childCount = 0;
                nt.alive = true;
                int ni = (int)tris.size();
                tris.push_back(nt);
                newIdx[j] = ni;
                if (be.nb != -1) {
                    if (be.sideNb < 0) {
                        // shouldn't happen
                    } else {
                        tris[be.nb].nb[be.sideNb] = ni;
                    }
                }
                // ensure arrays size for stamps
                if ((int)vis.size() <= ni) {
                    vis.resize(ni+1, 0);
                    badStamp.resize(ni+1, 0);
                }
            }
            if (B > 0) {
                int startNew = newIdx[0];
                for (int bt : badList) {
                    tris[bt].childStart = startNew;
                    tris[bt].childCount = (int)B;
                }
            }
            // link around p
            for (size_t j=0;j<B;j++) {
                size_t nj = (j+1)%B;
                int a = newIdx[j], b = newIdx[nj];
                tris[a].nb[1] = b; // edge v_j -> p
                tris[b].nb[2] = a; // edge p -> u_{j+1}=v_j
            }
            if (B > 0) rootHint = newIdx[0];
            // If boundary empty (shouldn't), rootHint stays old possibly dead
        }
    }

    vector<Tri> realTriangles(int n) const {
        vector<Tri> res;
        res.reserve(2*n+10);
        for (const Tri& t : tris) {
            if (!t.alive) continue;
            if (t.v[0] < n && t.v[1] < n && t.v[2] < n) res.push_back(t);
        }
        return res;
    }
};

// ---------------- KD tree for nearest neighbor ----------------
struct KDTree {
    int n;
    vector<Pt> pts;
    vector<int> lc, rc, idx;
    vector<int> minx, maxx, miny, maxy;
    int root = -1;

    KDTree(const vector<Pt>& p) : n((int)p.size()), pts(p) {
        lc.assign(n+1, -1); rc.assign(n+1, -1);
        int* a = nullptr; (void)a;
        vector<int> ids(n);
        iota(ids.begin(), ids.end(), 0);
        idx.resize(n);
        minx.resize(n); maxx.resize(n); miny.resize(n); maxy.resize(n);
        // We'll use node id = one of pt indices; recursion returns node id
        int counter = 0;
        (void)counter;
        root = build(ids, 0, n, 0);
    }

    int build(vector<int>& ids, int l, int r, int dep) {
        if (l >= r) return -1;
        // compute bbox to choose axis
        int mnx=INT_MAX,mxx=INT_MIN,mny=INT_MAX,mxy=INT_MIN;
        for (int i=l;i<r;i++) {
            const Pt& p=pts[ids[i]];
            mnx=min(mnx,(int)p.x); mxx=max(mxx,(int)p.x);
            mny=min(mny,(int)p.y); mxy=max(mxy,(int)p.y);
        }
        int axis;
        if (mxx-mnx >= mxy-mny) axis=0; else axis=1;
        int mid=(l+r)/2;
        nth_element(ids.begin()+l, ids.begin()+mid, ids.begin()+r,
            [&](int a, int b){
                if (axis==0) { if (pts[a].x != pts[b].x) return pts[a].x < pts[b].x; return pts[a].y < pts[b].y; }
                else { if (pts[a].y != pts[b].y) return pts[a].y < pts[b].y; return pts[a].x < pts[b].x; }
            });
        int node = ids[mid];
        idx.push_back(node); // not used
        lc[node] = build(ids, l, mid, dep+1);
        rc[node] = build(ids, mid+1, r, dep+1);
        minx[node]=mnx; maxx[node]=mxx; miny[node]=mny; maxy[node]=mxy;
        return node;
    }

    inline double bboxDist2(int node, double qx, double qy) const {
        double dx=0, dy=0;
        if (qx < minx[node]) dx = minx[node] - qx;
        else if (qx > maxx[node]) dx = qx - maxx[node];
        if (qy < miny[node]) dy = miny[node] - qy;
        else if (qy > maxy[node]) dy = qy - maxy[node];
        return dx*dx + dy*dy;
    }

    // returns {nearest point index, squared distance}
    pair<int,double> nearest(double qx, double qy) const {
        int bestIdx = -1;
        double bestD2 = numeric_limits<double>::infinity();
        if (root != -1) query(root, qx, qy, bestIdx, bestD2);
        return {bestIdx, bestD2};
    }

    void query(int node, double qx, double qy, int& bestIdx, double& bestD2) const {
        double dx = pts[node].x - qx;
        double dy = pts[node].y - qy;
        double d2 = dx*dx + dy*dy;
        if (d2 < bestD2) { bestD2 = d2; bestIdx = node; }
        int a=lc[node], b=rc[node];
        if (a == -1 && b == -1) return;
        double da, db;
        if (a == -1) da = 1e300;
        else da = bboxDist2(a, qx, qy);
        if (b == -1) db = 1e300;
        else db = bboxDist2(b, qx, qy);
        if (da > db) { swap(a,b); swap(da,db); }
        const double marg = 1e-9;
        if (a != -1 && da <= bestD2 + marg) query(a, qx, qy, bestIdx, bestD2);
        if (b != -1 && db <= bestD2 + marg) query(b, qx, qy, bestIdx, bestD2);
    }
};

// ---------------- Grid + KD hybrid nearest neighbor ----------------
struct GridNN {
    int n;
    vector<Pt> pts;
    int gx, gy;
    double minx, miny, maxx, maxy, cellS;
    vector<int> head, nxt;
    KDTree kd;

    GridNN(const vector<Pt>& p) : n((int)p.size()), pts(p), kd(p) {
        minx = maxx = p[0].x; miny = maxy = p[0].y;
        for (auto &q : p) {
            minx = min(minx, (double)q.x); maxx = max(maxx, (double)q.x);
            miny = min(miny, (double)q.y); maxy = max(maxy, (double)q.y);
        }
        double width = max(1.0, maxx - minx + 1e-9);
        double height = max(1.0, maxy - miny + 1e-9);
        double targetCells = max(1.0, n / 4.0);
        cellS = sqrt((width * height) / targetCells);
        if (!(cellS > 0)) cellS = 1.0;
        for (int iter=0; iter<20; iter++) {
            gx = max(1, (int)ceil(width / cellS));
            gy = max(1, (int)ceil(height / cellS));
            if ((long long)gx * gy <= 1000000LL) break;
            cellS *= 1.5;
        }
        gx = max(1, min(gx, 2000000));
        gy = max(1, min(gy, 2000000));
        head.assign((size_t)gx * gy, -1);
        nxt.assign(n, -1);
        for (int i=0;i<n;i++) {
            int ix = (int)floor((pts[i].x - minx) / cellS);
            int iy = (int)floor((pts[i].y - miny) / cellS);
            if (ix < 0) ix = 0; if (ix >= gx) ix = gx-1;
            if (iy < 0) iy = 0; if (iy >= gy) iy = gy-1;
            int c = iy * gx + ix;
            nxt[i] = head[c]; head[c] = i;
        }
    }

    pair<int,double> nearest(double qx, double qy) {
        int cx = (int)floor((qx - minx) / cellS);
        int cy = (int)floor((qy - miny) / cellS);
        if (cx < 0) cx = 0; if (cx >= gx) cx = gx-1;
        if (cy < 0) cy = 0; if (cy >= gy) cy = gy-1;
        int bestIdx = -1;
        double bestD2 = numeric_limits<double>::infinity();
        const int MAXR = 2;
        bool done = false;
        for (int r=0; r<=MAXR; r++) {
            int x0 = max(0, cx-r), x1 = min(gx-1, cx+r);
            int y0 = max(0, cy-r), y1 = min(gy-1, cy+r);
            for (int iy=y0; iy<=y1; iy++) {
                int row = iy * gx;
                for (int ix=x0; ix<=x1; ix++) {
                    if (r > 0 && abs(ix-cx) < r && abs(iy-cy) < r) continue;
                    int c = row + ix;
                    for (int id=head[c]; id!=-1; id=nxt[id]) {
                        double dx = pts[id].x - qx;
                        double dy = pts[id].y - qy;
                        double d2 = dx*dx + dy*dy;
                        if (d2 < bestD2) { bestD2 = d2; bestIdx = id; }
                    }
                }
            }
            if (bestIdx != -1) {
                double xL = minx + (double)x0 * cellS;
                double xR = minx + (double)(x1 + 1) * cellS;
                double yB = miny + (double)y0 * cellS;
                double yT = miny + (double)(y1 + 1) * cellS;
                double minD = min(min(qx - xL, xR - qx), min(qy - yB, yT - qy));
                if (minD > 0 && minD * minD > bestD2 + 1e-9) { done = true; break; }
            }
        }
        if (done) return {bestIdx, bestD2};
        return kd.nearest(qx, qy);
    }
};

// ---------------- Offline point-in-polygon via sweep + splay ----------------
struct SplayPIP {
    // Active polygon edges (non-vertical) ordered by y at sweepX.
    int n;
    vector<Pt> poly;
    // edge data oriented left->right: ex0,ey0,ex1,ey1
    vector<double> ex0, ey0, ex1, ey1, slope;
    vector<int> lc, rc, par, sz;
    vector<unsigned> prio;
    int root = -1;
    double sweepX = 0.0;

    SplayPIP(const vector<Pt>& p) : n((int)p.size()), poly(p) {
        lc.assign(n, -1); rc.assign(n, -1); par.assign(n, -1); sz.assign(n, 0);
        ex0.assign(n,0); ey0.assign(n,0); ex1.assign(n,0); ey1.assign(n,0); slope.assign(n,0);
        for (int i=0;i<n;i++) {
            Pt a=poly[i], b=poly[(i+1)%n];
            if (a.x < b.x) { ex0[i]=a.x; ey0[i]=a.y; ex1[i]=b.x; ey1[i]=b.y; }
            else { ex0[i]=b.x; ey0[i]=b.y; ex1[i]=a.x; ey1[i]=a.y; }
            double dx = ex1[i]-ex0[i];
            slope[i] = (dx==0)? 0 : (ey1[i]-ey0[i])/dx;
        }
    }

    inline double yAt(int e, double X) const {
        double dx = ex1[e]-ex0[e];
        if (dx == 0) return ey0[e];
        return ey0[e] + (ey1[e]-ey0[e]) * ((X-ex0[e])/dx);
    }

    inline bool lessEdge(int a, int b, double X) const {
        double ya = yAt(a,X), yb = yAt(b,X);
        if (ya != yb) return ya < yb;
        if (slope[a] != slope[b]) return slope[a] < slope[b];
        return a < b;
    }

    inline void pull(int x) {
        sz[x] = 1 + (lc[x]==-1?0:sz[lc[x]]) + (rc[x]==-1?0:sz[rc[x]]);
    }

    void rotateUp(int x) {
        int p = par[x], g = par[p];
        if (lc[p] == x) {
            lc[p] = rc[x];
            if (rc[x] != -1) par[rc[x]] = p;
            rc[x] = p; par[p] = x;
        } else {
            rc[p] = lc[x];
            if (lc[x] != -1) par[lc[x]] = p;
            lc[x] = p; par[p] = x;
        }
        par[x] = g;
        if (g != -1) {
            if (lc[g] == p) lc[g] = x; else rc[g] = x;
        } else root = x;
        pull(p); pull(x);
    }

    void splay(int x, int goal = -1) {
        while (par[x] != goal) {
            int p = par[x], g = par[p];
            if (g != goal) {
                if ((lc[g] == p) == (lc[p] == x)) rotateUp(p);
                else rotateUp(x);
            }
            rotateUp(x);
        }
        if (goal == -1) root = x;
    }

    void insert(int e, double X) {
        sweepX = X;
        lc[e]=rc[e]=par[e]=-1; sz[e]=1;
        if (root == -1) { root = e; return; }
        int y = root;
        vector<int> path;
        while (true) {
            path.push_back(y);
            if (lessEdge(e, y, X)) {
                if (lc[y] == -1) { lc[y]=e; par[e]=y; break; }
                y = lc[y];
            } else {
                if (rc[y] == -1) { rc[y]=e; par[e]=y; break; }
                y = rc[y];
            }
        }
        // increment sizes along path
        for (int v : path) sz[v]++;
        splay(e);
    }

    void eraseEdge(int e) {
        if (e < 0 || sz[e] == 0) return;
        splay(e);
        int l = lc[e], r = rc[e];
        if (l != -1) par[l] = -1;
        if (r != -1) par[r] = -1;
        lc[e]=rc[e]=par[e]=-1; sz[e]=0;
        if (l == -1) { root = r; return; }
        // splay rightmost of l as root of l
        int x = l;
        while (rc[x] != -1) x = rc[x];
        // splay x within tree l (root parent -1)
        // manual splay to root
        while (par[x] != -1) {
            int p=par[x], g=par[p];
            if (g != -1) {
                if ((lc[g]==p)==(lc[p]==x)) rotateUp(p); else rotateUp(x);
            }
            rotateUp(x);
        }
        // x is root of l, par[x]==-1
        rc[x] = r;
        if (r != -1) par[r] = x;
        pull(x);
        root = x;
    }

    // count active edges with y(X) > qy, and splay accessed
    int countAbove(double X, double qy) {
        sweepX = X;
        int t = root;
        int res = 0;
        int last = -1;
        while (t != -1) {
            last = t;
            double y = yAt(t, X);
            if (y > qy) {
                res += 1 + (rc[t]==-1?0:sz[rc[t]]);
                t = lc[t];
            } else {
                t = rc[t];
            }
        }
        if (last != -1) splay(last);
        return res;
    }
};

// ---------------- Main algorithm ----------------
int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n;
    if (!(cin >> n)) return 0;
    vector<Pt> poly(n);
    for (int i=0;i<n;i++) cin >> poly[i].x >> poly[i].y;

    // Delaunay triangulation
    Delaunay dt(poly);
    vector<Delaunay::Tri> realTris = dt.realTriangles(n);

    struct QPoint { long double x, y; double r; };
    vector<QPoint> queries;
    queries.reserve(realTris.size());
    for (const auto& t : realTris) {
        Pt a=poly[t.v[0]], b=poly[t.v[1]], c=poly[t.v[2]];
        ld ax=a.x, ay=a.y, bx=b.x, by=b.y, cx=c.x, cy=c.y;
        ld d = 2*(ax*(by-cy) + bx*(cy-ay) + cx*(ay-by));
        if (fabsl(d) < 1e-18L) continue;
        ld ux = ((ax*ax+ay*ay)*(by-cy) + (bx*bx+by*by)*(cy-ay) + (cx*cx+cy*cy)*(ay-by)) / d;
        ld uy = ((ax*ax+ay*ay)*(cx-bx) + (bx*bx+by*by)*(ax-cx) + (cx*cx+cy*cy)*(bx-ax)) / d;
        ld dx = ux-ax, dy = uy-ay;
        ld rad = sqrtl(dx*dx+dy*dy);
        queries.push_back({ux, uy, (double)rad});
    }

    // Offline PIP for query circumcenters
    vector<char> inside(queries.size(), 0);
    {
        struct Event {
            long double x;
            int type; // 0 remove, 1 add, 2 query
            int id;
            bool operator<(const Event& o) const {
                if (x != o.x) return x < o.x;
                if (type != o.type) return type < o.type;
                return id < o.id;
            }
        };
        vector<Event> ev;
        ev.reserve(2*n + queries.size());
        for (int i=0;i<n;i++) {
            Pt a=poly[i], b=poly[(i+1)%n];
            if (a.x == b.x) continue;
            ll mnx=min(a.x,b.x), mxx=max(a.x,b.x);
            ev.push_back({(long double)mnx, 1, i});
            ev.push_back({(long double)mxx, 0, i});
        }
        for (size_t i=0;i<queries.size();i++) {
            ev.push_back({queries[i].x, 2, (int)i});
        }
        sort(ev.begin(), ev.end());
        SplayPIP pip(poly);
        for (const auto& e : ev) {
            if (e.type == 0) {
                pip.eraseEdge(e.id);
            } else if (e.type == 1) {
                pip.insert(e.id, (double)e.x);
            } else {
                double qy = (double)queries[e.id].y;
                int cnt = pip.countAbove((double)e.x, qy);
                inside[e.id] = (cnt & 1);
            }
        }
    }

    // Nearest neighbor structure
    GridNN kd(poly);

    double best = 0.0;
    // Interior candidates: circumcenters inside polygon
    for (size_t i=0;i<queries.size();i++) {
        if (!inside[i]) continue;
        double qx=(double)queries[i].x, qy=(double)queries[i].y;
        auto pr = kd.nearest(qx, qy);
        double f = sqrt(max(0.0, pr.second));
        if (f > best) best = f;
    }

    // Branch and bound over polygon boundary
    struct BItem {
        int e;
        double t1, t2;
        double f1, f2;
        int v1, v2;
        double ub;
        bool operator<(const BItem& o) const { return ub < o.ub; }
    };
    auto edgePoint = [&](int e, double t, double& x, double& y) {
        const Pt& a=poly[e]; const Pt& b=poly[(e+1)%n];
        x = a.x + t*(double)(b.x - a.x);
        y = a.y + t*(double)(b.y - a.y);
    };
    auto dist2 = [&](double x, double y, int v)->double{
        double dx = x - poly[v].x, dy = y - poly[v].y;
        return dx*dx + dy*dy;
    };
    auto edgeUB = [&](int e, double t1, double t2)->double {
        const Pt& a=poly[e]; const Pt& b=poly[(e+1)%n];
        long double dx = (long double)b.x - a.x;
        long double dy = (long double)b.y - a.y;
        long double L = sqrtl(dx*dx + dy*dy);
        // max over t in [t1,t2] of min(t,1-t)*L
        long double lo = t1, hi = t2;
        // function peaks at 0.5
        long double val;
        if (lo <= 0.5L && 0.5L <= hi) val = 0.5L * L;
        else {
            long double tc = (hi < 0.5L) ? hi : lo;
            val = min(tc, 1.0L - tc) * L;
        }
        return (double)val;
    };
    auto calcUB = [&](int e, double t1, double t2, double f1, double f2, int v1, int v2)->double {
        double x1,y1,x2,y2;
        edgePoint(e,t1,x1,y1); edgePoint(e,t2,x2,y2);
        double len = hypot(x2-x1, y2-y1);
        double ub = edgeUB(e,t1,t2);
        // Lipschitz from endpoints
        ub = min(ub, min(f1 + len, f2 + len));
        // single-site bounds using endpoint nearest sites
        double b1 = sqrt(max(dist2(x1,y1,v1), dist2(x2,y2,v1)));
        double b2 = sqrt(max(dist2(x1,y1,v2), dist2(x2,y2,v2)));
        ub = min(ub, min(b1,b2));
        // add tiny safety
        ub += 1e-12;
        return ub;
    };

    priority_queue<BItem> pq;
    auto getNearest = [&](double x, double y, int& vid)->double {
        auto pr = kd.nearest(x,y);
        vid = pr.first;
        return sqrt(max(0.0, pr.second));
    };

    // initial midpoint evaluation for every edge
    vector<BItem> initial;
    initial.reserve(2*n);
    for (int e=0;e<n;e++) {
        double mx,my;
        edgePoint(e,0.5,mx,my);
        int vm=-1;
        double fm=getNearest(mx,my,vm);
        if (fm > best) best = fm;
        int va=e, vb=(e+1)%n;
        double f0=0.0, f1=0.0;
        // left [0,0.5]
        BItem it1{e, 0.0, 0.5, 0.0, fm, va, vm, 0.0};
        it1.ub = calcUB(e,0.0,0.5,0.0,fm,va,vm);
        // right [0.5,1]
        BItem it2{e, 0.5, 1.0, fm, 0.0, vm, vb, 0.0};
        it2.ub = calcUB(e,0.5,1.0,fm,0.0,vm,vb);
        initial.push_back(it1);
        initial.push_back(it2);
    }
    for (auto& it : initial) if (it.ub > best + 1e-12) pq.push(it);
    initial.clear(); initial.shrink_to_fit();

    double epsBase = 2e-7;
    while (!pq.empty()) {
        BItem it = pq.top(); pq.pop();
        double eps = epsBase * max(1.0, best);
        if (it.ub <= best + eps) break;
        double tm = 0.5*(it.t1 + it.t2);
        double mx,my; edgePoint(it.e, tm, mx,my);
        int vm=-1;
        double fm=getNearest(mx,my,vm);
        if (fm > best) best = fm;
        eps = epsBase * max(1.0, best);
        if (it.ub <= best + eps) {
            // still maybe this split children? if parent ub<=new best+eps, can skip
            continue;
        }
        // left child
        BItem L{it.e, it.t1, tm, it.f1, fm, it.v1, vm, 0.0};
        L.ub = calcUB(it.e, it.t1, tm, it.f1, fm, it.v1, vm);
        BItem R{it.e, tm, it.t2, fm, it.f2, vm, it.v2, 0.0};
        R.ub = calcUB(it.e, tm, it.t2, fm, it.f2, vm, it.v2);
        if (L.ub > best + eps) pq.push(L);
        if (R.ub > best + eps) pq.push(R);
    }

    double finalEps = epsBase * max(1.0, best);
    cout.setf(ios::fixed);
    cout << setprecision(10) << (best + 0.5 * finalEps) << '\n';
    return 0;
}

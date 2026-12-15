#include <bits/stdc++.h>
using namespace std;

static const int INF = 1000000000;

struct StateSpace {
    int R, C;
    vector<string> g;
    vector<int> cellId;          // R*C -> cell index
    vector<int> cx, cy;
    int K, N;
    vector<int> obs;
    vector<int> comp;
    vector<array<int,3>> trans;  // 0=left, 1=right, 2=step
    const int dx[4] = {-1,0,1,0};
    const int dy[4] = {0,1,0,-1};

    StateSpace(int r, int c, vector<string> grid) : R(r), C(c), g(std::move(grid)) {
        cellId.assign(R*C, -1);
        for (int i=0;i<R;i++) for (int j=0;j<C;j++) if (g[i][j]=='.') {
            int id = (int)cx.size();
            cellId[i*C+j] = id;
            cx.push_back(i); cy.push_back(j);
        }
        K = (int)cx.size();
        N = K*4;
        obs.assign(N, 0);
        trans.resize(N);
        vector<array<int,4>> dist(K);
        for (int c=0;c<K;c++) {
            int i=cx[c], j=cy[c];
            for (int d=0;d<4;d++) {
                int x=i+dx[d], y=j+dy[d], cnt=0;
                while (x>=0 && x<R && y>=0 && y<C && g[x][y]=='.') {
                    cnt++; x+=dx[d]; y+=dy[d];
                }
                dist[c][d]=cnt;
            }
        }
        for (int c=0;c<K;c++) for (int d=0;d<4;d++) {
            int s = c*4+d;
            obs[s] = dist[c][d];
            trans[s][0] = c*4 + ((d+3)&3);
            trans[s][1] = c*4 + ((d+1)&3);
            if (dist[c][d] > 0) {
                int ni = cx[c]+dx[d], nj = cy[c]+dy[d];
                int nc = cellId[ni*C+nj];
                trans[s][2] = nc*4+d;
            } else trans[s][2] = -1;
        }
        // connected components of open cells
        comp.assign(K, -1);
        int cid = 0;
        vector<int> q;
        for (int st=0; st<K; st++) if (comp[st] == -1) {
            comp[st] = cid;
            q.clear(); q.push_back(st);
            for (size_t qi=0; qi<q.size(); qi++) {
                int c = q[qi];
                int i = cx[c], j = cy[c];
                for (int d=0; d<4; d++) {
                    int ni = i+dx[d], nj = j+dy[d];
                    if (ni<0 || ni>=R || nj<0 || nj>=C) continue;
                    int nc = cellId[ni*C+nj];
                    if (nc >= 0 && comp[nc] == -1) {
                        comp[nc] = cid;
                        q.push_back(nc);
                    }
                }
            }
            cid++;
        }
    }
    inline int getCell(int s) const { return s >> 2; }
    inline int getDir(int s) const { return s & 3; }
};

// Hopcroft partition refinement for coarsest bisimulation (labels = obs)
vector<int> computeClasses(const StateSpace &ss) {
    int N = ss.N;
    int M = N + 1;
    int sink = N;
    vector<array<int,3>> tr(M);
    for (int s=0;s<N;s++) {
        tr[s][0] = ss.trans[s][0];
        tr[s][1] = ss.trans[s][1];
        tr[s][2] = (ss.trans[s][2] == -1 ? sink : ss.trans[s][2]);
    }
    tr[sink] = {sink, sink, sink};
    vector<int> ob(M);
    for (int s=0;s<N;s++) ob[s] = ss.obs[s];
    ob[sink] = -1;

    vector<int> blockOf(M), posInBlock(M);
    vector<vector<int>> members;
    unordered_map<int,int> obsBlock;
    obsBlock.reserve(128);
    for (int s=0;s<M;s++) {
        auto it = obsBlock.find(ob[s]);
        int b;
        if (it == obsBlock.end()) {
            b = (int)members.size();
            obsBlock[ob[s]] = b;
            members.emplace_back();
        } else b = it->second;
        blockOf[s] = b;
        posInBlock[s] = (int)members[b].size();
        members[b].push_back(s);
    }

    vector<vector<int>> inv[3];
    for (int a=0;a<3;a++) {
        inv[a].resize(M);
        for (int s=0;s<M;s++) inv[a][tr[s][a]].push_back(s);
    }

    deque<int> work;
    vector<char> inWork(members.size(), false);
    for (int b=0;b<(int)members.size();b++) {
        work.push_back(b);
        inWork[b] = true;
    }

    vector<int> markFlag(M, 0);
    int token = 0;
    vector<vector<int>> marked(M);
    vector<int> touched;
    vector<int> unmarked;

    while (!work.empty()) {
        int A = work.front(); work.pop_front();
        inWork[A] = false;
        if (members[A].empty()) continue;
        vector<int> Aset = members[A];
        for (int a=0;a<3;a++) {
            token++;
            touched.clear();
            for (int t : Aset) {
                for (int s : inv[a][t]) {
                    int b = blockOf[s];
                    if (marked[b].empty()) touched.push_back(b);
                    marked[b].push_back(s);
                    markFlag[s] = token;
                }
            }
            for (int b : touched) {
                vector<int> mk = std::move(marked[b]);
                marked[b].clear();
                int m = (int)mk.size();
                int sz = (int)members[b].size();
                if (m == sz) continue;
                int nid = (int)members.size();
                members.emplace_back();
                inWork.push_back(false);
                if (m <= sz - m) {
                    members[nid].reserve(m);
                    for (int s : mk) {
                        int pos = posInBlock[s];
                        int last = members[b].back();
                        members[b][pos] = last;
                        posInBlock[last] = pos;
                        members[b].pop_back();
                        blockOf[s] = nid;
                        posInBlock[s] = (int)members[nid].size();
                        members[nid].push_back(s);
                    }
                } else {
                    unmarked.clear();
                    for (int s : members[b]) if (markFlag[s] != token) unmarked.push_back(s);
                    members[b].clear();
                    for (int s : mk) {
                        blockOf[s] = b;
                        posInBlock[s] = (int)members[b].size();
                        members[b].push_back(s);
                    }
                    members[nid].reserve(unmarked.size());
                    for (int s : unmarked) {
                        blockOf[s] = nid;
                        posInBlock[s] = (int)members[nid].size();
                        members[nid].push_back(s);
                    }
                }
                if (b == A && !inWork[A]) {
                    inWork[A] = true;
                    work.push_back(A);
                }
                if (!inWork[nid]) {
                    inWork[nid] = true;
                    work.push_back(nid);
                }
            }
        }
    }

    vector<int> cls(N);
    for (int s=0;s<N;s++) cls[s] = blockOf[s];
    return cls;
}

struct AlignResult {
    bool possible = false;
    vector<int> actions;
};

struct AlignWorkspace {
    static const int OFF = 105;
    static const int SZ = 211;
    static const int TOT = SZ*SZ*4;
    vector<int> par;
    vector<signed char> parAct;
    vector<int> vis;
    int token = 0;
    int qbuf[TOT];

    AlignWorkspace() {
        par.resize(TOT);
        parAct.resize(TOT);
        vis.assign(TOT, 0);
    }
    inline int enc(int zx, int zy, int t) const {
        return (((zx + OFF) * SZ + (zy + OFF)) << 2) | t;
    }
    inline void dec(int id, int &zx, int &zy, int &t) const {
        t = id & 3;
        int v = id >> 2;
        zx = v / SZ - OFF;
        zy = v % SZ - OFF;
    }
    inline void rot(int a, int b, int d, int &ra, int &rb) const {
        if (d == 0) { ra = a; rb = b; }
        else if (d == 1) { ra = b; rb = -a; }
        else if (d == 2) { ra = -a; rb = -b; }
        else { ra = -b; rb = a; }
    }

    bool quickPossible(const StateSpace &ss, const vector<int> &B) const {
        int k = (int)B.size();
        if (k == 0) return true;
        int c0 = ss.getCell(B[0]);
        bool same = true;
        for (int s : B) if (ss.getCell(s) != c0) { same = false; break; }
        if (same) return true;
        if (k > 4) return false;
        int comp0 = ss.comp[c0];
        int dirMask = 0;
        int px[4], py[4], delta[4];
        int dir0 = ss.getDir(B[0]);
        for (int j=0;j<k;j++) {
            int c = ss.getCell(B[j]);
            if (ss.comp[c] != comp0) return false;
            int d = ss.getDir(B[j]);
            if (dirMask & (1 << d)) return false;
            dirMask |= (1 << d);
            px[j] = ss.cx[c]; py[j] = ss.cy[c];
            delta[j] = (d - dir0 + 4) & 3;
        }
        int Zx = 0, Zy = 0;
        bool haveZ = false;
        for (int j=1;j<k;j++) {
            int dx = px[j] - px[0], dy = py[j] - py[0];
            int d = delta[j];
            if (d == 0) {
                if (dx != 0 || dy != 0) return false;
            } else {
                int na, nb;
                if (d == 1) {
                    if (((dx + dy) & 1) || ((dy - dx) & 1)) return false;
                    na = (dx + dy) / 2; nb = (dy - dx) / 2;
                } else if (d == 2) {
                    if ((dx & 1) || (dy & 1)) return false;
                    na = dx / 2; nb = dy / 2;
                } else {
                    if (((dx - dy) & 1) || ((dx + dy) & 1)) return false;
                    na = (dx - dy) / 2; nb = (dx + dy) / 2;
                }
                if (!haveZ) { Zx = na; Zy = nb; haveZ = true; }
                else if (Zx != na || Zy != nb) return false;
            }
        }
        if (haveZ) {
            for (int j=1;j<k;j++) {
                int rx, ry;
                rot(Zx, Zy, delta[j], rx, ry);
                if (px[j] + rx != px[0] + Zx || py[j] + ry != py[0] + Zy) return false;
            }
            int tx = px[0] + Zx, ty = py[0] + Zy;
            if (tx < 0 || tx >= ss.R || ty < 0 || ty >= ss.C || ss.cellId[tx*ss.C+ty] < 0) return false;
        }
        return true;
    }

    AlignResult run(const StateSpace &ss, const vector<int> &B) {
        AlignResult res;
        int k = (int)B.size();
        if (k == 0) return res;
        int c0 = ss.getCell(B[0]);
        bool same = true;
        for (int s : B) if (ss.getCell(s) != c0) { same = false; break; }
        if (same) { res.possible = true; return res; }
        if (k > 4) return res;

        // All states must be in the same connected component, and no two can
        // have the same direction (otherwise their relative displacement is fixed).
        int comp0 = ss.comp[ss.getCell(B[0])];
        int dirMask = 0;
        int bx[4], by[4], bd[4];
        for (int j=0;j<k;j++) {
            int c = ss.getCell(B[j]);
            if (ss.comp[c] != comp0) return res;
            int d = ss.getDir(B[j]);
            if (dirMask & (1 << d)) return res;
            dirMask |= (1 << d);
            bx[j] = ss.cx[c]; by[j] = ss.cy[c]; bd[j] = d;
        }
        if (k == 2) {
            int delta = (bd[1] - bd[0] + 4) & 3;
            if (delta == 2) {
                if (((bx[0] + bx[1]) & 1) || ((by[0] + by[1]) & 1)) return res;
            }
        }

        int R = ss.R, C = ss.C;
        int px[4], py[4], d0[4], delta[4];
        int dir0 = ss.getDir(B[0]);
        for (int j=0;j<k;j++) {
            int c = ss.getCell(B[j]);
            px[j] = ss.cx[c]; py[j] = ss.cy[c];
            d0[j] = ss.getDir(B[j]);
            delta[j] = (d0[j] - dir0 + 4) & 3;
        }
        // Necessary geometric condition: there must exist an integer displacement Z
        // such that all states can occupy the same cell after the relative rotation.
        {
            int Zx = 0, Zy = 0;
            bool haveZ = false;
            for (int j=1;j<k;j++) {
                int dx = px[j] - px[0], dy = py[j] - py[0];
                int d = delta[j];
                if (d == 0) {
                    if (dx != 0 || dy != 0) return res;
                } else {
                    int na, nb;
                    if (d == 1) {
                        if (((dx + dy) & 1) || ((dy - dx) & 1)) return res;
                        na = (dx + dy) / 2; nb = (dy - dx) / 2;
                    } else if (d == 2) {
                        if ((dx & 1) || (dy & 1)) return res;
                        na = dx / 2; nb = dy / 2;
                    } else {
                        if (((dx - dy) & 1) || ((dx + dy) & 1)) return res;
                        na = (dx - dy) / 2; nb = (dx + dy) / 2;
                    }
                    if (!haveZ) { Zx = na; Zy = nb; haveZ = true; }
                    else if (Zx != na || Zy != nb) return res;
                }
            }
            if (haveZ) {
                for (int j=1;j<k;j++) {
                    int rx, ry;
                    rot(Zx, Zy, delta[j], rx, ry);
                    if (px[j] + rx != px[0] + Zx || py[j] + ry != py[0] + Zy) return res;
                }
                int tx = px[0] + Zx, ty = py[0] + Zy;
                if (tx < 0 || tx >= R || ty < 0 || ty >= C || ss.cellId[tx*C+ty] < 0) return res;
            }
        }
        const int fdx[4] = {-1,0,1,0};
        const int fdy[4] = {0,1,0,-1};

        auto isGoal = [&](int zx, int zy) -> bool {
            int gx = 0, gy = 0;
            for (int j=0;j<k;j++) {
                int rx, ry;
                rot(zx, zy, delta[j], rx, ry);
                int x = px[j] + rx, y = py[j] + ry;
                if (x < 0 || x >= R || y < 0 || y >= C) return false;
                if (ss.cellId[x*C+y] < 0) return false;
                if (j == 0) { gx = x; gy = y; }
                else if (x != gx || y != gy) return false;
            }
            return true;
        };

        token++;
        if (token == INT_MAX) {
            fill(vis.begin(), vis.end(), 0);
            token = 1;
        }
        int start = enc(0,0,0);
        int head = 0, tail = 0;
        vis[start] = token;
        par[start] = -2;
        parAct[start] = -1;
        qbuf[tail++] = start;
        int goal = -1;
        if (isGoal(0,0)) { res.possible = true; return res; }

        while (head < tail) {
            int id = qbuf[head++];
            int zx, zy, t;
            dec(id, zx, zy, t);
            // turns
            for (int a=0;a<2;a++) {
                int nt = (a == 0 ? (t + 3) & 3 : (t + 1) & 3);
                int nid = enc(zx, zy, nt);
                if (vis[nid] != token) {
                    vis[nid] = token;
                    par[nid] = id;
                    parAct[nid] = (signed char)a;
                    if (isGoal(zx, zy)) { goal = nid; goto found; }
                    qbuf[tail++] = nid;
                }
            }
            // step
            {
                int dcur = (dir0 + t) & 3;
                int ndx = fdx[dcur], ndy = fdy[dcur];
                bool ok = true;
                for (int j=0;j<k;j++) {
                    int rx, ry;
                    rot(zx, zy, delta[j], rx, ry);
                    int x = px[j] + rx, y = py[j] + ry;
                    if (x < 0 || x >= R || y < 0 || y >= C || ss.cellId[x*C+y] < 0) { ok = false; break; }
                    int dj = (d0[j] + t) & 3;
                    int ax = x + fdx[dj], ay = y + fdy[dj];
                    if (ax < 0 || ax >= R || ay < 0 || ay >= C || ss.cellId[ax*C+ay] < 0) { ok = false; break; }
                }
                if (ok) {
                    int nzx = zx + ndx, nzy = zy + ndy;
                    if (nzx >= -OFF && nzx <= OFF && nzy >= -OFF && nzy <= OFF) {
                        int nid = enc(nzx, nzy, t);
                        if (vis[nid] != token) {
                            vis[nid] = token;
                            par[nid] = id;
                            parAct[nid] = 2;
                            if (isGoal(nzx, nzy)) { goal = nid; goto found; }
                            qbuf[tail++] = nid;
                        }
                    }
                }
            }
        }
    found:
        if (goal == -1) return res;
        res.possible = true;
        vector<int> acts;
        for (int cur = goal; par[cur] != -2; cur = par[cur]) acts.push_back(parAct[cur]);
        reverse(acts.begin(), acts.end());
        res.actions = std::move(acts);
        return res;
    }
};

struct Key128 {
    uint64_t a, b;
    bool operator==(const Key128 &o) const { return a == o.a && b == o.b; }
};
struct KeyHash {
    size_t operator()(const Key128 &k) const {
        uint64_t x = k.a ^ (k.b + 0x9e3779b97f4a7c15ULL + (k.a << 6) + (k.a >> 2));
        x ^= x >> 33; x *= 0xff51afd7ed558ccdULL;
        x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ULL;
        x ^= x >> 33;
        return (size_t)x;
    }
};
static inline uint64_t splitmix64(uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}
static inline Key128 hashSlice(const int *B, int n) {
    uint64_t h1 = 0x123456789abcdef0ULL + (uint64_t)n * 0x9e3779b97f4a7c15ULL;
    uint64_t h2 = 0xfedcba9876543210ULL + (uint64_t)n * 0xbf58476d1ce4e5b9ULL;
    for (int i=0;i<n;i++) {
        int s = B[i];
        h1 += splitmix64((uint64_t)s + 0x1111111111111111ULL);
        h2 += splitmix64((uint64_t)s + 0x7777777777777777ULL);
    }
    return {h1, h2};
}
static inline Key128 hashVec(const vector<int> &B) {
    return hashSlice(B.data(), (int)B.size());
}

struct MemoVal {
    int maxFail = -1;
    int minSucc = INF;
};

struct ExactPlanner {
    const StateSpace &ss;
    const vector<int> &cls;
    AlignWorkspace &aw;
    unordered_map<Key128, MemoVal, KeyHash> memo;
    unordered_map<Key128, int, KeyHash> alignCache;
    vector<vector<int>> scratch;
    long long nodes = 0;
    long long nodeLimit = 0;
    chrono::steady_clock::time_point deadline;
    bool abortFlag = false;

    ExactPlanner(const StateSpace &s, const vector<int> &c, AlignWorkspace &w)
        : ss(s), cls(c), aw(w) {
        memo.reserve(1 << 16);
        alignCache.reserve(1 << 12);
        scratch.resize(210);
    }

    int getAlignLen(const int *B, int n, const Key128 &key) {
        auto it = alignCache.find(key);
        if (it != alignCache.end()) return it->second;
        vector<int> v(B, B+n);
        AlignResult ar = aw.run(ss, v);
        int res = ar.possible ? (int)ar.actions.size() : -1;
        alignCache.emplace(key, res);
        return res;
    }
    int getAlignLen(const vector<int> &B) {
        Key128 key = hashVec(B);
        auto it = alignCache.find(key);
        if (it != alignCache.end()) return it->second;
        AlignResult ar = aw.run(ss, B);
        int res = ar.possible ? (int)ar.actions.size() : -1;
        alignCache.emplace(key, res);
        return res;
    }

    inline void updateMinSucc(const Key128 &key, int v) {
        auto it = memo.find(key);
        if (it == memo.end()) {
            MemoVal mv; mv.minSucc = v;
            memo.emplace(key, mv);
        } else {
            if (v < it->second.minSucc) it->second.minSucc = v;
        }
    }
    inline void updateMaxFail(const Key128 &key, int v) {
        auto it = memo.find(key);
        if (it == memo.end()) {
            MemoVal mv; mv.maxFail = v;
            memo.emplace(key, mv);
        } else {
            if (v > it->second.maxFail) it->second.maxFail = v;
        }
    }

    // B is a slice (not necessarily sorted). Returns whether can finish within t commands.
    bool canSolve(const int *B, int n, int t, int lev) {
        nodes++;
        if (abortFlag) return false;
        if (lev > 200) { abortFlag = true; return false; }
        if (nodes > nodeLimit) { abortFlag = true; return false; }
        if ((nodes & 255) == 0 && chrono::steady_clock::now() > deadline) {
            abortFlag = true; return false;
        }
        if (lev >= (int)scratch.size()) { abortFlag = true; return false; }

        int c0 = ss.getCell(B[0]);
        int cl0 = cls[B[0]];
        bool sameCell = true, sameClass = true;
        Key128 key = hashSlice(B, n);
        for (int i=1;i<n;i++) {
            int s = B[i];
            if (ss.getCell(s) != c0) sameCell = false;
            if (cls[s] != cl0) sameClass = false;
        }
        auto it = memo.find(key);
        if (it != memo.end()) {
            if (t >= it->second.minSucc) return true;
            if (t <= it->second.maxFail) return false;
        }
        if (sameCell) {
            bool r = (t >= 1);
            if (r) updateMinSucc(key, 1);
            else updateMaxFail(key, t);
            return r;
        }
        if (sameClass) {
            int L = getAlignLen(B, n, key);
            int c = (L < 0 ? 1 : L + 1);
            bool r = (c <= t);
            if (r) updateMinSucc(key, c);
            else updateMaxFail(key, t);
            return r;
        }
        if (t <= 1) {
            updateMaxFail(key, t);
            return false;
        }

        // Try left / right turns
        for (int a=0;a<2;a++) {
            int cnt[100] = {0};
            for (int i=0;i<n;i++) {
                int ns = ss.trans[B[i]][a];
                cnt[ss.obs[ns]]++;
            }
            int off[100], pos[100];
            int acc = 0;
            for (int o=0;o<100;o++) { off[o] = acc; pos[o] = acc; acc += cnt[o]; }
            vector<int> &buf = scratch[lev];
            buf.resize(n);
            for (int i=0;i<n;i++) {
                int ns = ss.trans[B[i]][a];
                int o = ss.obs[ns];
                buf[pos[o]++] = ns;
            }
            int order[100], m = 0;
            for (int o=0;o<100;o++) if (cnt[o] > 0) order[m++] = o;
            // hardest (largest) branches first
            sort(order, order + m, [&](int x, int y){ return cnt[x] > cnt[y]; });
            bool ok = true;
            for (int idx=0; idx<m; idx++) {
                int o = order[idx];
                if (!canSolve(buf.data() + off[o], cnt[o], t - 1, lev + 1)) {
                    ok = false;
                    break;
                }
                if (abortFlag) return false;
            }
            if (abortFlag) return false;
            if (ok) {
                updateMinSucc(key, t);
                return true;
            }
        }
        // step
        if (ss.obs[B[0]] > 0) {
            vector<int> &buf = scratch[lev];
            buf.resize(n);
            for (int i=0;i<n;i++) buf[i] = ss.trans[B[i]][2];
            bool ok = canSolve(buf.data(), n, t - 1, lev + 1);
            if (abortFlag) return false;
            if (ok) {
                updateMinSucc(key, t);
                return true;
            }
        }
        updateMaxFail(key, t);
        return false;
    }

    // returns action 0/1/2, or -1 if aborted. Assumes B is mixed-class and not all same cell.
    int decide(const vector<int> &B, double timeBudget) {
        struct BudgetGuard {};
        abortFlag = false;
        nodes = 0;
        nodeLimit = 600000;
        deadline = chrono::steady_clock::now() + chrono::duration_cast<chrono::steady_clock::duration>(chrono::duration<double>(timeBudget));

        const int *bp = B.data();
        int n = (int)B.size();
        int hi = -1, prevFail = 1;
        // exponential search for a feasible upper bound
        for (int t = 2; ; t *= 2) {
            if (t > 100000) t = 100000;
            if (canSolve(bp, n, t, 0)) { hi = t; break; }
            if (abortFlag) return -1;
            prevFail = t;
            if (t >= 100000) return -1;
        }
        int lo = prevFail + 1;
        if (hi < lo) lo = hi;
        while (lo < hi) {
            int mid = lo + (hi - lo) / 2;
            if (canSolve(bp, n, mid, 0)) hi = mid;
            else {
                if (abortFlag) return -1;
                lo = mid + 1;
            }
        }
        int t = lo;
        memo[hashVec(B)].minSucc = min(memo[hashVec(B)].minSucc, t);
        if (t - 1 >= 0) memo[hashVec(B)].maxFail = max(memo[hashVec(B)].maxFail, t - 1);

        // choose an action valid at this optimal minimax t
        int bestAct = -1;
        int bestMaxChild = INT_MAX;
        long long bestSumSq = LLONG_MAX;
        // turns
        for (int a=0;a<2;a++) {
            int cnt[100] = {0};
            for (int s : B) {
                int ns = ss.trans[s][a];
                cnt[ss.obs[ns]]++;
            }
            int off[100], pos[100];
            int acc = 0;
            for (int o=0;o<100;o++) { off[o] = acc; pos[o] = acc; acc += cnt[o]; }
            vector<int> buf(n);
            for (int s : B) {
                int ns = ss.trans[s][a];
                int o = ss.obs[ns];
                buf[pos[o]++] = ns;
            }
            bool ok = true;
            int maxc = 0;
            long long sumsq = 0;
            for (int o=0;o<100;o++) if (cnt[o] > 0) {
                if (!canSolve(buf.data() + off[o], cnt[o], t - 1, 0)) { ok = false; break; }
                if (abortFlag) return -1;
                maxc = max(maxc, cnt[o]);
                sumsq += 1LL * cnt[o] * cnt[o];
            }
            if (abortFlag) return -1;
            if (ok) {
                if (maxc < bestMaxChild || (maxc == bestMaxChild && sumsq < bestSumSq)) {
                    bestMaxChild = maxc; bestSumSq = sumsq; bestAct = a;
                }
            }
        }
        if (ss.obs[B[0]] > 0) {
            vector<int> buf(n);
            for (int i=0;i<n;i++) buf[i] = ss.trans[B[i]][2];
            if (canSolve(buf.data(), n, t - 1, 0)) {
                int maxc = n;
                long long sumsq = 1LL * n * n;
                if (maxc < bestMaxChild || (maxc == bestMaxChild && sumsq < bestSumSq)) {
                    bestMaxChild = maxc; bestSumSq = sumsq; bestAct = 2;
                }
            } else {
                if (abortFlag) return -1;
            }
        }
        if (abortFlag) return -1;
        return bestAct;
    }
};

struct FallbackPlanner {
    const StateSpace &ss;
    static const int OFF = 105;
    static const int SZ = 211;
    int rx = 0, ry = 0, rdir = 0;
    vector<array<signed char,4>> known;
    vector<char> visitedCell;
    vector<int> parentDirCell;
    struct Frame { int cell; int backDir; };
    vector<Frame> st;
    bool probeAll = false;
    bool complete = false;
    const int dx[4] = {-1,0,1,0};
    const int dy[4] = {0,1,0,-1};

    FallbackPlanner(const StateSpace &s) : ss(s) {
        known.resize(SZ*SZ);
        visitedCell.resize(SZ*SZ);
        parentDirCell.resize(SZ*SZ);
        reset();
    }
    inline int cellIdx(int x, int y) const {
        x += OFF; y += OFF;
        if (x < 0 || x >= SZ || y < 0 || y >= SZ) return -1;
        return x * SZ + y;
    }
    void reset() {
        rx = ry = rdir = 0;
        probeAll = false;
        complete = false;
        fill(known.begin(), known.end(), array<signed char,4>{-1,-1,-1,-1});
        fill(visitedCell.begin(), visitedCell.end(), 0);
        fill(parentDirCell.begin(), parentDirCell.end(), -1);
        st.clear();
        int idx = cellIdx(0,0);
        visitedCell[idx] = 1;
        parentDirCell[idx] = -1;
        st.push_back({idx, -1});
    }
    void resetProbeAll() {
        probeAll = true;
        complete = false;
        fill(visitedCell.begin(), visitedCell.end(), 0);
        fill(parentDirCell.begin(), parentDirCell.end(), -1);
        st.clear();
        int idx = cellIdx(rx, ry);
        visitedCell[idx] = 1;
        parentDirCell[idx] = -1;
        st.push_back({idx, -1});
    }

    int choose(int d) {
        complete = false;
        int idx = cellIdx(rx, ry);
        if (idx < 0) { complete = true; return -2; }
        known[idx][rdir] = (d > 0 ? 1 : 0);

        if (probeAll) {
            for (int dir=0;dir<4;dir++) {
                if (known[idx][dir] == -1) {
                    if (dir == rdir) return (d > 0 ? 2 : 0);
                    int diff = (dir - rdir + 4) & 3;
                    if (diff == 1) return 1;
                    if (diff == 3) return 0;
                    return 1;
                }
            }
        }

        int tvx = 1, tvy = 0;
        if (rx == 0) tvx = 0; else tvx = (rx > 0 ? 1 : -1);
        if (ry == 0) tvy = 0; else tvy = (ry > 0 ? 1 : -1);
        int bestDir = -1;
        double bestScore = -1e100;
        for (int dir=0;dir<4;dir++) {
            int nrx = rx + dx[dir], nry = ry + dy[dir];
            int nidx = cellIdx(nrx, nry);
            if (nidx < 0) continue;
            if (visitedCell[nidx]) continue;
            if (known[idx][dir] == 0) continue;
            double score = (known[idx][dir] == 1 ? 100.0 : 0.0);
            score += 10.0 * (dx[dir]*tvx + dy[dir]*tvy);
            if (dir != rdir) score -= 0.1;
            if (score > bestScore) { bestScore = score; bestDir = dir; }
        }
        if (bestDir != -1) {
            if (bestDir == rdir) {
                if (d > 0) return 2;
                known[idx][rdir] = 0;
                return 0;
            } else {
                int diff = (bestDir - rdir + 4) & 3;
                if (diff == 1) return 1;
                if (diff == 3) return 0;
                return 1;
            }
        }
        // backtrack
        if (st.size() > 1) {
            int pdir = st.back().backDir;
            if (rdir == pdir) return (d > 0 ? 2 : 0);
            int diff = (pdir - rdir + 4) & 3;
            if (diff == 1) return 1;
            if (diff == 3) return 0;
            return 1;
        }
        // finished a pass
        if (!probeAll) {
            resetProbeAll();
            return choose(d);
        }
        complete = true;
        return -2;
    }

    void applyAction(int act) {
        if (act == 0) {
            rdir = (rdir + 3) & 3;
        } else if (act == 1) {
            rdir = (rdir + 1) & 3;
        } else if (act == 2) {
            int idx = cellIdx(rx, ry);
            int nrx = rx + dx[rdir], nry = ry + dy[rdir];
            int nidx = cellIdx(nrx, nry);
            bool toParent = (idx >= 0 && parentDirCell[idx] == rdir);
            if (idx >= 0) known[idx][rdir] = 1;
            rx = nrx; ry = nry;
            if (nidx < 0) return;
            if (!visitedCell[nidx]) {
                visitedCell[nidx] = 1;
                parentDirCell[nidx] = (rdir + 2) & 3;
                st.push_back({nidx, (rdir + 2) & 3});
            } else if (toParent) {
                if (st.size() > 1 && st.back().cell == idx) st.pop_back();
            }
        }
    }
};

static inline bool allSameCell(const StateSpace &ss, const vector<int> &B) {
    if (B.empty()) return true;
    int c = ss.getCell(B[0]);
    for (int s : B) if (ss.getCell(s) != c) return false;
    return true;
}
static inline bool isOneClass(const vector<int> &B, const vector<int> &cls) {
    if (B.empty()) return true;
    int c = cls[B[0]];
    for (int s : B) if (cls[s] != c) return false;
    return true;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int R, C;
    if (!(cin >> R >> C)) return 0;
    vector<string> grid(R);
    for (int i=0;i<R;i++) cin >> grid[i];
    StateSpace ss(R, C, grid);
    vector<int> cls = computeClasses(ss);
    int numClasses = 0;
    for (int s=0;s<ss.N;s++) numClasses = max(numClasses, cls[s] + 1);

    AlignWorkspace aw;
    ExactPlanner ep(ss, cls, aw);
    FallbackPlanner fp(ss);

    auto startClock = chrono::steady_clock::now();
    auto elapsed = [&]() -> double {
        return chrono::duration<double>(chrono::steady_clock::now() - startClock).count();
    };

    int curD;
    if (!(cin >> curD)) return 0;

    vector<vector<int>> byObs(101);
    for (int s=0;s<ss.N;s++) byObs[ss.obs[s]].push_back(s);
    vector<int> B;
    B.reserve(ss.N);
    if (curD >= 0 && curD < 100) B = byObs[curD];
    vector<int> nbuf;
    nbuf.reserve(ss.N);

    vector<vector<int>> groups(numClasses);
    vector<int> touched;

    auto updateBelief = [&](vector<int> &V, int action, int newD) {
        nbuf.clear();
        for (int s : V) {
            int ns = ss.trans[s][action];
            if (ss.obs[ns] == newD) nbuf.push_back(ns);
        }
        V.swap(nbuf);
    };

    auto allUnalignable = [&](const vector<int> &V) -> bool {
        touched.clear();
        for (int s : V) {
            int c = cls[s];
            if (groups[c].empty()) touched.push_back(c);
            groups[c].push_back(s);
        }
        bool allUn = true;
        for (int c : touched) {
            auto &g = groups[c];
            if (g.size() > 4) continue; // impossible by injectivity
            if (g.size() == 1) { allUn = false; break; }
            if (aw.quickPossible(ss, g)) { allUn = false; break; }
        }
        for (int c : touched) groups[c].clear();
        return allUn;
    };

    auto printAction = [&](int act) {
        if (act == 0) cout << "left\n";
        else if (act == 1) cout << "right\n";
        else cout << "step\n";
        cout << flush;
    };

    vector<int> pending;
    bool fallbackActive = false;
    bool fpStale = false;

    while (true) {
        if (allSameCell(ss, B)) {
            int cell = ss.getCell(B[0]);
            cout << "yes " << (ss.cx[cell] + 1) << ' ' << (ss.cy[cell] + 1) << '\n' << flush;
            return 0;
        }

        int act = -1;
        bool usedFallback = false;

        if (!pending.empty()) {
            act = pending.front();
            pending.erase(pending.begin());
        } else if (isOneClass(B, cls)) {
            AlignResult ar = aw.run(ss, B);
            if (!ar.possible) {
                cout << "no\n" << flush;
                return 0;
            }
            if (ar.actions.empty()) {
                int cell = ss.getCell(B[0]);
                cout << "yes " << (ss.cx[cell] + 1) << ' ' << (ss.cy[cell] + 1) << '\n' << flush;
                return 0;
            }
            pending = ar.actions;
            act = pending.front();
            pending.erase(pending.begin());
        } else {
            if (allUnalignable(B)) {
                cout << "no\n" << flush;
                return 0;
            }
            if (ep.memo.size() > 900000 || ep.alignCache.size() > 400000) {
                ep.memo.clear(); ep.memo.reserve(1 << 16);
                ep.alignCache.clear(); ep.alignCache.reserve(1 << 12);
            }
            bool tryExact = false;
            if (elapsed() < 6.0) {
                if (!fallbackActive) tryExact = true;
                else if ((int)B.size() <= 40) tryExact = true;
            }
            if (tryExact) {
                double budget = 0.08;
                double rem = 6.0 - elapsed();
                if (rem < budget) budget = max(0.001, rem);
                int r = ep.decide(B, budget);
                if (r >= 0) {
                    act = r;
                    if (fallbackActive) fpStale = true;
                } else {
                    if (!fallbackActive) {
                        fallbackActive = true;
                        fp.reset();
                        fpStale = false;
                    } else if (fpStale) {
                        fp.reset();
                        fpStale = false;
                    }
                }
            }
            if (act < 0) {
                if (!fallbackActive) {
                    fallbackActive = true;
                    fp.reset();
                    fpStale = false;
                } else if (fpStale) {
                    fp.reset();
                    fpStale = false;
                }
                int r = fp.choose(curD);
                if (r >= 0) {
                    act = r;
                    usedFallback = true;
                } else {
                    // complete exploration
                    if (allUnalignable(B)) {
                        cout << "no\n" << flush;
                        return 0;
                    }
                    int rr = ep.decide(B, max(0.05, min(1.0, 6.2 - elapsed())));
                    if (rr >= 0) {
                        act = rr;
                        fpStale = true;
                    } else {
                        fp.reset();
                        fpStale = false;
                        int r2 = fp.choose(curD);
                        if (r2 >= 0) {
                            act = r2;
                            usedFallback = true;
                        } else {
                            act = 0;
                        }
                    }
                }
            }
        }

        if (act == 2 && curD == 0) act = 0;

        printAction(act);

        int newD;
        if (!(cin >> newD)) return 0;
        updateBelief(B, act, newD);
        if (usedFallback) {
            fp.applyAction(act);
        } else if (fallbackActive) {
            fpStale = true;
        }
        curD = newD;
    }
    return 0;
}

// Folding Game of Ohto Ai
// Key facts (verified empirically up to n=17 and reasoned):
//  - Every valid fold merges floor((D+1)/2) pairs along a diameter; the number of
//    folds until one vertex remains is INDEPENDENT of the choices made.
//  - We simulate an arbitrary valid play efficiently:
//      * maintain the tree rooted at the current center (vertex, or one endpoint
//        of the center edge in the bicenter case)
//      * each fold kills one "spine" (a root-to-leaf path of a deepest branch)
//        and merges it pointwise onto another deepest branch
//      * center shifts are handled by re-rooting along a path
//    Total spine length over the whole run is O(N), total center movement O(N).
//    With mergeable (leftist) heaps per node for child heights / child diameters
//    the whole simulation runs in O(N log N).
#include <bits/stdc++.h>
using namespace std;

static char inbuf[1 << 20];
static size_t inpos = 0, inlen = 0;
static inline int readChar() {
    if (inpos >= inlen) {
        inlen = fread(inbuf, 1, sizeof(inbuf), stdin);
        inpos = 0;
        if (inlen == 0) return -1;
    }
    return inbuf[inpos++];
}
static inline int readInt() {
    int c;
    do { c = readChar(); } while (c <= ' ' && c != -1);
    int x = 0;
    while (c > ' ') { x = x * 10 + (c - '0'); c = readChar(); }
    return x;
}

// ---------------- leftist max-heap pool ----------------
struct Pool {
    int *key = nullptr, *val = nullptr, *lc = nullptr, *rc = nullptr, *ver = nullptr;
    unsigned char *dist = nullptr;
    int cnt = 0;
    void init(int cap) {
        key = new int[cap]; val = new int[cap];
        lc = new int[cap]; rc = new int[cap]; ver = new int[cap];
        dist = new unsigned char[cap];
        key[0] = INT_MIN; val[0] = 0; lc[0] = rc[0] = 0; dist[0] = 0; ver[0] = 0;
        cnt = 0;
    }
    void release() {
        delete[] key; delete[] val; delete[] lc; delete[] rc; delete[] dist; delete[] ver;
        key = val = lc = rc = nullptr; dist = nullptr; ver = nullptr; cnt = 0;
    }
    inline int newNode(int k, int v, int vs) {
        ++cnt;
        key[cnt] = k; val[cnt] = v; lc[cnt] = 0; rc[cnt] = 0; dist[cnt] = 1; ver[cnt] = vs;
        return cnt;
    }
    inline int meld(int a, int b) {
        if (!a) return b;
        if (!b) return a;
        if (key[a] < key[b]) swap(a, b);
        rc[a] = meld(rc[a], b);
        if (dist[lc[a]] < dist[rc[a]]) swap(lc[a], rc[a]);
        dist[a] = (unsigned char)(dist[rc[a]] + 1);
        return a;
    }
};

static inline int findRoot(vector<int>& uf, int x) {
    int r = x;
    while (uf[r] != r) r = uf[r];
    while (uf[x] != r) { int nx = uf[x]; uf[x] = r; x = nx; }
    return r;
}

int N;
vector<int> uf, parRef, ht, dn_, dmd, de1, de2, Hrt, Drt, mark, verH, verD;
Pool HP, DP;
int stamp = 0;

static inline bool validH(int u, int entry) {
    int v = HP.val[entry];
    if (HP.ver[entry] != verH[v]) return false;
    int rv = findRoot(uf, v);
    if (rv != v) return false;
    int p = parRef[v];
    if (p < 0) return false;
    if (findRoot(uf, p) != u) return false;
    return ht[v] == HP.key[entry];
}
static inline bool validD(int u, int entry) {
    int v = DP.val[entry];
    if (DP.ver[entry] != verD[v]) return false;
    int rv = findRoot(uf, v);
    if (rv != v) return false;
    int p = parRef[v];
    if (p < 0) return false;
    if (findRoot(uf, p) != u) return false;
    return dmd[v] == DP.key[entry];
}
static inline int cleanH(int u, int root) {
    while (root && !validH(u, root)) {
        int a = HP.lc[root], b = HP.rc[root];
        root = HP.meld(a, b);
    }
    return root;
}
static inline int cleanD(int u, int root) {
    while (root && !validD(u, root)) {
        int a = DP.lc[root], b = DP.rc[root];
        root = DP.meld(a, b);
    }
    return root;
}

static inline void pushH(int u, int key, int v) {
    ++verH[v];
    Hrt[u] = HP.meld(Hrt[u], HP.newNode(key, v, verH[v]));
}
static inline void pushD(int u, int key, int v) {
    ++verD[v];
    Drt[u] = DP.meld(Drt[u], DP.newNode(key, v, verD[v]));
}

// recompute aggregates of active node u from its heaps
void refresh(int u) {
    Hrt[u] = cleanH(u, Hrt[u]);
    if (!Hrt[u]) {
        ht[u] = 0; dn_[u] = u; dmd[u] = 0; de1[u] = u; de2[u] = u;
        return;
    }
    int root = Hrt[u];
    int c1 = HP.val[root];
    // pop c1
    Hrt[u] = HP.meld(HP.lc[root], HP.rc[root]);
    Hrt[u] = cleanH(u, Hrt[u]);
    int c2 = Hrt[u] ? HP.val[Hrt[u]] : -1;
    // reinsert c1 (reuse entry as singleton)
    HP.lc[root] = 0; HP.rc[root] = 0; HP.dist[root] = 1;
    Hrt[u] = HP.meld(Hrt[u], root);

    int h1 = ht[c1];
    ht[u] = h1 + 1;
    dn_[u] = dn_[c1];
    int pathLen, pa, pb;
    if (c2 != -1) {
        pathLen = (ht[c1] + 1) + (ht[c2] + 1);
        pa = dn_[c1]; pb = dn_[c2];
    } else {
        pathLen = ht[c1] + 1;
        pa = dn_[c1]; pb = u;
    }
    Drt[u] = cleanD(u, Drt[u]);
    int cd = Drt[u] ? DP.key[Drt[u]] : -1;
    if (cd > pathLen) {
        int cc = DP.val[Drt[u]];
        dmd[u] = cd;
        de1[u] = de1[cc];
        de2[u] = de2[cc];
    } else {
        dmd[u] = pathLen;
        de1[u] = pa; de2[u] = pb;
    }
}

// returns the tallest child of u (valid entry), or -1
static inline int getMaxChild(int u) {
    Hrt[u] = cleanH(u, Hrt[u]);
    if (!Hrt[u]) return -1;
    return HP.val[Hrt[u]];
}

// get top two children by height (by value and id). Returns heights h1>=h2 (h2=-1 if fewer than 2)
static inline void getTopTwo(int u, int &c1, int &h1, int &c2, int &h2) {
    Hrt[u] = cleanH(u, Hrt[u]);
    if (!Hrt[u]) { c1 = -1; h1 = -1; c2 = -1; h2 = -1; return; }
    int root = Hrt[u];
    c1 = HP.val[root]; h1 = HP.key[root];
    Hrt[u] = HP.meld(HP.lc[root], HP.rc[root]);
    Hrt[u] = cleanH(u, Hrt[u]);
    if (Hrt[u]) { c2 = HP.val[Hrt[u]]; h2 = HP.key[Hrt[u]]; }
    else { c2 = -1; h2 = -1; }
    HP.lc[root] = 0; HP.rc[root] = 0; HP.dist[root] = 1;
    Hrt[u] = HP.meld(Hrt[u], root);
}

// max child of u excluding child 'ex' (which must be a child id)
static inline int maxChildExcl(int u, int ex) {
    Hrt[u] = cleanH(u, Hrt[u]);
    if (!Hrt[u]) return -1;
    int root = Hrt[u];
    if (HP.val[root] != ex) return HP.val[root];
    Hrt[u] = HP.meld(HP.lc[root], HP.rc[root]);
    Hrt[u] = cleanH(u, Hrt[u]);
    int res = Hrt[u] ? HP.val[Hrt[u]] : -1;
    HP.lc[root] = 0; HP.rc[root] = 0; HP.dist[root] = 1;
    Hrt[u] = HP.meld(Hrt[u], root);
    return res;
}

// absorb node b into node a (same height along a spine); does not push to parent
static inline void absorb(int a, int b) {
    uf[b] = a;
    Hrt[a] = HP.meld(Hrt[a], Hrt[b]); Hrt[b] = 0;
    Drt[a] = DP.meld(Drt[a], Drt[b]); Drt[b] = 0;
    refresh(a);
}

static vector<pair<int,int>> pairs_buf;

// merge u and v along deepest spines; p is common parent of u,v (or -1)
void foldSpine(int u, int v, int p) {
    pairs_buf.clear();
    int cu = u, cv = v;
    while (true) {
        pairs_buf.push_back({cu, cv});
        if (ht[cv] == 0) break;
        cu = getMaxChild(cu);
        cv = getMaxChild(cv);
    }
    for (int i = (int)pairs_buf.size() - 1; i >= 0; i--) {
        int a = pairs_buf[i].first, b = pairs_buf[i].second;
        absorb(a, b);
        int par = (i == 0) ? p : pairs_buf[i-1].first;
        if (par != -1) pushD(par, dmd[a], a);
    }
}

int R;            // current root
int mode;         // 0 = vertex center at R, 1 = center edge (R, cE)
int cE;           // other endpoint of center edge when mode==1
long long activeCount;
long long foldsAns;

vector<int> pathBuf, pathBuf2;

void rerootTo(int c) {
    if (c == R) return;
    pathBuf.clear();
    int cur = c;
    while (true) {
        pathBuf.push_back(cur);
        if (cur == R) break;
        cur = findRoot(uf, parRef[cur]);
    }
    reverse(pathBuf.begin(), pathBuf.end());
    int L = pathBuf.size();
    for (int i = 0; i + 1 < L; i++) {
        int a = pathBuf[i], b = pathBuf[i+1];
        parRef[b] = -1;
        refresh(a);
        parRef[a] = b;
        pushH(b, ht[a], a);
        pushD(b, dmd[a], a);
    }
    refresh(c);
    R = c;
}

void doCenterShift() {
    int c1, h1, c2, h2;
    getTopTwo(R, c1, h1, c2, h2);
    // c1 must be unique max child
    int A = h1 + 1;
    int B = (c2 != -1) ? (h2 + 1) : 0;
    long long cross = (long long)A + B;
    long long internal = dmd[c1];
    int x, y, L;
    if (internal > cross) {
        x = findRoot(uf, de1[c1]);
        y = findRoot(uf, de2[c1]);
        L = (int)internal;
    } else {
        x = findRoot(uf, dn_[c1]);
        if (c2 != -1) y = findRoot(uf, dn_[c2]);
        else y = R;
        L = (int)cross;
    }
    // build path x..y
    stamp++;
    pathBuf.clear();
    int cur = x;
    while (true) {
        mark[cur] = stamp;
        pathBuf.push_back(cur);
        if (cur == R) break;
        cur = findRoot(uf, parRef[cur]);
    }
    pathBuf2.clear();
    cur = y;
    while (mark[cur] != stamp) {
        pathBuf2.push_back(cur);
        cur = findRoot(uf, parRef[cur]);
    }
    int lca = cur;
    // pathBuf is x..R, and lca is in pathBuf at some index; truncate pathBuf to x..lca
    int idx = -1;
    for (int i = 0; i < (int)pathBuf.size(); i++) if (pathBuf[i] == lca) { idx = i; break; }
    pathBuf.resize(idx + 1);
    for (int i = (int)pathBuf2.size() - 1; i >= 0; i--) pathBuf.push_back(pathBuf2[i]);
    // pathBuf is now x..y
    int len = (int)pathBuf.size() - 1;
    (void)len; // == L
    if ((L & 1) == 0) {
        int c = pathBuf[L/2];
        rerootTo(c);
        mode = 0;
    } else {
        int p = pathBuf[L/2], q = pathBuf[L/2 + 1];
        rerootTo(p);
        mode = 1; cE = q;
    }
}

void solveCase() {
    // find center: BFS twice
    // graph stored in CSR
    vector<int> head(N+1, -1), to(2*max(0,N-1)), nxt(2*max(0,N-1));
    int ec = 0;
    auto addEdge = [&](int a, int b) {
        to[ec] = b; nxt[ec] = head[a]; head[a] = ec++;
    };
    for (int i = 0; i < N-1; i++) {
        int x = readInt(), y = readInt();
        addEdge(x, y); addEdge(y, x);
    }
    if (N == 1) { printf("0\n"); return; }

    vector<int> distArr(N+1, -1), bfsQ(N+1);
    auto bfs = [&](int s, vector<int>& par) {
        fill(distArr.begin(), distArr.end(), -1);
        if (par.size() != (size_t)N+1) par.assign(N+1, -1);
        else fill(par.begin(), par.end(), -1);
        int qh = 0, qt = 0;
        bfsQ[qt++] = s; distArr[s] = 0;
        while (qh < qt) {
            int u = bfsQ[qh++];
            for (int e = head[u]; e != -1; e = nxt[e]) {
                int w = to[e];
                if (distArr[w] < 0) { distArr[w] = distArr[u] + 1; par[w] = u; bfsQ[qt++] = w; }
            }
        }
    };
    vector<int> par1(N+1, -1);
    bfs(1, par1);
    int a = 1;
    for (int i = 1; i <= N; i++) if (distArr[i] > distArr[a]) a = i;
    bfs(a, par1);
    int b = 1;
    for (int i = 1; i <= N; i++) if (distArr[i] > distArr[b]) b = i;
    int D = distArr[b];
    // path a..b
    vector<int> dpath; dpath.reserve(D+1);
    { int x = b; while (x != -1) { dpath.push_back(x); if (x == a) break; x = par1[x]; } }
    reverse(dpath.begin(), dpath.end());

    uf.resize(N+1); parRef.assign(N+1, -1); ht.assign(N+1, 0);
    dn_.assign(N+1, 0); dmd.assign(N+1, 0); de1.assign(N+1, 0); de2.assign(N+1, 0);
    Hrt.assign(N+1, 0); Drt.assign(N+1, 0); mark.assign(N+1, 0);
    verH.assign(N+1, 0); verD.assign(N+1, 0);
    HP.init(2*N + 1024);
    DP.init(3*N + 1024);
    for (int i = 1; i <= N; i++) { uf[i] = i; dn_[i] = i; de1[i] = de2[i] = i; }
    stamp = 0;

    if ((D & 1) == 0) {
        R = dpath[D/2]; mode = 0; cE = -1;
    } else {
        R = dpath[D/2]; cE = dpath[D/2 + 1]; mode = 1;
    }
    // root tree at R
    {
        fill(distArr.begin(), distArr.end(), -1);
        // reuse bfsQ for order
        vector<int> order; order.reserve(N);
        int qh = 0, qt = 0;
        bfsQ[qt++] = R; parRef[R] = -1; distArr[R] = 0;
        while (qh < qt) {
            int u = bfsQ[qh++];
            order.push_back(u);
            for (int e = head[u]; e != -1; e = nxt[e]) {
                int w = to[e];
                if (distArr[w] < 0) { distArr[w] = distArr[u] + 1; parRef[w] = u; bfsQ[qt++] = w; }
            }
        }
        // bottom-up aggregates
        for (int i = N - 1; i >= 0; i--) {
            int u = order[i];
            // gather children via adjacency
            int c1 = -1, h1 = -1, c2 = -1, h2 = -1;
            int bestChildDiam = -1, bestChildDiamC = -1;
            for (int e = head[u]; e != -1; e = nxt[e]) {
                int w = to[e];
                if (parRef[w] != u) continue;
                // child w
                int hw = ht[w];
                if (hw > h1) { c2 = c1; h2 = h1; c1 = w; h1 = hw; }
                else if (hw > h2) { c2 = w; h2 = hw; }
                if (dmd[w] > bestChildDiam) { bestChildDiam = dmd[w]; bestChildDiamC = w; }
            }
            if (c1 == -1) {
                ht[u] = 0; dn_[u] = u; dmd[u] = 0; de1[u] = u; de2[u] = u;
            } else {
                ht[u] = h1 + 1; dn_[u] = dn_[c1];
                int pathLen, pa, pb;
                if (c2 != -1) { pathLen = (h1+1)+(h2+1); pa = dn_[c1]; pb = dn_[c2]; }
                else { pathLen = h1+1; pa = dn_[c1]; pb = u; }
                if (bestChildDiam > pathLen) {
                    dmd[u] = bestChildDiam;
                    de1[u] = de1[bestChildDiamC]; de2[u] = de2[bestChildDiamC];
                } else {
                    dmd[u] = pathLen; de1[u] = pa; de2[u] = pb;
                }
            }
        }
        // build heaps
        for (int u = 1; u <= N; u++) {
            for (int e = head[u]; e != -1; e = nxt[e]) {
                int w = to[e];
                if (parRef[w] != u) continue;
                ++verH[w]; Hrt[u] = HP.meld(Hrt[u], HP.newNode(ht[w], w, verH[w]));
                ++verD[w]; Drt[u] = DP.meld(Drt[u], DP.newNode(dmd[w], w, verD[w]));
            }
        }
    }
    // free graph memory
    { vector<int>().swap(head); vector<int>().swap(to); vector<int>().swap(nxt);
      vector<int>().swap(distArr); vector<int>().swap(bfsQ); vector<int>().swap(par1); }

    activeCount = N;
    foldsAns = 0;
    pairs_buf.reserve(64);
    pathBuf.reserve(64); pathBuf2.reserve(64);

    while (activeCount > 1) {
        if (mode == 0) {
            int c1, h1, c2, h2;
            getTopTwo(R, c1, h1, c2, h2);
            if (c1 == -1) break;
            if (c2 == -1 || h2 < h1) {
                doCenterShift();
                continue;
            }
            // fold c1 and c2 (parent R)
            foldSpine(c1, c2, R);
            activeCount -= (h1 + 1);
            foldsAns++;
        } else {
            int cc = maxChildExcl(R, cE);
            int ra = (cc == -1) ? 0 : ht[cc] + 1;
            if (ra == 0) {
                // tree is single edge R-cE
                absorb(R, cE);
                activeCount -= 1;
                foldsAns++;
                mode = 0;
                break;
            }
            int cv = getMaxChild(cE);
            absorb(R, cE);
            activeCount -= 1;
            foldSpine(cc, cv, R);
            activeCount -= ra;
            foldsAns++;
            mode = 0; cE = -1;
        }
    }
    printf("%lld\n", foldsAns);
    HP.release(); DP.release();
}

int main() {
    int T;
    T = readInt(); if (T <= 0) return 0;
    while (T--) {
        N = readInt();
        solveCase();
    }
    return 0;
}

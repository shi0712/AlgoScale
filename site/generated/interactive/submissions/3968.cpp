#include <bits/stdc++.h>
using namespace std;

// Fast-ish interactive output
static string outBuf;
static void outFlush() {
    fwrite(outBuf.data(), 1, outBuf.size(), stdout);
    fflush(stdout);
    outBuf.clear();
}
static inline void appendInt(int x) {
    char tmp[16]; int len = 0;
    if (x == 0) tmp[len++] = '0';
    else {
        while (x > 0) { tmp[len++] = char('0' + x % 10); x /= 10; }
        reverse(tmp, tmp + len);
    }
    outBuf.append(tmp, tmp + len);
}

struct DSU {
    vector<int> p, sz;
    DSU() {}
    DSU(int n) { init(n); }
    void init(int n) {
        p.resize(n); sz.assign(n, 1);
        iota(p.begin(), p.end(), 0);
    }
    int find(int x) {
        while (p[x] != x) { p[x] = p[p[x]]; x = p[x]; }
        return x;
    }
    bool unite(int a, int b) {
        a = find(a); b = find(b);
        if (a == b) return false;
        if (sz[a] < sz[b]) swap(a, b);
        p[b] = a; sz[a] += sz[b];
        return true;
    }
};

#define FINISH_T 100
static uint64_t rng_state = 88172645463325252ULL;
static inline uint64_t rng64() {
    uint64_t x = rng_state;
    x ^= x << 7;
    x ^= x >> 9;
    rng_state = x;
    return x;
}
static inline uint32_t rng32() { return (uint32_t)rng64(); }
static inline int rngInt(int n) { return (int)(rng64() % (uint64_t)n); }

int N, M;
vector<int> EU, EV;
vector<vector<int>> incEdges;

// blocks
vector<vector<int>> blocks;       // edge ids in each biconnected block
vector<vector<int>> blockBase;    // base spanning tree edges per block
vector<int> answerEdges;
long long queryCount = 0;

// Read one integer from judge output (interactive)
static int readAnswer() {
    int x;
    if (scanf("%d", &x) != 1) {
        // If input ends unexpectedly, exit immediately.
        exit(0);
    }
    return x;
}

vector<int> gFixedOther;

int queryBlockTree(const vector<int>& blockTreeEdges) {
    outBuf.clear();
    outBuf.reserve((size_t)(N + 5) * 4);
    outBuf.push_back('?');
    for (int e : blockTreeEdges) {
        outBuf.push_back(' ');
        appendInt(e);
    }
    for (int e : gFixedOther) {
        outBuf.push_back(' ');
        appendInt(e);
    }
    outBuf.push_back('\n');
    outFlush();
    ++queryCount;
    return readAnswer();
}

// ============================================================
// Tarjan vertex-biconnected components (edge blocks)
// ============================================================
vector<int> dfn, low;
int dfsTimer;
vector<int> edgeStack;

void tarjanDfs(int u, int parentEdge) {
    dfn[u] = low[u] = ++dfsTimer;
    for (int eid : incEdges[u]) {
        if (eid == parentEdge) continue;
        int v = EU[eid] ^ EV[eid] ^ u;
        if (!dfn[v]) {
            edgeStack.push_back(eid);
            tarjanDfs(v, eid);
            low[u] = min(low[u], low[v]);
            if (low[v] >= dfn[u]) {
                vector<int> comp;
                while (true) {
                    int x = edgeStack.back(); edgeStack.pop_back();
                    comp.push_back(x);
                    if (x == eid) break;
                }
                blocks.push_back(move(comp));
            }
        } else if (dfn[v] < dfn[u]) {
            edgeStack.push_back(eid);
            low[u] = min(low[u], dfn[v]);
        }
    }
}

// ============================================================
// General block solver
// ============================================================
struct BlockSolver {
    int nb;                       // number of vertices in block
    int mb;                       // number of edges in block
    vector<int> be;               // global edge ids
    vector<int> verts;            // global vertex ids
    vector<int> loc;              // global vertex -> local (size N), -1 if not in block
    vector<int> status;           // per local edge index: 0 unknown, 1 in B, -1 non-B
    vector<int> Kedges;           // known B edges (global edge ids)
    DSU kdsu;                     // over global vertices (or N)
    vector<int> compOfGlobal;     // size N, current K component id
    int c;                        // number of current K components in block

    // matchings
    vector<vector<pair<int,int>>> matchings; // local vertex pairs
    vector<vector<int>> colorOf;             // nb x nb color id

    // sampler structure
    struct Sampler {
        int c;
        bool useWilson;
        vector<int> cand;         // local block edge indices, between computed components
        vector<int> candKey;      // pair key cu*c+cv (cu<cv)
        vector<int> count;        // c*c
        vector<int> offset;       // c*c
        vector<int> flat;         // local block edge indices grouped by pair
        // dense cumulative for Wilson
        vector<int> cum;          // c*c
        vector<int> rowSum;       // c
        vector<int> compGlobal;   // size N, component id; copied for convenience
    } smp;

    BlockSolver(int nb_, const vector<int>& be_, const vector<int>& verts_)
        : nb(nb_), mb((int)be_.size()), be(be_), verts(verts_) {
        loc.assign(N, -1);
        for (int i = 0; i < nb; i++) loc[verts[i]] = i;
        status.assign(mb, 0);
        kdsu.init(N);
        compOfGlobal.assign(N, -1);
        buildMatchings();
    }

    inline int otherV(int eid, int v) const { return EU[eid] ^ EV[eid] ^ v; }

    void buildMatchings() {
        colorOf.assign(nb, vector<int>(nb, -1));
        matchings.clear();
        if (nb % 2 == 0) {
            int n = nb;
            int m = n - 1;
            matchings.resize(m);
            for (int r = 0; r < m; r++) {
                int col = r;
                auto addPair = [&](int a, int b) {
                    if (a < nb && b < nb && a != b) {
                        colorOf[a][b] = colorOf[b][a] = col;
                        matchings[col].push_back({a, b});
                    }
                };
                addPair(n - 1, r);
                for (int k = 1; k <= (n - 2) / 2; k++) {
                    int a = (r - k) % m; if (a < 0) a += m;
                    int b = (r + k) % m; if (b >= m) b -= m;
                    addPair(a, b);
                }
            }
        } else {
            int n = nb + 1; // even
            int m = n - 1;  // = nb
            matchings.resize(m);
            for (int r = 0; r < m; r++) {
                int col = r;
                auto addPair = [&](int a, int b) {
                    if (a < nb && b < nb && a != b) {
                        colorOf[a][b] = colorOf[b][a] = col;
                        matchings[col].push_back({a, b});
                    }
                };
                addPair(n - 1, r); // dummy n-1 == nb ignored
                for (int k = 1; k <= (n - 2) / 2; k++) {
                    int a = (r - k) % m; if (a < 0) a += m;
                    int b = (r + k) % m; if (b >= m) b -= m;
                    addPair(a, b);
                }
            }
        }
    }

    void addKEdgeGlobal(int eid) {
        Kedges.push_back(eid);
        kdsu.unite(EU[eid], EV[eid]);
        // status locate local
        int idx = -1;
        for (int i = 0; i < mb; i++) if (be[i] == eid) { idx = i; break; }
        // This linear search is only called n times per block; total O(n*mb) acceptable but optimize via map
        // (we fill a map below)
        if (idx >= 0) status[idx] = 1;
    }

    // faster global->local edge index map
    vector<int> edgeIdToLocal; // size M, -1 mostly
    void initEdgeMap() {
        edgeIdToLocal.assign(M, -1);
        for (int i = 0; i < mb; i++) edgeIdToLocal[be[i]] = i;
    }
    inline int localOfGlobal(int eid) const { return edgeIdToLocal[eid]; }

    void addKLocal(int localIdx) {
        int eid = be[localIdx];
        status[localIdx] = 1;
        Kedges.push_back(eid);
        kdsu.unite(EU[eid], EV[eid]);
    }

    void recomputeComps() {
        unordered_map<int,int> mp;
        mp.reserve(nb * 2 + 10);
        c = 0;
        for (int i = 0; i < nb; i++) {
            int v = verts[i];
            int r = kdsu.find(v);
            auto it = mp.find(r);
            if (it == mp.end()) {
                mp[r] = c;
                compOfGlobal[v] = c;
                c++;
            } else {
                compOfGlobal[v] = it->second;
            }
        }
    }

    // Build sampler for current K state
    void buildSampler() {
        recomputeComps();
        Sampler& S = smp;
        S.c = c;
        S.compGlobal = compOfGlobal;
        // count candidate edges
        S.cand.clear(); S.candKey.clear();
        vector<int> cnt(c * c, 0);
        for (int i = 0; i < mb; i++) {
            if (status[i] == 1) continue;
            int u = EU[be[i]], v = EV[be[i]];
            int cu = compOfGlobal[u], cv = compOfGlobal[v];
            if (cu == cv) { if (status[i] == 0) status[i] = -1; continue; }
            if (cu > cv) swap(cu, cv);
            int key = cu * c + cv;
            S.cand.push_back(i);
            S.candKey.push_back(key);
            cnt[key]++;
        }
        S.count = cnt;
        vector<int> off(c * c, 0);
        int running = 0;
        for (int i = 0; i < c * c; i++) {
            off[i] = running;
            running += cnt[i];
        }
        S.offset.assign(c * c, 0);
        // only meaningful keys cu<cv; copying all okay
        S.offset = off;
        vector<int> cur = off;
        S.flat.assign(S.cand.size(), 0);
        for (size_t j = 0; j < S.cand.size(); j++) {
            int key = S.candKey[j];
            S.flat[cur[key]++] = S.cand[j];
        }
        // Wilson dense cumulative rows
        S.cum.assign(c * c, 0);
        S.rowSum.assign(c, 0);
        for (int u = 0; u < c; u++) {
            int acc = 0;
            for (int v = 0; v < c; v++) {
                if (u < v) acc += cnt[u * c + v];
                else if (v < u) acc += cnt[v * c + u];
                S.cum[u * c + v] = acc;
            }
            S.rowSum[u] = acc;
        }
        S.useWilson = (mb > 32 * c);
    }

    inline int randomNeighbor(const Sampler& S, int u) {
        int total = S.rowSum[u];
        int r = (int)(rng64() % (uint64_t)total);
        const int* row = &S.cum[u * S.c];
        int lo = 0, hi = S.c - 1, ans = S.c - 1;
        while (lo <= hi) {
            int mid = (lo + hi) >> 1;
            if (row[mid] > r) { ans = mid; hi = mid - 1; }
            else lo = mid + 1;
        }
        return ans;
    }

    inline int pickOriginalEdge(const Sampler& S, int u, int v) {
        int cu = min(u, v), cv = max(u, v);
        int key = cu * S.c + cv;
        int st = S.offset[key];
        int cnt = S.count[key];
        int idx = st + (int)(rng64() % (uint64_t)cnt);
        return S.flat[idx]; // local block edge index
    }

    vector<int> sampleTreeBlockEdges() {
        // returns c-1 global edge ids forming a spanning tree on K components
        Sampler& S = smp;
        int cc = S.c;
        vector<int> res;
        if (cc <= 1) return res;
        res.reserve(cc - 1);
        if (!S.useWilson) {
            // random Kruskal on candidate edges
            int sz = (int)S.cand.size();
            vector<int> work = S.cand;
            for (int i = sz - 1; i > 0; i--) {
                int j = (int)(rng64() % (uint64_t)(i + 1));
                swap(work[i], work[j]);
            }
            DSU d(cc);
            for (int idx : work) {
                int eid = be[idx];
                int cu = S.compGlobal[EU[eid]];
                int cv = S.compGlobal[EV[eid]];
                if (d.unite(cu, cv)) {
                    res.push_back(eid);
                    if ((int)res.size() == cc - 1) break;
                }
            }
            return res;
        }
        // Wilson's algorithm on weighted simple graph (weights = parallel edge counts)
        int root = rngInt(cc);
        vector<char> inTree(cc, 0);
        vector<int> pos(cc, -1);
        vector<int> stackv;
        stackv.reserve(cc);
        inTree[root] = 1;
        int inCnt = 1;
        while (inCnt < cc) {
            int start;
            do { start = rngInt(cc); } while (inTree[start]);
            stackv.clear();
            int u = start;
            while (!inTree[u]) {
                if (pos[u] != -1) {
                    int p = pos[u];
                    while ((int)stackv.size() > p + 1) {
                        int x = stackv.back(); stackv.pop_back();
                        pos[x] = -1;
                    }
                    u = randomNeighbor(S, u);
                } else {
                    pos[u] = (int)stackv.size();
                    stackv.push_back(u);
                    u = randomNeighbor(S, u);
                }
            }
            int prev = u; // in tree
            for (int idx = (int)stackv.size() - 1; idx >= 0; idx--) {
                int x = stackv[idx];
                int localE = pickOriginalEdge(S, x, prev);
                res.push_back(be[localE]);
                inTree[x] = 1;
                pos[x] = -1;
                inCnt++;
                prev = x;
            }
        }
        return res;
    }

    // Contract all bridges of current quotient multigraph into K.
    bool contractBridges() {
        recomputeComps();
        if (c <= 1) return false;
        vector<vector<pair<int,int>>> adj(c); // (neighbor, local edge index)
        for (int i = 0; i < mb; i++) {
            if (status[i] == 1) continue;
            int u = EU[be[i]], v = EV[be[i]];
            int cu = compOfGlobal[u], cv = compOfGlobal[v];
            if (cu == cv) { if (status[i] == 0) status[i] = -1; continue; }
            adj[cu].push_back({cv, i});
            adj[cv].push_back({cu, i});
        }
        vector<int> tin(c, -1), lowlink(c, -1);
        int timer = 0;
        vector<int> bridges;
        function<void(int,int)> dfs = [&](int u, int peid) {
            tin[u] = lowlink[u] = timer++;
            for (auto [v, eidx] : adj[u]) {
                if (eidx == peid) continue;
                if (tin[v] != -1) {
                    lowlink[u] = min(lowlink[u], tin[v]);
                } else {
                    dfs(v, eidx);
                    lowlink[u] = min(lowlink[u], lowlink[v]);
                    if (lowlink[v] > tin[u]) bridges.push_back(eidx);
                }
            }
        };
        for (int i = 0; i < c; i++) if (tin[i] == -1) dfs(i, -1);
        if (bridges.empty()) return false;
        for (int idx : bridges) {
            if (status[idx] != 1) addKLocal(idx);
        }
        return true;
    }

    int queryBlockEdges(vector<int> treeEdges) {
        return queryBlockTree(treeEdges);
    }

    // Build a tree of the block containing forest S (global edge ids) plus subset of K.
    // S must be a forest and K ∪ S connected.
    vector<int> buildTreeContaining(const vector<int>& S) {
        DSU d(N);
        vector<int> tree;
        tree.reserve(nb - 1);
        for (int eid : S) {
            int u = EU[eid], v = EV[eid];
            bool ok = d.unite(u, v);
            (void)ok;
            tree.push_back(eid);
        }
        for (int eid : Kedges) {
            int u = EU[eid], v = EV[eid];
            if (d.unite(u, v)) tree.push_back(eid);
        }
        return tree;
    }

    // Measure x(X) for forest X compatible with anchor P (P is a spanning tree on K components,
    // |P| = c-1, and P ∪ X is a forest).  Requires A_P already known.
    int measureForest(const vector<int>& P, int AP, const vector<int>& X) {
        vector<int> S;
        S.reserve(P.size() + X.size());
        S.insert(S.end(), P.begin(), P.end());
        S.insert(S.end(), X.begin(), X.end());
        vector<int> tree = buildTreeContaining(S);
        int AS = queryBlockEdges(tree);
        int s = (int)X.size();
        // AS = C + k - s + x(P) + x(X), AP = C + k + x(P)
        return AS - AP + s;
    }

    // Find an improving single exchange between low and high trees (both spanning trees
    // extending K, ansHigh > ansLow). Returns pair (B edge in high, non-B edge in low).
    pair<int,int> extractExchange(vector<int> low, int ansLow, vector<int> high, int ansHigh) {
        while (true) {
            // sort both for intersections/differences
            sort(low.begin(), low.end());
            sort(high.begin(), high.end());
            vector<int> E, F;
            // E = high \ low, F = low \ high
            {
                size_t i = 0, j = 0;
                while (i < high.size() && j < low.size()) {
                    if (high[i] == low[j]) { i++; j++; }
                    else if (high[i] < low[j]) { E.push_back(high[i]); i++; }
                    else { F.push_back(low[j]); j++; }
                }
                while (i < high.size()) { E.push_back(high[i]); i++; }
                while (j < low.size()) { F.push_back(low[j]); j++; }
            }
            int k = (int)E.size();
            if (k == 1) {
                return {E[0], F[0]};
            }
            // C = intersection
            vector<int> C;
            C.reserve(low.size() - k);
            {
                size_t i = 0, j = 0;
                while (i < high.size() && j < low.size()) {
                    if (high[i] == low[j]) { C.push_back(high[i]); i++; j++; }
                    else if (high[i] < low[j]) i++;
                    else j++;
                }
            }
            // Build DSU on global vertices from C; assign component indices 0..k
            DSU d(N);
            for (int eid : C) d.unite(EU[eid], EV[eid]);
            vector<int> roots;
            roots.reserve(k + 1);
            for (int e : C) {
                int r = d.find(EU[e]);
                // not used
                (void)r;
            }
            // map roots of E endpoints: easier map all DSU roots appearing
            unordered_map<int,int> mp;
            mp.reserve(2 * k + 10);
            auto getComp = [&](int v) -> int {
                int r = d.find(v);
                auto it = mp.find(r);
                if (it == mp.end()) {
                    int id = (int)mp.size();
                    mp[r] = id;
                    return id;
                }
                return it->second;
            };
            // collect comps from E edges
            vector<pair<int,int>> Ecomp(k), Fcomp(k);
            for (int i = 0; i < k; i++) {
                Ecomp[i] = {getComp(EU[E[i]]), getComp(EV[E[i]])};
            }
            for (int i = 0; i < k; i++) {
                Fcomp[i] = {getComp(EU[F[i]]), getComp(EV[F[i]])};
            }
            int numNodes = (int)mp.size(); // should be k+1
            // S starts as all F edges
            vector<int> S = F;
            vector<int> ScompA, ScompB; // component endpoints parallel to S
            ScompA.reserve(k); ScompB.reserve(k);
            for (int i = 0; i < k; i++) { ScompA.push_back(Fcomp[i].first); ScompB.push_back(Fcomp[i].second); }
            vector<char> inS(k, 0); // by F index
            // We'll track which E indices are in S too: counts
            int cntE = 0;
            int target = k / 2; // between 1 and k-1 for k>1
            // For membership of E in S, use a set of E indices bool
            vector<char> EinS(k, 0);
            vector<char> Fremoved(k, 0);
            // BFS over S tree to find path between two component nodes; need edge identifiers:
            // use adjacency built each swap from current S edges with id: 0..k-1 for F edges, k..2k-1 for E edges.
            while (cntE < target) {
                int chosenEi = -1;
                for (int i = 0; i < k; i++) if (!EinS[i]) { chosenEi = i; break; }
                // find path in S between Ecomp[chosenEi].first and .second
                // build adjacency list on numNodes
                vector<vector<pair<int,int>>> adj(numNodes);
                for (int i = 0; i < k; i++) {
                    // S currently stores F edges and added E edges; rebuild from S + flags?
                }
                // We need know current S edges endpoints; reconstruct from F not removed + added E
                // Let's maintain S as vector of pairs (edgeId, compA, compB) instead? Simpler rebuild:
                // We maintain vector<char> Fremoved(k,0), EinS.
                // Build:
                for (int i = 0; i < k; i++) if (!Fremoved[i]) {
                    int a = Fcomp[i].first, b = Fcomp[i].second;
                    adj[a].push_back({b, i});
                    adj[b].push_back({a, i});
                }
                for (int i = 0; i < k; i++) if (EinS[i]) {
                    int a = Ecomp[i].first, b = Ecomp[i].second;
                    adj[a].push_back({b, k + i});
                    adj[b].push_back({a, k + i});
                }
                int src = Ecomp[chosenEi].first, dst = Ecomp[chosenEi].second;
                vector<int> parNode(numNodes, -1), parEdge(numNodes, -1);
                queue<int> q; q.push(src); parNode[src] = src;
                while (!q.empty() && parNode[dst] == -1) {
                    int u = q.front(); q.pop();
                    for (auto [v, eid2] : adj[u]) {
                        if (parNode[v] == -1) {
                            parNode[v] = u;
                            parEdge[v] = eid2;
                            q.push(v);
                        }
                    }
                }
                // path edges from src to dst; find an F edge (id < k)
                int cur = dst;
                int removeF = -1;
                while (cur != src) {
                    int eid2 = parEdge[cur];
                    if (eid2 < k) { removeF = eid2; break; }
                    cur = parNode[cur];
                }
                if (removeF == -1) {
                    // theoretically impossible because E is a tree; safeguard
                    for (int i = 0; i < k; i++) if (!Fremoved[i]) { removeF = i; break; }
                }
                // perform swap: remove F[removeF], add chosenEi
                Fremoved[removeF] = 1;
                EinS[chosenEi] = 1;
                cntE++;
            }
            // Construct S edges = F not removed + E in S
            vector<int> Sedges;
            Sedges.reserve(k);
            for (int i = 0; i < k; i++) if (!Fremoved[i]) Sedges.push_back(F[i]);
            for (int i = 0; i < k; i++) if (EinS[i]) Sedges.push_back(E[i]);
            // T_S = C + Sedges
            vector<int> TS = C;
            TS.insert(TS.end(), Sedges.begin(), Sedges.end());
            int ansTS = queryBlockEdges(buildTreeContaining(TS));
            if (ansTS > ansLow) {
                // recurse on (low, T_S)
                high = move(TS); ansHigh = ansTS;
            } else {
                // recurse on (T_S, high)
                low = move(TS); ansLow = ansTS;
            }
        }
    }

    // Compatibility test helper: anchor P components (DSU over original vertices)
    // safe condition for bulk matching X: each edge has >=1 endpoint outside U.
    void solveGeneral() {
        initEdgeMap();
        // K initially empty
        while (true) {
            recomputeComps();
            if (c == 1) break;
            if (c <= FINISH_T && 3 * c <= nb) {
                // deterministic finish
                bool progressed = deterministicFinishStep();
                if (progressed) continue;
                // If not progressed and not done, try again (should not infinite)
                // To avoid infinite, we will handle inside deterministicFinishStep fully until c changes or done.
                continue;
            }
            // contract bridges
            if (contractBridges()) continue;
            recomputeComps();
            if (c == 1) break;
            if (c <= FINISH_T && 3 * c <= nb) continue; // loop to finish branch
            buildSampler();
            // sampling loop until we extract one new B edge
            vector<int> refY; // c-1 edges
            int refAns = 0;
            bool haveRef = false;
            while (true) {
                vector<int> Y = sampleTreeBlockEdges();
                vector<int> blockTree = Kedges;
                blockTree.insert(blockTree.end(), Y.begin(), Y.end());
                int ansY = queryBlockEdges(blockTree);
                if (!haveRef) {
                    refY = Y; refAns = ansY; haveRef = true;
                    continue;
                }
                if (ansY == refAns) continue;
                vector<int> lowTree, highTree;
                int ansLow, ansHigh;
                if (ansY > refAns) {
                    lowTree = Kedges; lowTree.insert(lowTree.end(), refY.begin(), refY.end());
                    highTree = blockTree;
                    ansLow = refAns; ansHigh = ansY;
                } else {
                    lowTree = blockTree;
                    highTree = Kedges; highTree.insert(highTree.end(), refY.begin(), refY.end());
                    ansLow = ansY; ansHigh = refAns;
                }
                auto pr = extractExchange(lowTree, ansLow, highTree, ansHigh);
                int eLocal = localOfGlobal(pr.first);
                if (eLocal >= 0 && status[eLocal] != 1) addKLocal(eLocal);
                int fLocal = localOfGlobal(pr.second);
                if (fLocal >= 0 && status[fLocal] == 0) status[fLocal] = -1;
                break;
            }
        }
    }

    // deterministic finish helper; returns true if K changed or done
    bool deterministicFinishStep() {
        // We will run anchors until either K changes or all candidate edges are determined.
        while (true) {
            recomputeComps();
            if (c == 1) return true;
            int remainingB = c - 1; // hidden B edges still missing from K
            buildSampler();
            // choose random anchor P spanning tree of components
            vector<int> P = sampleTreeBlockEdges();
            // Query anchor tree K + P
            vector<int> anchorTree = Kedges;
            anchorTree.insert(anchorTree.end(), P.begin(), P.end());
            int AP = queryBlockEdges(anchorTree);
            // DSU for P components on original vertices, and mark U vertices
            DSU dp(N);
            vector<char> inU(N, 0);
            for (int eid : P) {
                int u = EU[eid], v = EV[eid];
                dp.unite(u, v);
                inU[u] = inU[v] = 1;
            }
            vector<int> pendingB;
            // First: safe bulk edges = untested candidate edge with at least one endpoint outside U
            vector<vector<int>> byColor(nb);
            vector<int> unknownUnsafe; // local indices both endpoints in U
            for (int i = 0; i < mb; i++) {
                if (status[i] != 0) continue;
                int u = EU[be[i]], v = EV[be[i]];
                if (compOfGlobal[u] == compOfGlobal[v]) { status[i] = -1; continue; }
                if (!inU[u] || !inU[v]) {
                    int col = colorOf[loc[u]][loc[v]];
                    byColor[col].push_back(i);
                } else {
                    unknownUnsafe.push_back(i);
                }
            }
            int colors = (int)matchings.size();
            for (int col = 0; col < colors; col++) {
                if ((int)pendingB.size() >= remainingB) break;
                auto& list = byColor[col];
                if (list.empty()) continue;
                vector<int> X;
                X.reserve(list.size());
                for (int idx : list) X.push_back(be[idx]);
                int cnt = measureForest(P, AP, X);
                resolveEdges(P, AP, list, cnt, pendingB, remainingB);
            }
            // If we found any new royal edge in the safe part, add them and restart.
            if (!pendingB.empty()) {
                for (int idx : pendingB) {
                    if (status[idx] != 1) status[idx] = 1;
                    int eid = be[idx];
                    Kedges.push_back(eid);
                    kdsu.unite(EU[eid], EV[eid]);
                }
                return true;
            }
            // No safe royal edge found. Handle unsafe edges compatible with P in batches
            // using matchings that are acyclic on P-components.
            {
                // Map P-component roots to dense ids for vertices of this block.
                vector<int> compP(N, -1);
                unordered_map<int,int> rootMap;
                rootMap.reserve(nb * 2 + 10);
                int pcount = 0;
                for (int v : verts) {
                    int r = dp.find(v);
                    auto it = rootMap.find(r);
                    if (it == rootMap.end()) {
                        rootMap[r] = pcount;
                        compP[v] = pcount++;
                    } else compP[v] = it->second;
                }
                vector<int> compat;
                for (int idx : unknownUnsafe) {
                    if (status[idx] != 0) continue;
                    int u = EU[be[idx]], v = EV[be[idx]];
                    if (compOfGlobal[u] == compOfGlobal[v]) { status[idx] = -1; continue; }
                    if (compP[u] != compP[v]) compat.push_back(idx);
                }
                if (!compat.empty()) {
                    struct CD {
                        vector<char> used;
                        DSU d;
                        vector<int> edges;
                    };
                    vector<CD> cols;
                    for (int idx : compat) {
                        int u = EU[be[idx]], v = EV[be[idx]];
                        int cu = compP[u], cv = compP[v];
                        bool placed = false;
                        for (int ci = 0; ci < (int)cols.size(); ci++) {
                            CD& C = cols[ci];
                            if (!C.used[u] && !C.used[v] && C.d.find(cu) != C.d.find(cv)) {
                                C.used[u] = C.used[v] = 1;
                                C.d.unite(cu, cv);
                                C.edges.push_back(idx);
                                placed = true;
                                break;
                            }
                        }
                        if (!placed) {
                            CD C;
                            C.used.assign(N, 0);
                            C.d.init(pcount);
                            C.used[u] = C.used[v] = 1;
                            C.d.unite(cu, cv);
                            C.edges.push_back(idx);
                            cols.push_back(move(C));
                        }
                    }
                    for (auto& C : cols) {
                        if ((int)pendingB.size() >= remainingB) break;
                        vector<int> X;
                        X.reserve(C.edges.size());
                        for (int idx : C.edges) X.push_back(be[idx]);
                        int cnt = measureForest(P, AP, X);
                        resolveEdges(P, AP, C.edges, cnt, pendingB, remainingB);
                    }
                }
            }
            if (!pendingB.empty()) {
                for (int idx : pendingB) {
                    int eid = be[idx];
                    Kedges.push_back(eid);
                    kdsu.unite(EU[eid], EV[eid]);
                }
                return true;
            }
            // No B found with this anchor. Check if any untested candidate edge remains.
            bool anyUntested = false;
            for (int i = 0; i < mb; i++) {
                if (status[i] != 0) continue;
                int u = EU[be[i]], v = EV[be[i]];
                if (compOfGlobal[u] == compOfGlobal[v]) { status[i] = -1; continue; }
                anyUntested = true;
                break;
            }
            if (!anyUntested) {
                recomputeComps();
                if (c == 1) return true;
            }
            // Loop and try another random anchor.
        }
    }

    void resolveEdges(const vector<int>& P, int AP,
                      const vector<int>& list, int cnt,
                      vector<int>& pendingB, int limit) {
        if ((int)pendingB.size() >= limit) return;
        if (cnt == 0) {
            for (int idx : list) if (status[idx] == 0) status[idx] = -1;
            return;
        }
        if (cnt == (int)list.size()) {
            for (int idx : list) {
                if ((int)pendingB.size() >= limit) return;
                if (status[idx] == 0) {
                    status[idx] = 1;
                    pendingB.push_back(idx);
                }
            }
            return;
        }
        int mid = (int)list.size() / 2;
        vector<int> left(list.begin(), list.begin() + mid);
        vector<int> right(list.begin() + mid, list.end());
        vector<int> Xleft;
        Xleft.reserve(left.size());
        for (int idx : left) Xleft.push_back(be[idx]);
        int cl = measureForest(P, AP, Xleft);
        resolveEdges(P, AP, left, cl, pendingB, limit);
        resolveEdges(P, AP, right, cnt - cl, pendingB, limit);
    }
};

// ============================================================
// Cycle block solver
// ============================================================
vector<int> solveCycleBlock(const vector<int>& be) {
    int mb = (int)be.size();
    // query omitting edge 0
    auto makeTreeOmit = [&](int omit) {
        vector<int> t; t.reserve(mb - 1);
        for (int i = 0; i < mb; i++) if (i != omit) t.push_back(be[i]);
        return t;
    };
    int A0 = queryBlockTree(makeTreeOmit(0));
    int A1 = queryBlockTree(makeTreeOmit(1));
    int hiddenOmit = -1;
    if (A0 != A1) {
        hiddenOmit = (A0 > A1) ? 0 : 1;
    } else {
        int low = A0;
        for (int j = 2; j <= mb - 2; j++) {
            int Aj = queryBlockTree(makeTreeOmit(j));
            if (Aj > low) { hiddenOmit = j; break; }
        }
        if (hiddenOmit == -1) hiddenOmit = mb - 1;
    }
    vector<int> res;
    res.reserve(mb - 1);
    for (int i = 0; i < mb; i++) if (i != hiddenOmit) res.push_back(be[i]);
    return res;
}

// ============================================================
int main() {
    // read input
    if (scanf("%d %d", &N, &M) != 2) return 0;
    EU.resize(M); EV.resize(M);
    incEdges.assign(N, {});
    for (int i = 0; i < M; i++) {
        int u, v; scanf("%d %d", &u, &v);
        EU[i] = u; EV[i] = v;
        incEdges[u].push_back(i);
        incEdges[v].push_back(i);
    }
    // find blocks
    dfn.assign(N, 0); low.assign(N, 0); dfsTimer = 0; edgeStack.clear();
    tarjanDfs(0, -1);
    // Build block base trees
    int nbBlocks = (int)blocks.size();
    blockBase.resize(nbBlocks);
    vector<int> blockVerticesCount(nbBlocks);
    vector<vector<int>> blockVerts(nbBlocks);
    for (int b = 0; b < nbBlocks; b++) {
        // vertices
        vector<int> vs;
        for (int eid : blocks[b]) { vs.push_back(EU[eid]); vs.push_back(EV[eid]); }
        sort(vs.begin(), vs.end());
        vs.erase(unique(vs.begin(), vs.end()), vs.end());
        blockVerts[b] = vs;
        blockVerticesCount[b] = (int)vs.size();
        // base spanning tree
        DSU d(N);
        vector<int> base;
        for (int eid : blocks[b]) {
            if (d.unite(EU[eid], EV[eid])) base.push_back(eid);
        }
        blockBase[b] = move(base);
    }
    // process blocks
    for (int b = 0; b < nbBlocks; b++) {
        auto& be = blocks[b];
        int nb = blockVerticesCount[b];
        int mb = (int)be.size();
        // fixed other edges
        gFixedOther.clear();
        gFixedOther.reserve(N);
        for (int j = 0; j < nbBlocks; j++) if (j != b) {
            for (int e : blockBase[j]) gFixedOther.push_back(e);
        }
        if (mb == nb - 1) {
            // bridge block (should be single edge)
            for (int e : be) answerEdges.push_back(e);
        } else if (mb == nb) {
            vector<int> res = solveCycleBlock(be);
            for (int e : res) answerEdges.push_back(e);
        } else {
            BlockSolver solver(nb, be, blockVerts[b]);
            solver.initEdgeMap();
            solver.solveGeneral();
            for (int e : solver.Kedges) answerEdges.push_back(e);
        }
    }
    // print answer
    outBuf.clear();
    outBuf.reserve((size_t)(N + 5) * 4);
    outBuf.push_back('!');
    for (int e : answerEdges) {
        outBuf.push_back(' ');
        appendInt(e);
    }
    outBuf.push_back('\n');
    outFlush();
    return 0;
}

#include <bits/stdc++.h>
using namespace std;

static const int MAXN = 3002;
static int16_t colMat[MAXN][MAXN];

using Edge = uint32_t;
static inline int eu(Edge e){ return (int)(e >> 16); }
static inline int ev(Edge e){ return (int)(e & 65535u); }
static inline Edge mkEdge(int u, int v){ return (Edge(u) << 16) | Edge(v); }

// ---------------- Bipartite regular graph factorization ----------------
// Graph has m left vertices and m right vertices, d-regular, edges packed.
// Returns decomposition into d perfect matchings.
static void hopcroftKarp(const vector<Edge>& edges, int m, int d,
                         vector<int>& matchL, vector<int>& matchR) {
    matchL.assign(m, -1);
    matchR.assign(m, -1);
    // Greedy initial matching
    int matched = 0;
    for (const Edge &e : edges) {
        int u = eu(e), v = ev(e);
        if (matchL[u] == -1 && matchR[v] == -1) {
            matchL[u] = v;
            matchR[v] = u;
            ++matched;
        }
        if (matched == m) break;
    }
    if (matched == m) return;

    // Build left adjacency CSR (each left vertex degree d)
    vector<int> adj((size_t)m * d);
    vector<int> pos(m, 0);
    for (const Edge &e : edges) {
        int u = eu(e), v = ev(e);
        adj[(size_t)u * d + pos[u]++] = v;
    }

    vector<int> dist(m), ptr(m);
    vector<int> q(m);
    while (true) {
        int head = 0, tail = 0;
        const int INF = 1e9;
        int distNil = INF;
        for (int u = 0; u < m; ++u) {
            if (matchL[u] == -1) { dist[u] = 0; q[tail++] = u; }
            else dist[u] = INF;
        }
        while (head < tail) {
            int u = q[head++];
            if (dist[u] >= distNil) continue;
            int base = u * d;
            for (int k = 0; k < d; ++k) {
                int v = adj[base + k];
                int u2 = matchR[v];
                if (u2 == -1) {
                    if (dist[u] + 1 < distNil) distNil = dist[u] + 1;
                } else if (dist[u2] == INF) {
                    dist[u2] = dist[u] + 1;
                    q[tail++] = u2;
                }
            }
        }
        if (distNil == INF) break;
        fill(ptr.begin(), ptr.end(), 0);

        // recursive DFS for layered augmenting paths
        auto dfs = [&](auto&& self, int u) -> bool {
            int base = u * d;
            for (int &k = ptr[u]; k < d; ++k) {
                int v = adj[base + k];
                int u2 = matchR[v];
                if (u2 == -1) {
                    if (dist[u] + 1 == distNil) {
                        matchL[u] = v;
                        matchR[v] = u;
                        return true;
                    }
                } else if (dist[u2] == dist[u] + 1) {
                    if (self(self, u2)) {
                        matchL[u] = v;
                        matchR[v] = u;
                        return true;
                    }
                }
            }
            dist[u] = INF;
            return false;
        };

        for (int u = 0; u < m; ++u) {
            if (matchL[u] == -1) {
                if (dfs(dfs, u)) {
                    ++matched;
                }
            }
        }
        if (matched == m) break;
    }
}

static void eulerSplit(const vector<Edge>& edges, int d, int m,
                       vector<Edge>& c0, vector<Edge>& c1) {
    int E = (int)edges.size();
    int V = 2 * m;
    // Build adjacency of edge indices; every vertex has degree d
    vector<int> pos(V, 0);
    vector<int> adj((size_t)V * d);
    for (int ei = 0; ei < E; ++ei) {
        int u = eu(edges[ei]);
        int v = ev(edges[ei]);
        adj[(size_t)u * d + pos[u]++] = ei;
        adj[(size_t)(m + v) * d + pos[m + v]++] = ei;
    }
    vector<int> it(V, 0);
    vector<char> used(E, 0);
    c0.reserve(E / 2);
    c1.reserve(E / 2);

    vector<int> vst, est, tour;
    vst.reserve(1024);
    est.reserve(1024);
    tour.reserve(1024);

    for (int start = 0; start < V; ++start) {
        while (it[start] < d && used[adj[(size_t)start * d + it[start]]]) ++it[start];
        if (it[start] >= d) continue;

        vst.clear();
        est.clear();
        tour.clear();
        vst.push_back(start);
        while (!vst.empty()) {
            int v = vst.back();
            int base = v * d;
            while (it[v] < d && used[adj[(size_t)base + it[v]]]) ++it[v];
            if (it[v] < d) {
                int ei = adj[(size_t)base + it[v]++];
                if (used[ei]) continue;
                used[ei] = 1;
                int u = eu(edges[ei]);
                int w = ev(edges[ei]);
                int to = (v < m) ? (m + w) : u;
                vst.push_back(to);
                est.push_back(ei);
            } else {
                vst.pop_back();
                if (!est.empty()) {
                    tour.push_back(est.back());
                    est.pop_back();
                }
            }
        }
        for (size_t i = 0; i < tour.size(); ++i) {
            if (i & 1) c1.push_back(edges[tour[i]]);
            else c0.push_back(edges[tour[i]]);
        }
    }
}

static void factorizeBip(vector<Edge> edges, int d, int m,
                         vector<vector<Edge>>& out) {
    if (d == 0) return;
    if (d == 1) {
        out.push_back(std::move(edges));
        return;
    }
    if (d & 1) {
        vector<int> matchL, matchR;
        hopcroftKarp(edges, m, d, matchL, matchR);
        vector<Edge> M;
        M.reserve(m);
        for (int u = 0; u < m; ++u) {
            M.push_back(mkEdge(u, matchL[u]));
        }
        vector<Edge> rem;
        rem.reserve((size_t)(d - 1) * m);
        for (const Edge &e : edges) {
            int u = eu(e), v = ev(e);
            if (matchL[u] != v) rem.push_back(e);
        }
        out.push_back(std::move(M));
        vector<Edge>().swap(edges);
        factorizeBip(std::move(rem), d - 1, m, out);
        return;
    } else {
        vector<Edge> c0, c1;
        c0.reserve(edges.size() / 2);
        c1.reserve(edges.size() / 2);
        eulerSplit(edges, d, m, c0, c1);
        vector<Edge>().swap(edges);
        factorizeBip(std::move(c0), d / 2, m, out);
        factorizeBip(std::move(c1), d / 2, m, out);
    }
}

// ---------------- Building block helpers ----------------

// Generate standard perfect matching factorization (K_m, m even) anchored at Mlist
// and fill colors for side vertices (global vertex ids in sideVerts).
static void fillCliqueEven(const vector<int>& sideVerts, int m,
                           const vector<pair<int,int>>& Mlist,
                           int colorOffset, vector<vector<int>>& outMap) {
    // Standard vertices: 0..L-1 finite (L=m-1 odd), and index m-1 is infinity.
    int L = m - 1;
    vector<int> mapStd(m);
    int h = L / 2; // (m-2)/2
    // Mlist has m/2 pairs
    mapStd[m - 1] = Mlist[0].first;
    mapStd[0] = Mlist[0].second;
    for (int i = 1; i <= h; ++i) {
        auto p = Mlist[i];
        mapStd[i] = p.first;
        mapStd[L - i] = p.second;
    }
    outMap.push_back(mapStd);
    // Fill edges
    int inf = m - 1;
    for (int c = 0; c < L; ++c) {
        int colorId = colorOffset + c; // colorOffset is 1-based first color
        // edge inf - c
        {
            int u = sideVerts[mapStd[inf]];
            int v = sideVerts[mapStd[c]];
            colMat[u][v] = colMat[v][u] = (int16_t)colorId;
        }
        for (int i = 1; i <= h; ++i) {
            int x = (c + i) % L;
            int y = (c - i) % L;
            if (y < 0) y += L;
            int u = sideVerts[mapStd[x]];
            int v = sideVerts[mapStd[y]];
            colMat[u][v] = colMat[v][u] = (int16_t)colorId;
        }
    }
}

// Fill clique odd near-one-factorization anchored at missing vMissing
// with prescribed near-perfect matching Nspecial containing special edges.
// Coloring is done by caller via mapStd: standard color c misses mapStd[c].
static void buildMapOdd(int m, int vMissing,
                        const vector<pair<int,int>>& Nspecial,
                        vector<int>& mapStd) {
    // Standard K_m on Z_m; color c misses c.
    mapStd.assign(m, -1);
    mapStd[0] = vMissing;
    int h = (m - 1) / 2;
    for (int i = 1; i <= h; ++i) {
        auto p = Nspecial[i - 1];
        mapStd[i] = p.first;
        mapStd[m - i] = p.second;
    }
}

static void fillCliqueOddEdges(const vector<int>& sideVerts, int m,
                               const vector<int>& mapStd,
                               const vector<int>& colorForStd,
                               const vector<int>& stdOfLocal) {
    // For each standard color c, its near-matching is paired symmetric around c.
    // colorForStd[c] is color id for matching missing mapStd[c].
    int h = (m - 1) / 2;
    for (int c = 0; c < m; ++c) {
        int colorId = colorForStd[c];
        for (int i = 1; i <= h; ++i) {
            int x = (c + i) % m;
            int y = (c - i) % m;
            if (y < 0) y += m;
            int u = sideVerts[mapStd[x]];
            int v = sideVerts[mapStd[y]];
            colMat[u][v] = colMat[v][u] = (int16_t)colorId;
        }
    }
}

// ---------------- Even N construction ----------------
// hNbr[v][0..1] gives 2-factor complement H. Writes colors for all G=K_n-H edges.
static void solveEven(int n, array<int,2>* hNbr) {
    int m = n / 2;
    // 1. Decompose H into cycles
    vector<char> vis(n, 0);
    vector<vector<int>> cycles;
    for (int v = 0; v < n; ++v) {
        if (vis[v]) continue;
        vector<int> cyc;
        int cur = v, prev = -1;
        while (!vis[cur]) {
            vis[cur] = 1;
            cyc.push_back(cur);
            int nxt;
            if (hNbr[cur][0] != prev) nxt = hNbr[cur][0];
            else nxt = hNbr[cur][1];
            prev = cur;
            cur = nxt;
        }
        cycles.push_back(std::move(cyc));
    }

    vector<int> oddIdx;
    for (int i = 0; i < (int)cycles.size(); ++i) {
        if (cycles[i].size() & 1) oddIdx.push_back(i);
    }

    // Build H' (all even cycles)
    vector<pair<int,int>> eList, fList;
    vector<vector<int>> evenCycles;
    if (!oddIdx.empty()) {
        // Create big merged even cycle by concatenating odd cycles' vertex orders
        vector<int> big;
        for (int oi = 0; oi < (int)oddIdx.size(); ++oi) {
            const auto &cyc = cycles[oddIdx[oi]];
            int L = (int)cyc.size();
            // remove edge cyc[L-1] - cyc[0]
            eList.push_back({cyc[L-1], cyc[0]});
            for (int x : cyc) big.push_back(x);
        }
        int K = (int)oddIdx.size();
        // connectors between end of cycle oi and start of next
        for (int oi = 0; oi < K; ++oi) {
            const auto &c1 = cycles[oddIdx[oi]];
            const auto &c2 = cycles[oddIdx[(oi + 1) % K]];
            fList.push_back({c1.back(), c2.front()});
        }
        evenCycles.push_back(std::move(big));
    }
    for (int i = 0; i < (int)cycles.size(); ++i) {
        if (!(cycles[i].size() & 1)) evenCycles.push_back(cycles[i]);
    }

    // Build H' neighbor arrays (if no odd cycles, same as hNbr)
    array<int,2>* hp = hNbr;
    static array<int,2> hpBuf[MAXN];
    if (!oddIdx.empty()) {
        // init hpBuf to -1
        for (int v = 0; v < n; ++v) hpBuf[v] = {-1, -1};
        for (const auto &cyc : evenCycles) {
            int L = (int)cyc.size();
            for (int i = 0; i < L; ++i) {
                int u = cyc[i], v = cyc[(i + 1) % L];
                if (hpBuf[u][0] == -1) hpBuf[u][0] = v; else hpBuf[u][1] = v;
                if (hpBuf[v][0] == -1) hpBuf[v][0] = u; else hpBuf[v][1] = u;
            }
        }
        hp = hpBuf;
    }

    // 2. Bipartition each even cycle of H'
    // evenCycles currently includes all H' cycles
    vector<int> side(n, -1);
    vector<int> A, B;
    A.reserve(m); B.reserve(m);
    for (const auto &cyc : evenCycles) {
        int L = (int)cyc.size();
        for (int i = 0; i < L; ++i) side[cyc[i]] = i & 1;
    }
    // Need also include even cycles kept from original when oddIdx empty: evenCycles has them.
    for (int v = 0; v < n; ++v) {
        if (side[v] == 0) A.push_back(v);
        else if (side[v] == 1) B.push_back(v);
    }
    // A should have m vertices, B m vertices
    // Local index maps
    vector<int> locA(n, -1), locB(n, -1);
    for (int i = 0; i < m; ++i) {
        locA[A[i]] = i;
        locB[B[i]] = i;
    }

    // Collect special removed edges eList by side
    vector<pair<int,int>> eAList, eBList;
    vector<char> forbA(m, 0), forbB(m, 0);
    for (auto &e : eList) {
        int u = e.first, v = e.second;
        if (side[u] == 0) {
            int x = locA[u], y = locA[v];
            eAList.push_back({x, y});
            forbA[x] = forbA[y] = 1;
        } else {
            int x = locB[u], y = locB[v];
            eBList.push_back({x, y});
            forbB[x] = forbB[y] = 1;
        }
    }

    // 3. Build G_C = K_{A,B} - H' edges
    int D = m - 2;
    vector<Edge> bipEdges;
    bipEdges.reserve((size_t)max(D, 0) * m);
    if (D > 0) {
        for (int i = 0; i < m; ++i) {
            int av = A[i];
            int f1 = locB[hp[av][0]];
            int f2 = locB[hp[av][1]];
            for (int j = 0; j < m; ++j) {
                if (j == f1 || j == f2) continue;
                bipEdges.push_back(mkEdge(i, j));
            }
        }
    }
    vector<vector<Edge>> matchings;
    factorizeBip(std::move(bipEdges), D, m, matchings);

    if ((m & 1) == 0) {
        // m even: clique perfect matching factorization + paired colors
        // Build M_A containing eAList, M_B containing eBList
        auto buildPerfect = [&](const vector<pair<int,int>>& special, int mm) {
            vector<char> used(mm, 0);
            vector<pair<int,int>> M;
            for (auto &p : special) {
                used[p.first] = used[p.second] = 1;
                M.push_back(p);
            }
            vector<int> rem;
            for (int i = 0; i < mm; ++i) if (!used[i]) rem.push_back(i);
            for (int i = 0; i + 1 < (int)rem.size(); i += 2)
                M.push_back({rem[i], rem[i+1]});
            return M;
        };
        auto MA = buildPerfect(eAList, m);
        auto MB = buildPerfect(eBList, m);
        vector<vector<int>> dummy;
        fillCliqueEven(A, m, MA, 1, dummy);
        fillCliqueEven(B, m, MB, 1, dummy);

        // Cross matchings get colors m .. m + D - 1 = 2m-3
        for (int mi = 0; mi < D; ++mi) {
            int colorId = m + mi;
            for (const Edge &e : matchings[mi]) {
                int a = eu(e), b = ev(e);
                int u = A[a], v = B[b];
                colMat[u][v] = colMat[v][u] = (int16_t)colorId;
            }
        }
    } else {
        // m odd. Need choose M0 good matching containing edge avoiding forbidden
        int M0idx = -1;
        int vA = -1, vB = -1;
        for (int mi = 0; mi < D && M0idx == -1; ++mi) {
            for (const Edge &e : matchings[mi]) {
                int a = eu(e), b = ev(e);
                if (!forbA[a] && !forbB[b]) {
                    M0idx = mi;
                    vA = a; vB = b;
                    break;
                }
            }
        }
        // In valid instances (m>=5 or k=0) this must exist.
        // Fallback (should not happen): if not found, pick any edge (for N=6 k=1 issue).
        if (M0idx == -1) {
            // This could only occur in tiny degenerate case; use first edge.
            const Edge &e = matchings[0][0];
            M0idx = 0; vA = eu(e); vB = ev(e);
        }
        const auto &M0 = matchings[M0idx];
        // Build special near-perfect matching NspecialA containing eAList missing vA
        auto buildNear = [&](const vector<pair<int,int>>& special, int mm, int vMiss) {
            vector<char> used(mm, 0);
            used[vMiss] = 1;
            vector<pair<int,int>> N;
            for (auto &p : special) {
                used[p.first] = used[p.second] = 1;
                N.push_back(p);
            }
            vector<int> rem;
            for (int i = 0; i < mm; ++i) if (!used[i]) rem.push_back(i);
            for (int i = 0; i + 1 < (int)rem.size(); i += 2)
                N.push_back({rem[i], rem[i+1]});
            return N;
        };
        auto NA = buildNear(eAList, m, vA);
        auto NB = buildNear(eBList, m, vB);
        vector<int> mapA, mapB;
        buildMapOdd(m, vA, NA, mapA);
        buildMapOdd(m, vB, NB, mapB);

        // stdOfLocalA, cidA: choose color id = c+1 for standard c in A
        vector<int> stdOfLocalA(m, -1);
        for (int c = 0; c < m; ++c) stdOfLocalA[mapA[c]] = c;
        vector<int> colorForStdA(m);
        for (int c = 0; c < m; ++c) colorForStdA[c] = c + 1;
        fillCliqueOddEdges(A, m, mapA, colorForStdA, stdOfLocalA);

        // For B, color of standard cB is colorForStdA[stdOfLocalA[mateBtoA[mapB[cB]]]]
        vector<int> mateBtoA(m, -1);
        for (const Edge &e : M0) {
            int a = eu(e), b = ev(e);
            mateBtoA[b] = a;
        }
        vector<int> colorForStdB(m);
        for (int c = 0; c < m; ++c) {
            int bLoc = mapB[c];
            int aLoc = mateBtoA[bLoc];
            int cA = stdOfLocalA[aLoc];
            colorForStdB[c] = colorForStdA[cA];
        }
        fillCliqueOddEdges(B, m, mapB, colorForStdB, stdOfLocalA);

        // Fill M0 cross edges with color of A endpoint
        for (const Edge &e : M0) {
            int a = eu(e), b = ev(e);
            int colorId = colorForStdA[stdOfLocalA[a]];
            int u = A[a], v = B[b];
            colMat[u][v] = colMat[v][u] = (int16_t)colorId;
        }
        // Remaining cross matchings get new colors m+1 .. 2m-3
        int nextColor = m + 1;
        for (int mi = 0; mi < D; ++mi) {
            if (mi == M0idx) continue;
            int colorId = nextColor++;
            for (const Edge &e : matchings[mi]) {
                int a = eu(e), b = ev(e);
                int u = A[a], v = B[b];
                colMat[u][v] = colMat[v][u] = (int16_t)colorId;
            }
        }
    }

    // Set f edges (added cross connectors that belong to original G) to color 1
    for (auto &f : fList) {
        int u = f.first, v = f.second;
        colMat[u][v] = colMat[v][u] = 1;
    }
}

// ---------------- Main ----------------
struct FastOutput {
    static const int SZ = 1 << 20;
    char buf[SZ];
    int idx = 0;
    ~FastOutput() { flush(); }
    inline void flush() {
        if (idx) { fwrite(buf, 1, idx, stdout); idx = 0; }
    }
    inline void putChar(char c) {
        if (idx == SZ) flush();
        buf[idx++] = c;
    }
    inline void writeInt(int x) {
        if (x < 0) { putChar('-'); x = -x; }
        if (x == 0) { putChar('0'); return; }
        char s[8]; int n = 0;
        while (x) { s[n++] = char('0' + x % 10); x /= 10; }
        while (n) putChar(s[--n]);
    }
};

int main() {
    // Fast input
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int N;
    cin >> N;
    static array<int,2> origH[MAXN];
    static array<int,2> workH[MAXN];
    for (int i = 0; i < N; ++i) origH[i] = {-1, -1};
    string s;
    for (int i = 0; i < N; ++i) {
        cin >> s;
        int cnt = 0;
        for (int j = 0; j < N; ++j) {
            if (j != i && s[j] == '0') {
                if (cnt < 2) origH[i][cnt] = j;
                ++cnt;
            }
        }
    }

    int C;
    if (N & 1) {
        // Odd N: insert dummy vertex z into an edge p-q of H
        int p = -1, q = -1;
        for (int i = 0; i < N && p == -1; ++i) {
            p = i;
            q = origH[i][0];
        }
        int z = N;
        int nStar = N + 1;
        for (int i = 0; i < N; ++i) workH[i] = origH[i];
        // Update p and q replacing each other with z
        for (int k = 0; k < 2; ++k) if (workH[p][k] == q) workH[p][k] = z;
        for (int k = 0; k < 2; ++k) if (workH[q][k] == p) workH[q][k] = z;
        workH[z] = {p, q};
        solveEven(nStar, workH);
        C = N - 2;
    } else {
        // Even N. Special handle N=6 with two triangles (K3,3)
        if (N == 6) {
            // Detect if complement consists of two triangles
            vector<char> vis(6, 0);
            vector<vector<int>> cyc;
            for (int v = 0; v < 6; ++v) {
                if (vis[v]) continue;
                vector<int> cur;
                int x = v, prev = -1;
                while (!vis[x]) {
                    vis[x] = 1; cur.push_back(x);
                    int nxt = (origH[x][0] != prev) ? origH[x][0] : origH[x][1];
                    prev = x; x = nxt;
                }
                cyc.push_back(cur);
            }
            if (cyc.size() == 2 && cyc[0].size() == 3) {
                // G = K_{3,3} between the two triangles
                for (int si = 0; si < 2; ++si) {
                    for (int i = 0; i < 3; ++i) {
                        for (int j = 0; j < 3; ++j) {
                            int u = cyc[0][i], v = cyc[1][j];
                            if (si == 0) {
                                int colorId = ((i + j) % 3) + 1;
                                colMat[u][v] = colMat[v][u] = (int16_t)colorId;
                            }
                        }
                    }
                }
                // Output directly using colMat and origH
                FastOutput out;
                out.writeInt(3); out.putChar('\n');
                for (int i = 0; i < N; ++i) {
                    for (int j = 0; j < N; ++j) {
                        int val;
                        if (i == j || j == origH[i][0] || j == origH[i][1]) val = -1;
                        else val = colMat[i][j];
                        out.writeInt(val);
                        out.putChar(j + 1 == N ? '\n' : ' ');
                    }
                }
                return 0;
            }
        }
        for (int i = 0; i < N; ++i) workH[i] = origH[i];
        solveEven(N, workH);
        C = N - 3;
    }

    FastOutput out;
    out.writeInt(C); out.putChar('\n');
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            int val;
            if (i == j || j == origH[i][0] || j == origH[i][1]) {
                val = -1;
            } else {
                val = colMat[i][j];
            }
            out.writeInt(val);
            out.putChar(j + 1 == N ? '\n' : ' ');
        }
    }
    return 0;
}

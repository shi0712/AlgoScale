#include <bits/stdc++.h>
using namespace std;

struct Center {
    int cell;
    int copy0, copy1;
    int dots[4];
    int dcnt = 0;
    bool plus = false;
};

class GeneralMatching {
public:
    int n;
    vector<int> start, adj;
    vector<int> match;

    GeneralMatching(int n_, vector<int> start_, vector<int> adj_)
        : n(n_), start(std::move(start_)), adj(std::move(adj_)), match(n_, -1) {}

    // Try several greedy constructions for this particular graph.
    void greedyInitialize(const vector<Center>& centers, mt19937& rng) {
        const int C = (int)centers.size();
        vector<int> order(C);
        iota(order.begin(), order.end(), 0);

        auto potential = [&](const Center& c) {
            int even = 0, odd = 0;
            // Row parity is not stored in Center, so this branch is filled
            // by the caller through a prepared potential array.
            return 0;
        };
        (void)potential;

        vector<int> bestMatch(n, -1);
        int bestK = -1;

        // The actual greedy uses dot row parities stored through a callback-like
        // vector prepared outside.  For simplicity, the center list has dots
        // already split only by copy restrictions when matching is performed,
        // so here we only need adjacency to copies and can use a generic greedy
        // matching on the expanded graph.
        //
        // A generic greedy matching is used, followed by augmentations.
        for (int attempt = 0; attempt < 5; ++attempt) {
            vector<int> cur(n, -1);

            if (attempt == 0) {
                // Prefer higher-degree vertices first, which usually helps.
                sort(order.begin(), order.end(), [&](int a, int b) {
                    return (int)centers[a].dcnt > (int)centers[b].dcnt;
                });
            } else {
                shuffle(order.begin(), order.end(), rng);
            }

            // Generic greedy matching on the expanded graph.
            vector<int> vertices(n);
            iota(vertices.begin(), vertices.end(), 0);
            if (attempt > 1) shuffle(vertices.begin(), vertices.end(), rng);

            for (int v : vertices) {
                if (cur[v] != -1) continue;
                for (int ei = start[v]; ei < start[v + 1]; ++ei) {
                    int u = adj[ei];
                    if (cur[u] == -1) {
                        cur[v] = u;
                        cur[u] = v;
                        break;
                    }
                }
            }

            int matchingEdges = 0;
            for (int v = 0; v < n; ++v)
                if (cur[v] != -1) ++matchingEdges;
            matchingEdges /= 2;

            if (matchingEdges > bestK) {
                bestK = matchingEdges;
                bestMatch.swap(cur);
            }
        }

        match.swap(bestMatch);
    }

    // Maximum cardinality matching in a general graph.
    // Uses Edmonds blossom BFS in phases, with multiple augmentations
    // from disjoint alternating trees in one phase.
    void solve() {
        vector<int> freeList;
        vector<int> freePos(n, -1);
        for (int v = 0; v < n; ++v) {
            if (match[v] == -1) {
                freePos[v] = (int)freeList.size();
                freeList.push_back(v);
            }
        }

        vector<int> vis(n, 0), used(n, 0), dead(n, 0);
        vector<int> p(n, -1), treeRoot(n, -1);
        vector<int> compParent(n), baseVertex(n);
        vector<int> head(n), tail(n), nxt(n, -1);
        vector<int> lcaMark(n, 0), bloomStamp(n, 0);
        vector<int> lcaTimer(1, 0), bloomTimer(1, 0);

        int phase = 0;

        auto isVis = [&](int v) { return vis[v] == phase; };
        auto isUsed = [&](int v) { return used[v] == phase; };
        auto isDead = [&](int r) { return dead[r] == phase; };

        function<int(int)> findRoot = [&](int x) -> int {
            int r = x;
            while (compParent[r] != r) r = compParent[r];
            while (compParent[x] != x) {
                int y = compParent[x];
                compParent[x] = r;
                x = y;
            }
            return r;
        };

        auto baseOf = [&](int v) -> int {
            return baseVertex[findRoot(v)];
        };

        auto initVertex = [&](int v) {
            if (vis[v] == phase) return;
            vis[v] = phase;
            compParent[v] = v;
            baseVertex[v] = v;
            head[v] = tail[v] = v;
            nxt[v] = -1;
        };

        auto removeFree = [&](int r) {
            int pos = freePos[r];
            if (pos < 0) return;
            int last = freeList.back();
            freeList[pos] = last;
            freePos[last] = pos;
            freeList.pop_back();
            freePos[r] = -1;
        };

        auto flipFromInner = [&](int v) {
            while (v != -1) {
                int pv = p[v];
                int ppv = match[pv];
                match[v] = pv;
                match[pv] = v;
                v = ppv;
            }
        };

        auto augmentBetweenOuter = [&](int v, int u) {
            int mv = match[v];
            int mu = match[u];

            match[v] = u;
            match[u] = v;

            if (mv != -1) flipFromInner(mv);
            if (mu != -1) flipFromInner(mu);
        };

        vector<int> queueVec;
        queueVec.reserve(n);
        vector<int> bloomList;

        while (!freeList.empty()) {
            ++phase;

            // Defensive reset of phase stamps if they ever approach overflow.
            queueVec.clear();
            bloomList.clear();

            for (int v : freeList) {
                initVertex(v);
                used[v] = phase;
                treeRoot[v] = v;
                p[v] = -1;
                queueVec.push_back(v);
            }

            bool augmentedAny = false;

            auto addBloom = [&](int id) {
                if (id < 0) return;
                if (bloomStamp[id] == bloomTimer[0]) return;
                bloomStamp[id] = bloomTimer[0];
                bloomList.push_back(id);
            };

            function<int(int, int)> lca = [&](int a, int b) -> int {
                ++lcaTimer[0];
                int x = a;
                while (true) {
                    x = baseOf(x);
                    lcaMark[x] = lcaTimer[0];
                    if (match[x] == -1) break;
                    x = p[match[x]];
                }
                int y = b;
                while (true) {
                    y = baseOf(y);
                    if (lcaMark[y] == lcaTimer[0]) return y;
                    y = p[match[y]];
                }
            };

            function<void(int, int, int)> markPath =
                [&](int v, int b, int children) {
                    while (baseOf(v) != b) {
                        int bv = baseOf(v);
                        int mv = match[v];
                        int bmv = baseOf(mv);
                        addBloom(bv);
                        addBloom(bmv);
                        p[v] = children;
                        children = mv;
                        v = p[mv];
                    }
                };

            size_t qHead = 0;
            while (qHead < queueVec.size()) {
                int v = queueVec[qHead++];

                int rvTree = treeRoot[v];
                if (isDead(rvTree)) continue;

                for (int ei = start[v]; ei < start[v + 1]; ++ei) {
                    int u = adj[ei];

                    if (match[v] == u) continue;

                    if (isVis(u) && isDead(treeRoot[u])) continue;

                    if (!isVis(u)) {
                        // u becomes an inner vertex.
                        initVertex(u);
                        p[u] = v;
                        treeRoot[u] = rvTree;
                        // used[u] remains unset: inner vertices are not outer.

                        int w = match[u];
                        if (w == -1) {
                            // Should not happen because all free vertices were
                            // initialized as roots. Handle defensively.
                            // Treat u as a free root and augment between v,u.
                            initVertex(u);
                            used[u] = phase;
                            treeRoot[u] = u;
                            // Not expected in this construction.
                            continue;
                        }

                        initVertex(w);
                        used[w] = phase;
                        treeRoot[w] = rvTree;
                        queueVec.push_back(w);
                        continue;
                    }

                    if (!isUsed(u)) {
                        // Edge to an already known inner vertex: ignore.
                        continue;
                    }

                    int bv = baseOf(v);
                    int bu = baseOf(u);
                    if (bv == bu) continue;

                    int ru = treeRoot[u];
                    if (rvTree != ru) {
                        // Augmenting path between two different free trees.
                        augmentBetweenOuter(v, u);
                        augmentedAny = true;

                        int r1 = rvTree;
                        int r2 = ru;

                        dead[r1] = phase;
                        dead[r2] = phase;

                        removeFree(r1);
                        removeFree(r2);

                        break; // this tree is now dead
                    }

                    // Same tree: contract a blossom.
                    int b = lca(v, u);
                    ++bloomTimer[0];
                    bloomList.clear();

                    markPath(v, b, u);
                    markPath(u, b, v);
                    addBloom(b);

                    int rootRep = findRoot(b);

                    for (int id : bloomList) {
                        int rep = findRoot(id);
                        if (rep == rootRep) continue;

                        // Every vertex in the merged component becomes outer.
                        for (int x = head[rep]; x != -1; x = nxt[x]) {
                            if (used[x] != phase) {
                                used[x] = phase;
                                queueVec.push_back(x);
                            }
                        }

                        // Merge component lists.
                        nxt[tail[rootRep]] = head[rep];
                        tail[rootRep] = tail[rep];

                        compParent[rep] = rootRep;
                    }

                    baseVertex[rootRep] = b;
                }
            }

            if (!augmentedAny) break;
        }
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    cin >> n >> m;
    vector<string> board(n);
    for (int i = 0; i < n; ++i) cin >> board[i];

    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    int totalCells = n * m;
    vector<char> relevantDot(totalCells, 0);

    struct RawCenter {
        int r, c, cell;
        bool plus;
        int nbCells[4];
        int nbCnt = 0;
    };

    vector<RawCenter> rawCenters;

    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < m; ++c) {
            char ch = board[r][c];
            if (ch != '*' && ch != '+') continue;

            RawCenter rc;
            rc.r = r;
            rc.c = c;
            rc.cell = r * m + c;
            rc.plus = (ch == '+');
            rc.nbCnt = 0;

            int evenCnt = 0, oddCnt = 0;

            for (int d = 0; d < 4; ++d) {
                int nr = r + dr[d];
                int nc = c + dc[d];
                if (nr < 0 || nr >= n || nc < 0 || nc >= m) continue;
                if (board[nr][nc] != '.') continue;

                rc.nbCells[rc.nbCnt++] = nr * m + nc;
                if (nr & 1) ++oddCnt;
                else ++evenCnt;
            }

            bool possible;
            if (rc.plus) {
                possible = (rc.nbCnt >= 2);
            } else {
                // '*' needs one vertical and one horizontal neighbor,
                // equivalently one dot of each row parity.
                possible = (evenCnt >= 1 && oddCnt >= 1);
            }

            if (!possible) continue;

            for (int i = 0; i < rc.nbCnt; ++i)
                relevantDot[rc.nbCells[i]] = 1;

            rawCenters.push_back(rc);
        }
    }

    if (rawCenters.empty()) {
        for (const string& s : board) cout << s << '\n';
        return 0;
    }

    vector<int> cellToDot(totalCells, -1);
    vector<int> dotCell;
    dotCell.reserve(totalCells / 2);

    for (int cell = 0; cell < totalCells; ++cell) {
        if (relevantDot[cell]) {
            cellToDot[cell] = (int)dotCell.size();
            dotCell.push_back(cell);
        }
    }

    int D = (int)dotCell.size();
    int C = (int)rawCenters.size();

    vector<Center> centers(C);
    for (int i = 0; i < C; ++i) {
        centers[i].cell = rawCenters[i].cell;
        centers[i].plus = rawCenters[i].plus;
        centers[i].copy0 = D + 2 * i;
        centers[i].copy1 = D + 2 * i + 1;
        centers[i].dcnt = 0;

        for (int j = 0; j < rawCenters[i].nbCnt; ++j) {
            int cell = rawCenters[i].nbCells[j];
            int d = cellToDot[cell];
            if (d != -1) {
                centers[i].dots[centers[i].dcnt++] = d;
            }
        }
    }

    int V = D + 2 * C;

    vector<pair<int, int>> edges;
    edges.reserve((size_t)V * 3);

    auto addEdge = [&](int a, int b) {
        edges.emplace_back(a, b);
    };

    for (int i = 0; i < C; ++i) {
        int c0 = centers[i].copy0;
        int c1 = centers[i].copy1;

        addEdge(c0, c1);

        for (int j = 0; j < centers[i].dcnt; ++j) {
            int d = centers[i].dots[j];

            if (centers[i].plus) {
                addEdge(d, c0);
                addEdge(d, c1);
            } else {
                int cell = dotCell[d];
                int r = cell / m;
                if ((r & 1) == 0) addEdge(d, c0);
                else addEdge(d, c1);
            }
        }
    }

    // Build CSR adjacency.
    vector<int> degree(V, 0);
    for (auto [a, b] : edges) {
        ++degree[a];
        ++degree[b];
    }

    vector<int> start(V + 1, 0);
    for (int i = 0; i < V; ++i) start[i + 1] = start[i] + degree[i];

    vector<int> adj(start[V]);
    vector<int> ptr = start;
    for (auto [a, b] : edges) {
        adj[ptr[a]++] = b;
        adj[ptr[b]++] = a;
    }
    edges.clear();
    edges.shrink_to_fit();

    GeneralMatching matcher(V, std::move(start), std::move(adj));

    // Improve the generic greedy initialization using the special structure:
    // random greedy 2-star packings followed by internal matching of unused centers.
    {
        const int Cnt = C;
        mt19937 rng((unsigned)chrono::steady_clock::now().time_since_epoch().count());

        vector<int> bestMatch(V, -1);
        int bestK = -1;

        vector<int> order(Cnt);
        iota(order.begin(), order.end(), 0);

        for (int attempt = 0; attempt < 6; ++attempt) {
            vector<int> cur(V, -1);

            if (attempt == 0) {
                // Scarce centers first.
                sort(order.begin(), order.end(), [&](int a, int b) {
                    int ca = 0, cb = 0;
                    for (int j = 0; j < centers[a].dcnt; ++j) ++ca;
                    for (int j = 0; j < centers[b].dcnt; ++j) ++cb;
                    return ca < cb;
                });
            } else {
                shuffle(order.begin(), order.end(), rng);
            }

            int k = 0;

            for (int idx : order) {
                const Center& c = centers[idx];

                if (c.plus) {
                    int avail[4], ac = 0;
                    for (int j = 0; j < c.dcnt; ++j) {
                        int d = c.dots[j];
                        if (cur[d] == -1) avail[ac++] = d;
                    }
                    if (ac < 2) continue;

                    int p1 = rng() % ac;
                    swap(avail[0], avail[p1]);
                    int p2 = 1 + rng() % (ac - 1);
                    swap(avail[1], avail[p2]);

                    int d1 = avail[0], d2 = avail[1];
                    cur[c.copy0] = d1;
                    cur[d1] = c.copy0;
                    cur[c.copy1] = d2;
                    cur[d2] = c.copy1;
                    ++k;
                } else {
                    int evenAvail[4], ec = 0;
                    int oddAvail[4], oc = 0;
                    for (int j = 0; j < c.dcnt; ++j) {
                        int d = c.dots[j];
                        if (cur[d] != -1) continue;
                        int r = dotCell[d] / m;
                        if (r & 1) oddAvail[oc++] = d;
                        else evenAvail[ec++] = d;
                    }
                    if (ec == 0 || oc == 0) continue;

                    int d1 = evenAvail[rng() % ec];
                    int d2 = oddAvail[rng() % oc];

                    // copy0 connects to even-row dots, copy1 to odd-row dots.
                    cur[c.copy0] = d1;
                    cur[d1] = c.copy0;
                    cur[c.copy1] = d2;
                    cur[d2] = c.copy1;
                    ++k;
                }
            }

            // Match the two copies of unused centers.
            for (const Center& c : centers) {
                if (cur[c.copy0] == -1 && cur[c.copy1] == -1) {
                    cur[c.copy0] = c.copy1;
                    cur[c.copy1] = c.copy0;
                }
            }

            if (k > bestK) {
                bestK = k;
                bestMatch.swap(cur);
            }
        }

        matcher.match.swap(bestMatch);
    }

    // Complete to a maximum matching.
    matcher.solve();

    vector<int> owner(totalCells, -1);
    vector<int> triColor;
    vector<array<int, 3>> trominoes;

    for (int i = 0; i < C; ++i) {
        int c0 = centers[i].copy0;
        int c1 = centers[i].copy1;

        int m0 = matcher.match[c0];
        int m1 = matcher.match[c1];

        if (m0 >= 0 && m0 < D && m1 >= 0 && m1 < D) {
            int centerCell = centers[i].cell;
            int cell1 = dotCell[m0];
            int cell2 = dotCell[m1];

            int id = (int)trominoes.size();
            trominoes.push_back({centerCell, cell1, cell2});

            owner[centerCell] = id;
            owner[cell1] = id;
            owner[cell2] = id;
        }
    }

    if (trominoes.empty()) {
        for (const string& s : board) cout << s << '\n';
        return 0;
    }

    int T = (int)trominoes.size();
    triColor.assign(T, -1);
    vector<string> answer = board;

    auto cellR = [&](int cell) { return cell / m; };
    auto cellC = [&](int cell) { return cell % m; };

    for (int t = 0; t < T; ++t) {
        bool forbidden[26] = {};

        for (int k = 0; k < 3; ++k) {
            int cell = trominoes[t][k];
            int r = cellR(cell);
            int c = cellC(cell);

            for (int d = 0; d < 4; ++d) {
                int nr = r + dr[d];
                int nc = c + dc[d];
                if (nr < 0 || nr >= n || nc < 0 || nc >= m) continue;
                int nb = nr * m + nc;
                int id = owner[nb];
                if (id >= 0 && id != t && triColor[id] >= 0) {
                    forbidden[triColor[id]] = true;
                }
            }
        }

        int col = 0;
        while (col < 26 && forbidden[col]) ++col;
        if (col == 26) col = t % 26; // should never be needed (degree <= 8)
        triColor[t] = col;

        char ch = char('a' + col);
        for (int k = 0; k < 3; ++k) {
            int cell = trominoes[t][k];
            int r = cellR(cell);
            int c = cellC(cell);
            answer[r][c] = ch;
        }
    }

    for (const string& s : answer) cout << s << '\n';
    return 0;
}

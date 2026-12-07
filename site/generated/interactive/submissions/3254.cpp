#include <bits/stdc++.h>
using namespace std;

struct DSU {
    vector<int> p, sz;
    explicit DSU(int n = 0) : p(n), sz(n, 1) {
        iota(p.begin(), p.end(), 0);
    }
    int find(int x) {
        return p[x] == x ? x : p[x] = find(p[x]);
    }
    bool unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return false;
        if (sz[a] < sz[b]) swap(a, b);
        p[b] = a;
        sz[a] += sz[b];
        return true;
    }
};

int n, m, r;
vector<pair<int,int>> edges;
vector<int> treeEdges;
vector<char> inTree;
vector<int> state; // -1 unknown, 0 non-royal, 1 royal
int K;

vector<int> par, dep, parentEdge, dfsOrder;
vector<vector<int>> up;
int LOG;

int lca(int a, int b) {
    if (dep[a] < dep[b]) swap(a, b);
    int diff = dep[a] - dep[b];
    for (int k = 0; k < LOG; ++k) {
        if (diff & (1 << k)) a = up[k][a];
    }
    if (a == b) return a;
    for (int k = LOG - 1; k >= 0; --k) {
        if (up[k][a] != up[k][b]) {
            a = up[k][a];
            b = up[k][b];
        }
    }
    return par[a];
}

int ask(const vector<int>& labels) {
    cout << '?';
    for (int e : labels) cout << ' ' << e;
    cout << '\n' << flush;
    int res;
    if (!(cin >> res)) exit(0);
    if (res == -1) exit(0);
    return res;
}

bool allTreeKnown() {
    for (int e : treeEdges) {
        if (state[e] == -1) return false;
    }
    return true;
}

void propagate() {
    bool changed = true;
    while (changed) {
        changed = false;

        int royalS = 0, nonRoyalS = 0;
        for (int e : treeEdges) {
            if (state[e] == 1) ++royalS;
            else if (state[e] == 0) ++nonRoyalS;
        }

        if (royalS == K) {
            for (int e : treeEdges) {
                if (state[e] == -1) {
                    state[e] = 0;
                    changed = true;
                }
            }
        } else if (nonRoyalS == r - K) {
            for (int e : treeEdges) {
                if (state[e] == -1) {
                    state[e] = 1;
                    changed = true;
                }
            }
        }

        int knownRoyalOut = 0, unknownOut = 0;
        for (int e = 0; e < m; ++e) {
            if (inTree[e]) continue;
            if (state[e] == 1) ++knownRoyalOut;
            else if (state[e] == -1) ++unknownOut;
        }

        int needOut = r - K - knownRoyalOut;

        if (needOut == 0) {
            for (int e = 0; e < m; ++e) {
                if (!inTree[e] && state[e] == -1) {
                    state[e] = 0;
                    changed = true;
                }
            }
        } else if (unknownOut == needOut) {
            for (int e = 0; e < m; ++e) {
                if (!inTree[e] && state[e] == -1) {
                    state[e] = 1;
                    changed = true;
                }
            }
        }
    }
}

vector<int> getCycle(int f) {
    int a = edges[f].first;
    int b = edges[f].second;
    int w = lca(a, b);
    vector<int> cyc;
    for (int x = a; x != w; x = par[x]) {
        cyc.push_back(parentEdge[x]);
    }
    for (int x = b; x != w; x = par[x]) {
        cyc.push_back(parentEdge[x]);
    }
    return cyc;
}

int askSwap(int pos, int f) {
    vector<int> q;
    q.reserve(r);
    for (int i = 0; i < r; ++i) {
        if (i != pos) q.push_back(treeEdges[i]);
    }
    q.push_back(f);
    return ask(q);
}

int queryForest(const vector<int>& forest) {
    DSU dsu(n);
    vector<int> q;
    q.reserve(r);

    for (int e : forest) {
        q.push_back(e);
        dsu.unite(edges[e].first, edges[e].second);
    }

    int knownRoyal = 0;
    for (int i = 0; i < r; ++i) {
        int e = treeEdges[i];
        if (dsu.unite(edges[e].first, edges[e].second)) {
            q.push_back(e);
            if (state[e] == 1) ++knownRoyal;
        }
    }

    int res = ask(q);
    return res - knownRoyal;
}

void printAnswer() {
    cout << '!';
    for (int e = 0; e < m; ++e) {
        if (state[e] == 1) cout << ' ' << e;
    }
    cout << '\n' << flush;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n >> m)) return 0;

    edges.resize(m);
    vector<vector<pair<int,int>>> adj(n);
    for (int i = 0; i < m; ++i) {
        int u, v;
        cin >> u >> v;
        edges[i] = {u, v};
        adj[u].push_back({v, i});
        adj[v].push_back({u, i});
    }

    par.assign(n, -1);
    dep.assign(n, 0);
    parentEdge.assign(n, -1);
    vector<char> vis(n, 0);

    function<void(int)> dfs = [&](int v) {
        vis[v] = 1;
        dfsOrder.push_back(v);
        for (auto [to, e] : adj[v]) {
            if (vis[to]) continue;
            par[to] = v;
            dep[to] = dep[v] + 1;
            parentEdge[to] = (int)treeEdges.size();
            treeEdges.push_back(e);
            dfs(to);
        }
    };

    dfs(0);
    r = n - 1;

    if (m == r) {
        state.assign(m, 1);
        printAnswer();
        return 0;
    }

    inTree.assign(m, 0);
    for (int e : treeEdges) inTree[e] = 1;

    K = ask(treeEdges);
    if (K == r) {
        state.assign(m, 0);
        for (int e : treeEdges) state[e] = 1;
        printAnswer();
        return 0;
    }

    state.assign(m, -1);

    LOG = 1;
    while ((1 << LOG) <= n) ++LOG;
    up.assign(LOG, vector<int>(n));
    for (int v = 0; v < n; ++v) {
        up[0][v] = (par[v] == -1 ? v : par[v]);
    }
    for (int k = 1; k < LOG; ++k) {
        for (int v = 0; v < n; ++v) {
            up[k][v] = up[k - 1][up[k - 1][v]];
        }
    }

    vector<int> cover(r, -1), bestLen(r, -1);

    if (K == 0) {
        for (int e : treeEdges) state[e] = 0;
    } else {
        int unassigned = r;

        for (int f = 0; f < m && unassigned > 0; ++f) {
            if (inTree[f]) continue;

            int a = edges[f].first;
            int b = edges[f].second;
            int w = lca(a, b);
            int len = dep[a] + dep[b] - 2 * dep[w];

            auto relax = [&](int x) {
                int p = parentEdge[x];
                if (len > bestLen[p]) {
                    if (cover[p] == -1) --unassigned;
                    cover[p] = f;
                    bestLen[p] = len;
                }
            };

            for (int x = a; x != w; x = par[x]) relax(x);
            for (int x = b; x != w; x = par[x]) relax(x);
        }

        for (int i = 0; i < r; ++i) {
            if (cover[i] == -1) state[treeEdges[i]] = 1;
        }
    }

    propagate();

    while (!allTreeKnown()) {
        propagate();

        int pos = -1;
        for (int i = 0; i < r; ++i) {
            if (state[treeEdges[i]] == -1) {
                pos = i;
                break;
            }
        }
        if (pos == -1) break;

        int f = cover[pos];
        vector<int> cyc = getCycle(f);

        if (state[f] != -1) {
            int xf = state[f];

            for (int p : cyc) {
                if (state[treeEdges[p]] != -1) continue;

                int y = askSwap(p, f);
                state[treeEdges[p]] = K + xf - y;

                propagate();
                if (allTreeKnown()) break;
            }
        } else {
            int knownPos = -1;
            for (int p : cyc) {
                if (state[treeEdges[p]] != -1) {
                    knownPos = p;
                    break;
                }
            }

            if (knownPos != -1) {
                int y = askSwap(knownPos, f);
                int xf = y - K + state[treeEdges[knownPos]];
                state[f] = xf;

                propagate();

                for (int p : cyc) {
                    if (allTreeKnown()) break;
                    if (state[treeEdges[p]] != -1) continue;

                    y = askSwap(p, f);
                    state[treeEdges[p]] = K + xf - y;
                    propagate();
                }
            } else {
                vector<int> diff(cyc.size());
                bool hasPlus = false;
                bool hasMinus = false;

                for (int i = 0; i < (int)cyc.size(); ++i) {
                    int y = askSwap(cyc[i], f);
                    diff[i] = y - K;
                    if (diff[i] == 1) hasPlus = true;
                    if (diff[i] == -1) hasMinus = true;
                }

                int xf = hasPlus ? 1 : 0;
                state[f] = xf;

                for (int i = 0; i < (int)cyc.size(); ++i) {
                    state[treeEdges[cyc[i]]] = xf - diff[i];
                }

                propagate();
            }
        }
    }

    propagate();

    vector<int> pref(n, 0);
    for (int v : dfsOrder) {
        if (par[v] != -1) {
            pref[v] = pref[par[v]] +
                      (state[treeEdges[parentEdge[v]]] == 0 ? 1 : 0);
        }
    }

    for (int f = 0; f < m; ++f) {
        if (inTree[f] || state[f] != -1) continue;

        int a = edges[f].first;
        int b = edges[f].second;
        int w = lca(a, b);

        if (pref[a] + pref[b] - 2 * pref[w] == 0) {
            state[f] = 0;
        }
    }

    propagate();

    int royalCount = 0;
    vector<int> candidates;
    for (int e = 0; e < m; ++e) {
        if (state[e] == 1) ++royalCount;
        if (!inTree[e] && state[e] == -1) candidates.push_back(e);
    }

    function<void(const vector<int>&, int)> solveForest =
        [&](const vector<int>& forest, int cnt) {
            if (cnt == 0) {
                for (int e : forest) state[e] = 0;
                return;
            }
            if (cnt == (int)forest.size()) {
                for (int e : forest) state[e] = 1;
                return;
            }

            int mid = (int)forest.size() / 2;
            vector<int> left(forest.begin(), forest.begin() + mid);
            vector<int> right(forest.begin() + mid, forest.end());

            int leftCount = queryForest(left);
            solveForest(left, leftCount);
            solveForest(right, cnt - leftCount);
        };

    vector<char> removed(m, 0);

    while (royalCount < r) {
        DSU dsu(n);
        vector<int> forest;

        for (int e : candidates) {
            if (dsu.unite(edges[e].first, edges[e].second)) {
                forest.push_back(e);
            }
        }

        if (forest.empty()) break;

        for (int e : forest) removed[e] = 1;

        vector<int> nextCandidates;
        nextCandidates.reserve(candidates.size());
        for (int e : candidates) {
            if (!removed[e]) nextCandidates.push_back(e);
        }
        candidates.swap(nextCandidates);

        int cnt = queryForest(forest);
        solveForest(forest, cnt);
        royalCount += cnt;
    }

    printAnswer();
    return 0;
}

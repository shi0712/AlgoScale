#include <bits/stdc++.h>
using namespace std;

struct DSU {
    vector<int> p, sz;

    explicit DSU(int n = 0) {
        init(n);
    }

    void init(int n) {
        p.resize(n + 1);
        iota(p.begin(), p.end(), 0);
        sz.assign(n + 1, 1);
    }

    int find(int x) {
        while (p[x] != x) {
            p[x] = p[p[x]];
            x = p[x];
        }
        return x;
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

void rootTree(
    int n,
    const vector<vector<pair<int,int>>>& adj,
    vector<int>& parent,
    vector<int>& parentEdge,
    vector<int>& depth
) {
    parent.assign(n + 1, 0);
    parentEdge.assign(n + 1, -1);
    depth.assign(n + 1, 0);

    vector<int> order;
    order.reserve(n);
    order.push_back(1);

    for (size_t i = 0; i < order.size(); ++i) {
        int v = order[i];
        for (auto [to, id] : adj[v]) {
            if (to == parent[v]) continue;
            parent[to] = v;
            parentEdge[to] = id;
            depth[to] = depth[v] + 1;
            order.push_back(to);
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int t;
    cin >> t;

    while (t--) {
        int n, m;
        cin >> n >> m;

        vector<int> uA(m + 1), vA(m + 1);
        vector<int> uB(m + 1), vB(m + 1);
        vector<vector<pair<int,int>>> adjA(n + 1);

        for (int i = 1; i <= m; ++i) {
            cin >> uA[i] >> vA[i] >> uB[i] >> vB[i];
            adjA[uA[i]].push_back({vA[i], i});
            adjA[vA[i]].push_back({uA[i], i});
        }

        // Find all bridges of A, iteratively.
        vector<int> tin(n + 1, 0), low(n + 1, 0);
        vector<int> parent(n + 1, 0), parentEdge(n + 1, -1);
        vector<int> ptr(n + 1, 0);
        vector<char> isBridge(m + 1, false);

        int timer = 0;
        vector<int> st;
        st.reserve(n);
        st.push_back(1);
        tin[1] = low[1] = ++timer;

        while (!st.empty()) {
            int v = st.back();

            if (ptr[v] < (int)adjA[v].size()) {
                auto [to, id] = adjA[v][ptr[v]++];

                if (id == parentEdge[v]) continue;

                if (tin[to]) {
                    low[v] = min(low[v], tin[to]);
                } else {
                    parent[to] = v;
                    parentEdge[to] = id;
                    tin[to] = low[to] = ++timer;
                    st.push_back(to);
                }
            } else {
                st.pop_back();
                int p = parent[v];

                if (p != 0) {
                    low[p] = min(low[p], low[v]);
                    if (low[v] > tin[p]) {
                        isBridge[parentEdge[v]] = true;
                    }
                }
            }
        }

        vector<int> bridges;
        for (int i = 1; i <= m; ++i) {
            if (isBridge[i]) bridges.push_back(i);
        }

        /*
          Every spanning tree of A contains every bridge of A.
          If these edges are dependent in B, the answer is immediately YES.
          Otherwise, contract all of them in both graphs.
        */
        DSU dsuA(n), dsuB(n);
        bool dependentInB = false;

        for (int e : bridges) {
            dsuA.unite(uA[e], vA[e]);
            if (!dsuB.unite(uB[e], vB[e])) {
                dependentInB = true;
            }
        }

        if (dependentInB) {
            cout << "YES\n";
            continue;
        }

        // Renumber vertices after contraction.
        vector<int> mapA(n + 1, -1), mapB(n + 1, -1);
        int N = 0;

        for (int v = 1; v <= n; ++v) {
            int r = dsuA.find(v);
            if (mapA[r] == -1) mapA[r] = ++N;
        }

        int NB = 0;
        for (int v = 1; v <= n; ++v) {
            int r = dsuB.find(v);
            if (mapB[r] == -1) mapB[r] = ++NB;
        }

        // Both contractions remove the same number of vertices.
        // NB == N.

        vector<int> ua2(m + 1), va2(m + 1);
        vector<int> ub2(m + 1), vb2(m + 1);

        for (int e = 1; e <= m; ++e) {
            if (isBridge[e]) continue;

            ua2[e] = mapA[dsuA.find(uA[e])];
            va2[e] = mapA[dsuA.find(vA[e])];
            ub2[e] = mapB[dsuB.find(uB[e])];
            vb2[e] = mapB[dsuB.find(vB[e])];
        }

        // Pick a spanning tree T of the contracted A.
        DSU dsuTree(N);
        vector<char> inTree(m + 1, false);
        vector<int> treeEdges;

        for (int e = 1; e <= m; ++e) {
            if (isBridge[e]) continue;
            if (dsuTree.unite(ua2[e], va2[e])) {
                inTree[e] = true;
                treeEdges.push_back(e);
            }
        }

        // T must also be a spanning tree in contracted B.
        DSU dsuCheck(N);
        bool commonTree = true;

        for (int e : treeEdges) {
            if (ub2[e] == vb2[e] || !dsuCheck.unite(ub2[e], vb2[e])) {
                commonTree = false;
                break;
            }
        }

        if (!commonTree) {
            cout << "YES\n";
            continue;
        }

        // Root the common tree in both graphs.
        vector<vector<pair<int,int>>> treeA(N + 1), treeB(N + 1);

        for (int e : treeEdges) {
            treeA[ua2[e]].push_back({va2[e], e});
            treeA[va2[e]].push_back({ua2[e], e});

            treeB[ub2[e]].push_back({vb2[e], e});
            treeB[vb2[e]].push_back({ub2[e], e});
        }

        vector<int> parA, peA, depA;
        vector<int> parB, peB, depB;

        rootTree(N, treeA, parA, peA, depA);
        rootTree(N, treeB, parB, peB, depB);

        /*
          Compare all fundamental cycles with respect to T.
          Equal fundamental cycles for every non-tree edge mean that
          the two cycle matroids are equal.
        */
        vector<int> mark(m + 1, 0);
        int stamp = 0;
        bool different = false;

        for (int e = 1; e <= m && !different; ++e) {
            if (isBridge[e] || inTree[e]) continue;

            ++stamp;

            int x = ub2[e], y = vb2[e];
            int lenB = 0;

            while (x != y) {
                if (depB[x] < depB[y]) swap(x, y);
                int id = peB[x];
                mark[id] = stamp;
                ++lenB;
                x = parB[x];
            }

            x = ua2[e];
            y = va2[e];
            int lenA = 0;

            while (x != y) {
                if (depA[x] < depA[y]) swap(x, y);
                int id = peA[x];

                if (mark[id] != stamp) {
                    different = true;
                    break;
                }

                ++lenA;
                x = parA[x];
            }

            if (!different && lenA != lenB) {
                different = true;
            }
        }

        cout << (different ? "YES\n" : "NO\n");
    }

    return 0;
}

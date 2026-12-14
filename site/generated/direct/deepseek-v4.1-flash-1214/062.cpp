#include <bits/stdc++.h>
using namespace std;

using ull = unsigned long long;

struct DSU {
    vector<int> p, sz;

    explicit DSU(int n = 0) { init(n); }

    void init(int n) {
        p.resize(n);
        sz.assign(n, 1);
        iota(p.begin(), p.end(), 0);
    }

    int find(int x) {
        while (x != p[x]) {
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

struct TestCase {
    int n, m;
    vector<int> ua, va, ub, vb;
};

/*
    Build the set of root-to-vertex paths in a tree, represented as bitsets.
    Every bit corresponds to an edge index.
*/
static void buildPathBits(
    int n,
    int m,
    const vector<vector<pair<int, int>>>& adj,
    vector<ull>& bits
) {
    const int W = (m + 63) >> 6;
    bits.assign((size_t)n * W, 0);

    vector<int> parent(n, -1);
    vector<int> st;
    st.reserve(n);

    parent[0] = 0;
    st.push_back(0);

    while (!st.empty()) {
        int v = st.back();
        st.pop_back();

        for (auto [to, eid] : adj[v]) {
            if (parent[to] != -1) continue;
            parent[to] = v;

            ull* dst = bits.data() + (size_t)to * W;
            const ull* src = bits.data() + (size_t)v * W;
            memcpy(dst, src, sizeof(ull) * W);

            dst[eid >> 6] |= 1ULL << (eid & 63);
            st.push_back(to);
        }
    }
}

/*
    Checks a spanning tree T of A.

    Returns:
      0 : T is a spanning tree in B and no immediate A-exchange leads
          to a non-tree in B.
      1 : T itself is not a spanning tree in B, or an immediate A-exchange
          produces a set which is a tree in A but not in B.
*/
static bool treeIsBadOrUnsafe(
    const TestCase& tc,
    const vector<int>& treeEdges,
    bool checkExchange
) {
    int n = tc.n, m = tc.m;
    const auto& ua = tc.ua;
    const auto& va = tc.va;
    const auto& ub = tc.ub;
    const auto& vb = tc.vb;

    vector<char> inTree(m, 0);
    for (int e : treeEdges) inTree[e] = 1;

    // Check whether T is a spanning tree in B.
    {
        DSU dsu(n);
        int merged = 0;
        for (int e : treeEdges) {
            if (dsu.unite(ub[e], vb[e])) ++merged;
        }
        if (merged != n - 1) return true;
    }

    if (!checkExchange) return false;

    // Build the tree adjacency lists in A and in B.
    vector<vector<pair<int, int>>> adjA(n), adjB(n);
    for (int e : treeEdges) {
        adjA[ua[e]].push_back({va[e], e});
        adjA[va[e]].push_back({ua[e], e});

        adjB[ub[e]].push_back({vb[e], e});
        adjB[vb[e]].push_back({ub[e], e});
    }

    const int W = (m + 63) >> 6;
    vector<ull> pathA, pathB;
    buildPathBits(n, m, adjA, pathA);
    buildPathBits(n, m, adjB, pathB);

    /*
        For a non-tree edge e:
          fundamental A-circuit path = path_A(ua[e], va[e])
          fundamental B-circuit path = path_B(ub[e], vb[e])

        If the A-path contains a tree edge not in the B-path, then replacing
        that tree edge by e gives a spanning tree of A which is not a
        spanning tree of B.
    */
    for (int e = 0; e < m; ++e) {
        if (inTree[e]) continue;

        const ull* au = pathA.data() + (size_t)ua[e] * W;
        const ull* av = pathA.data() + (size_t)va[e] * W;
        const ull* bu = pathB.data() + (size_t)ub[e] * W;
        const ull* bv = pathB.data() + (size_t)vb[e] * W;

        for (int k = 0; k < W; ++k) {
            ull pa = au[k] ^ av[k];
            ull pb = bu[k] ^ bv[k];
            if (pa & ~pb) return true;
        }
    }

    return false;
}

static vector<int> kruskalTree(
    const TestCase& tc,
    const vector<int>& order,
    int forbiddenEdge
) {
    int n = tc.n;
    DSU dsu(n);
    vector<int> treeEdges;
    treeEdges.reserve(n - 1);

    for (int e : order) {
        if (e == forbiddenEdge) continue;
        if (dsu.unite(tc.ua[e], tc.va[e])) {
            treeEdges.push_back(e);
            if ((int)treeEdges.size() == n - 1) break;
        }
    }

    if ((int)treeEdges.size() != n - 1) return {};
    return treeEdges;
}

static bool solveExhaustiveSmall(const TestCase& tc) {
    int n = tc.n, m = tc.m;
    vector<int> chosen;
    chosen.reserve(n - 1);

    bool answer = false;

    auto dfs = [&](auto&& self, int pos, int need) -> void {
        if (answer) return;
        if (need == 0) {
            DSU da(n), db(n);
            for (int e : chosen) {
                if (!da.unite(tc.ua[e], tc.va[e])) return;
            }
            bool bTree = true;
            for (int e : chosen) {
                if (!db.unite(tc.ub[e], tc.vb[e])) {
                    bTree = false;
                    break;
                }
            }
            if (bTree) {
                // Since both have n-1 edges, no cycle implies connected.
            } else {
                answer = true;
            }
            return;
        }
        if (m - pos < need) return;

        for (int i = pos; i <= m - need; ++i) {
            chosen.push_back(i);
            self(self, i + 1, need - 1);
            chosen.pop_back();
            if (answer) return;
        }
    };

    dfs(dfs, 0, n - 1);
    return answer;
}

static bool solveCase(const TestCase& tc) {
    int n = tc.n, m = tc.m;

    // Exact enumeration for very small instances.
    if (m <= 18) {
        return solveExhaustiveSmall(tc);
    }

    vector<int> baseOrder(m);
    iota(baseOrder.begin(), baseOrder.end(), 0);

    // Deterministic trees.
    {
        vector<int> ord = baseOrder;
        vector<int> tree = kruskalTree(tc, ord, -1);
        if (!tree.empty() && treeIsBadOrUnsafe(tc, tree, true)) return true;

        reverse(ord.begin(), ord.end());
        tree = kruskalTree(tc, ord, -1);
        if (!tree.empty() && treeIsBadOrUnsafe(tc, tree, true)) return true;
    }

    // Trees avoiding each single edge (capped to keep the runtime small).
    int skipTrials = min(m, 1200);
    for (int i = 0; i < skipTrials; ++i) {
        int forbidden = (i < m ? i : 0);
        vector<int> tree = kruskalTree(tc, baseOrder, forbidden);
        if (!tree.empty() && treeIsBadOrUnsafe(tc, tree, false)) return true;
    }

    // Randomized Kruskal trees, with local fundamental-cycle checks.
    mt19937_64 rng(
        chrono::steady_clock::now().time_since_epoch().count()
    );

    vector<int> ord(m);
    const int RANDOM_TRIALS = 70;
    for (int it = 0; it < RANDOM_TRIALS; ++it) {
        iota(ord.begin(), ord.end(), 0);
        shuffle(ord.begin(), ord.end(), rng);

        // Mix a few random priorities into the order.
        vector<ull> key(m);
        for (int i = 0; i < m; ++i) key[i] = rng();
        sort(ord.begin(), ord.end(), [&](int x, int y) {
            return key[x] < key[y];
        });

        vector<int> tree = kruskalTree(tc, ord, -1);
        if (!tree.empty() && treeIsBadOrUnsafe(tc, tree, true)) return true;
    }

    return false;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int t;
    cin >> t;

    while (t--) {
        int n, m;
        cin >> n >> m;

        TestCase tc;
        tc.n = n;
        tc.m = m;
        tc.ua.resize(m);
        tc.va.resize(m);
        tc.ub.resize(m);
        tc.vb.resize(m);

        for (int i = 0; i < m; ++i) {
            cin >> tc.ua[i] >> tc.va[i] >> tc.ub[i] >> tc.vb[i];
            --tc.ua[i];
            --tc.va[i];
            --tc.ub[i];
            --tc.vb[i];
        }

        cout << (solveCase(tc) ? "YES\n" : "NO\n");
    }

    return 0;
}

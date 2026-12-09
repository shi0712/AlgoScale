#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <random>
#include <utility>
#include <vector>

using namespace std;

struct DSU {
    vector<int> parent, sz;
    DSU(int n) : parent(n), sz(n, 1) {
        iota(parent.begin(), parent.end(), 0);
    }
    int find(int x) {
        while (parent[x] != x) {
            parent[x] = parent[parent[x]];
            x = parent[x];
        }
        return x;
    }
    bool unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return false;
        if (sz[a] < sz[b]) swap(a, b);
        parent[b] = a;
        sz[a] += sz[b];
        return true;
    }
};

void solve(mt19937_64& rng) {
    int n, m;
    if (!(cin >> n >> m)) return;

    vector<int> uA(m), vA(m), uB(m), vB(m);
    vector<vector<pair<int, int>>> adjA(n + 1);
    for (int i = 0; i < m; ++i) {
        cin >> uA[i] >> vA[i] >> uB[i] >> vB[i];
        adjA[uA[i]].emplace_back(vA[i], i);
        adjA[vA[i]].emplace_back(uA[i], i);
    }

    // 1. Find all bridges in graph A using Tarjan's DFS
    vector<int> tin(n + 1, 0), low(n + 1, 0);
    vector<char> is_bridge_A(m, 0);
    int timer = 0;

    auto dfs_bridges = [&](auto& self, int u, int pe) -> void {
        tin[u] = low[u] = ++timer;
        for (auto [v, eid] : adjA[u]) {
            if (eid == pe) continue;
            if (tin[v]) {
                low[u] = min(low[u], tin[v]);
            } else {
                self(self, v, eid);
                low[u] = min(low[u], low[v]);
                if (low[v] > tin[u]) {
                    is_bridge_A[eid] = 1;
                }
            }
        }
    };
    dfs_bridges(dfs_bridges, 1, -1);

    // 2. Check if bridges of A form a forest in B, and contract them in both A and B
    DSU dsuA(n + 1), dsuB(n + 1);
    for (int i = 0; i < m; ++i) {
        if (is_bridge_A[i]) {
            dsuA.unite(uA[i], vA[i]);
            if (!dsuB.unite(uB[i], vB[i])) {
                cout << "YES\n";
                return;
            }
        }
    }

    // 3. Build a spanning tree T of A' and verify T is also a spanning tree of B'
    DSU tree_dsuA(n + 1), tree_dsuB(n + 1);
    vector<vector<pair<int, int>>> treeA(n + 1), treeB(n + 1);
    vector<int> cuA(m), cvA(m), cuB(m), cvB(m);
    vector<char> in_T(m, 0);

    for (int i = 0; i < m; ++i) {
        if (is_bridge_A[i]) continue;
        cuA[i] = dsuA.find(uA[i]);
        cvA[i] = dsuA.find(vA[i]);
        cuB[i] = dsuB.find(uB[i]);
        cvB[i] = dsuB.find(vB[i]);

        // Self-loop in B' after contracting bridges of A means a cycle in B is acyclic in A
        if (cuB[i] == cvB[i]) {
            cout << "YES\n";
            return;
        }

        if (tree_dsuA.unite(cuA[i], cvA[i])) {
            if (!tree_dsuB.unite(cuB[i], cvB[i])) {
                cout << "YES\n";
                return;
            }
            in_T[i] = 1;
            treeA[cuA[i]].emplace_back(cvA[i], i);
            treeA[cvA[i]].emplace_back(cuA[i], i);
            treeB[cuB[i]].emplace_back(cvB[i], i);
            treeB[cvB[i]].emplace_back(cuB[i], i);
        }
    }

    // 4. Verify all fundamental cycles match via 128-bit subtree XORs on T_A' and T_B'
    vector<uint64_t> r1(m, 0), r2(m, 0);
    vector<uint64_t> diffA1(n + 1, 0), diffA2(n + 1, 0);
    vector<uint64_t> diffB1(n + 1, 0), diffB2(n + 1, 0);

    for (int i = 0; i < m; ++i) {
        if (is_bridge_A[i] || in_T[i]) continue;
        r1[i] = rng();
        r2[i] = rng();
        diffA1[cuA[i]] ^= r1[i];
        diffA1[cvA[i]] ^= r1[i];
        diffA2[cuA[i]] ^= r2[i];
        diffA2[cvA[i]] ^= r2[i];

        diffB1[cuB[i]] ^= r1[i];
        diffB1[cvB[i]] ^= r1[i];
        diffB2[cuB[i]] ^= r2[i];
        diffB2[cvB[i]] ^= r2[i];
    }

    vector<uint64_t> edge_xorA1(m, 0), edge_xorA2(m, 0);
    vector<uint64_t> edge_xorB1(m, 0), edge_xorB2(m, 0);

    auto dfs_tree = [&](auto& self, int u, int p,
                        const vector<vector<pair<int, int>>>& tree,
                        vector<uint64_t>& d1, vector<uint64_t>& d2,
                        vector<uint64_t>& ex1, vector<uint64_t>& ex2) -> void {
        for (auto [v, eid] : tree[u]) {
            if (v == p) continue;
            self(self, v, u, tree, d1, d2, ex1, ex2);
            ex1[eid] = d1[v];
            ex2[eid] = d2[v];
            d1[u] ^= d1[v];
            d2[u] ^= d2[v];
        }
    };

    int rootA = dsuA.find(1);
    int rootB = dsuB.find(1);
    dfs_tree(dfs_tree, rootA, -1, treeA, diffA1, diffA2, edge_xorA1, edge_xorA2);
    dfs_tree(dfs_tree, rootB, -1, treeB, diffB1, diffB2, edge_xorB1, edge_xorB2);

    for (int i = 0; i < m; ++i) {
        if (in_T[i]) {
            if (edge_xorA1[i] != edge_xorB1[i] || edge_xorA2[i] != edge_xorB2[i]) {
                cout << "YES\n";
                return;
            }
        }
    }

    cout << "NO\n";
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    random_device rd;
    uint64_t seed = (static_cast<uint64_t>(rd()) << 32) ^
                    static_cast<uint64_t>(chrono::steady_clock::now().time_since_epoch().count());
    mt19937_64 rng(seed);

    int t;
    if (cin >> t) {
        while (t--) {
            solve(rng);
        }
    }
    return 0;
}

#include <bits/stdc++.h>
using namespace std;

struct DSU {
    int n;
    vector<int> p, sz;
    DSU(int n = 0) : n(n), p(n), sz(n, 1) {
        iota(p.begin(), p.end(), 0);
    }
    int find(int x) {
        while (p[x] != x) {
            p[x] = p[p[x]];
            x = p[x];
        }
        return x;
    }
    bool same(int a, int b) {
        return find(a) == find(b);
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

struct Edge {
    int u, v;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    if (!(cin >> n >> m)) return 0;

    vector<Edge> edges(m);
    vector<vector<pair<int, int>>> adj(n);
    for (int i = 0; i < m; ++i) {
        cin >> edges[i].u >> edges[i].v;
        adj[edges[i].u].push_back({edges[i].v, i});
        adj[edges[i].v].push_back({edges[i].u, i});
    }

    auto ask = [&](const vector<int>& tree_edges) -> int {
        cout << '?';
        for (int e : tree_edges) {
            cout << ' ' << e;
        }
        cout << '\n';
        cout.flush();
        int res;
        if (!(cin >> res) || res < 0) {
            exit(0);
        }
        return res;
    };

    vector<int> state(m, -1); // -1: unknown, 0: non-royal, 1: royal
    int found_royal = 0;
    int unknown_total = m;
    DSU dsu_royal(n);
    DSU dsu_known(n);

    vector<int> in_T0(m, 0);
    int tree_known_1 = 0;
    int tree_known_0 = 0;
    int tree_royal_target = -1;

    auto set_edge_state = [&](int e, int val) {
        if (state[e] != -1) return;
        state[e] = val;
        unknown_total--;
        if (val == 1) {
            found_royal++;
            dsu_royal.unite(edges[e].u, edges[e].v);
        }
        if (in_T0[e]) {
            dsu_known.unite(edges[e].u, edges[e].v);
            if (val == 1) tree_known_1++;
            else tree_known_0++;
        }
    };

    // Find bridges using Tarjan's algorithm
    vector<int> tin(n, -1), low(n, -1);
    vector<int> is_bridge(m, 0);
    int timer = 0;
    auto dfs_bridges = [&](auto& self, int u, int pe) -> void {
        tin[u] = low[u] = timer++;
        for (auto [v, id] : adj[u]) {
            if (id == pe) continue;
            if (tin[v] != -1) {
                low[u] = min(low[u], tin[v]);
            } else {
                self(self, v, id);
                low[u] = min(low[u], low[v]);
                if (low[v] > tin[u]) {
                    is_bridge[id] = 1;
                }
            }
        }
    };
    dfs_bridges(dfs_bridges, 0, -1);

    // Build initial spanning tree T0 via BFS from a maximum-degree vertex
    int root = 0;
    for (int i = 1; i < n; ++i) {
        if (adj[i].size() > adj[root].size()) root = i;
    }

    vector<int> T0;
    T0.reserve(n - 1);
    vector<int> parent(n, -1), parent_edge(n, -1), depth(n, 0);
    vector<int> vis(n, 0);
    queue<int> q;
    vis[root] = 1;
    q.push(root);
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        for (auto [v, id] : adj[u]) {
            if (!vis[v]) {
                vis[v] = 1;
                parent[v] = u;
                parent_edge[v] = id;
                depth[v] = depth[u] + 1;
                in_T0[id] = 1;
                T0.push_back(id);
                q.push(v);
            }
        }
    }

    // All bridges must belong to every spanning tree
    for (int e : T0) {
        if (is_bridge[e]) {
            set_edge_state(e, 1);
        }
    }

    auto finish_if_ready = [&]() {
        if (found_royal == n - 1) {
            for (int e = 0; e < m; ++e) {
                if (state[e] == -1) set_edge_state(e, 0);
            }
        } else if (unknown_total == (n - 1) - found_royal) {
            for (int e = 0; e < m; ++e) {
                if (state[e] == -1) set_edge_state(e, 1);
            }
        }
        if (found_royal == n - 1) {
            cout << '!';
            for (int e = 0; e < m; ++e) {
                if (state[e] == 1) cout << ' ' << e;
            }
            cout << '\n';
            cout.flush();
            exit(0);
        }
    };

    finish_if_ready();

    auto check_tree_completion = [&]() {
        if (tree_royal_target == -1) return;
        if (tree_known_1 == tree_royal_target) {
            for (int e : T0) {
                if (state[e] == -1) set_edge_state(e, 0);
            }
        } else if (tree_known_0 == (n - 1) - tree_royal_target) {
            for (int e : T0) {
                if (state[e] == -1) set_edge_state(e, 1);
            }
        }
        finish_if_ready();
    };

    // Phase 1: Determine all edges in T0
    int f_T0 = ask(T0);
    tree_royal_target = f_T0;
    check_tree_completion();

    auto get_cycle_edges = [&](int g) -> vector<int> {
        int u = edges[g].u, v = edges[g].v;
        vector<int> cyc;
        while (depth[u] > depth[v]) {
            cyc.push_back(parent_edge[u]);
            u = parent[u];
        }
        while (depth[v] > depth[u]) {
            cyc.push_back(parent_edge[v]);
            v = parent[v];
        }
        while (u != v) {
            cyc.push_back(parent_edge[u]);
            cyc.push_back(parent_edge[v]);
            u = parent[u];
            v = parent[v];
        }
        return cyc;
    };

    vector<pair<int, int>> non_tree_edges;
    for (int e = 0; e < m; ++e) {
        if (!in_T0[e]) {
            int u = edges[e].u, v = edges[e].v;
            // Approximate cycle length quickly by walking up
            int len = 0, a = u, b = v;
            while (depth[a] > depth[b]) { len++; a = parent[a]; }
            while (depth[b] > depth[a]) { len++; b = parent[b]; }
            while (a != b) { len += 2; a = parent[a]; b = parent[b]; }
            non_tree_edges.push_back({len, e});
        }
    }
    sort(non_tree_edges.begin(), non_tree_edges.end());

    vector<int> T_mod = T0;
    vector<int> pos_in_T0(m, -1);
    for (int i = 0; i < n - 1; ++i) pos_in_T0[T0[i]] = i;

    auto ask_replace_in_T0 = [&](int e_out, int e_in) -> int {
        int idx = pos_in_T0[e_out];
        T_mod[idx] = e_in;
        int res = ask(T_mod);
        T_mod[idx] = e_out;
        return res;
    };

    for (auto [len, g] : non_tree_edges) {
        if (tree_known_1 + tree_known_0 == n - 1) break;
        int u = edges[g].u, v = edges[g].v;
        if (dsu_known.same(u, v)) continue;

        vector<int> S = get_cycle_edges(g);
        vector<int> U;
        int known_zero_e = -1;
        for (int e : S) {
            if (state[e] == -1) {
                U.push_back(e);
            } else if (state[e] == 0) {
                known_zero_e = e;
            }
        }
        if (U.empty()) continue;

        vector<int> diff(U.size(), 0);
        int deduced_xg = -1;
        for (size_t i = 0; i < U.size(); ++i) {
            if (tree_known_1 + tree_known_0 == n - 1) break;
            int e = U[i];
            if (state[e] != -1) {
                if (deduced_xg == -1) {
                    int val = ask_replace_in_T0(e, g);
                    deduced_xg = state[e] + (val - f_T0);
                }
                continue;
            }
            int val = ask_replace_in_T0(e, g);
            diff[i] = val - f_T0; // x_g - x_e
            if (diff[i] == 1) {
                deduced_xg = 1;
                set_edge_state(g, 1);
                set_edge_state(e, 0);
                check_tree_completion();
            } else if (diff[i] == -1) {
                deduced_xg = 0;
                set_edge_state(g, 0);
                set_edge_state(e, 1);
                check_tree_completion();
            }
        }

        if (deduced_xg == -1) {
            // All queried edges in U had diff == 0, meaning x_e == x_g for all e in U.
            // If all known edges in S \ U have x == 1 (including when S == U),
            // x_g cannot be 1 because S U {g} is a cycle.
            if (known_zero_e == -1) {
                deduced_xg = 0;
            } else {
                int val = ask_replace_in_T0(known_zero_e, g);
                deduced_xg = val - f_T0;
            }
        }

        set_edge_state(g, deduced_xg);
        for (size_t i = 0; i < U.size(); ++i) {
            if (state[U[i]] == -1) {
                set_edge_state(U[i], deduced_xg - diff[i]);
            }
        }
        check_tree_completion();
    }

    // Phase 2: Determine all remaining unknown non-tree edges using maximal forests
    auto query_forest = [&](const vector<int>& A) -> int {
        DSU dsu(n);
        vector<int> T;
        T.reserve(n - 1);
        int known_sum = 0;
        for (int e : A) {
            dsu.unite(edges[e].u, edges[e].v);
            T.push_back(e);
            if (state[e] != -1) known_sum += state[e];
        }
        for (int e : T0) {
            if (dsu.unite(edges[e].u, edges[e].v)) {
                T.push_back(e);
                known_sum += state[e];
            }
        }
        int total = ask(T);
        return total - known_sum;
    };

    auto solve_forest = [&](auto& self, vector<int> A, int k) -> void {
        vector<int> rem;
        rem.reserve(A.size());
        for (int e : A) {
            if (state[e] != -1) {
                k -= state[e];
            } else if (dsu_royal.same(edges[e].u, edges[e].v)) {
                set_edge_state(e, 0);
            } else {
                rem.push_back(e);
            }
        }
        finish_if_ready();
        if (rem.empty()) return;

        if (k <= 0) {
            for (int e : rem) set_edge_state(e, 0);
            finish_if_ready();
            return;
        }
        if (k >= (int)rem.size()) {
            for (int e : rem) set_edge_state(e, 1);
            finish_if_ready();
            return;
        }

        int mid = (int)rem.size() / 2;
        vector<int> L(rem.begin(), rem.begin() + mid);
        vector<int> R(rem.begin() + mid, rem.end());
        int kL = query_forest(L);
        int kR = k - kL;
        self(self, move(L), kL);
        self(self, move(R), kR);
    };

    while (found_royal < n - 1) {
        for (int e = 0; e < m; ++e) {
            if (state[e] == -1 && dsu_royal.same(edges[e].u, edges[e].v)) {
                set_edge_state(e, 0);
            }
        }
        finish_if_ready();

        DSU dsu_f(n);
        vector<int> F;
        for (int e = 0; e < m; ++e) {
            if (state[e] == -1 && dsu_f.unite(edges[e].u, edges[e].v)) {
                F.push_back(e);
            }
        }
        int k = ((int)F.size() == unknown_total)
                    ? ((n - 1) - found_royal)
                    : query_forest(F);
        solve_forest(solve_forest, move(F), k);
    }

    finish_if_ready();
    return 0;
}

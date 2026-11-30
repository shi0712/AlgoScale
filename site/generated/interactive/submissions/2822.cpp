#include <bits/stdc++.h>
using namespace std;

constexpr int MAXN = 500;

int main() {
    int n, m;
    if (scanf("%d %d", &n, &m) != 2) return 0;
    vector<pair<int,int>> edges(m);
    for (int i = 0; i < m; i++) {
        scanf("%d %d", &edges[i].first, &edges[i].second);
    }

    // Build an arbitrary spanning tree T0 using DSU
    vector<int> dsu(n);
    iota(dsu.begin(), dsu.end(), 0);
    function<int(int)> find = [&](int x) {
        return dsu[x] == x ? x : dsu[x] = find(dsu[x]);
    };
    auto unite = [&](int a, int b) {
        a = find(a); b = find(b);
        if (a == b) return false;
        dsu[b] = a;
        return true;
    };

    vector<int> T0;
    T0.reserve(n-1);
    vector<bool> is_tree(m, false);
    for (int i = 0; i < m; i++) {
        if (unite(edges[i].first, edges[i].second)) {
            T0.push_back(i);
            is_tree[i] = true;
        }
    }

    // T0 is our fixed spanning tree
    vector<int> tree_idx(m, -1);
    for (int i = 0; i < n-1; i++) tree_idx[T0[i]] = i;

    vector<int> non_tree_edges;
    vector<int> non_tree_idx(m, -1);
    for (int i = 0; i < m; i++) {
        if (!is_tree[i]) {
            non_tree_idx[i] = non_tree_edges.size();
            non_tree_edges.push_back(i);
        }
    }

    // Build adjacency of T0
    vector<vector<pair<int,int>>> adj(n);
    for (int e : T0) {
        int u = edges[e].first, v = edges[e].second;
        adj[u].push_back({v, e});
        adj[v].push_back({u, e});
    }

    // Precompute all-pairs path bitsets in T0
    vector<vector<bitset<MAXN>>> path_bits(n, vector<bitset<MAXN>>(n));
    for (int u = 0; u < n; u++) {
        queue<int> q;
        q.push(u);
        vector<int> parent(n, -1);
        path_bits[u][u].reset();
        parent[u] = u;
        while (!q.empty()) {
            int cur = q.front(); q.pop();
            for (auto [nxt, e] : adj[cur]) {
                if (parent[nxt] == -1) {
                    parent[nxt] = cur;
                    path_bits[u][nxt] = path_bits[u][cur];
                    path_bits[u][nxt].set(tree_idx[e]);
                    q.push(nxt);
                }
            }
        }
    }

    // Cycle bitsets for non-tree edges
    int nt = non_tree_edges.size();
    vector<bitset<MAXN>> cycle(nt);
    for (int i = 0; i < nt; i++) {
        int e = non_tree_edges[i];
        int u = edges[e].first, v = edges[e].second;
        cycle[i] = path_bits[u][v];
    }

    // Fast output
    const int OUTBUF_SIZE = 1 << 20;
    static char outbuf[OUTBUF_SIZE];
    int outbuf_idx = 0;
    auto write_str = [&](const char* s) {
        while (*s) outbuf[outbuf_idx++] = *s++;
    };
    auto write_int = [&](int x) {
        if (x == 0) { outbuf[outbuf_idx++] = '0'; return; }
        char s[12];
        int n_dig = 0;
        while (x > 0) { s[n_dig++] = '0' + x % 10; x /= 10; }
        for (int i = n_dig-1; i >= 0; i--) outbuf[outbuf_idx++] = s[i];
    };
    auto flush_out = [&]() {
        fwrite(outbuf, 1, outbuf_idx, stdout);
        fflush(stdout);
        outbuf_idx = 0;
    };

    auto query = [&](int remove_edge, int add_edge) -> int {
        write_str("?");
        for (int i = 0; i < n-1; i++) {
            write_str(" ");
            int e = T0[i];
            if (e == remove_edge) e = add_edge;
            write_int(e);
        }
        write_str("\n");
        flush_out();
        int res;
        if (scanf("%d", &res) != 1) exit(0);
        if (res == -1) exit(0);
        return res;
    };

    // Initial query on T0
    int k0 = query(-1, -1);
    if (k0 == n-1) {
        write_str("!");
        for (int e : T0) {
            write_str(" ");
            write_int(e);
        }
        write_str("\n");
        flush_out();
        return 0;
    }

    vector<int> status(m, -1); // -1 unknown, 0 not in S, 1 in S
    queue<int> q;
    int found_in = 0;
    auto set_status = [&](int e, int val) {
        if (status[e] == -1) {
            status[e] = val;
            if (val == 1) found_in++;
            q.push(e);
        }
    };

    // Cycle method on first non-tree edge
    if (nt == 0) {
        write_str("!");
        for (int e : T0) { write_str(" "); write_int(e); }
        write_str("\n");
        flush_out();
        return 0;
    }

    int f0 = non_tree_edges[0];
    int f0_nt_idx = non_tree_idx[f0];
    vector<int> cycle_tree_edges;
    for (int i = 0; i < n-1; i++) {
        if (cycle[f0_nt_idx].test(i)) cycle_tree_edges.push_back(T0[i]);
    }

    bool found = false;
    for (int i = 0; i < (int)cycle_tree_edges.size(); i++) {
        int f = cycle_tree_edges[i];
        int res = query(f, f0);
        int d = res - k0;
        if (d == 1) {
            set_status(f0, 1);
            set_status(f, 0);
            for (int j = 0; j < i; j++) set_status(cycle_tree_edges[j], 1);
            found = true;
            break;
        } else if (d == -1) {
            set_status(f0, 0);
            set_status(f, 1);
            for (int j = 0; j < i; j++) set_status(cycle_tree_edges[j], 0);
            found = true;
            break;
        }
    }
    if (!found) {
        // all d == 0
        set_status(f0, 0);
        for (int f : cycle_tree_edges) set_status(f, 0);
    }

    if (found_in == n-1) {
        write_str("!");
        for (int e : T0) {
            if (status[e] == 1) { write_str(" "); write_int(e); }
        }
        for (int e : non_tree_edges) {
            if (status[e] == 1) { write_str(" "); write_int(e); }
        }
        write_str("\n");
        flush_out();
        return 0;
    }

    // BFS to propagate known edges
    while (!q.empty() && found_in < n-1) {
        int u = q.front(); q.pop();
        if (is_tree[u]) {
            int t_idx = tree_idx[u];
            for (int v : non_tree_edges) {
                if (found_in == n-1) break;
                if (status[v] != -1) continue;
                int v_nt_idx = non_tree_idx[v];
                if (cycle[v_nt_idx].test(t_idx)) {
                    int res = query(u, v);
                    int val = res - k0 + status[u];
                    set_status(v, val);
                }
            }
        } else {
            int nt_idx = non_tree_idx[u];
            for (int i = 0; i < n-1; i++) {
                if (found_in == n-1) break;
                if (!cycle[nt_idx].test(i)) continue;
                int f = T0[i];
                if (status[f] != -1) continue;
                int res = query(f, u);
                int val = k0 - res + status[u];
                set_status(f, val);
            }
        }
    }

    // Output answer
    write_str("!");
    for (int e : T0) {
        if (status[e] == 1) { write_str(" "); write_int(e); }
    }
    for (int e : non_tree_edges) {
        if (status[e] == 1) { write_str(" "); write_int(e); }
    }
    write_str("\n");
    flush_out();
    return 0;
}

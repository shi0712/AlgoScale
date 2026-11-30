#include <bits/stdc++.h>
using namespace std;

int main() {
    int n;
    if (scanf("%d", &n) != 1) return 0;

    vector<int> C(n + 1);
    vector<vector<int8_t>> g(n, vector<int8_t>(n + 1)); // g[edge][vertex], edges 1..n-1

    string zero_str(n - 1, '0');
    vector<string> unit_str(n);
    for (int i = 1; i <= n - 1; ++i) {
        unit_str[i] = zero_str;
        unit_str[i][i - 1] = '1';
    }

    auto query = [&](int v, const string& b) -> int {
        printf("? %d %s\n", v, b.c_str());
        fflush(stdout);
        int ans;
        scanf("%d", &ans);
        if (ans == -1) exit(0);
        return ans;
    };

    // Get C[v] for all vertices
    for (int v = 1; v <= n; ++v) {
        C[v] = query(v, zero_str);
    }

    // Get g[i][v] for all edges and vertices
    for (int i = 1; i <= n - 1; ++i) {
        for (int v = 1; v <= n; ++v) {
            int ans = query(v, unit_str[i]);
            int val = ans - C[v]; // will be +1 or -1
            g[i][v] = static_cast<int8_t>(val);
        }
    }

    // Compute all-pairs distances
    vector<vector<int>> dist(n + 1, vector<int>(n + 1, 0));
    for (int u = 1; u <= n; ++u) {
        for (int v = u + 1; v <= n; ++v) {
            int d = 0;
            for (int i = 1; i <= n - 1; ++i) {
                if (g[i][u] != g[i][v]) ++d;
            }
            dist[u][v] = dist[v][u] = d;
        }
    }

    // Extract the undirected tree edges (pairs with distance 1)
    vector<pair<int, int>> tree_edges;
    for (int u = 1; u <= n; ++u) {
        for (int v = u + 1; v <= n; ++v) {
            if (dist[u][v] == 1) tree_edges.emplace_back(u, v);
        }
    }

    // Match each original edge to the tree edge that crosses its cut
    vector<pair<int, int>> ans_edges(n); // 1-indexed
    for (int i = 1; i <= n - 1; ++i) {
        int u_found = -1, v_found = -1;
        for (auto [u, v] : tree_edges) {
            bool u_in = (g[i][u] == 1);
            bool v_in = (g[i][v] == 1);
            if (u_in != v_in) {
                u_found = u;
                v_found = v;
                break;
            }
        }
        // Determine orientation: g[i][v] == 1 means v is in f_i's component
        if (g[i][u_found] == 1) {
            ans_edges[i] = {v_found, u_found}; // s_i = v_found, f_i = u_found
        } else {
            ans_edges[i] = {u_found, v_found}; // s_i = u_found, f_i = v_found
        }
    }

    // Output the answer
    printf("!");
    for (int i = 1; i <= n - 1; ++i) {
        printf(" %d %d", ans_edges[i].first, ans_edges[i].second);
    }
    printf("\n");
    fflush(stdout);

    return 0;
}

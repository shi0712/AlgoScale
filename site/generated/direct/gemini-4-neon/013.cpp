#include <algorithm>
#include <iostream>
#include <vector>

using namespace std;

static constexpr long long NEG_INF = -(1LL << 60);

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, s;
    if (!(cin >> n >> s)) return 0;

    vector<long long> w(n + 1), p(n + 1);
    vector<int> a(n + 1);
    for (int i = 1; i <= n; ++i) cin >> w[i];
    for (int i = 1; i <= n; ++i) cin >> p[i];
    for (int i = 1; i <= n; ++i) cin >> a[i];

    vector<vector<int>> adj(n + 1);
    for (int i = 1; i <= n; ++i) {
        adj[a[i]].push_back(i);
    }

    // Check if s is on a cycle by following pointers backwards (i -> a[i]).
    vector<int> vis(n + 1, 0);
    vector<int> path;
    int cur = s;
    while (!vis[cur]) {
        vis[cur] = 1;
        path.push_back(cur);
        cur = a[cur];
    }

    bool s_on_cycle = (cur == s);
    vector<int> cycle;
    vector<char> in_cycle(n + 1, 0);
    if (s_on_cycle) {
        // path is s, a[s], a[a[s]], ..., which is reverse of flow direction.
        cycle.push_back(s);
        for (int i = (int)path.size() - 1; i >= 1; --i) {
            cycle.push_back(path[i]);
        }
        for (int u : cycle) in_cycle[u] = 1;
    }

    // Helper for 3-state tree DP (k in {0, 1, 2}) on a tree rooted at root (excluding root itself).
    auto solve_tree_3 = [&](int root, long long &sum1, long long &sum2) {
        vector<int> order;
        order.push_back(root);
        for (size_t idx = 0; idx < order.size(); ++idx) {
            int u = order[idx];
            for (int v : adj[u]) {
                if (!in_cycle[v]) {
                    order.push_back(v);
                }
            }
        }
        vector<long long> g1(n + 1, 0), g2(n + 1, 0);
        for (int idx = (int)order.size() - 1; idx >= 1; --idx) {
            int u = order[idx];
            long long c1 = 0, c2 = 0;
            for (int v : adj[u]) {
                if (!in_cycle[v]) {
                    c1 += g1[v];
                    c2 += g2[v];
                }
            }
            long long dp0 = 0;
            long long dp1 = w[u] - p[u] + c1;
            long long dp2 = -2 * p[u] + c2;
            g1[u] = max(dp0, dp1);
            g2[u] = max(g1[u], dp2);
        }
        sum1 = 0;
        sum2 = 0;
        for (int v : adj[root]) {
            if (!in_cycle[v]) {
                sum1 += g1[v];
                sum2 += g2[v];
            }
        }
    };

    if (!s_on_cycle) {
        // Case 1: s is not on a cycle.
        long long sum1 = 0, sum2 = 0;
        solve_tree_3(s, sum1, sum2);
        long long ans0 = w[s] + sum1;
        long long ans1 = -p[s] + sum2;
        cout << max(ans0, ans1) << '\n';
        return 0;
    }

    int m = (int)cycle.size();
    if (m == 2) {
        // Case 2: s is on a cycle of length 2.
        int v0 = cycle[0], v1 = cycle[1];
        long long s0_1 = 0, s0_2 = 0, s1_1 = 0, s1_2 = 0;
        solve_tree_3(v0, s0_1, s0_2);
        solve_tree_3(v1, s1_1, s1_2);

        long long ans_00 = w[v0] + s0_1;
        long long ans_10 = -p[v0] + s0_2;
        long long ans_01 = w[v0] + w[v1] - p[v1] + s0_1 + s1_1;
        cout << max({ans_00, ans_10, ans_01}) << '\n';
        return 0;
    }

    // Case 3: s is on a cycle of length m >= 3.
    int cap = max(4, (int)(30000000LL / n));
    vector<int> height(n + 1, 0);
    vector<vector<long long>> g(n + 1);

    int max_h = 0;
    vector<vector<long long>> tree_sum(m);

    for (int j = 0; j < m; ++j) {
        int root = cycle[j];
        vector<int> order;
        order.push_back(root);
        for (size_t idx = 0; idx < order.size(); ++idx) {
            int u = order[idx];
            for (int v : adj[u]) {
                if (!in_cycle[v]) {
                    order.push_back(v);
                }
            }
        }

        for (int idx = (int)order.size() - 1; idx >= 1; --idx) {
            int u = order[idx];
            int h = 0;
            for (int v : adj[u]) {
                if (!in_cycle[v]) {
                    h = max(h, height[v] + 1);
                }
            }
            height[u] = h;
            int lim = min(h + 1, cap);
            vector<long long> cur_g(lim + 1, 0);

            for (int v : adj[u]) {
                if (!in_cycle[v]) {
                    const auto &gv = g[v];
                    int vlim = (int)gv.size() - 1;
                    for (int x = 0; x <= vlim; ++x) cur_g[x] += gv[x];
                    long long last_val = gv[vlim];
                    for (int x = vlim + 1; x <= lim; ++x) cur_g[x] += last_val;
                    g[v].clear();
                    g[v].shrink_to_fit();
                }
            }

            long long best = NEG_INF;
            for (int x = 0; x <= lim; ++x) {
                long long dp_val = (x & 1 ? w[u] : 0LL) - p[u] * x + cur_g[x];
                if (dp_val > best) best = dp_val;
                cur_g[x] = best;
            }
            g[u] = std::move(cur_g);
        }

        int rh = 0;
        for (int v : adj[root]) {
            if (!in_cycle[v]) {
                rh = max(rh, height[v] + 1);
            }
        }
        max_h = max(max_h, rh);
        int rlim = min(rh, cap);
        tree_sum[j].assign(rlim + 1, 0);
        for (int v : adj[root]) {
            if (!in_cycle[v]) {
                const auto &gv = g[v];
                int vlim = (int)gv.size() - 1;
                for (int x = 0; x <= vlim && x <= rlim; ++x) tree_sum[j][x] += gv[x];
                long long last_val = gv[vlim];
                for (int x = vlim + 1; x <= rlim; ++x) tree_sum[j][x] += last_val;
                g[v].clear();
                g[v].shrink_to_fit();
            }
        }
    }

    auto get_A = [&](int j, int x) -> long long {
        int u = cycle[j];
        int idx = min(x, (int)tree_sum[j].size() - 1);
        return (x & 1 ? w[u] : 0LL) - p[u] * x + tree_sum[j][idx];
    };

    int max_K = min(max_h + 3, cap);
    long long ans = NEG_INF;

    for (int K = 1; K <= max_K; ++K) {
        // dp[d] corresponds to k'_j = K - d, for d in {0, 1, 2}.
        long long dp0 = get_A(0, K) + p[s];
        long long dp1 = NEG_INF;
        long long dp2 = NEG_INF;

        for (int j = 1; j < m; ++j) {
            long long ndp0 = dp0 + get_A(j, K);
            long long ndp1 = max(dp0, dp1) + get_A(j, K - 1);
            long long ndp2 = NEG_INF;
            if (K >= 2) {
                ndp2 = max({dp0, dp1, dp2}) + get_A(j, K - 2);
            }
            dp0 = ndp0;
            dp1 = ndp1;
            dp2 = ndp2;
        }
        ans = max({ans, dp0, dp1, dp2});
    }

    cout << ans << '\n';
    return 0;
}

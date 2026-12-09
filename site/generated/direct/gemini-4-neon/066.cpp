#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <queue>
#include <tuple>
#include <vector>

using namespace std;

static constexpr double INF = 1e18;
static constexpr double EPS = 5e-11;

struct RawEdge {
    int u, v, w;
    bool operator<(const RawEdge& o) const {
        return tie(u, v, w) < tie(o.u, o.v, o.w);
    }
    bool operator==(const RawEdge& o) const {
        return u == o.u && v == o.v && w == o.w;
    }
};

struct WalkInfo {
    int l = 0;
    int W = 0;
    int S = 0;

    double var() const {
        long long num = 1LL * l * S - 1LL * W * W;
        return static_cast<double>(num) / static_cast<double>(1LL * l * l);
    }

    double val_at(double mu) const {
        double d = mu - static_cast<double>(W) / static_cast<double>(l);
        return var() + d * d;
    }
};

struct SccEdge {
    int to;
    int w;
    int global_eid;
    double cost;
};

struct SccRevEdge {
    int from;
    int fwd_idx;
};

struct CrossEdge {
    int to;
    int w;
    int global_eid;
};

struct Interval {
    double L, R, lb;
    WalkInfo pL, pR;
    bool operator>(const Interval& o) const {
        return lb > o.lb;
    }
};

double calc_lb(double L, double fL, double R, double fR) {
    double d = R - L;
    double d2 = d * d;
    double alpha = 0.5 - (fR - fL) / (2.0 * d2);
    if (alpha <= 0.0) return fL;
    if (alpha >= 1.0) return fR;
    return fL - d2 * alpha * alpha;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    if (!(cin >> n >> m)) return 0;

    vector<RawEdge> raw_edges(m);
    for (int i = 0; i < m; ++i) {
        int x, y, w;
        cin >> x >> y >> w;
        raw_edges[i] = {x - 1, y - 1, w};
    }

    // Deduplicate identical (u, v, w) edges
    sort(raw_edges.begin(), raw_edges.end());
    raw_edges.erase(unique(raw_edges.begin(), raw_edges.end()), raw_edges.end());

    // Reachability from 0 and to n-1
    vector<vector<int>> fwd(n), bwd(n);
    for (const auto& e : raw_edges) {
        fwd[e.u].push_back(e.v);
        bwd[e.v].push_back(e.u);
    }

    vector<char> reach0(n, 0), reachN(n, 0);
    {
        queue<int> q;
        reach0[0] = 1;
        q.push(0);
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            for (int v : fwd[u]) {
                if (!reach0[v]) {
                    reach0[v] = 1;
                    q.push(v);
                }
            }
        }
    }
    if (!reach0[n - 1]) {
        cout << -1 << '\n';
        return 0;
    }
    {
        queue<int> q;
        reachN[n - 1] = 1;
        q.push(n - 1);
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            for (int v : bwd[u]) {
                if (!reachN[v]) {
                    reachN[v] = 1;
                    q.push(v);
                }
            }
        }
    }

    // Compress active subgraph G'
    vector<int> new_id(n, -1);
    int N = 0;
    for (int i = 0; i < n; ++i) {
        if (reach0[i] && reachN[i]) {
            new_id[i] = N++;
        }
    }
    int src = new_id[0];
    int dst = new_id[n - 1];

    vector<RawEdge> edges;
    vector<vector<int>> adj_g(N);
    for (const auto& e : raw_edges) {
        if (new_id[e.u] != -1 && new_id[e.v] != -1) {
            int u = new_id[e.u];
            int v = new_id[e.v];
            edges.push_back({u, v, e.w});
            adj_g[u].push_back(v);
        }
    }

    // Tarjan's SCC algorithm
    vector<int> dfn(N, -1), low(N, 0), scc_id(N, -1), st;
    vector<char> in_st(N, 0);
    int dfs_timer = 0, num_scc = 0;

    auto tarjan = [&](auto&& self, int u) -> void {
        dfn[u] = low[u] = dfs_timer++;
        st.push_back(u);
        in_st[u] = 1;
        for (int v : adj_g[u]) {
            if (dfn[v] == -1) {
                self(self, v);
                low[u] = min(low[u], low[v]);
            } else if (in_st[v]) {
                low[u] = min(low[u], dfn[v]);
            }
        }
        if (low[u] == dfn[u]) {
            while (true) {
                int v = st.back();
                st.pop_back();
                in_st[v] = 0;
                scc_id[v] = num_scc;
                if (v == u) break;
            }
            ++num_scc;
        }
    };

    for (int i = 0; i < N; ++i) {
        if (dfn[i] == -1) tarjan(tarjan, i);
    }

    // Reverse SCC IDs so topological order is 0 .. num_scc - 1
    for (int i = 0; i < N; ++i) {
        scc_id[i] = num_scc - 1 - scc_id[i];
    }

    vector<vector<int>> scc_nodes(num_scc);
    vector<int> local_id(N, 0);
    for (int i = 0; i < N; ++i) {
        int s = scc_id[i];
        local_id[i] = static_cast<int>(scc_nodes[s].size());
        scc_nodes[s].push_back(i);
    }

    vector<vector<vector<SccEdge>>> scc_adj(num_scc);
    vector<vector<vector<SccRevEdge>>> scc_rev(num_scc);
    vector<char> scc_has_edge(num_scc, 0);
    vector<vector<CrossEdge>> cross_adj(N);

    for (int s = 0; s < num_scc; ++s) {
        int k = static_cast<int>(scc_nodes[s].size());
        scc_adj[s].resize(k);
        scc_rev[s].resize(k);
    }

    for (int eid = 0; eid < static_cast<int>(edges.size()); ++eid) {
        const auto& e = edges[eid];
        if (scc_id[e.u] == scc_id[e.v]) {
            int s = scc_id[e.u];
            int lu = local_id[e.u];
            int lv = local_id[e.v];
            int fwd_idx = static_cast<int>(scc_adj[s][lu].size());
            scc_adj[s][lu].push_back({lv, e.w, eid, 0.0});
            scc_rev[s][lv].push_back({lu, fwd_idx});
            scc_has_edge[s] = 1;
        } else {
            cross_adj[e.u].push_back({e.v, e.w, eid});
        }
    }

    // Warm-started policies for Howard's algorithm
    vector<vector<int>> howard_pi(num_scc);
    for (int s = 0; s < num_scc; ++s) {
        howard_pi[s].assign(scc_nodes[s].size(), 0);
    }

    // Minimum mean cycle inside a non-trivial SCC via Howard's algorithm + Karp fallback
    auto solve_scc_mmc = [&](int s, double mu, vector<double>& h, WalkInfo& out_cyc) -> double {
        int k = static_cast<int>(scc_nodes[s].size());
        auto& adj = scc_adj[s];
        const auto& rev = scc_rev[s];
        auto& pi = howard_pi[s];

        for (int u = 0; u < k; ++u) {
            for (auto& e : adj[u]) {
                double d = e.w - mu;
                e.cost = d * d;
            }
        }

        h.assign(k, 0.0);
        vector<int> vis(k, 0);
        vector<char> known(k, 0);
        vector<int> rev_pi_head(k, -1), rev_pi_next(k, -1);
        vector<int> que(k);
        vector<int> cyc;
        cyc.reserve(k);

        constexpr int MAX_HOWARD_ITERS = 30;
        for (int iter = 0; iter < MAX_HOWARD_ITERS; ++iter) {
            // Step 1: find minimum mean cycle in current policy graph
            fill(vis.begin(), vis.end(), 0);
            int timer = 0;
            double best_lambda = INF;
            int best_root = -1;

            for (int i = 0; i < k; ++i) {
                if (vis[i]) continue;
                ++timer;
                int cur = i;
                while (!vis[cur]) {
                    vis[cur] = timer;
                    cur = adj[cur][pi[cur]].to;
                }
                if (vis[cur] == timer) {
                    double sum = 0.0;
                    int len = 0;
                    int x = cur;
                    do {
                        const auto& e = adj[x][pi[x]];
                        sum += e.cost;
                        ++len;
                        x = e.to;
                    } while (x != cur);
                    double mean = sum / len;
                    if (mean < best_lambda) {
                        best_lambda = mean;
                        best_root = cur;
                    }
                }
            }

            // Step 2: compute potentials h[u] from best_root's cycle
            cyc.clear();
            {
                int x = best_root;
                do {
                    cyc.push_back(x);
                    x = adj[x][pi[x]].to;
                } while (x != best_root);
            }

            fill(known.begin(), known.end(), 0);
            int L = static_cast<int>(cyc.size());
            h[cyc[0]] = 0.0;
            known[cyc[0]] = 1;
            for (int i = L - 1; i >= 1; --i) {
                int u = cyc[i];
                int nxt = cyc[(i + 1) % L];
                h[u] = adj[u][pi[u]].cost - best_lambda + h[nxt];
                known[u] = 1;
            }

            fill(rev_pi_head.begin(), rev_pi_head.end(), -1);
            for (int u = 0; u < k; ++u) {
                int v = adj[u][pi[u]].to;
                rev_pi_next[u] = rev_pi_head[v];
                rev_pi_head[v] = u;
            }

            int qh = 0, qt = 0;
            for (int v : cyc) que[qt++] = v;
            while (qh < qt) {
                int v = que[qh++];
                for (int u = rev_pi_head[v]; u != -1; u = rev_pi_next[u]) {
                    if (!known[u]) {
                        known[u] = 1;
                        h[u] = adj[u][pi[u]].cost - best_lambda + h[v];
                        que[qt++] = u;
                    }
                }
            }

            if (qt < k) {
                qh = 0;
                while (qh < qt) {
                    int v = que[qh++];
                    for (const auto& re : rev[v]) {
                        int u = re.from;
                        if (!known[u]) {
                            known[u] = 1;
                            pi[u] = re.fwd_idx;
                            h[u] = adj[u][re.fwd_idx].cost - best_lambda + h[v];
                            que[qt++] = u;
                        }
                    }
                }
            }

            // Step 3: policy improvement
            bool improved = false;
            for (int u = 0; u < k; ++u) {
                int best_e = -1;
                double best_val = INF;
                for (int ei = 0; ei < static_cast<int>(adj[u].size()); ++ei) {
                    const auto& e = adj[u][ei];
                    double val = e.cost - best_lambda + h[e.to];
                    if (val < best_val) {
                        best_val = val;
                        best_e = ei;
                    }
                }
                if (best_e != pi[u] && best_val < h[u] - 1e-12) {
                    pi[u] = best_e;
                    improved = true;
                }
            }

            if (!improved) {
                WalkInfo info{0, 0, 0};
                for (int u : cyc) {
                    int w = adj[u][pi[u]].w;
                    info.l += 1;
                    info.W += w;
                    info.S += w * w;
                }
                out_cyc = info;
                return best_lambda;
            }
        }

        // Deterministic fallback: Karp's minimum mean cycle algorithm
        vector<vector<double>> dp(k + 1, vector<double>(k, INF));
        vector<vector<int>> par_u(k + 1, vector<int>(k, -1));
        vector<vector<int>> par_w(k + 1, vector<int>(k, 0));
        for (int v = 0; v < k; ++v) dp[0][v] = 0.0;

        for (int step = 1; step <= k; ++step) {
            for (int u = 0; u < k; ++u) {
                if (dp[step - 1][u] >= INF * 0.5) continue;
                for (const auto& e : adj[u]) {
                    double nd = dp[step - 1][u] + e.cost;
                    if (nd < dp[step][e.to]) {
                        dp[step][e.to] = nd;
                        par_u[step][e.to] = u;
                        par_w[step][e.to] = e.w;
                    }
                }
            }
        }

        double best_lambda = INF;
        int best_v = -1;
        for (int v = 0; v < k; ++v) {
            if (dp[k][v] >= INF * 0.5) continue;
            double mx = -INF;
            for (int j = 0; j < k; ++j) {
                if (dp[j][v] < INF * 0.5) {
                    mx = max(mx, (dp[k][v] - dp[j][v]) / (k - j));
                }
            }
            if (mx < best_lambda) {
                best_lambda = mx;
                best_v = v;
            }
        }

        for (int v = 0; v < k; ++v) {
            double pv = INF;
            for (int j = 0; j < k; ++j) {
                if (dp[j][v] < INF * 0.5) {
                    pv = min(pv, dp[j][v] - j * best_lambda);
                }
            }
            h[v] = -pv;
        }

        // Extract a simple cycle from the length-k walk ending at best_v
        vector<int> seen_step(k, -1);
        vector<int> trace_w(k + 1, 0);
        int cur = best_v;
        for (int step = k; step >= 0; --step) {
            if (seen_step[cur] != -1) {
                WalkInfo info{0, 0, 0};
                for (int t = step + 1; t <= seen_step[cur]; ++t) {
                    int w = trace_w[t];
                    info.l += 1;
                    info.W += w;
                    info.S += w * w;
                }
                out_cyc = info;
                break;
            }
            seen_step[cur] = step;
            if (step > 0) {
                trace_w[step] = par_w[step][cur];
                cur = par_u[step][cur];
            }
        }
        return best_lambda;
    };

    double best_ans = INF;
    vector<double> h_global(N, 0.0);
    vector<double> dist(N), shifted(N);
    vector<int> par_edge(N);
    vector<char> dij_vis(N);

    auto eval = [&](double mu) -> WalkInfo {
        double best_lambda = INF;
        WalkInfo best_walk{0, 0, 0};
        bool has_cycle = false;

        fill(h_global.begin(), h_global.end(), 0.0);
        vector<double> h_local;

        for (int s = 0; s < num_scc; ++s) {
            if (!scc_has_edge[s]) continue;
            WalkInfo cyc;
            double lam = solve_scc_mmc(s, mu, h_local, cyc);
            for (int lu = 0; lu < static_cast<int>(scc_nodes[s].size()); ++lu) {
                h_global[scc_nodes[s][lu]] = h_local[lu];
            }
            if (lam < best_lambda) {
                best_lambda = lam;
                best_walk = cyc;
                has_cycle = true;
            }
        }

        auto shortest_path = [&](double lam_cur, WalkInfo& out_path) -> double {
            fill(dist.begin(), dist.end(), INF);
            fill(par_edge.begin(), par_edge.end(), -1);
            dist[src] = 0.0;

            for (int s = 0; s < num_scc; ++s) {
                int k = static_cast<int>(scc_nodes[s].size());
                if (k == 1) {
                    int u = scc_nodes[s][0];
                    if (dist[u] >= INF * 0.5) continue;
                    for (const auto& ce : cross_adj[u]) {
                        double d = ce.w - mu;
                        double nd = dist[u] + d * d - lam_cur;
                        if (nd < dist[ce.to]) {
                            dist[ce.to] = nd;
                            par_edge[ce.to] = ce.global_eid;
                        }
                    }
                } else {
                    for (int lu = 0; lu < k; ++lu) {
                        int u = scc_nodes[s][lu];
                        shifted[lu] = (dist[u] < INF * 0.5) ? (dist[u] + h_global[u]) : INF;
                        dij_vis[lu] = 0;
                    }

                    const auto& adj = scc_adj[s];
                    for (int it = 0; it < k; ++it) {
                        int lu = -1;
                        double mn = INF * 0.5;
                        for (int i = 0; i < k; ++i) {
                            if (!dij_vis[i] && shifted[i] < mn) {
                                mn = shifted[i];
                                lu = i;
                            }
                        }
                        if (lu == -1) break;
                        dij_vis[lu] = 1;
                        int u = scc_nodes[s][lu];
                        for (const auto& e : adj[lu]) {
                            if (dij_vis[e.to]) continue;
                            int v = scc_nodes[s][e.to];
                            double w_eff = e.cost - lam_cur + h_global[v] - h_global[u];
                            if (w_eff < 0.0) w_eff = 0.0;
                            double cand = shifted[lu] + w_eff;
                            if (cand < shifted[e.to]) {
                                shifted[e.to] = cand;
                                par_edge[v] = e.global_eid;
                            }
                        }
                    }

                    for (int lu = 0; lu < k; ++lu) {
                        int u = scc_nodes[s][lu];
                        if (shifted[lu] < INF * 0.5) {
                            dist[u] = shifted[lu] - h_global[u];
                        }
                    }

                    for (int lu = 0; lu < k; ++lu) {
                        int u = scc_nodes[s][lu];
                        if (dist[u] >= INF * 0.5) continue;
                        for (const auto& ce : cross_adj[u]) {
                            double d = ce.w - mu;
                            double nd = dist[u] + d * d - lam_cur;
                            if (nd < dist[ce.to]) {
                                dist[ce.to] = nd;
                                par_edge[ce.to] = ce.global_eid;
                            }
                        }
                    }
                }
            }

            WalkInfo info{0, 0, 0};
            int cur = dst;
            while (cur != src) {
                int eid = par_edge[cur];
                int w = edges[eid].w;
                info.l += 1;
                info.W += w;
                info.S += w * w;
                cur = edges[eid].u;
            }
            out_path = info;
            return dist[dst];
        };

        // Dinkelbach's algorithm for minimum mean path from src to dst
        double lam_cur;
        WalkInfo path;
        if (!has_cycle) {
            shortest_path(0.0, path);
            lam_cur = path.val_at(mu);
            best_walk = path;
        } else {
            lam_cur = best_lambda;
        }

        for (int it = 0; it <= N; ++it) {
            shortest_path(lam_cur, path);
            double pm = path.val_at(mu);
            if (pm < lam_cur - 1e-12) {
                lam_cur = pm;
                best_walk = path;
            } else {
                break;
            }
        }

        best_ans = min(best_ans, best_walk.var());
        return best_walk;
    };

    // Initial integer grid mu = 0, 1, ..., 20
    vector<WalkInfo> grid(21);
    for (int i = 0; i <= 20; ++i) {
        grid[i] = eval(static_cast<double>(i));
        if (best_ans == 0.0) {
            cout << fixed << setprecision(15) << 0.0 << '\n';
            return 0;
        }
    }

    priority_queue<Interval, vector<Interval>, greater<Interval>> pq;
    auto try_push = [&](double L, const WalkInfo& pL, double R, const WalkInfo& pR) {
        if (R - L <= 1e-12) return;
        double fL = pL.val_at(L);
        double fR = pR.val_at(R);
        if (pL.val_at(R) <= fR + EPS) return;
        if (pR.val_at(L) <= fL + EPS) return;
        double lb = calc_lb(L, fL, R, fR);
        if (lb >= best_ans - EPS) return;
        pq.push({L, R, lb, pL, pR});
    };

    for (int i = 0; i < 20; ++i) {
        try_push(static_cast<double>(i), grid[i], static_cast<double>(i + 1), grid[i + 1]);
    }

    while (!pq.empty()) {
        if (best_ans == 0.0) break;
        Interval cur = pq.top();
        pq.pop();
        if (cur.lb >= best_ans - EPS) break;

        long long den = 2LL * (1LL * cur.pL.l * cur.pR.W - 1LL * cur.pR.l * cur.pL.W);
        double mid;
        if (den > 0) {
            long long num = 1LL * cur.pL.l * cur.pR.S - 1LL * cur.pR.l * cur.pL.S;
            mid = static_cast<double>(num) / static_cast<double>(den);
            if (mid <= cur.L + 1e-11 || mid >= cur.R - 1e-11) {
                mid = 0.5 * (cur.L + cur.R);
            }
        } else {
            mid = 0.5 * (cur.L + cur.R);
        }

        WalkInfo pM = eval(mid);
        if (best_ans == 0.0) break;

        try_push(cur.L, cur.pL, mid, pM);
        try_push(mid, pM, cur.R, cur.pR);
    }

    cout << fixed << setprecision(15) << best_ans << '\n';
    return 0;
}

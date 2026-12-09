#include <algorithm>
#include <iostream>
#include <limits>
#include <queue>
#include <utility>
#include <vector>

using namespace std;

static constexpr long long INF = 1'000'000'000'000'000'000LL;

struct Edge {
    int to;
    int rev;
    int cap;
    long long cost;
};

struct MinCostFlow {
    int V;
    vector<vector<Edge>> adj;

    explicit MinCostFlow(int n) : V(n), adj(n) {}

    int add_edge(int u, int v, int cap, long long cost) {
        int id = static_cast<int>(adj[u].size());
        adj[u].push_back({v, static_cast<int>(adj[v].size()), cap, cost});
        adj[v].push_back({u, id, 0, -cost});
        return id;
    }

    long long min_cost_flow(int SS, int TT, int req_flow) {
        long long total_cost = 0;
        int rem = req_flow;
        vector<long long> pot(V, 0), dist(V);
        vector<int> vis(V, 0), cur(V, 0);
        int iter = 0;

        using P = pair<long long, int>;
        priority_queue<P, vector<P>, greater<P>> pq;

        auto dfs = [&](auto &&self, int u, int f) -> int {
            if (u == TT) return f;
            vis[u] = iter;
            int tot = 0;
            for (int &i = cur[u]; i < static_cast<int>(adj[u].size()); ++i) {
                auto &e = adj[u][i];
                if (e.cap > 0 && vis[e.to] != iter && e.cost + pot[u] - pot[e.to] == 0) {
                    int pushed = self(self, e.to, min(f - tot, e.cap));
                    if (pushed > 0) {
                        e.cap -= pushed;
                        adj[e.to][e.rev].cap += pushed;
                        tot += pushed;
                        if (tot == f) {
                            vis[u] = 0;
                            return tot;
                        }
                    }
                }
            }
            return tot;
        };

        while (rem > 0) {
            fill(dist.begin(), dist.end(), INF);
            dist[SS] = 0;
            while (!pq.empty()) pq.pop();
            pq.push({0, SS});

            while (!pq.empty()) {
                auto [d, u] = pq.top();
                pq.pop();
                if (d != dist[u]) continue;
                if (u == TT) break;
                for (const auto &e : adj[u]) {
                    if (e.cap > 0) {
                        long long nd = d + e.cost + pot[u] - pot[e.to];
                        if (nd < dist[e.to]) {
                            dist[e.to] = nd;
                            pq.push({nd, e.to});
                        }
                    }
                }
            }

            long long d_cap = dist[TT];
            for (int u = 0; u < V; ++u) {
                pot[u] += min(dist[u], d_cap);
            }

            while (rem > 0) {
                fill(cur.begin(), cur.end(), 0);
                ++iter;
                int pushed = dfs(dfs, SS, rem);
                if (pushed == 0) break;
                rem -= pushed;
                total_cost += static_cast<long long>(pushed) * pot[TT];
            }
        }

        return total_cost;
    }
};

struct Casino {
    bool has_cancel = false;
    int def_winner = 0;     // 0 = nobody, 1..m = player
    int cancel_winner = 0;  // 0 = nobody, 1..m = player
    long long cancel_cost = 0;
    long long win_cost = 0;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    if (!(cin >> n >> m)) return 0;

    vector<Casino> casinos(n);
    vector<int> cnt(m + 1, 0);
    int num_cancel = 0;

    vector<pair<int, int>> vals;
    vals.reserve(m);

    for (int i = 0; i < n; ++i) {
        vals.clear();
        for (int j = 1; j <= m; ++j) {
            int x;
            cin >> x;
            if (x > 0) vals.emplace_back(x, j);
        }
        sort(vals.begin(), vals.end(), [](const pair<int, int> &a, const pair<int, int> &b) {
            return a.first > b.first;
        });

        int u1 = 0, p1 = 0;
        int p2 = 0;
        int uniq_found = 0;

        int sz = static_cast<int>(vals.size());
        for (int l = 0; l < sz;) {
            int r = l + 1;
            while (r < sz && vals[r].first == vals[l].first) ++r;
            if (r - l == 1) {
                if (uniq_found == 0) {
                    u1 = vals[l].first;
                    p1 = vals[l].second;
                    uniq_found = 1;
                } else if (uniq_found == 1) {
                    p2 = vals[l].second;
                    uniq_found = 2;
                    break;
                }
            }
            l = r;
        }

        long long cand = static_cast<long long>(u1) + 1;
        for (int idx = sz - 1; idx >= 0; --idx) {
            long long v = vals[idx].first;
            if (v < cand) continue;
            if (v == cand) {
                ++cand;
            } else {
                break;
            }
        }

        casinos[i].win_cost = cand;
        if (uniq_found >= 1) {
            casinos[i].has_cancel = true;
            casinos[i].def_winner = p1;
            casinos[i].cancel_winner = (uniq_found >= 2 ? p2 : 0);
            casinos[i].cancel_cost = u1;
            ++num_cancel;
        } else {
            casinos[i].has_cancel = false;
            casinos[i].def_winner = 0;
        }
        ++cnt[casinos[i].def_winner];
    }

    int R = (n + 1) / 2;
    vector<long long> memo(R + 1, -1);
    long long best_cost = INF;
    vector<long long> best_b(n, 0);

    auto eval = [&](int K) -> long long {
        if (K > R) return INF + K;
        if (memo[K] != -1) return memo[K];

        const int US = m + 1;
        const int POOL = m + 2;
        const int SS = m + 3;
        const int TT = m + 4;
        const int V = m + 5 + num_cancel;

        MinCostFlow mcf(V);

        int excess = 0;
        for (int j = 1; j <= m; ++j) {
            if (cnt[j] > K) {
                excess += cnt[j] - K;
                mcf.add_edge(SS, j, cnt[j] - K, 0);
                if (K > 0) mcf.add_edge(POOL, j, K, 0);
            } else {
                if (K - cnt[j] > 0) mcf.add_edge(j, POOL, K - cnt[j], 0);
                if (cnt[j] > 0) mcf.add_edge(POOL, j, cnt[j], 0);
            }
        }

        mcf.add_edge(0, POOL, n, 0);
        if (cnt[0] > 0) mcf.add_edge(POOL, 0, cnt[0], 0);

        if (K > 0) mcf.add_edge(US, TT, K, 0);
        mcf.add_edge(US, POOL, n, 0);

        if (excess > K) {
            mcf.add_edge(POOL, TT, excess - K, 0);
        } else if (K > excess) {
            mcf.add_edge(SS, POOL, K - excess, 0);
        }

        vector<int> v_node(n, -1);
        vector<int> edge_cancel(n, -1);
        vector<int> edge_win(n, -1);
        int next_v = m + 5;

        for (int i = 0; i < n; ++i) {
            if (!casinos[i].has_cancel) {
                edge_win[i] = mcf.add_edge(0, US, 1, casinos[i].win_cost);
            } else {
                int vi = next_v++;
                v_node[i] = vi;
                mcf.add_edge(casinos[i].def_winner, vi, 1, 0);
                edge_cancel[i] = mcf.add_edge(vi, casinos[i].cancel_winner, 1, casinos[i].cancel_cost);
                edge_win[i] = mcf.add_edge(vi, US, 1, casinos[i].win_cost);
            }
        }

        int target_flow = max(excess, K);
        long long cost = mcf.min_cost_flow(SS, TT, target_flow);
        memo[K] = cost;

        if (cost < best_cost) {
            best_cost = cost;
            for (int i = 0; i < n; ++i) {
                if (!casinos[i].has_cancel) {
                    best_b[i] = (mcf.adj[0][edge_win[i]].cap == 0 ? casinos[i].win_cost : 0);
                } else {
                    int vi = v_node[i];
                    if (mcf.adj[vi][edge_cancel[i]].cap == 0) {
                        best_b[i] = casinos[i].cancel_cost;
                    } else if (mcf.adj[vi][edge_win[i]].cap == 0) {
                        best_b[i] = casinos[i].win_cost;
                    } else {
                        best_b[i] = 0;
                    }
                }
            }
        }

        return cost;
    };

    // Fibonacci search on convex f(K) over [0, R]
    vector<int> fib = {0, 1, 1};
    while (fib.back() < R) {
        fib.push_back(fib[fib.size() - 1] + fib[fib.size() - 2]);
    }
    int k = static_cast<int>(fib.size()) - 1;
    if (k < 3) {
        fib.push_back(2);
        k = 3;
    }

    int l = 0;
    while (k > 3) {
        int x1 = l + fib[k - 2];
        int x2 = l + fib[k - 1];
        if (eval(x1) <= eval(x2)) {
            // keep [l, x2]
        } else {
            l = x1;
        }
        --k;
    }

    for (int K = l; K <= l + 2 && K <= R; ++K) {
        eval(K);
    }

    for (int i = 0; i < n; ++i) {
        if (i > 0) cout << ' ';
        cout << best_b[i];
    }
    cout << '\n';

    return 0;
}

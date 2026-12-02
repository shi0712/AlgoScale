#include <bits/stdc++.h>
using namespace std;

const long long INF = 1e18;

struct Edge {
    int to, rev, cap;
    long long cost;
};

vector<vector<Edge>> g;

void add_edge(int u, int v, int cap, long long cost) {
    Edge a{v, (int)g[v].size(), cap, cost};
    Edge b{u, (int)g[u].size(), 0, -cost};
    g[u].push_back(a);
    g[v].push_back(b);
}

pair<int, long long> min_cost_flow(int s, int t, int maxf) {
    int flow = 0;
    long long cost = 0;
    int V = g.size();
    vector<long long> pot(V, 0);
    vector<long long> dist(V);
    vector<int> pv(V), pe(V);
    priority_queue<pair<long long,int>, vector<pair<long long,int>>, greater<>> pq;
    while (flow < maxf) {
        fill(dist.begin(), dist.end(), INF);
        fill(pv.begin(), pv.end(), -1);
        fill(pe.begin(), pe.end(), -1);
        dist[s] = 0;
        pq.push({0, s});
        while (!pq.empty()) {
            auto [d, v] = pq.top(); pq.pop();
            if (d != dist[v]) continue;
            for (int i = 0; i < (int)g[v].size(); ++i) {
                Edge &e = g[v][i];
                if (e.cap > 0) {
                    long long nd = d + e.cost + pot[v] - pot[e.to];
                    if (nd < dist[e.to]) {
                        dist[e.to] = nd;
                        pv[e.to] = v;
                        pe[e.to] = i;
                        pq.push({nd, e.to});
                    }
                }
            }
        }
        if (dist[t] == INF) break;
        for (int v = 0; v < V; ++v) if (dist[v] < INF) pot[v] += dist[v];
        int add = maxf - flow;
        for (int v = t; v != s; v = pv[v]) {
            add = min(add, g[pv[v]][pe[v]].cap);
        }
        flow += add;
        cost += add * pot[t];
        for (int v = t; v != s; v = pv[v]) {
            int u = pv[v];
            int eidx = pe[v];
            g[u][eidx].cap -= add;
            g[v][g[u][eidx].rev].cap += add;
        }
    }
    return {flow, cost};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    cin >> n >> m;
    vector<vector<int>> a(n, vector<int>(m));
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < m; ++j)
            cin >> a[i][j];

    vector<int> p(n, -1), q(n, -1), M(n, 0);
    vector<long long> c(n);

    for (int i = 0; i < n; ++i) {
        vector<pair<int,int>> pos;
        for (int j = 0; j < m; ++j) {
            if (a[i][j] > 0) pos.push_back({a[i][j], j});
        }
        sort(pos.begin(), pos.end());
        vector<pair<int,int>> unique;
        int idx = 0;
        while (idx < (int)pos.size()) {
            int v = pos[idx].first;
            int j = pos[idx].second;
            int cnt = 0;
            int last_j = -1;
            while (idx < (int)pos.size() && pos[idx].first == v) {
                cnt++;
                last_j = pos[idx].second;
                idx++;
            }
            if (cnt == 1) {
                unique.push_back({v, last_j});
            }
        }
        sort(unique.rbegin(), unique.rend());
        if (!unique.empty()) {
            M[i] = unique[0].first;
            p[i] = unique[0].second;
            if (unique.size() >= 2) {
                q[i] = unique[1].second;
            }
        }
        set<int> S;
        for (auto &pr : pos) S.insert(pr.first);
        int x = M[i] + 1;
        while (S.count(x)) x++;
        c[i] = x;
    }

    auto solve_k = [&](int k, bool need_assign, vector<int>& b_out) -> pair<bool, long long> {
        int V = 4 + n + m + 2;
        g.assign(V, {});
        int SS = 0, S = 1, T = 2, TT = 3;
        int item_start = 4;
        int player_start = item_start + n;
        int self_node = player_start + m;
        int none_node = self_node + 1;

        add_edge(SS, S, n, 0);
        vector<vector<pair<int,int>>> item_edges(n);
        for (int i = 0; i < n; ++i) {
            add_edge(S, item_start + i, 1, 0);
            int item = item_start + i;
            // self
            int idx = g[item].size();
            add_edge(item, self_node, 1, c[i]);
            item_edges[i].push_back({idx, (int)c[i]});
            // p
            if (p[i] != -1) {
                idx = g[item].size();
                add_edge(item, player_start + p[i], 1, 0);
                item_edges[i].push_back({idx, 0});
            }
            // q
            if (q[i] != -1) {
                idx = g[item].size();
                add_edge(item, player_start + q[i], 1, M[i]);
                item_edges[i].push_back({idx, M[i]});
            }
            // none
            if (p[i] == -1 || q[i] == -1) {
                int cost_none = (p[i] == -1) ? 0 : M[i];
                idx = g[item].size();
                add_edge(item, none_node, 1, cost_none);
                item_edges[i].push_back({idx, cost_none});
            }
        }
        for (int j = 0; j < m; ++j) {
            add_edge(player_start + j, T, k, 0);
        }
        add_edge(none_node, T, n, 0);
        add_edge(self_node, TT, k, 0);
        add_edge(T, TT, n - k, 0);

        auto [flow, cost] = min_cost_flow(SS, TT, n);
        if (flow < n) return {false, INF};
        if (need_assign) {
            b_out.assign(n, 0);
            for (int i = 0; i < n; ++i) {
                int item = item_start + i;
                for (auto [idx, val] : item_edges[i]) {
                    if (g[item][idx].cap == 0) {
                        b_out[i] = val;
                        break;
                    }
                }
            }
        }
        return {true, cost};
    };

    // Find smallest feasible k
    int low = 0, high = n, k_min = n;
    while (low <= high) {
        int mid = (low + high) / 2;
        vector<int> dummy;
        auto [feas, cost] = solve_k(mid, false, dummy);
        if (feas) {
            k_min = mid;
            high = mid - 1;
        } else {
            low = mid + 1;
        }
    }

    // Binary search for minimum cost on [k_min, n]
    int l = k_min, r = n;
    while (l < r) {
        int mid = (l + r) / 2;
        vector<int> dummy;
        auto [f1, c1] = solve_k(mid, false, dummy);
        auto [f2, c2] = solve_k(mid + 1, false, dummy);
        if (c1 <= c2) {
            r = mid;
        } else {
            l = mid + 1;
        }
    }
    int best_k = l;

    vector<int> b_out;
    solve_k(best_k, true, b_out);

    for (int i = 0; i < n; ++i) {
        cout << b_out[i] << (i + 1 == n ? '\n' : ' ');
    }

    return 0;
}

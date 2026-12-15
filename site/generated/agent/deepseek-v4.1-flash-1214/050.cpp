#include <bits/stdc++.h>
using namespace std;
typedef long long ll;
static const ll INF = (ll)1e18;
static const ll BIG = (ll)1e12; // dominates all real costs (max real cost <= 800*1e8 = 8e10)

struct MinCostFlow {
    struct Edge { int to, cap; ll cost; int rev; };
    int V;
    vector<vector<Edge>> g;
    vector<ll> h, dist;
    vector<int> level, cur;
    MinCostFlow(int V) : V(V), g(V), h(V, 0), dist(V), level(V), cur(V) {}
    // returns index of forward edge in g[u]
    int addEdge(int u, int v, int cap, ll cost) {
        int idx = (int)g[u].size();
        g[u].push_back({v, cap, cost, (int)g[v].size()});
        g[v].push_back({u, 0, -cost, idx});
        return idx;
    }
    void initPotentials(int s) {
        vector<ll> d(V, INF);
        vector<char> inq(V, 0);
        deque<int> dq;
        d.assign(V, INF);
        d[s] = 0; dq.push_back(s); inq[s] = 1;
        while (!dq.empty()) {
            int u = dq.front(); dq.pop_front(); inq[u] = 0;
            for (auto &e : g[u]) {
                if (e.cap > 0 && d[e.to] > d[u] + e.cost) {
                    d[e.to] = d[u] + e.cost;
                    if (!inq[e.to]) { inq[e.to] = 1; dq.push_back(e.to); }
                }
            }
        }
        for (int v = 0; v < V; v++) h[v] = (d[v] >= INF / 2) ? 0 : d[v];
    }
    // Dinic on the admissible (zero reduced cost) subgraph
    int pushAdmissible(int s, int t, int maxf) {
        int pushed = 0;
        while (pushed < maxf) {
            // BFS levels
            fill(level.begin(), level.end(), -1);
            queue<int> q;
            level[s] = 0; q.push(s);
            while (!q.empty()) {
                int u = q.front(); q.pop();
                for (auto &e : g[u]) {
                    if (e.cap > 0 && level[e.to] < 0 && e.cost + h[u] - h[e.to] == 0) {
                        level[e.to] = level[u] + 1;
                        q.push(e.to);
                    }
                }
            }
            if (level[t] < 0) break;
            fill(cur.begin(), cur.end(), 0);
            // iterative DFS blocking flow
            function<int(int,int)> dfs = [&](int u, int f) -> int {
                if (u == t) return f;
                for (int &i = cur[u]; i < (int)g[u].size(); i++) {
                    Edge &e = g[u][i];
                    if (e.cap > 0 && level[e.to] == level[u] + 1 &&
                        e.cost + h[u] - h[e.to] == 0) {
                        int d = dfs(e.to, min(f, e.cap));
                        if (d > 0) {
                            e.cap -= d;
                            g[e.to][e.rev].cap += d;
                            return d;
                        }
                    }
                }
                return 0;
            };
            while (pushed < maxf) {
                int d = dfs(s, maxf - pushed);
                if (d == 0) break;
                pushed += d;
            }
        }
        return pushed;
    }
    // returns (flow, cost)
    pair<int, ll> minCostFlow(int s, int t, int maxf) {
        initPotentials(s);
        int flow = 0; ll cost = 0;
        typedef pair<ll,int> P;
        while (flow < maxf) {
            fill(dist.begin(), dist.end(), INF);
            dist[s] = 0;
            priority_queue<P, vector<P>, greater<P>> pq;
            pq.push({0, s});
            while (!pq.empty()) {
                auto [d, u] = pq.top(); pq.pop();
                if (d != dist[u]) continue;
                for (auto &e : g[u]) {
                    if (e.cap <= 0) continue;
                    ll rc = e.cost + h[u] - h[e.to];
                    if (dist[e.to] > d + rc) {
                        dist[e.to] = d + rc;
                        pq.push({dist[e.to], e.to});
                    }
                }
            }
            if (dist[t] >= INF / 2) break;
            for (int v = 0; v < V; v++) if (dist[v] < INF / 2) h[v] += dist[v];
            int pushed = pushAdmissible(s, t, maxf - flow);
            if (pushed == 0) break;
            flow += pushed;
            cost += (ll)pushed * h[t];
        }
        return {flow, cost};
    }
};

struct CasinoInfo {
    int keepTarget; // -1 nobody, else player id
    bool hasFlip;
    int flipTarget; // -1 nobody, else player id
    ll flipCost;    // u
    ll takeCost;    // c
    ll u;           // unique top value (0 if none)
};

int n, m;
vector<CasinoInfo> info;

struct BuildResult {
    int usFlow;
    ll realCost;
    vector<int> chosen; // for each casino: 0=keep,1=flip,2=take
};

BuildResult solveK(int k, bool wantAssignment) {
    int S = 0;
    int CB = 1;
    int PB = 1 + n;
    int US = PB + m;
    int NO = US + 1;
    int T = NO + 1;
    int V = T + 1;
    MinCostFlow mcf(V);
    vector<int> keepRef(n, -1), flipRef(n, -1), takeRef(n, -1);
    auto tgtNode = [&](int t) { return t < 0 ? NO : PB + t; };
    for (int i = 0; i < n; i++) {
        const auto &ci = info[i];
        int node = CB + i;
        mcf.addEdge(S, node, 1, 0);
        keepRef[i] = mcf.addEdge(node, tgtNode(ci.keepTarget), 1, 0);
        if (ci.hasFlip) {
            flipRef[i] = mcf.addEdge(node, tgtNode(ci.flipTarget), 1, ci.flipCost);
        }
        takeRef[i] = mcf.addEdge(node, US, 1, ci.takeCost - BIG);
    }
    for (int j = 0; j < m; j++) mcf.addEdge(PB + j, T, k, 0);
    int usEdge = mcf.addEdge(US, T, k, 0);
    mcf.addEdge(NO, T, n, 0);

    auto [flow, cost] = mcf.minCostFlow(S, T, n);
    BuildResult res;
    int residualUs = mcf.g[US][usEdge].cap;
    res.usFlow = k - residualUs;
    res.realCost = cost + BIG * (ll)res.usFlow;
    if (flow < n || res.usFlow < k) {
        res.realCost = INF;
        res.usFlow = -1;
    }
    if (wantAssignment) {
        res.chosen.assign(n, 0);
        for (int i = 0; i < n; i++) {
            int node = CB + i;
            if (mcf.g[node][takeRef[i]].cap == 0) res.chosen[i] = 2;
            else if (flipRef[i] != -1 && mcf.g[node][flipRef[i]].cap == 0) res.chosen[i] = 1;
            else res.chosen[i] = 0;
        }
    }
    return res;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    if (!(cin >> n >> m)) return 0;
    info.resize(n);
    vector<pair<int,int>> row(m);   // (value, player)
    vector<int> distinctPos;
    distinctPos.reserve(m);
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < m; j++) {
            int x; cin >> x;
            row[j] = {x, j};
        }
        sort(row.begin(), row.end());
        distinctPos.clear();
        int u = -1, p = -1, v2 = -1, q = -1;
        int idx = 0;
        while (idx < m) {
            int j2 = idx;
            while (j2 < m && row[j2].first == row[idx].first) j2++;
            int val = row[idx].first;
            if (val > 0) {
                distinctPos.push_back(val);
                if (j2 - idx == 1) { // unique positive value
                    int pl = row[idx].second;
                    if (val > u) { v2 = u; q = p; u = val; p = pl; }
                    else if (val > v2) { v2 = val; q = pl; }
                }
            }
            idx = j2;
        }
        // minimal winning value c: smallest integer > u (or >=1) not among positive existing values
        ll c = (u > 0) ? (ll)u + 1 : 1;
        int k2 = 0;
        while (k2 < (int)distinctPos.size() && distinctPos[k2] < c) k2++;
        while (k2 < (int)distinctPos.size() && (ll)distinctPos[k2] == c) { c++; k2++; }
        CasinoInfo ci;
        ci.hasFlip = false; ci.flipTarget = -1; ci.flipCost = 0;
        if (u > 0) {
            ci.keepTarget = p; ci.u = u;
            ci.hasFlip = true;
            ci.flipTarget = (v2 > 0) ? q : -1;
            ci.flipCost = u;
        } else {
            ci.keepTarget = -1; ci.u = 0;
        }
        ci.takeCost = c;
        info[i] = ci;
    }
    // f(k) = min cost with us winning exactly k, others <= k; convex in k.
    vector<ll> memo(n + 1, -1);
    auto eval = [&](int k) -> ll {
        if (memo[k] != -1) return memo[k];
        BuildResult r = solveK(k, false);
        memo[k] = r.realCost;
        return memo[k];
    };
    int lo = 0, hi = n;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        ll a = eval(mid), b = eval(mid + 1);
        if (a >= INF / 2) { lo = mid + 1; continue; } // infeasible prefix
        if (a <= b) hi = mid; else lo = mid + 1;
    }
    int bestK = lo;
    BuildResult r = solveK(bestK, true);
    vector<ll> b(n, 0);
    for (int i = 0; i < n; i++) {
        const auto &ci = info[i];
        if (r.chosen[i] == 2) b[i] = ci.takeCost;
        else if (r.chosen[i] == 1) b[i] = ci.u;
        else b[i] = 0;
    }
    for (int i = 0; i < n; i++) {
        if (i) cout << ' ';
        cout << b[i];
    }
    cout << '\n';
    return 0;
}

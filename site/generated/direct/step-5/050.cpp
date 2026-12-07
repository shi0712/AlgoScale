#include <bits/stdc++.h>
using namespace std;

using ll = long long;
static constexpr ll INF = (1LL << 62);

struct Casino {
    int def = -1;   // owner of the largest count occurring exactly once
    int sec = -1;   // owner of the second-largest such count
    int M = 0;      // largest count occurring exactly once, or 0
    int winCost = 1;
};

struct MCF {
    struct Edge {
        int to, rev, cap;
        ll cost;
    };

    int N;
    vector<vector<Edge>> g;
    vector<ll> pot;

    explicit MCF(int n) : N(n), g(n), pot(n, 0) {}

    int addEdge(int u, int v, int cap, ll cost) {
        int a = (int)g[u].size();
        int b = (int)g[v].size();
        g[u].push_back({v, b, cap, cost});
        g[v].push_back({u, a, 0, -cost});
        return a;
    }

    pair<int, ll> minCostFlow(int s, int t, int maxFlow) {
        int flow = 0;
        ll cost = 0;

        while (flow < maxFlow) {
            vector<ll> dist(N, INF);
            vector<int> pv(N, -1), pe(N, -1);

            priority_queue<pair<ll, int>,
                           vector<pair<ll, int>>,
                           greater<pair<ll, int>>> pq;

            dist[s] = 0;
            pq.push({0, s});

            while (!pq.empty()) {
                auto [d, v] = pq.top();
                pq.pop();
                if (d != dist[v]) continue;

                for (int i = 0; i < (int)g[v].size(); ++i) {
                    const Edge &e = g[v][i];
                    if (e.cap <= 0) continue;

                    ll nd = d + e.cost + pot[v] - pot[e.to];
                    if (nd < dist[e.to]) {
                        dist[e.to] = nd;
                        pv[e.to] = v;
                        pe[e.to] = i;
                        pq.push({nd, e.to});
                    }
                }
            }

            if (dist[t] == INF) break;

            for (int v = 0; v < N; ++v) {
                if (dist[v] != INF) pot[v] += dist[v];
            }

            int add = maxFlow - flow;
            for (int v = t; v != s; ) {
                int u = pv[v];
                add = min(add, g[u][pe[v]].cap);
                v = u;
            }

            for (int v = t; v != s; ) {
                int u = pv[v];
                Edge &e = g[u][pe[v]];
                e.cap -= add;
                g[v][e.rev].cap += add;
                cost += (ll)add * e.cost;
                v = u;
            }

            flow += add;
        }

        return {flow, cost};
    }
};

struct Dinic {
    struct Edge {
        int to, rev, cap;
    };

    int N;
    vector<vector<Edge>> g;
    vector<int> level, it;

    explicit Dinic(int n) : N(n), g(n), level(n), it(n) {}

    int addEdge(int u, int v, int cap) {
        int a = (int)g[u].size();
        int b = (int)g[v].size();
        g[u].push_back({v, b, cap});
        g[v].push_back({u, a, 0});
        return a;
    }

    bool bfs(int s, int t) {
        fill(level.begin(), level.end(), -1);
        queue<int> q;
        level[s] = 0;
        q.push(s);

        while (!q.empty()) {
            int v = q.front();
            q.pop();
            for (const Edge &e : g[v]) {
                if (e.cap > 0 && level[e.to] == -1) {
                    level[e.to] = level[v] + 1;
                    q.push(e.to);
                }
            }
        }
        return level[t] != -1;
    }

    int dfs(int v, int t, int f) {
        if (v == t) return f;

        for (int &i = it[v]; i < (int)g[v].size(); ++i) {
            Edge &e = g[v][i];
            if (e.cap > 0 && level[e.to] == level[v] + 1) {
                int ret = dfs(e.to, t, min(f, e.cap));
                if (ret > 0) {
                    e.cap -= ret;
                    g[e.to][e.rev].cap += ret;
                    return ret;
                }
            }
        }
        return 0;
    }

    int maxFlow(int s, int t, int limit) {
        int flow = 0;
        while (flow < limit && bfs(s, t)) {
            fill(it.begin(), it.end(), 0);
            while (flow < limit) {
                int add = dfs(s, t, limit - flow);
                if (add == 0) break;
                flow += add;
            }
        }
        return flow;
    }
};

struct Spec {
    int u, v, cap;
    ll cost;
};

struct BuiltNetwork {
    vector<Spec> specs;
    // Choices: 0 = we win, 1 = default winner,
    //          2 = second winner, 3 = nobody.
    vector<array<int, 4>> choice;
};

int n, m;
vector<Casino> casinos;

int S, T, SS, TT, NODES;

int casinoNode(int i) {
    return 1 + i;
}

// Players 0..m-1 are opponents, m is us, m+1 is "nobody".
int playerNode(int p) {
    return 1 + n + p;
}

BuiltNetwork buildNetwork(int k) {
    BuiltNetwork built;
    built.choice.assign(n, array<int, 4>{-1, -1, -1, -1});

    auto add = [&](int u, int v, int cap, ll cost) {
        int id = (int)built.specs.size();
        built.specs.push_back({u, v, cap, cost});
        return id;
    };

    add(SS, S, n, 0);

    for (int i = 0; i < n; ++i) {
        add(S, casinoNode(i), 1, 0);
    }

    for (int i = 0; i < n; ++i) {
        const Casino &c = casinos[i];

        built.choice[i][0] =
            add(casinoNode(i), playerNode(m), 1, c.winCost);

        if (c.def != -1) {
            built.choice[i][1] =
                add(casinoNode(i), playerNode(c.def), 1, 0);
        }

        if (c.sec != -1) {
            built.choice[i][2] =
                add(casinoNode(i), playerNode(c.sec), 1, c.M);
        } else if (c.def != -1) {
            // Cancel the only surviving positive count: nobody wins.
            built.choice[i][3] =
                add(casinoNode(i), playerNode(m + 1), 1, c.M);
        } else {
            // All positive existing counts were already cancelled.
            built.choice[i][3] =
                add(casinoNode(i), playerNode(m + 1), 1, 0);
        }
    }

    // Lower-bound transformation:
    // original circulation has T -> S with flow n and us -> T with flow k.
    if (k > 0) {
        add(playerNode(m), TT, k, 0);
        for (int j = 0; j < m; ++j) {
            add(playerNode(j), T, k, 0);
        }
    }

    add(playerNode(m + 1), T, n, 0);

    if (k < n) {
        add(T, TT, n - k, 0);
    }

    return built;
}

bool feasible(int k) {
    BuiltNetwork built = buildNetwork(k);
    Dinic dinic(NODES);

    for (const Spec &e : built.specs) {
        dinic.addEdge(e.u, e.v, e.cap);
    }

    return dinic.maxFlow(SS, TT, n) == n;
}

struct SolveResult {
    bool ok;
    ll cost;
    vector<int> b;
};

SolveResult solve(int k, bool extract) {
    BuiltNetwork built = buildNetwork(k);
    MCF mcf(NODES);

    vector<int> edgeId(built.specs.size());
    for (int i = 0; i < (int)built.specs.size(); ++i) {
        const Spec &e = built.specs[i];
        edgeId[i] = mcf.addEdge(e.u, e.v, e.cap, e.cost);
    }

    auto [flow, cost] = mcf.minCostFlow(SS, TT, n);
    if (flow != n) return {false, INF, {}};

    SolveResult result{true, cost, {}};

    if (extract) {
        result.b.resize(n);

        for (int i = 0; i < n; ++i) {
            int chosen = -1;

            for (int c = 0; c < 4; ++c) {
                int specId = built.choice[i][c];
                if (specId == -1) continue;

                int ei = edgeId[specId];
                if (mcf.g[casinoNode(i)][ei].cap == 0) {
                    chosen = c;
                    break;
                }
            }

            if (chosen == -1) {
                result.ok = false;
                return result;
            }

            if (chosen == 0) {
                result.b[i] = casinos[i].winCost;
            } else if (chosen == 1) {
                result.b[i] = 0;
            } else if (chosen == 2) {
                result.b[i] = casinos[i].M;
            } else {
                result.b[i] = (casinos[i].def != -1 ? casinos[i].M : 0);
            }
        }
    }

    return result;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n >> m;
    casinos.resize(n);

    for (int i = 0; i < n; ++i) {
        // value -> {frequency, owner}
        map<int, pair<int, int>> info;

        for (int j = 0; j < m; ++j) {
            int x;
            cin >> x;
            if (x > 0) {
                info[x].first++;
                info[x].second = j;
            }
        }

        vector<pair<int, int>> uniqueCounts;
        for (const auto &[value, data] : info) {
            if (data.first == 1) {
                uniqueCounts.push_back({value, data.second});
            }
        }

        sort(uniqueCounts.begin(), uniqueCounts.end(),
             greater<pair<int, int>>());

        if (!uniqueCounts.empty()) {
            casinos[i].M = uniqueCounts[0].first;
            casinos[i].def = uniqueCounts[0].second;

            if (uniqueCounts.size() >= 2) {
                casinos[i].sec = uniqueCounts[1].second;
            }
        }

        // To win, our count must exceed every surviving count and must
        // not occur in the original row: otherwise our dice would also
        // be cancelled. Counts above M occurring in the row are duplicated.
        casinos[i].winCost = casinos[i].M + 1;
        while (info.find(casinos[i].winCost) != info.end()) {
            ++casinos[i].winCost;
        }
    }

    S = 0;
    T = 1 + n + m + 2;
    SS = T + 1;
    TT = T + 2;
    NODES = TT + 1;

    // Feasibility is monotone in k.
    int lo = 0, hi = n;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        if (feasible(mid)) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }
    int firstFeasible = lo;

    // f(k), the minimum cost with exactly k wins for us, is discrete convex.
    vector<char> seen(n + 1, false);
    vector<ll> cached(n + 1, INF);

    auto eval = [&](int k) -> ll {
        if (!seen[k]) {
            seen[k] = true;
            SolveResult r = solve(k, false);
            cached[k] = r.ok ? r.cost : INF;
        }
        return cached[k];
    };

    lo = firstFeasible;
    hi = n;

    while (lo < hi) {
        int mid = (lo + hi) / 2;
        ll f0 = eval(mid);
        ll f1 = eval(mid + 1);

        if (f0 <= f1) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }

    int bestK = lo;
    SolveResult answer = solve(bestK, true);

    for (int i = 0; i < n; ++i) {
        if (i) cout << ' ';
        cout << answer.b[i];
    }
    cout << '\n';

    return 0;
}

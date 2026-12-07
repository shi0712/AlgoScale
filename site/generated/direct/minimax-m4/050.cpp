#include <bits/stdc++.h>
using namespace std;

using ll = long long;

const ll INF = (1LL << 60);

struct Edge {
    int to;
    int rev;
    int cap;
    ll cost;
};

struct MinCostFlow {
    int n;
    vector<vector<Edge>> g;

    explicit MinCostFlow(int n) : n(n), g(n) {}

    int addEdge(int u, int v, int cap, ll cost) {
        int idx = (int)g[u].size();
        Edge forward{v, (int)g[v].size(), cap, cost};
        Edge backward{u, idx, 0, -cost};
        g[u].push_back(forward);
        g[v].push_back(backward);
        return idx;
    }

    pair<int, ll> minCostFlow(int s, int t, int need) {
        vector<ll> pot(n, 0);

        // Initial potentials. The initial residual graph is acyclic,
        // but SPFA is used for convenience with negative edge costs.
        vector<char> inQueue(n, 1);
        queue<int> q;
        for (int i = 0; i < n; i++) q.push(i);

        while (!q.empty()) {
            int u = q.front();
            q.pop();
            inQueue[u] = 0;

            for (const Edge &e : g[u]) {
                if (e.cap <= 0) continue;
                ll nd = pot[u] + e.cost;
                if (nd < pot[e.to]) {
                    pot[e.to] = nd;
                    if (!inQueue[e.to]) {
                        inQueue[e.to] = 1;
                        q.push(e.to);
                    }
                }
            }
        }

        vector<ll> dist(n);
        vector<int> prevVertex(n), prevEdge(n);

        int flow = 0;
        ll cost = 0;

        while (flow < need) {
            fill(dist.begin(), dist.end(), INF);
            fill(prevVertex.begin(), prevVertex.end(), -1);

            priority_queue<pair<ll, int>,
                           vector<pair<ll, int>>,
                           greater<pair<ll, int>>> pq;

            dist[s] = 0;
            pq.push({0, s});

            while (!pq.empty()) {
                auto [d, u] = pq.top();
                pq.pop();

                if (d != dist[u]) continue;

                for (int i = 0; i < (int)g[u].size(); i++) {
                    const Edge &e = g[u][i];
                    if (e.cap <= 0) continue;

                    ll reduced = e.cost + pot[u] - pot[e.to];
                    ll nd = d + reduced;

                    if (nd < dist[e.to]) {
                        dist[e.to] = nd;
                        prevVertex[e.to] = u;
                        prevEdge[e.to] = i;
                        pq.push({nd, e.to});
                    }
                }
            }

            if (dist[t] == INF) break;

            for (int v = 0; v < n; v++) {
                if (dist[v] != INF) pot[v] += dist[v];
            }

            int add = need - flow;
            for (int v = t; v != s; v = prevVertex[v]) {
                const Edge &e = g[prevVertex[v]][prevEdge[v]];
                add = min(add, e.cap);
            }

            for (int v = t; v != s; v = prevVertex[v]) {
                Edge &e = g[prevVertex[v]][prevEdge[v]];
                e.cap -= add;
                g[v][e.rev].cap += add;
                cost += (ll)add * e.cost;
            }

            flow += add;
        }

        return {flow, cost};
    }
};

struct Choice {
    int edgeIndex;
    int dice;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    cin >> n >> m;

    vector<int> firstPlayer(n, -1);
    vector<int> secondPlayer(n, -1);
    vector<int> cancelValue(n, 0);
    vector<int> winValue(n, 0);

    ll constantCost = 0;

    for (int i = 0; i < n; i++) {
        vector<pair<int, int>> positive;
        vector<int> values;

        for (int j = 0; j < m; j++) {
            int x;
            cin >> x;
            if (x > 0) {
                positive.push_back({x, j});
                values.push_back(x);
            }
        }

        sort(positive.begin(), positive.end(),
             [](const pair<int, int> &a, const pair<int, int> &b) {
                 return a.first > b.first;
             });

        vector<int> remainingPlayers;
        vector<int> remainingValues;

        for (int l = 0; l < (int)positive.size();) {
            int r = l;
            while (r < (int)positive.size() &&
                   positive[r].first == positive[l].first) {
                r++;
            }

            if (r - l == 1) {
                remainingPlayers.push_back(positive[l].second);
                remainingValues.push_back(positive[l].first);
            }

            l = r;
        }

        if (!remainingPlayers.empty()) {
            firstPlayer[i] = remainingPlayers[0];
            cancelValue[i] = remainingValues[0];
        }
        if (remainingPlayers.size() >= 2) {
            secondPlayer[i] = remainingPlayers[1];
        }

        sort(values.begin(), values.end());
        values.erase(unique(values.begin(), values.end()), values.end());

        int candidate = remainingPlayers.empty() ? 1 : cancelValue[i] + 1;
        while (binary_search(values.begin(), values.end(), candidate)) {
            candidate++;
        }

        winValue[i] = candidate;
        constantCost += candidate;
    }

    const int source = 0;
    const int casinoStart = 1;
    const int playerStart = casinoStart + n;
    const int dummy = playerStart + m;
    const int sink = dummy + 1;
    const int nodeCount = sink + 1;

    auto solveForK = [&](int k, vector<int> *placement) -> ll {
        MinCostFlow flow(nodeCount);
        vector<vector<Choice>> choices(n);

        for (int i = 0; i < n; i++) {
            int casinoNode = casinoStart + i;
            flow.addEdge(source, casinoNode, 1, 0);

            if (firstPlayer[i] == -1) {
                // No existing player remains. Leaving zero dice gives no winner.
                int idx = flow.addEdge(casinoNode, dummy, 1,
                                       -(ll)winValue[i]);
                choices[i].push_back({idx, 0});
            } else {
                // Leave the existing unique maximum as the winner.
                int idx = flow.addEdge(
                    casinoNode,
                    playerStart + firstPlayer[i],
                    1,
                    -(ll)winValue[i]
                );
                choices[i].push_back({idx, 0});

                // Cancel the existing unique maximum.
                int target;
                if (secondPlayer[i] != -1) {
                    target = playerStart + secondPlayer[i];
                } else {
                    target = dummy;
                }

                idx = flow.addEdge(
                    casinoNode,
                    target,
                    1,
                    (ll)cancelValue[i] - winValue[i]
                );
                choices[i].push_back({idx, cancelValue[i]});
            }
        }

        for (int j = 0; j < m; j++) {
            flow.addEdge(playerStart + j, sink, k, 0);
        }
        flow.addEdge(dummy, sink, n, 0);

        auto result = flow.minCostFlow(source, sink, n - k);
        if (result.first != n - k) return INF;

        if (placement != nullptr) {
            placement->assign(n, 0);

            for (int i = 0; i < n; i++) {
                int casinoNode = casinoStart + i;
                int dice = winValue[i];

                for (const Choice &choice : choices[i]) {
                    if (flow.g[casinoNode][choice.edgeIndex].cap == 0) {
                        dice = choice.dice;
                        break;
                    }
                }

                (*placement)[i] = dice;
            }
        }

        return constantCost + result.second;
    };

    vector<ll> memo(n + 1, 0);
    vector<char> known(n + 1, 0);

    auto getCost = [&](int k) -> ll {
        if (!known[k]) {
            memo[k] = solveForK(k, nullptr);
            known[k] = 1;
        }
        return memo[k];
    };

    // Feasibility is monotone in k.
    int lo = 0, hi = n;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        if (getCost(mid) < INF) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }

    int firstFeasible = lo;

    // The optimum value is convex in k.
    lo = firstFeasible;
    hi = n;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        if (getCost(mid) > getCost(mid + 1)) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }

    int bestK = lo;
    vector<int> answer;
    solveForK(bestK, &answer);

    for (int i = 0; i < n; i++) {
        if (i) cout << ' ';
        cout << answer[i];
    }
    cout << '\n';

    return 0;
}

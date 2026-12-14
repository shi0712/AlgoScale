#include <bits/stdc++.h>
using namespace std;

using ll = long long;
static const ll INF = (1LL << 62);

struct MinCostFlow {
    struct Edge {
        int to, rev, cap;
        ll cost;
    };

    int n;
    vector<vector<Edge>> g;

    explicit MinCostFlow(int n) : n(n), g(n) {}

    // Returns the index of the forward edge in g[u].
    int addEdge(int u, int v, int cap, ll cost) {
        int idx = (int)g[u].size();
        Edge a{v, (int)g[v].size(), cap, cost};
        Edge b{u, idx, 0, -cost};
        g[u].push_back(a);
        g[v].push_back(b);
        return idx;
    }

    pair<int, ll> minCostMaxFlow(int s, int t, int requiredFlow) {
        int flow = 0;
        ll totalCost = 0;

        vector<ll> potential(n, 0), dist(n);
        vector<int> prevNode(n), prevEdge(n);

        while (flow < requiredFlow) {
            fill(dist.begin(), dist.end(), INF);
            fill(prevNode.begin(), prevNode.end(), -1);

            priority_queue<
                pair<ll, int>,
                vector<pair<ll, int>>,
                greater<pair<ll, int>>
            > pq;

            dist[s] = 0;
            pq.push({0, s});

            while (!pq.empty()) {
                auto [d, v] = pq.top();
                pq.pop();

                if (d != dist[v]) continue;

                for (int i = 0; i < (int)g[v].size(); ++i) {
                    const Edge &e = g[v][i];
                    if (e.cap <= 0) continue;

                    ll reducedCost = e.cost + potential[v] - potential[e.to];
                    ll nd = d + reducedCost;

                    if (nd < dist[e.to]) {
                        dist[e.to] = nd;
                        prevNode[e.to] = v;
                        prevEdge[e.to] = i;
                        pq.push({nd, e.to});
                    }
                }
            }

            if (dist[t] == INF) break;

            for (int v = 0; v < n; ++v) {
                if (dist[v] < INF) potential[v] += dist[v];
            }

            int add = requiredFlow - flow;
            for (int v = t; v != s; v = prevNode[v]) {
                add = min(add, g[prevNode[v]][prevEdge[v]].cap);
            }

            ll pathCost = 0;
            for (int v = t; v != s; v = prevNode[v]) {
                Edge &e = g[prevNode[v]][prevEdge[v]];
                pathCost += e.cost;
                e.cap -= add;
                g[v][e.rev].cap += add;
            }

            flow += add;
            totalCost += pathCost * add;
        }

        return {flow, totalCost};
    }
};

struct CasinoInfo {
    int p1 = -1;     // Player with largest unique positive count
    int p2 = -1;     // Player with second largest unique positive count
    ll c1 = 0;       // Largest unique positive count
    ll winCost;      // Minimum b needed for us to win this casino
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    cin >> n >> m;

    vector<CasinoInfo> info(n);

    for (int i = 0; i < n; ++i) {
        vector<ll> row(m);
        unordered_map<ll, int> freq;
        freq.reserve(2 * m + 10);

        for (int j = 0; j < m; ++j) {
            cin >> row[j];
            if (row[j] > 0) {
                ++freq[row[j]];
            }
        }

        ll max1 = -1, max2 = -1;
        int p1 = -1, p2 = -1;

        for (int j = 0; j < m; ++j) {
            if (row[j] <= 0) continue;
            if (freq[row[j]] != 1) continue;

            if (row[j] > max1) {
                max2 = max1;
                p2 = p1;
                max1 = row[j];
                p1 = j;
            } else if (row[j] > max2) {
                max2 = row[j];
                p2 = j;
            }
        }

        info[i].p1 = p1;
        info[i].p2 = p2;
        info[i].c1 = (p1 == -1 ? 0 : max1);

        // To win, b must be larger than all unique surviving counts,
        // and must not equal any opponent's count (otherwise we cancel).
        ll w = (p1 == -1 ? 1 : max1 + 1);
        while (freq.find(w) != freq.end()) ++w;
        info[i].winCost = w;
    }

    auto solveForK = [&](int K, vector<ll>* answer) -> ll {
        // Nodes:
        // source, casinos, opponents, us, non-us aggregation, sink
        int source = 0;
        int casinoBase = 1;
        int opponentBase = casinoBase + n;
        int usNode = opponentBase + m;
        int nonUsNode = usNode + 1;
        int sink = nonUsNode + 1;
        int totalNodes = sink + 1;

        MinCostFlow mcf(totalNodes);

        for (int i = 0; i < n; ++i) {
            mcf.addEdge(source, casinoBase + i, 1, 0);
        }

        vector<vector<int>> optionEdgeIndex(n);
        vector<vector<ll>> optionB(n);

        for (int i = 0; i < n; ++i) {
            int casinoNode = casinoBase + i;
            const CasinoInfo &ci = info[i];

            auto addOption = [&](int target, ll cost, ll bValue) {
                int idx = mcf.addEdge(casinoNode, target, 1, cost);
                optionEdgeIndex[i].push_back(idx);
                optionB[i].push_back(bValue);
            };

            if (ci.p1 != -1) {
                // b = 0: p1 wins.
                addOption(opponentBase + ci.p1, 0, 0);

                // b = c1: cancels p1; p2 wins or nobody wins.
                if (ci.p2 != -1) {
                    addOption(opponentBase + ci.p2, ci.c1, ci.c1);
                } else {
                    addOption(nonUsNode, ci.c1, ci.c1);
                }
            } else {
                // Nobody wins by default.
                addOption(nonUsNode, 0, 0);
            }

            // We win.
            addOption(usNode, ci.winCost, ci.winCost);
        }

        // Each opponent can win at most K casinos.
        for (int j = 0; j < m; ++j) {
            mcf.addEdge(opponentBase + j, nonUsNode, K, 0);
        }

        // At most n-K casinos may be won by opponents or nobody,
        // which means we win at least K casinos.
        mcf.addEdge(nonUsNode, sink, n - K, 0);
        mcf.addEdge(usNode, sink, n, 0);

        auto [flow, cost] = mcf.minCostMaxFlow(source, sink, n);
        if (flow != n) return INF;

        if (answer != nullptr) {
            answer->assign(n, 0);
            for (int i = 0; i < n; ++i) {
                int casinoNode = casinoBase + i;
                for (int t = 0; t < (int)optionEdgeIndex[i].size(); ++t) {
                    int edgeIdx = optionEdgeIndex[i][t];
                    if (mcf.g[casinoNode][edgeIdx].cap == 0) {
                        (*answer)[i] = optionB[i][t];
                        break;
                    }
                }
            }
        }

        return cost;
    };

    // It is sufficient to consider K <= floor(n/2).
    int hi = n / 2;
    vector<ll> memo(hi + 2, -1);

    auto evaluate = [&](int K) -> ll {
        if (memo[K] == -1) {
            memo[K] = solveForK(K, nullptr);
        }
        return memo[K];
    };

    // The optimal cost as a function of K is discrete convex.
    int lo = 0, right = hi;
    while (lo < right) {
        int mid = (lo + right) / 2;
        ll fMid = evaluate(mid);
        ll fNext = evaluate(mid + 1);

        if (fMid <= fNext) {
            right = mid;
        } else {
            lo = mid + 1;
        }
    }

    int bestK = lo;
    vector<ll> answer;
    solveForK(bestK, &answer);

    for (int i = 0; i < n; ++i) {
        if (i) cout << ' ';
        cout << answer[i];
    }
    cout << '\n';

    return 0;
}

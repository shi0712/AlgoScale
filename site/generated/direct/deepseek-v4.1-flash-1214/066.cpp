#include <bits/stdc++.h>
using namespace std;

struct Edge {
    int x, y, w;
};

struct LocalEdge {
    int u, v;
    int edgeId;
};

struct SccData {
    int size = 0;
    vector<LocalEdge> edges;
    vector<double> dp;
};

struct Interval {
    double l, r;
    double fl, fr;
    double lb;
};

struct IntervalCmp {
    bool operator()(const Interval& a, const Interval& b) const {
        return a.lb > b.lb;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    cin >> n >> m;

    vector<Edge> allEdges(m);
    vector<vector<int>> adj(n), radj(n);

    for (int i = 0; i < m; ++i) {
        int x, y, w;
        cin >> x >> y >> w;
        --x;
        --y;
        allEdges[i] = {x, y, w};
        adj[x].push_back(y);
        radj[y].push_back(x);
    }

    // Vertices reachable from 1.
    vector<char> fromStart(n, false);
    {
        queue<int> q;
        q.push(0);
        fromStart[0] = true;
        while (!q.empty()) {
            int v = q.front();
            q.pop();
            for (int to : adj[v]) {
                if (!fromStart[to]) {
                    fromStart[to] = true;
                    q.push(to);
                }
            }
        }
    }

    if (!fromStart[n - 1]) {
        cout << -1 << '\n';
        return 0;
    }

    // Vertices from which n is reachable.
    vector<char> toEnd(n, false);
    {
        queue<int> q;
        q.push(n - 1);
        toEnd[n - 1] = true;
        while (!q.empty()) {
            int v = q.front();
            q.pop();
            for (int to : radj[v]) {
                if (!toEnd[to]) {
                    toEnd[to] = true;
                    q.push(to);
                }
            }
        }
    }

    // Only these vertices/edges can appear in a walk from 1 to n.
    vector<char> relevant(n, false);
    for (int v = 0; v < n; ++v) {
        relevant[v] = fromStart[v] && toEnd[v];
    }

    vector<Edge> edges;
    edges.reserve(m);
    for (const Edge& e : allEdges) {
        if (relevant[e.x] && relevant[e.y]) {
            edges.push_back(e);
        }
    }

    // Build graph on relevant vertices for SCC decomposition.
    vector<vector<int>> relAdj(n), relRadj(n);
    for (const Edge& e : edges) {
        relAdj[e.x].push_back(e.y);
        relRadj[e.y].push_back(e.x);
    }

    // Kosaraju's algorithm.
    vector<char> used(n, false);
    vector<int> order;
    order.reserve(n);

    function<void(int)> dfs1 = [&](int v) {
        used[v] = true;
        for (int to : relAdj[v]) {
            if (!used[to]) dfs1(to);
        }
        order.push_back(v);
    };

    for (int v = 0; v < n; ++v) {
        if (relevant[v] && !used[v]) dfs1(v);
    }

    vector<int> comp(n, -1);
    vector<vector<int>> components;

    function<void(int, int)> dfs2 = [&](int v, int cid) {
        comp[v] = cid;
        components[cid].push_back(v);
        for (int to : relRadj[v]) {
            if (comp[to] == -1) dfs2(to, cid);
        }
    };

    reverse(order.begin(), order.end());
    for (int v : order) {
        if (comp[v] == -1) {
            int cid = (int)components.size();
            components.push_back({});
            dfs2(v, cid);
        }
    }

    // Local indices in SCCs and structures for Karp's algorithm.
    vector<int> localIndex(n, -1);
    for (int cid = 0; cid < (int)components.size(); ++cid) {
        for (int i = 0; i < (int)components[cid].size(); ++i) {
            localIndex[components[cid][i]] = i;
        }
    }

    vector<int> sccDataIndex(components.size(), -1);
    vector<SccData> sccs;

    for (int cid = 0; cid < (int)components.size(); ++cid) {
        int s = (int)components[cid].size();
        if (s >= 2) {
            SccData data;
            data.size = s;
            data.dp.assign((s + 1) * s, 0.0);
            sccDataIndex[cid] = (int)sccs.size();
            sccs.push_back(std::move(data));
        }
    }

    for (int i = 0; i < (int)edges.size(); ++i) {
        const Edge& e = edges[i];
        if (comp[e.x] == comp[e.y]) {
            int cid = comp[e.x];
            int idx = sccDataIndex[cid];
            if (idx != -1) {
                sccs[idx].edges.push_back({
                    localIndex[e.x],
                    localIndex[e.y],
                    i
                });
            }
        }
    }

    const double INF = 1e100;

    vector<double> edgeCost(edges.size());
    vector<double> dpPath(n), nextPath(n);

    // For a fixed mu, compute:
    // inf over walks 1 -> n of average (w - mu)^2.
    auto evaluate = [&](double mu) -> double {
        for (int i = 0; i < (int)edges.size(); ++i) {
            double d = (double)edges[i].w - mu;
            edgeCost[i] = d * d;
        }

        double best = INF;

        // Minimum average cost among walks of length 1..n-1 from 1 to n.
        // Every simple path has at most n-1 edges.
        fill(dpPath.begin(), dpPath.end(), INF);
        dpPath[0] = 0.0;

        for (int len = 1; len <= n - 1; ++len) {
            fill(nextPath.begin(), nextPath.end(), INF);

            for (int i = 0; i < (int)edges.size(); ++i) {
                const Edge& e = edges[i];
                if (dpPath[e.x] < INF / 2) {
                    double cand = dpPath[e.x] + edgeCost[i];
                    if (cand < nextPath[e.y]) {
                        nextPath[e.y] = cand;
                    }
                }
            }

            dpPath.swap(nextPath);

            if (dpPath[n - 1] < INF / 2) {
                best = min(best, dpPath[n - 1] / (double)len);
            }
        }

        // Minimum mean cycle in every SCC, using Karp's algorithm.
        for (SccData& scc : sccs) {
            int s = scc.size;
            vector<double>& dp = scc.dp;

            // dp[0][v] = 0 for all v.
            fill(dp.begin(), dp.begin() + s, 0.0);

            for (int k = 1; k <= s; ++k) {
                double* prev = dp.data() + (k - 1) * s;
                double* cur = dp.data() + k * s;
                fill(cur, cur + s, INF);

                for (const LocalEdge& le : scc.edges) {
                    double cand = prev[le.u] + edgeCost[le.edgeId];
                    if (cand < cur[le.v]) {
                        cur[le.v] = cand;
                    }
                }
            }

            double lambda = INF;
            double* last = dp.data() + s * s;

            for (int v = 0; v < s; ++v) {
                double mx = -INF;
                for (int k = 0; k < s; ++k) {
                    double val =
                        (last[v] - dp[k * s + v]) / (double)(s - k);
                    if (val > mx) mx = val;
                }
                if (mx < lambda) lambda = mx;
            }

            best = min(best, lambda);
        }

        if (best < 0.0) best = 0.0;
        return best;
    };

    /*
        F(mu) = inf over walks of average (w - mu)^2
              = mu^2 + h(mu),
        where h(mu) is a pointwise minimum of affine functions, hence concave.

        For an interval [l, r], h(mu) is at least its chord between l and r.
        Therefore F(mu) is bounded below by a convex quadratic, whose minimum
        on [l, r] gives a lower bound for branch-and-bound.
    */

    auto getLowerBound = [](double l, double r,
                            double fl, double fr) -> double {
        double hl = fl - l * l;
        double hr = fr - r * r;
        double slope = (hr - hl) / (r - l);

        double x0 = -0.5 * slope;
        if (x0 < l) x0 = l;
        if (x0 > r) x0 = r;

        double val = x0 * x0 + hl + slope * (x0 - l);
        if (val < 0.0) val = 0.0;
        return val;
    };

    double f0 = evaluate(0.0);
    double f20 = evaluate(20.0);
    double answer = min(f0, f20);

    priority_queue<Interval, vector<Interval>, IntervalCmp> pq;

    auto pushInterval = [&](double l, double r,
                            double fl, double fr) {
        if (r - l < 1e-14) return;

        double lb = getLowerBound(l, r, fl, fr);
        double eps = 1e-10 * max(1.0, answer);

        if (lb < answer - eps) {
            pq.push({l, r, fl, fr, lb});
        }
    };

    pushInterval(0.0, 20.0, f0, f20);

    while (!pq.empty()) {
        if (answer <= 1e-10) break;

        Interval cur = pq.top();

        double eps = 1e-10 * max(1.0, answer);
        if (cur.lb >= answer - eps) break;

        pq.pop();

        double width = cur.r - cur.l;
        if (width < 1e-13) continue;

        // The minimization point of the relaxed quadratic.
        double hl = cur.fl - cur.l * cur.l;
        double hr = cur.fr - cur.r * cur.r;
        double slope = (hr - hl) / width;
        double x0 = -0.5 * slope;
        x0 = max(cur.l, min(cur.r, x0));

        double mid;
        if (x0 > cur.l + 0.2 * width && x0 < cur.r - 0.2 * width) {
            mid = x0;
        } else {
            mid = 0.5 * (cur.l + cur.r);
        }

        double fm = evaluate(mid);
        if (fm < answer) answer = fm;

        pushInterval(cur.l, mid, cur.fl, fm);
        pushInterval(mid, cur.r, fm, cur.fr);
    }

    if (answer < 0.0) answer = 0.0;

    cout << fixed << setprecision(15) << answer << '\n';
    return 0;
}

#include <bits/stdc++.h>
using namespace std;

using i128 = __int128_t;

const i128 INF = ((i128)1 << 120);
const i128 BIG = (i128)1000000000000000000LL;

struct Edge {
    int u, v;
    long long w, w2;
};

struct Point {
    long long s, q, l;
};

struct Linear {
    i128 a, b;
};

static i128 abs128(i128 x) {
    return x < 0 ? -x : x;
}

static i128 gcd128(i128 a, i128 b) {
    a = abs128(a);
    b = abs128(b);
    while (b != 0) {
        i128 t = a % b;
        a = b;
        b = t;
    }
    return a;
}

static Point normalizePoint(Point p) {
    long long g = std::gcd(std::gcd(std::llabs(p.s), std::llabs(p.q)), p.l);
    p.s /= g;
    p.q /= g;
    p.l /= g;
    return p;
}

static int cmpX(const Point& a, const Point& b) {
    i128 lhs = (i128)a.s * b.l;
    i128 rhs = (i128)b.s * a.l;
    if (lhs < rhs) return -1;
    if (lhs > rhs) return 1;
    return 0;
}

static int cmpY(const Point& a, const Point& b) {
    i128 lhs = (i128)a.q * b.l;
    i128 rhs = (i128)b.q * a.l;
    if (lhs < rhs) return -1;
    if (lhs > rhs) return 1;
    return 0;
}

static bool samePoint(const Point& a, const Point& b) {
    return cmpX(a, b) == 0 && cmpY(a, b) == 0;
}

static bool fracLess(i128 n1, i128 d1, i128 n2, i128 d2) {
    return n1 * d2 < n2 * d1;
}

struct Solver {
    int r = 0;
    int start = -1, target = -1;
    vector<Edge> edges;
    vector<Point> seen;
    set<array<long long, 3>> seenSet;

    static i128 edgeCost(const Linear& L, const Edge& e) {
        return L.a * e.w2 + L.b * e.w;
    }

    static bool better(const Point& p, const Point& q, const Linear& L) {
        i128 lhs = (L.a * p.q + L.b * p.s) * q.l;
        i128 rhs = (L.a * q.q + L.b * q.s) * p.l;
        if (lhs != rhs) return lhs < rhs;

        int cy = cmpY(p, q);
        if (cy != 0) return cy < 0;

        int cx = cmpX(p, q);
        if (cx != 0) return cx < 0;

        return p.l < q.l;
    }

    void addPoint(Point p) {
        p = normalizePoint(p);
        array<long long, 3> key{p.s, p.q, p.l};
        if (seenSet.insert(key).second) {
            seen.push_back(p);
        }
    }

    bool pathOracle(const Linear& L, Point& answer) {
        int K = r;

        vector<vector<i128>> dp(K + 1, vector<i128>(r, INF));
        vector<vector<long long>> sumW(K + 1, vector<long long>(r, 0));
        vector<vector<long long>> sumQ(K + 1, vector<long long>(r, 0));

        dp[0][start] = 0;

        for (int k = 1; k <= K; ++k) {
            for (const Edge& e : edges) {
                if (dp[k - 1][e.u] == INF) continue;

                i128 cand = dp[k - 1][e.u] + edgeCost(L, e);
                long long ns = sumW[k - 1][e.u] + e.w;
                long long nq = sumQ[k - 1][e.u] + e.w2;

                bool take = cand < dp[k][e.v];
                if (cand == dp[k][e.v]) {
                    if (nq < sumQ[k][e.v] ||
                        (nq == sumQ[k][e.v] && ns < sumW[k][e.v])) {
                        take = true;
                    }
                }

                if (take) {
                    dp[k][e.v] = cand;
                    sumW[k][e.v] = ns;
                    sumQ[k][e.v] = nq;
                }
            }
        }

        bool have = false;
        for (int k = 1; k <= K; ++k) {
            if (dp[k][target] == INF) continue;
            Point p = normalizePoint({sumW[k][target], sumQ[k][target], k});
            if (!have || better(p, answer, L)) {
                answer = p;
                have = true;
            }
        }
        return have;
    }

    bool cycleOracle(const Linear& L, Point& answer) {
        struct AugEdge {
            int u, v;
            i128 cost;
            int id;
        };

        vector<AugEdge> ae;
        ae.reserve(edges.size() + r + 1);

        for (int i = 0; i < (int)edges.size(); ++i) {
            ae.push_back({edges[i].u, edges[i].v, edgeCost(L, edges[i]), i});
        }

        int source = r;
        for (int v = 0; v < r; ++v) {
            ae.push_back({source, v, 0, -1});
        }
        ae.push_back({source, source, BIG, -1});

        int V = r + 1;
        int K = V;

        vector<vector<i128>> d(K + 1, vector<i128>(V, INF));
        d[0][source] = 0;

        for (int k = 1; k <= K; ++k) {
            for (const AugEdge& e : ae) {
                if (d[k - 1][e.u] == INF) continue;
                i128 cand = d[k - 1][e.u] + e.cost;
                if (cand < d[k][e.v]) d[k][e.v] = cand;
            }
        }

        bool haveBest = false;
        i128 bestNum = 0, bestDen = 1;

        for (int v = 0; v < V; ++v) {
            if (d[K][v] == INF) continue;

            bool haveMax = false;
            i128 maxNum = 0, maxDen = 1;

            for (int k = 0; k < K; ++k) {
                if (d[k][v] == INF) continue;

                i128 num = d[K][v] - d[k][v];
                i128 den = K - k;

                if (!haveMax || fracLess(maxNum, maxDen, num, den)) {
                    maxNum = num;
                    maxDen = den;
                    haveMax = true;
                }
            }

            if (haveMax &&
                (!haveBest || fracLess(maxNum, maxDen, bestNum, bestDen))) {
                bestNum = maxNum;
                bestDen = maxDen;
                haveBest = true;
            }
        }

        if (!haveBest) return false;

        i128 g = gcd128(bestNum, bestDen);
        bestNum /= g;
        bestDen /= g;

        vector<i128> reduced(ae.size());
        for (int i = 0; i < (int)ae.size(); ++i) {
            reduced[i] = ae[i].cost * bestDen - bestNum;
        }

        vector<i128> dist(V, INF);
        dist[source] = 0;

        for (int it = 0; it < V - 1; ++it) {
            bool changed = false;
            for (int i = 0; i < (int)ae.size(); ++i) {
                if (dist[ae[i].u] == INF) continue;
                i128 cand = dist[ae[i].u] + reduced[i];
                if (cand < dist[ae[i].v]) {
                    dist[ae[i].v] = cand;
                    changed = true;
                }
            }
            if (!changed) break;
        }

        vector<vector<int>> tight(V);
        for (int i = 0; i < (int)ae.size(); ++i) {
            if (ae[i].id < 0) continue;
            if (dist[ae[i].u] == INF) continue;
            if (dist[ae[i].u] + reduced[i] == dist[ae[i].v]) {
                tight[ae[i].u].push_back(i);
            }
        }

        vector<int> color(V, 0), position(V, -1);
        vector<int> vertexStack, edgeStack, cycleEdges;

        function<bool(int)> dfs = [&](int v) {
            color[v] = 1;
            position[v] = (int)vertexStack.size();
            vertexStack.push_back(v);

            for (int id : tight[v]) {
                int to = ae[id].v;
                if (color[to] == 0) {
                    edgeStack.push_back(id);
                    if (dfs(to)) return true;
                    edgeStack.pop_back();
                } else if (color[to] == 1) {
                    int first = position[to];
                    for (int i = first; i < (int)edgeStack.size(); ++i) {
                        cycleEdges.push_back(edgeStack[i]);
                    }
                    cycleEdges.push_back(id);
                    return true;
                }
            }

            color[v] = 2;
            position[v] = -1;
            vertexStack.pop_back();
            return false;
        };

        for (int v = 0; v < r; ++v) {
            if (color[v] == 0 && dfs(v)) break;
        }

        if (cycleEdges.empty()) {
            vector<i128> dd(V, INF);
            vector<int> predVertex(V, -1), predEdge(V, -1);
            dd[source] = 0;

            int last = -1;
            for (int it = 0; it < V; ++it) {
                last = -1;
                for (int i = 0; i < (int)ae.size(); ++i) {
                    if (dd[ae[i].u] == INF) continue;
                    i128 cand = dd[ae[i].u] + reduced[i];
                    if (cand < dd[ae[i].v]) {
                        dd[ae[i].v] = cand;
                        predVertex[ae[i].v] = ae[i].u;
                        predEdge[ae[i].v] = i;
                        last = ae[i].v;
                    }
                }
                if (last == -1) break;
            }

            if (last == -1) return false;

            int x = last;
            for (int i = 0; i < V; ++i) x = predVertex[x];

            int y = x;
            do {
                cycleEdges.push_back(predEdge[y]);
                y = predVertex[y];
            } while (y != x);
        }

        long long s = 0, q = 0;
        for (int id : cycleEdges) {
            if (ae[id].id < 0) return false;
            s += edges[ae[id].id].w;
            q += edges[ae[id].id].w2;
        }

        answer = normalizePoint({s, q, (long long)cycleEdges.size()});
        return true;
    }

    Point oracle(const Linear& L) {
        Point best;
        bool have = pathOracle(L, best);

        Point cyc;
        if (cycleOracle(L, cyc)) {
            if (!have || better(cyc, best, L)) {
                best = cyc;
                have = true;
            }
        }

        if (!have) {
            // The graph has already been checked to contain an s-t path.
            best = {0, 0, 1};
        }

        addPoint(best);
        return best;
    }

    void buildHull(Point left, Point right) {
        for (int guard = 0; guard < 200000; ++guard) {
            if (cmpX(left, right) >= 0) return;

            i128 dx = (i128)right.s * left.l - (i128)left.s * right.l;
            i128 dy = (i128)right.q * left.l - (i128)left.q * right.l;

            Point mid = oracle({dx, -dy});

            i128 valueMid = dx * mid.q - dy * mid.s;
            i128 valueLeft = dx * left.q - dy * left.s;

            bool below = valueMid * left.l < valueLeft * mid.l;
            if (!below) return;

            int cl = cmpX(mid, left);
            int cr = cmpX(mid, right);

            if (cl < 0 || (cl == 0 && cmpY(mid, left) < 0)) {
                left = mid;
                continue;
            }
            if (cr > 0 || (cr == 0 && cmpY(mid, right) < 0)) {
                right = mid;
                continue;
            }
            if (cl == 0 || cr == 0) return;

            buildHull(left, mid);
            buildHull(mid, right);
            return;
        }
    }

    long double solve() {
        const i128 M = (i128)1000000000;

        Point left = oracle({(i128)1, M});
        Point right = oracle({(i128)1, -M});

        if (cmpX(left, right) > 0) swap(left, right);
        buildHull(left, right);

        long double answer = (long double)INF;
        for (const Point& p : seen) {
            long double numerator =
                (long double)p.q * p.l - (long double)p.s * p.s;
            long double denominator = (long double)p.l * p.l;
            answer = min(answer, numerator / denominator);
        }
        return answer;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    cin >> n >> m;

    vector<Edge> inputEdges(m);
    vector<vector<int>> graph(n), reverseGraph(n);

    for (int i = 0; i < m; ++i) {
        int x, y;
        long long w;
        cin >> x >> y >> w;
        --x;
        --y;
        inputEdges[i] = {x, y, w, w * w};
        graph[x].push_back(y);
        reverseGraph[y].push_back(x);
    }

    vector<char> fromStart(n, false), toTarget(n, false);

    function<void(int, const vector<vector<int>>&, vector<char>&)> dfsReach =
        [&](int v, const vector<vector<int>>& g, vector<char>& mark) {
            mark[v] = true;
            for (int to : g[v]) {
                if (!mark[to]) dfsReach(to, g, mark);
            }
        };

    dfsReach(0, graph, fromStart);
    dfsReach(n - 1, reverseGraph, toTarget);

    if (!fromStart[n - 1]) {
        cout << -1 << '\n';
        return 0;
    }

    vector<int> id(n, -1), vertices;
    for (int v = 0; v < n; ++v) {
        if (fromStart[v] && toTarget[v]) {
            id[v] = (int)vertices.size();
            vertices.push_back(v);
        }
    }

    Solver solver;
    solver.r = (int)vertices.size();
    solver.start = id[0];
    solver.target = id[n - 1];

    for (const Edge& e : inputEdges) {
        if (id[e.u] != -1 && id[e.v] != -1) {
            solver.edges.push_back({id[e.u], id[e.v], e.w, e.w2});
        }
    }

    long double answer = solver.solve();

    cout << fixed << setprecision(18) << (long double)answer << '\n';
    return 0;
}

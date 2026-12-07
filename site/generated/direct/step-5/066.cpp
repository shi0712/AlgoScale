#include <bits/stdc++.h>
using namespace std;

using ll = long long;
using i128 = __int128_t;

struct Edge {
    int u, v, w;
};

struct Rat {
    ll num, den;
};

struct Line {
    int len;
    int S;
    int Q;
};

struct LocalEdge {
    int u, v;
    int ei;
};

struct Component {
    vector<int> vertices;
    vector<LocalEdge> edges;
};

int n, m;
vector<Edge> edges;
vector<int> relevantEdges;
vector<Component> components;

const ll INF = (1LL << 62);

Rat makeRat(ll num, ll den) {
    if (den < 0) {
        num = -num;
        den = -den;
    }
    ll g = std::gcd(num < 0 ? -num : num, den);
    return {num / g, den / g};
}

bool ratEq(const Rat& a, const Rat& b) {
    return a.num * b.den == b.num * a.den;
}

bool fracLess(ll n1, ll d1, ll n2, ll d2) {
    return (i128)n1 * d2 < (i128)n2 * d1;
}

bool fracGreater(ll n1, ll d1, ll n2, ll d2) {
    return (i128)n1 * d2 > (i128)n2 * d1;
}

// Compares Q/len - 2*t*S/len for two lines.
bool lineLessAt(const Line& A, const Line& B, const Rat& t) {
    i128 lhs = (i128)t.den * A.Q - 2 * (i128)t.num * A.S;
    i128 rhs = (i128)t.den * B.Q - 2 * (i128)t.num * B.S;
    return lhs * B.len < rhs * A.len;
}

bool sameLine(const Line& A, const Line& B) {
    return (ll)A.S * B.len == (ll)B.S * A.len &&
           (ll)A.Q * B.len == (ll)B.Q * A.len;
}

Line lineFromEdges(const vector<int>& walkEdges) {
    Line res{0, 0, 0};
    res.len = (int)walkEdges.size();
    for (int ei : walkEdges) {
        res.S += edges[ei].w;
        res.Q += edges[ei].w * edges[ei].w;
    }
    return res;
}

// Among walks 1 -> n of length at most n-1, finds one minimizing
// the average of (w-t)^2.
optional<Line> pathOracle(const Rat& t, const vector<ll>& cost) {
    vector<vector<ll>> dp(n, vector<ll>(n, INF));
    vector<vector<int>> pred(n, vector<int>(n, -1));

    dp[0][0] = 0;

    ll bestNum = 0;
    int bestDen = 1;
    int bestK = -1;
    bool foundZero = false;

    for (int k = 1; k < n && !foundZero; ++k) {
        for (int ei : relevantEdges) {
            const auto& e = edges[ei];
            int u = e.u - 1;
            int v = e.v - 1;

            if (dp[k - 1][u] == INF) continue;

            ll val = dp[k - 1][u] + cost[ei];
            if (val < dp[k][v]) {
                dp[k][v] = val;
                pred[k][v] = ei;
            }
        }

        if (dp[k][n - 1] != INF) {
            ll num = dp[k][n - 1];
            int den = k;

            if (bestK == -1 || fracLess(num, den, bestNum, bestDen)) {
                bestNum = num;
                bestDen = den;
                bestK = k;
            }

            if (num == 0) foundZero = true;
        }
    }

    if (bestK == -1) return nullopt;

    vector<int> walkEdges;
    int v = n - 1;

    for (int k = bestK; k >= 1; --k) {
        int ei = pred[k][v];
        if (ei == -1) return nullopt;
        walkEdges.push_back(ei);
        v = edges[ei].u - 1;
    }

    if (v != 0) return nullopt;

    reverse(walkEdges.begin(), walkEdges.end());
    return lineFromEdges(walkEdges);
}

// Finds a cycle minimizing the average of (w-t)^2.
optional<Line> cycleOracle(const Rat& t, const vector<ll>& cost) {
    if (components.empty()) return nullopt;

    bool have = false;
    ll bestNum = 0;
    int bestDen = 1;
    int bestComp = -1;

    for (int ci = 0; ci < (int)components.size(); ++ci) {
        const auto& C = components[ci];
        int sz = (int)C.vertices.size();

        vector<vector<ll>> dp(sz + 1, vector<ll>(sz, INF));
        for (int v = 0; v < sz; ++v) dp[0][v] = 0;

        for (int k = 1; k <= sz; ++k) {
            for (const auto& e : C.edges) {
                if (dp[k - 1][e.u] == INF) continue;
                ll val = dp[k - 1][e.u] + cost[e.ei];
                if (val < dp[k][e.v]) {
                    dp[k][e.v] = val;
                }
            }
        }

        // Karp's minimum-mean-cycle formula.
        for (int v = 0; v < sz; ++v) {
            if (dp[sz][v] == INF) continue;

            bool first = true;
            ll mxNum = 0;
            int mxDen = 1;

            for (int k = 0; k < sz; ++k) {
                if (dp[k][v] == INF) continue;

                ll num = dp[sz][v] - dp[k][v];
                int den = sz - k;

                if (first || fracGreater(num, den, mxNum, mxDen)) {
                    first = false;
                    mxNum = num;
                    mxDen = den;
                }
            }

            if (first) continue;

            if (!have || fracLess(mxNum, mxDen, bestNum, bestDen)) {
                have = true;
                bestNum = mxNum;
                bestDen = mxDen;
                bestComp = ci;
            }
        }
    }

    if (!have) return nullopt;

    const auto& C = components[bestComp];
    int sz = (int)C.vertices.size();

    // Reduced costs are nonnegative, and every minimum-mean cycle
    // consists entirely of tight edges.
    vector<ll> h(sz, 0);
    for (int iter = 0; iter < sz; ++iter) {
        bool changed = false;
        for (const auto& e : C.edges) {
            ll reduced = (ll)bestDen * cost[e.ei] - bestNum;
            if (h[e.v] > h[e.u] + reduced) {
                h[e.v] = h[e.u] + reduced;
                changed = true;
            }
        }
        if (!changed) break;
    }

    vector<vector<int>> tight(sz);
    for (int idx = 0; idx < (int)C.edges.size(); ++idx) {
        const auto& e = C.edges[idx];
        ll reduced = (ll)bestDen * cost[e.ei] - bestNum;
        if (h[e.v] == h[e.u] + reduced) {
            tight[e.u].push_back(idx);
        }
    }

    vector<int> color(sz, 0);
    vector<int> parentVertex(sz, -1);
    vector<int> parentEdge(sz, -1);
    vector<int> foundCycle;

    function<bool(int)> dfs = [&](int u) -> bool {
        color[u] = 1;

        for (int idx : tight[u]) {
            const auto& e = C.edges[idx];
            int v = e.v;

            if (color[v] == 0) {
                parentVertex[v] = u;
                parentEdge[v] = e.ei;
                if (dfs(v)) return true;
            } else if (color[v] == 1) {
                vector<int> cyc;
                cyc.push_back(e.ei);

                int cur = u;
                while (cur != v && parentEdge[cur] != -1) {
                    cyc.push_back(parentEdge[cur]);
                    cur = parentVertex[cur];
                }

                if (cur == v) {
                    ll sum = 0;
                    for (int ei : cyc) sum += cost[ei];

                    if ((i128)sum * bestDen ==
                        (i128)bestNum * (ll)cyc.size()) {
                        foundCycle = move(cyc);
                        return true;
                    }
                }
            }
        }

        color[u] = 2;
        return false;
    };

    for (int v = 0; v < sz; ++v) {
        if (color[v] == 0 && dfs(v)) break;
    }

    if (foundCycle.empty()) return nullopt;
    return lineFromEdges(foundCycle);
}

optional<Line> oracle(const Rat& t) {
    vector<ll> cost(m);
    for (int i = 0; i < m; ++i) {
        ll a = t.num;
        ll b = t.den;
        ll x = b * edges[i].w - a;
        cost[i] = x * x;
    }

    auto p = pathOracle(t, cost);

    if (p) {
        i128 sum = (i128)t.den * t.den * p->Q
                 - 2 * (i128)t.num * t.den * p->S
                 + (i128)t.num * t.num * p->len;
        if (sum == 0) return p;
    }

    auto c = cycleOracle(t, cost);

    if (!p) return c;
    if (!c) return p;
    if (lineLessAt(*p, *c, t)) return p;
    return c;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n >> m;
    edges.resize(m);

    vector<vector<int>> adj(n + 1), radj(n + 1);

    for (int i = 0; i < m; ++i) {
        int x, y, w;
        cin >> x >> y >> w;
        edges[i] = {x, y, w};
        adj[x].push_back(y);
        radj[y].push_back(x);
    }

    vector<char> from1(n + 1, false), toN(n + 1, false);
    queue<int> q;

    from1[1] = true;
    q.push(1);
    while (!q.empty()) {
        int v = q.front();
        q.pop();
        for (int u : adj[v]) {
            if (!from1[u]) {
                from1[u] = true;
                q.push(u);
            }
        }
    }

    toN[n] = true;
    q.push(n);
    while (!q.empty()) {
        int v = q.front();
        q.pop();
        for (int u : radj[v]) {
            if (!toN[u]) {
                toN[u] = true;
                q.push(u);
            }
        }
    }

    if (!from1[n]) {
        cout << -1 << '\n';
        return 0;
    }

    vector<char> relevant(n + 1, false);
    for (int v = 1; v <= n; ++v) {
        relevant[v] = from1[v] && toN[v];
    }

    for (int i = 0; i < m; ++i) {
        if (relevant[edges[i].u] && relevant[edges[i].v]) {
            relevantEdges.push_back(i);
        }
    }

    // Tarjan SCC on the relevant subgraph.
    vector<int> disc(n + 1, 0), low(n + 1, 0), compId(n + 1, -1);
    vector<char> inStack(n + 1, false);
    vector<int> st;
    int timer = 0, compCount = 0;

    function<void(int)> tarjan = [&](int v) {
        disc[v] = low[v] = ++timer;
        st.push_back(v);
        inStack[v] = true;

        for (int u : adj[v]) {
            if (!relevant[u]) continue;
            if (disc[u] == 0) {
                tarjan(u);
                low[v] = min(low[v], low[u]);
            } else if (inStack[u]) {
                low[v] = min(low[v], disc[u]);
            }
        }

        if (low[v] == disc[v]) {
            while (true) {
                int u = st.back();
                st.pop_back();
                inStack[u] = false;
                compId[u] = compCount;
                if (u == v) break;
            }
            ++compCount;
        }
    };

    for (int v = 1; v <= n; ++v) {
        if (relevant[v] && disc[v] == 0) tarjan(v);
    }

    vector<vector<int>> groups(compCount);
    for (int v = 1; v <= n; ++v) {
        if (relevant[v]) groups[compId[v]].push_back(v);
    }

    for (int id = 0; id < compCount; ++id) {
        if (groups[id].size() <= 1) continue;

        Component C;
        C.vertices = groups[id];

        vector<int> loc(n + 1, -1);
        for (int i = 0; i < (int)C.vertices.size(); ++i) {
            loc[C.vertices[i]] = i;
        }

        for (int ei : relevantEdges) {
            int u = edges[ei].u;
            int v = edges[ei].v;
            if (compId[u] == id && compId[v] == id) {
                C.edges.push_back({loc[u], loc[v], ei});
            }
        }

        if (!C.edges.empty()) components.push_back(move(C));
    }

    long double best = numeric_limits<long double>::infinity();

    auto consider = [&](const Line& L) {
        ll numerator = (ll)L.len * L.Q - (ll)L.S * L.S;
        long double value =
            (long double)numerator / ((long double)L.len * L.len);
        if (value < best) best = value;
    };

    Rat left{0, 1}, right{20, 1};
    auto L = oracle(left);
    auto R = oracle(right);

    if (!L || !R) {
        cout << -1 << '\n';
        return 0;
    }

    consider(*L);
    consider(*R);

    struct Item {
        Rat a, b;
        Line A, B;
    };

    vector<Item> stackItems;
    if (best > 0 && !sameLine(*L, *R)) {
        stackItems.push_back({left, right, *L, *R});
    }

    while (!stackItems.empty() && best > 0) {
        Item cur = stackItems.back();
        stackItems.pop_back();

        if (sameLine(cur.A, cur.B)) continue;

        ll num = (ll)cur.A.Q * cur.B.len -
                 (ll)cur.B.Q * cur.A.len;
        ll den = 2LL * ((ll)cur.A.S * cur.B.len -
                        (ll)cur.B.S * cur.A.len);

        if (den == 0) continue;

        Rat x = makeRat(num, den);

        if (fracLess(x.num, x.den, cur.a.num, cur.a.den) ||
            fracGreater(x.num, x.den, cur.b.num, cur.b.den)) {
            continue;
        }

        if (ratEq(x, cur.a) || ratEq(x, cur.b)) continue;

        auto M = oracle(x);
        if (!M) continue;

        consider(*M);
        if (best == 0) break;

        // If M is not strictly below A at the intersection,
        // A and B are adjacent on the lower envelope.
        if (!lineLessAt(*M, cur.A, x)) continue;

        stackItems.push_back({cur.a, x, cur.A, *M});
        stackItems.push_back({x, cur.b, *M, cur.B});
    }

    cout << fixed << setprecision(15) << best << '\n';
    return 0;
}

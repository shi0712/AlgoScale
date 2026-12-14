#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

static int n;
static int64 oracleQuery(int l, int r) {
    printf("? %d %d\n", l, r);
    fflush(stdout);
    long long x;
    if (scanf("%lld", &x) != 1) exit(0);
    if (x == -1) exit(0);
    return x;
}

struct WeightedDSU {
    vector<int> parent, sz;
    vector<int64> diff; // D[x] - D[parent[x]]

    explicit WeightedDSU(int n = 0) {
        init(n);
    }

    void init(int n) {
        parent.resize(n);
        sz.assign(n, 1);
        diff.assign(n, 0);
        iota(parent.begin(), parent.end(), 0);
    }

    int find(int x) {
        if (parent[x] == x) return x;
        int p = parent[x];
        int r = find(p);
        diff[x] += diff[p];
        parent[x] = r;
        return r;
    }

    int64 potential(int x) {
        find(x);
        return diff[x]; // D[x] - D[root]
    }

    // Enforce D[v] - D[u] = w.
    bool unite(int u, int v, int64 w) {
        int ru = find(u);
        int64 du = diff[u];
        int rv = find(v);
        int64 dv = diff[v];

        if (ru == rv) {
            return (dv - du == w);
        }

        // X_rv - X_ru = w + du - dv, where X_r means D[root].
        int64 rvMinusRu = w + du - dv;

        if (sz[ru] >= sz[rv]) {
            parent[rv] = ru;
            diff[rv] = rvMinusRu;
            sz[ru] += sz[rv];
        } else {
            parent[ru] = rv;
            diff[ru] = -rvMinusRu;
            sz[rv] += sz[ru];
        }
        return true;
    }

    bool same(int u, int v) {
        return find(u) == find(v);
    }

    // Requires same root. Returns D[v] - D[u].
    int64 difference(int u, int v) {
        find(u);
        find(v);
        return diff[v] - diff[u];
    }
};

struct BIT2DMax {
    int n;
    vector<int64> bit;

    explicit BIT2DMax(int n_ = 0) : n(n_) {
        bit.assign((n + 1) * (n + 1), 0);
    }

    inline int idx(int x, int y) const {
        return x * (n + 1) + y;
    }

    void update(int x, int y, int64 val) {
        if (val <= 0) return;
        for (int i = x; i <= n; i += i & -i) {
            for (int j = y; j <= n; j += j & -j) {
                int id = idx(i, j);
                if (bit[id] < val) bit[id] = val;
            }
        }
    }

    int64 query(int x, int y) const {
        int64 res = 0;
        for (int i = x; i > 0; i -= i & -i) {
            for (int j = y; j > 0; j -= j & -j) {
                res = max(res, bit[idx(i, j)]);
            }
        }
        return res;
    }
};

struct Constraint {
    int u, v;
    int64 w; // D[v] - D[u] >= w
};

int main() {
    if (scanf("%d", &n) != 1) return 0;

    vector<int64> answer(n + 1, 0);

    int64 whole = oracleQuery(1, n);
    if (whole == 0) {
        printf("!");
        for (int i = 1; i <= n; ++i) printf(" 0");
        printf("\n");
        fflush(stdout);
        return 0;
    }

    vector<int> positivePos;
    vector<int64> p;

    const int SUB = 32;
    const int SUPER = 512;

    for (int superL = 1; superL <= n; superL += SUPER) {
        int superR = min(n, superL + SUPER - 1);
        if (oracleQuery(superL, superR) == 0) continue;

        for (int subL = superL; subL <= superR; subL += SUB) {
            int subR = min(superR, subL + SUB - 1);
            if (oracleQuery(subL, subR) == 0) continue;

            for (int i = subL; i <= subR; ++i) {
                int64 val = oracleQuery(i, i);
                if (val > 0) {
                    positivePos.push_back(i);
                    p.push_back(val);
                }
            }
        }
    }

    int m = (int)p.size();

    if (m == 0) {
        printf("!");
        for (int i = 1; i <= n; ++i) printf(" 0");
        printf("\n");
        fflush(stdout);
        return 0;
    }

    for (int i = 0; i < m; ++i) {
        answer[positivePos[i]] = p[i];
    }

    if (m == 1) {
        printf("!");
        for (int i = 1; i <= n; ++i) printf(" %lld", answer[i]);
        printf("\n");
        fflush(stdout);
        return 0;
    }

    // Prefix node D[k] = sum of the first k gap costs, k = 0..m-1.
    WeightedDSU dsu(m);

    // F[l][r] for intervals of positive elements, flattened.
    vector<int64> F((size_t)m * m, 0);
    auto atF = [&](int l, int r) -> int64& {
        return F[(size_t)l * m + r];
    };

    for (int i = 0; i < m; ++i) atF(i, i) = p[i];

    // low[i] is a componentwise lower bound for the original gap cost
    // between positive i and i+1.
    vector<int64> low(max(0, m - 1), 0);

    vector<Constraint> constraints;
    constraints.reserve((size_t)m * (m - 1) / 2);

    // Adjacent positive pairs.
    for (int i = 0; i + 1 < m; ++i) {
        int64 Q = oracleQuery(positivePos[i], positivePos[i + 1]);
        int64 base = max(p[i], p[i + 1]);
        int64 lower = p[i] + p[i + 1] - Q;
        if (lower < 0) lower = 0;
        low[i] = lower;
        atF(i, i + 1) = Q;

        if (Q > base) {
            // The whole pair is the unique kind of subarray attaining Q,
            // so the gap cost is exact.
            dsu.unite(i, i + 1, lower);
        }
    }

    // Prefix sums of positive values and pair lower bounds.
    vector<int64> prefP(m + 1, 0);
    for (int i = 0; i < m; ++i) prefP[i + 1] = prefP[i] + p[i];

    vector<int64> prefLow(m, 0);
    for (int i = 0; i < m - 1; ++i) {
        prefLow[i + 1] = prefLow[i] + low[i];
    }

    BIT2DMax bit(m + 2);

    auto addConstraint = [&](int u, int v, int64 w) {
        constraints.push_back({u, v, w});
        int64 pairBound = prefLow[v] - prefLow[u];
        int64 bonus = w - pairBound;
        if (bonus > 0) {
            // Transformed coordinates:
            // contained query wants u' >= u and v' <= v.
            int x = m - u;
            int y = v + 1;
            bit.update(x, y, bonus);
        }
    };

    // Process compressed intervals by increasing length.
    for (int len = 3; len <= m; ++len) {
        for (int l = 0; l + len <= m; ++l) {
            int r = l + len - 1;

            int64 base = max(atF(l + 1, r), atF(l, r - 1));
            int64 psum = prefP[r + 1] - prefP[l];

            if (dsu.same(l, r)) {
                int64 knownGapSum = dsu.difference(l, r);
                int64 direct = psum - knownGapSum;
                atF(l, r) = max(base, direct);
                continue;
            }

            int64 pairBound = prefLow[r] - prefLow[l];

            // Best extra lower bound coming from one already discovered
            // constraint wholly contained in [l, r].
            int xLimit = m - l;
            int yLimit = r + 1;
            int64 bonus = bit.query(xLimit, yLimit);

            int64 minGapSum = pairBound + bonus;
            int64 directUpper = psum - minGapSum;

            if (directUpper <= base) {
                atF(l, r) = base;
                continue;
            }

            int64 Q = oracleQuery(positivePos[l], positivePos[r]);
            atF(l, r) = max(base, Q);

            int64 lower = psum - Q;
            addConstraint(l, r, lower);

            if (Q > base) {
                // Any optimum above both neighbors must use both endpoints,
                // hence the whole interval sum is exactly Q.
                dsu.unite(l, r, lower);
            }
        }
    }

    // Contract equality constraints and build the difference-constraint graph.
    vector<int> rootId(m, -1);
    int comps = 0;
    for (int i = 0; i < m; ++i) {
        int r = dsu.find(i);
        if (rootId[r] == -1) rootId[r] = comps++;
    }

    vector<int64> pot(m);
    vector<int> comp(m);
    for (int i = 0; i < m; ++i) {
        int r = dsu.find(i);
        comp[i] = rootId[r];
        pot[i] = dsu.diff[i]; // D[i] - D[root]
    }

    struct Edge {
        int to;
        int64 w;
    };
    vector<vector<Edge>> graph(comps);

    auto addEdgeNode = [&](int u, int v, int64 w) {
        int cu = comp[u];
        int cv = comp[v];
        int64 cw = w + pot[u] - pot[v];
        if (cu == cv) return; // Consistency is guaranteed by feasibility.
        graph[cu].push_back({cv, cw});
    };

    // Adjacent pair lower bounds and nonnegativity.
    for (int i = 0; i + 1 < m; ++i) {
        addEdgeNode(i, i + 1, low[i]);
    }

    for (const auto& c : constraints) {
        addEdgeNode(c.u, c.v, c.w);
    }

    // Longest paths in a graph with no positive cycle.
    vector<int64> dist(comps, 0);
    vector<int> inQueue(comps, 0);
    vector<int> relaxCount(comps, 0);
    deque<int> dq;

    for (int i = 0; i < comps; ++i) {
        dq.push_back(i);
        inQueue[i] = 1;
    }

    while (!dq.empty()) {
        int u = dq.front();
        dq.pop_front();
        inQueue[u] = 0;

        for (const auto& e : graph[u]) {
            int v = e.to;
            int64 cand = dist[u] + e.w;
            if (cand > dist[v]) {
                dist[v] = cand;
                if (!inQueue[v]) {
                    if (!dq.empty() && dist[v] > dist[dq.front()]) {
                        dq.push_front(v);
                    } else {
                        dq.push_back(v);
                    }
                    inQueue[v] = 1;
                    if (++relaxCount[v] > comps + 5) {
                        // Should never happen for valid instances.
                        // Exit to avoid an infinite loop on malformed input.
                        return 0;
                    }
                }
            }
        }
    }

    // Recover gap costs from prefix potentials.
    vector<int64> D(m, 0);
    for (int i = 0; i < m; ++i) {
        D[i] = dist[comp[i]] + pot[i];
    }

    const int64 shift = D[0];
    for (int i = 0; i < m; ++i) D[i] -= shift;

    vector<int64> gap(max(0, m - 1), 0);
    for (int i = 0; i + 1 < m; ++i) {
        gap[i] = D[i + 1] - D[i];
        if (gap[i] < 0) gap[i] = 0; // Defensive; constraints guarantee >= 0.
    }

    // Place each gap's total nonpositive weight onto one intervening position.
    for (int i = 0; i + 1 < m; ++i) {
        if (gap[i] == 0) continue;
        int leftPos = positivePos[i];
        int rightPos = positivePos[i + 1];
        if (leftPos + 1 <= rightPos - 1) {
            answer[leftPos + 1] = -gap[i];
        }
    }

    printf("!");
    for (int i = 1; i <= n; ++i) {
        printf(" %lld", answer[i]);
    }
    printf("\n");
    fflush(stdout);
    return 0;
}

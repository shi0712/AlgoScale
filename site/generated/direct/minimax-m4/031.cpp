#include <bits/stdc++.h>
using namespace std;

static constexpr int MOD = 998244353;

static inline int addm(int a, int b) {
    int c = a + b;
    if (c >= MOD) c -= MOD;
    return c;
}

static inline int mulm(int a, int b) {
    return static_cast<int>(1LL * a * b % MOD);
}

struct Mat {
    int a, b, c, d;
};

static inline Mat mat_mul(const Mat& x, const Mat& y) {
    Mat z;
    z.a = static_cast<int>((1LL * x.a * y.a + 1LL * x.b * y.c) % MOD);
    z.b = static_cast<int>((1LL * x.a * y.b + 1LL * x.b * y.d) % MOD);
    z.c = static_cast<int>((1LL * x.c * y.a + 1LL * x.d * y.c) % MOD);
    z.d = static_cast<int>((1LL * x.c * y.b + 1LL * x.d * y.d) % MOD);
    return z;
}

/*
    c : product used when the parent is unprocessed
    s : product of B-values
    t : sum of A-values times products of the other B-values
*/
struct Agg {
    int c, s, t;
};

static inline Agg agg_mul(const Agg& x, const Agg& y) {
    Agg z;
    z.c = mulm(x.c, y.c);
    z.s = mulm(x.s, y.s);
    z.t = static_cast<int>((1LL * x.t * y.s + 1LL * x.s * y.t) % MOD);
    return z;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<vector<int>> graph(n);
    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
        --u;
        --v;
        graph[u].push_back(v);
        graph[v].push_back(u);
    }

    if (n == 1) return 0;

    vector<int> sequence(n - 1);
    vector<char> used(n, 0);
    for (int i = 0; i < n - 1; ++i) {
        int x;
        cin >> x;
        --x;
        sequence[i] = x;
        used[x] = 1;
    }

    int root = 0;
    while (used[root]) ++root;

    // Root the tree.
    vector<int> parent(n, -1);
    vector<int> order;
    order.reserve(n);
    order.push_back(root);

    for (int i = 0; i < static_cast<int>(order.size()); ++i) {
        int v = order[i];
        for (int u : graph[v]) {
            if (u == parent[v]) continue;
            parent[u] = v;
            order.push_back(u);
        }
    }

    // Heavy children.
    vector<int> subtree(n, 1), heavy(n, -1);
    for (int i = n - 1; i >= 0; --i) {
        int v = order[i];
        for (int u : graph[v]) {
            if (parent[u] != v) continue;
            subtree[v] += subtree[u];
            if (heavy[v] == -1 || subtree[u] > subtree[heavy[v]]) {
                heavy[v] = u;
            }
        }
    }

    // Heavy-light decomposition.
    vector<int> head(n), position(n), tail(n, -1);
    vector<pair<int, int>> stack_paths;
    stack_paths.emplace_back(root, root);

    int timer = 0;
    while (!stack_paths.empty()) {
        auto [start, path_head] = stack_paths.back();
        stack_paths.pop_back();

        int v = start;
        while (v != -1) {
            head[v] = path_head;
            position[v] = timer++;
            tail[path_head] = v;

            for (int u : graph[v]) {
                if (parent[u] == v && u != heavy[v]) {
                    stack_paths.emplace_back(u, u);
                }
            }

            v = heavy[v];
        }
    }

    vector<char> active(n, 0);
    vector<int> dpT(n, 0), dpS(n, 0);

    const Agg AGG_ID{1, 1, 0};
    const Mat MAT_ID{1, 0, 0, 1};

    // Signature of the edge gadget from a child to its parent.
    auto branch = [&](int u) -> Agg {
        int twice = addm(dpT[u], dpT[u]);
        if (active[u]) {
            int value = addm(twice, dpS[u]);
            return Agg{value, value, dpT[u]};
        }
        return Agg{dpT[u], twice, dpT[u]};
    };

    // Initial DP: all vertices are unprocessed.
    for (int i = n - 1; i >= 0; --i) {
        int v = order[i];

        if (!active[v]) {
            int product = 1;
            for (int u : graph[v]) {
                if (parent[u] != v) continue;
                product = mulm(product, branch(u).c);
            }
            dpT[v] = product;
            dpS[v] = 0;
        } else {
            Agg current = AGG_ID;
            for (int u : graph[v]) {
                if (parent[u] != v) continue;
                current = agg_mul(current, branch(u));
            }
            dpT[v] = current.t;
            dpS[v] = current.s;
        }
    }

    // Segment trees for light-child aggregates.
    vector<int> lightOffset(n, -1), lightSize(n, 1), lightLeaf(n, -1);
    int aggregateNodes = 0;

    for (int v = 0; v < n; ++v) {
        int count = 0;
        for (int u : graph[v]) {
            if (parent[u] == v && u != heavy[v]) ++count;
        }

        if (count > 0) {
            int size = 1;
            while (size < count) size <<= 1;
            lightOffset[v] = aggregateNodes;
            lightSize[v] = size;
            aggregateNodes += 2 * size;
        }
    }

    vector<Agg> aggregateTree(aggregateNodes, AGG_ID);

    for (int v = 0; v < n; ++v) {
        if (lightOffset[v] == -1) continue;

        int offset = lightOffset[v];
        int size = lightSize[v];
        int index = 0;

        for (int u : graph[v]) {
            if (parent[u] != v || u == heavy[v]) continue;
            lightLeaf[u] = offset + size + index;
            aggregateTree[lightLeaf[u]] = branch(u);
            ++index;
        }

        for (int i = size - 1; i >= 1; --i) {
            aggregateTree[offset + i] =
                agg_mul(aggregateTree[offset + 2 * i],
                        aggregateTree[offset + 2 * i + 1]);
        }
    }

    // Segment trees for matrix products on heavy paths.
    vector<int> pathOffset(n, -1), pathSize(n, 1), pathLeaf(n, -1);
    int matrixNodes = 0;

    for (int v = 0; v < n; ++v) {
        if (head[v] != v) continue;

        int length = position[tail[v]] - position[v] + 1;
        int size = 1;
        while (size < length) size <<= 1;

        pathOffset[v] = matrixNodes;
        pathSize[v] = size;
        matrixNodes += 2 * size;
    }

    vector<Mat> matrixTree(matrixNodes, MAT_ID);

    for (int v = 0; v < n; ++v) {
        int h = head[v];
        pathLeaf[v] = pathOffset[h] + pathSize[h] + position[v] - position[h];
    }

    auto getLightAggregate = [&](int v) -> Agg {
        if (lightOffset[v] == -1) return AGG_ID;
        return aggregateTree[lightOffset[v] + 1];
    };

    auto makeMatrix = [&](int v) -> Mat {
        Agg light = getLightAggregate(v);

        int h = heavy[v];
        int q = (h == -1 ? 1 : static_cast<int>(active[h]));

        Mat result;
        if (!active[v]) {
            result.a = mulm(light.c, addm(1, q));
            result.b = mulm(light.c, q);
            result.c = 0;
            result.d = 0;
        } else {
            int twiceT = addm(light.t, light.t);
            int twiceS = addm(light.s, light.s);

            result.a = addm(twiceT, light.s);
            result.b = mulm(light.t, q);
            result.c = twiceS;
            result.d = mulm(light.s, q);
        }
        return result;
    };

    for (int v = 0; v < n; ++v) {
        matrixTree[pathLeaf[v]] = makeMatrix(v);
    }

    for (int v = 0; v < n; ++v) {
        if (head[v] != v) continue;

        int offset = pathOffset[v];
        int size = pathSize[v];

        for (int i = size - 1; i >= 1; --i) {
            matrixTree[offset + i] =
                mat_mul(matrixTree[offset + 2 * i],
                        matrixTree[offset + 2 * i + 1]);
        }
    }

    auto refreshMatrix = [&](int v) {
        Mat value = makeMatrix(v);

        int offset = pathOffset[head[v]];
        int index = pathLeaf[v];

        matrixTree[index] = value;
        for (int i = (index - offset) >> 1; i >= 1; i >>= 1) {
            matrixTree[offset + i] =
                mat_mul(matrixTree[offset + 2 * i],
                        matrixTree[offset + 2 * i + 1]);
        }
    };

    auto updateLight = [&](int u) {
        int p = parent[u];
        int offset = lightOffset[p];
        int index = lightLeaf[u];

        aggregateTree[index] = branch(u);
        for (int i = (index - offset) >> 1; i >= 1; i >>= 1) {
            aggregateTree[offset + i] =
                agg_mul(aggregateTree[offset + 2 * i],
                        aggregateTree[offset + 2 * i + 1]);
        }
    };

    auto activate = [&](int x) {
        active[x] = 1;

        refreshMatrix(x);

        int p = parent[x];
        if (p != -1 && heavy[p] == x) {
            refreshMatrix(p);
        }

        int v = x;
        while (true) {
            int h = head[v];

            const Mat& product = matrixTree[pathOffset[h] + 1];
            dpT[h] = product.b;
            dpS[h] = product.d;

            if (h == root) break;

            updateLight(h);
            refreshMatrix(parent[h]);
            v = parent[h];
        }
    };

    for (int x : sequence) {
        activate(x);
        cout << dpT[root] << '\n';
    }

    return 0;
}

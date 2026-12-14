#include <bits/stdc++.h>
using namespace std;

struct LocalOp {
    array<int, 4> in{};
    array<int, 4> out{};
};

struct Operation {
    array<int, 4> path{};
    array<pair<int, int>, 3> add{};
};

using Tree = vector<vector<unsigned char>>;

static void removeEdge(Tree& adj, int u, int v) {
    adj[u][v] = adj[v][u] = 0;
}

static void addEdge(Tree& adj, int u, int v) {
    adj[u][v] = adj[v][u] = 1;
}

static void applyLocal(Tree& adj, const array<int, 4>& in,
                       const array<int, 4>& out,
                       vector<LocalOp>& ops) {
    for (int i = 0; i < 3; ++i) {
        removeEdge(adj, in[i], in[i + 1]);
    }
    for (int i = 0; i < 3; ++i) {
        addEdge(adj, out[i], out[i + 1]);
    }
    ops.push_back({in, out});
}

static void bfs(const Tree& adj, int n, int root,
                vector<int>& parent, vector<int>& depth) {
    parent.assign(n + 1, -1);
    depth.assign(n + 1, -1);

    queue<int> q;
    q.push(root);
    parent[root] = 0;
    depth[root] = 0;

    while (!q.empty()) {
        int u = q.front();
        q.pop();

        for (int v = 1; v <= n; ++v) {
            if (adj[u][v] && parent[v] == -1) {
                parent[v] = u;
                depth[v] = depth[u] + 1;
                q.push(v);
            }
        }
    }
}

// Canonical tree:
// edges (1,2), (2,3), and (1,v) for every v >= 4.
static vector<LocalOp> canonicalize(Tree adj, int n) {
    const int root = 1;
    vector<LocalOp> ops;

    auto nonRootEdgeCount = [&]() {
        int cnt = 0;
        for (int u = 2; u <= n; ++u) {
            for (int v = u + 1; v <= n; ++v) {
                if (adj[u][v]) ++cnt;
            }
        }
        return cnt;
    };

    while (true) {
        int m = nonRootEdgeCount();
        if (m <= 1) break;

        vector<int> parent, depth;
        bfs(adj, n, root, parent, depth);

        int deepVertex = -1;
        for (int v = 1; v <= n; ++v) {
            if (depth[v] >= 3) {
                deepVertex = v;
                break;
            }
        }

        if (deepVertex != -1) {
            // Path root - p1 - p2 - p3.
            int p3 = deepVertex;
            while (depth[p3] > 3) p3 = parent[p3];

            int p2 = parent[p3];
            int p1 = parent[p2];

            // Promote p2 from below p1 to be a child of root.
            array<int, 4> in = {root, p1, p2, p3};
            array<int, 4> out = {p1, root, p2, p3};
            applyLocal(adj, in, out, ops);
            continue;
        }

        // The tree currently has height at most 2 from root, and m > 1.
        vector<int> neighbors;
        for (int v = 2; v <= n; ++v) {
            if (adj[root][v]) neighbors.push_back(v);
        }

        vector<vector<int>> children(n + 1);
        for (int a : neighbors) {
            for (int v = 2; v <= n; ++v) {
                if (v != root && adj[a][v]) {
                    children[a].push_back(v);
                }
            }
        }

        int multi = -1;
        for (int a : neighbors) {
            if ((int)children[a].size() >= 2) {
                multi = a;
                break;
            }
        }

        if (multi != -1) {
            // Case 1: one neighbor of root has at least two children.
            int a = multi;
            int b = children[a][0];

            int d = -1;
            for (int x : neighbors) {
                if (x != a) {
                    d = x;
                    break;
                }
            }

            // b-a-root-d -> b-root-d-a
            // This creates a vertex at depth 3 below d-a.
            array<int, 4> in = {b, a, root, d};
            array<int, 4> out = {b, root, d, a};
            applyLocal(adj, in, out, ops);
        } else {
            // Case 2: all non-leaf neighbors have exactly one child,
            // and there are at least two such neighbors.
            int a = -1, d = -1;
            for (int x : neighbors) {
                if ((int)children[x].size() == 1) {
                    if (a == -1) a = x;
                    else {
                        d = x;
                        break;
                    }
                }
            }

            int b = children[a][0];

            // b-a-root-d -> b-root-a-d
            // This moves d below a, exposing d's child at depth 3.
            array<int, 4> in = {b, a, root, d};
            array<int, 4> out = {b, root, a, d};
            applyLocal(adj, in, out, ops);
        }
    }

    // Now there is exactly one edge not incident to root.
    // It must be the edge of a length-2 chain rooted at 1.
    int u = -1, v = -1;
    for (int i = 2; i <= n && u == -1; ++i) {
        for (int j = i + 1; j <= n; ++j) {
            if (adj[i][j]) {
                u = i;
                v = j;
                break;
            }
        }
    }

    // The tree has the form: root - a - b, and all others are leaves at root.
    int a, b;
    if (adj[root][u]) {
        a = u;
        b = v;
    } else {
        a = v;
        b = u;
    }

    // Make the chain root - 2 - 3.
    if (a != 2) {
        if (b == 2) {
            // Swap the two chain vertices using any leaf x.
            int x = -1;
            for (int z = 2; z <= n; ++z) {
                if (z != a && z != b) {
                    x = z;
                    break;
                }
            }

            // x-root-a-b -> x-root-b-a
            array<int, 4> in = {x, root, a, b};
            array<int, 4> out = {x, root, b, a};
            applyLocal(adj, in, out, ops);
            swap(a, b);
        } else {
            // 2 is a leaf. Replace the front chain vertex by 2.
            // 2-root-a-b -> a-root-2-b
            array<int, 4> in = {2, root, a, b};
            array<int, 4> out = {a, root, 2, b};
            applyLocal(adj, in, out, ops);
            a = 2;
        }
    }

    if (b != 3) {
        // 3 is a leaf now. Replace the tail chain vertex by 3.
        // 3-root-a-b -> b-root-a-3
        array<int, 4> in = {3, root, a, b};
        array<int, 4> out = {b, root, a, 3};
        applyLocal(adj, in, out, ops);
        b = 3;
    }

    return ops;
}

static bool hasP4(const Tree& adj, int n) {
    vector<int> deg(n + 1, 0);
    for (int u = 1; u <= n; ++u) {
        for (int v = 1; v <= n; ++v) {
            if (adj[u][v]) ++deg[u];
        }
    }

    for (int u = 1; u <= n; ++u) {
        for (int v = u + 1; v <= n; ++v) {
            if (adj[u][v] && deg[u] >= 2 && deg[v] >= 2) {
                return true;
            }
        }
    }
    return false;
}

static bool sameTree(const Tree& a, const Tree& b, int n) {
    for (int u = 1; u <= n; ++u) {
        for (int v = 1; v <= n; ++v) {
            if (a[u][v] != b[u][v]) return false;
        }
    }
    return true;
}

static Operation forwardOperation(const LocalOp& op) {
    Operation res;
    res.path = op.in;
    for (int i = 0; i < 3; ++i) {
        res.add[i] = {op.out[i], op.out[i + 1]};
    }
    return res;
}

static Operation reverseOperation(const LocalOp& op) {
    Operation res;
    res.path = op.out;
    for (int i = 0; i < 3; ++i) {
        res.add[i] = {op.in[i], op.in[i + 1]};
    }
    return res;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    cin >> n;

    Tree S(n + 1, vector<unsigned char>(n + 1, 0));
    Tree T(n + 1, vector<unsigned char>(n + 1, 0));

    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
        addEdge(S, u, v);
    }

    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
        addEdge(T, u, v);
    }

    if (sameTree(S, T, n)) {
        cout << "YES\n0\n";
        return 0;
    }

    // If S has no path on four vertices, no operation can ever be made.
    if (!hasP4(S, n)) {
        cout << "NO\n";
        return 0;
    }

    vector<Operation> answer;

    // Canonicalize S.
    vector<LocalOp> sOps = canonicalize(S, n);
    for (const auto& op : sOps) {
        answer.push_back(forwardOperation(op));
    }

    bool targetIsStar = !hasP4(T, n);

    if (!targetIsStar) {
        // Canonicalize T, then reverse those operations from the canonical tree.
        vector<LocalOp> tOps = canonicalize(T, n);
        for (int i = (int)tOps.size() - 1; i >= 0; --i) {
            answer.push_back(reverseOperation(tOps[i]));
        }
    } else {
        // Find the center of the target star.
        int center = -1;
        for (int u = 1; u <= n; ++u) {
            int deg = 0;
            for (int v = 1; v <= n; ++v) deg += T[u][v];
            if (deg == n - 1) {
                center = u;
                break;
            }
        }

        vector<int> others;
        for (int v = 1; v <= n; ++v) {
            if (v != center) others.push_back(v);
        }

        int a = others[0];
        int b = others[1];
        int d = others[2];

        // Build a pre-star tree H which becomes T after one final operation.
        // On {center,a,b,d} it is the path center-a-b-d.
        // Every outside vertex is already attached to center.
        Tree H(n + 1, vector<unsigned char>(n + 1, 0));

        auto inQuartet = [&](int x) {
            return x == center || x == a || x == b || x == d;
        };

        for (int v = 1; v <= n; ++v) {
            if (!inQuartet(v)) {
                addEdge(H, center, v);
            }
        }

        addEdge(H, center, a);
        addEdge(H, a, b);
        addEdge(H, b, d);

        // Canonicalize H, then reverse from the canonical tree to H.
        vector<LocalOp> hOps = canonicalize(H, n);
        for (int i = (int)hOps.size() - 1; i >= 0; --i) {
            answer.push_back(reverseOperation(hOps[i]));
        }

        // Final operation: replace path center-a-b-d by the local star at center.
        Operation finalOp;
        finalOp.path = {center, a, b, d};
        finalOp.add = {{
            {center, a},
            {center, b},
            {center, d}
        }};
        answer.push_back(finalOp);
    }

    if ((int)answer.size() > 400) {
        cout << "NO\n";
        return 0;
    }

    cout << "YES\n";
    cout << answer.size() << '\n';

    for (const auto& op : answer) {
        cout << op.path[0] << ' ' << op.path[1] << ' '
             << op.path[2] << ' ' << op.path[3] << '\n';

        cout << op.add[0].first << ' ' << op.add[0].second << ' '
             << op.add[1].first << ' ' << op.add[1].second << ' '
             << op.add[2].first << ' ' << op.add[2].second << '\n';
    }

    return 0;
}

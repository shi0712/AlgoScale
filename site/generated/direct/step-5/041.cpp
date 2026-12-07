#include <bits/stdc++.h>
using namespace std;

struct Operation {
    array<int, 4> path;
    array<pair<int, int>, 3> edges;
};

int n;
int coreRoot;
bool adj[105][105];
bool target[105][105];
vector<Operation> operations;

vector<int> corePath;
bool isCore[105];

void applyOperation(array<int, 4> path,
                    initializer_list<pair<int, int>> edges) {
    array<pair<int, int>, 3> e{};
    int k = 0;
    for (auto [u, v] : edges) {
        e[k++] = {u, v};
    }

    for (int i = 0; i < 3; ++i) {
        int u = path[i], v = path[i + 1];
        adj[u][v] = adj[v][u] = false;
    }
    for (auto [u, v] : e) {
        adj[u][v] = adj[v][u] = true;
    }
    operations.push_back({path, e});
}

int degree(int v) {
    int d = 0;
    for (int u = 1; u <= n; ++u) d += adj[v][u];
    return d;
}

vector<int> getPath(int source, int destination) {
    vector<int> parent(n + 1, -1);
    queue<int> q;
    parent[source] = source;
    q.push(source);

    while (!q.empty()) {
        int v = q.front();
        q.pop();
        if (v == destination) break;
        for (int u = 1; u <= n; ++u) {
            if (adj[v][u] && parent[u] == -1) {
                parent[u] = v;
                q.push(u);
            }
        }
    }

    vector<int> result;
    int v = destination;
    while (true) {
        result.push_back(v);
        if (v == source) break;
        v = parent[v];
    }
    reverse(result.begin(), result.end());
    return result;
}

// Reorder the four core vertices so that both p and coreRoot are internal.
void rearrangeCoreToMakeInternal(int p) {
    array<int, 4> currentOrder;
    for (int i = 0; i < 4; ++i) currentOrder[i] = corePath[i];

    vector<int> permutation = corePath;
    sort(permutation.begin(), permutation.end());

    array<int, 4> best{};
    bool found = false;

    do {
        int posP = -1, posR = -1;
        for (int i = 0; i < 4; ++i) {
            if (permutation[i] == p) posP = i;
            if (permutation[i] == coreRoot) posR = i;
        }
        if ((posP == 1 || posP == 2) &&
            (posR == 1 || posR == 2)) {
            for (int i = 0; i < 4; ++i) best[i] = permutation[i];
            found = true;
            break;
        }
    } while (next_permutation(permutation.begin(), permutation.end()));

    applyOperation(
        currentOrder,
        {{best[0], best[1]}, {best[1], best[2]}, {best[2], best[3]}}
    );

    corePath.assign(best.begin(), best.end());
}

// Replace old core vertex x by outside leaf y.
// Before the call, every outside leaf is attached to coreRoot.
void swapCoreVertex(int x, int y) {
    int idxR = -1, idxX = -1;
    for (int i = 0; i < 4; ++i) {
        if (corePath[i] == coreRoot) idxR = i;
        if (corePath[i] == x) idxX = i;
    }

    bool endpointAdjacentToRoot =
        (idxX == 0 || idxX == 3) && abs(idxX - idxR) == 1;

    if (endpointAdjacentToRoot) {
        int z, t;
        if (idxR == 1) {
            z = corePath[2];
            t = corePath[3];
        } else {
            z = corePath[1];
            t = corePath[0];
        }

        applyOperation(
            {x, coreRoot, z, t},
            {{x, z}, {z, coreRoot}, {coreRoot, t}}
        );
        corePath = {x, z, coreRoot, t};

        idxR = idxX = -1;
        for (int i = 0; i < 4; ++i) {
            if (corePath[i] == coreRoot) idxR = i;
            if (corePath[i] == x) idxX = i;
        }
    }

    bool distanceTwo =
        (idxR == 1 && idxX == 3) ||
        (idxR == 2 && idxX == 0);

    if (distanceTwo) {
        int z, q;
        if (idxR == 1) {
            q = corePath[0];
            z = corePath[2];
        } else {
            q = corePath[3];
            z = corePath[1];
        }

        applyOperation(
            {y, coreRoot, z, x},
            {{coreRoot, z}, {z, y}, {coreRoot, x}}
        );
        corePath = {q, coreRoot, z, y};
    } else {
        int t, q;
        if (idxR == 1) {
            q = corePath[0];
            t = corePath[3];
        } else {
            q = corePath[3];
            t = corePath[0];
        }

        applyOperation(
            {y, coreRoot, x, t},
            {{coreRoot, y}, {y, t}, {coreRoot, x}}
        );
        corePath = {q, coreRoot, y, t};
    }
}

// Move the subtree rooted at v so that v becomes attached to p.
void attachSubtree(int v, int p) {
    while (true) {
        vector<int> path = getPath(v, p);
        int d = (int)path.size() - 1;

        if (d == 1) return;

        if (isCore[p] && degree(p) == 1) {
            rearrangeCoreToMakeInternal(p);
            continue;
        }

        if (d == 2) {
            int a = path[1];

            if (degree(p) >= 2) {
                int helper = -1;
                for (int u = 1; u <= n; ++u) {
                    if (adj[p][u] && u != a) {
                        helper = u;
                        break;
                    }
                }

                applyOperation(
                    {v, a, p, helper},
                    {{v, p}, {a, p}, {p, helper}}
                );
                return;
            }

            int c = -1, helper = -1;
            for (int i = 0; i < 4 && c == -1; ++i) {
                int candidate = corePath[i];
                if (!adj[a][candidate]) continue;

                for (int j = 0; j < 4; ++j) {
                    int h = corePath[j];
                    if (h != a && h != candidate && adj[candidate][h]) {
                        c = candidate;
                        helper = h;
                        break;
                    }
                }
            }

            applyOperation(
                {p, a, c, helper},
                {{p, c}, {a, c}, {c, helper}}
            );
            continue;
        }

        if (d == 3) {
            applyOperation(
                {v, path[1], path[2], p},
                {{v, p}, {path[1], path[2]}, {path[2], p}}
            );
            return;
        }

        if (d == 4) {
            int a = path[1], b = path[2], c = path[3];

            if (degree(p) >= 2) {
                applyOperation(
                    {v, a, b, c},
                    {{v, c}, {a, b}, {b, c}}
                );
            } else {
                applyOperation(
                    {p, c, b, a},
                    {{p, b}, {c, b}, {b, a}}
                );
            }
            continue;
        }

        if (d == 5) {
            applyOperation(
                {v, path[1], path[2], path[3]},
                {{v, path[3]},
                 {path[1], path[2]},
                 {path[2], path[3]}}
            );
            continue;
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n;

    vector<vector<int>> sAdj(n + 1), tAdj(n + 1);

    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
        sAdj[u].push_back(v);
        sAdj[v].push_back(u);
        adj[u][v] = adj[v][u] = true;
    }

    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
        tAdj[u].push_back(v);
        tAdj[v].push_back(u);
        target[u][v] = target[v][u] = true;
    }

    bool equal = true;
    for (int u = 1; u <= n && equal; ++u) {
        for (int v = 1; v <= n; ++v) {
            if (adj[u][v] != target[u][v]) {
                equal = false;
                break;
            }
        }
    }

    if (equal) {
        cout << "YES\n0\n";
        return 0;
    }

    auto bfsFarthest = [&](int source, vector<int>& parent) {
        parent.assign(n + 1, -1);
        queue<int> q;
        parent[source] = source;
        q.push(source);

        int farthest = source;
        while (!q.empty()) {
            int v = q.front();
            q.pop();
            farthest = v;
            for (int u : sAdj[v]) {
                if (parent[u] == -1) {
                    parent[u] = v;
                    q.push(u);
                }
            }
        }
        return farthest;
    };

    vector<int> parent;
    int a = bfsFarthest(1, parent);
    int b = bfsFarthest(a, parent);

    vector<int> diameter;
    for (int v = b;; v = parent[v]) {
        diameter.push_back(v);
        if (v == a) break;
    }
    reverse(diameter.begin(), diameter.end());

    // A star has no four-vertex path, so no operation is possible.
    if (diameter.size() < 4) {
        cout << "NO\n";
        return 0;
    }

    vector<int> initialCore(diameter.begin(), diameter.begin() + 4);
    coreRoot = initialCore[1];
    corePath = initialCore;

    vector<bool> inInitialCore(n + 1, false);
    for (int v : initialCore) {
        inInitialCore[v] = true;
        isCore[v] = true;
    }

    // Normalize S: keep the initial core path and make every other
    // vertex a leaf attached to coreRoot.
    vector<int> parentS(n + 1, -1), orderS;
    queue<int> q;
    parentS[coreRoot] = coreRoot;
    q.push(coreRoot);

    while (!q.empty()) {
        int v = q.front();
        q.pop();
        orderS.push_back(v);
        for (int u : sAdj[v]) {
            if (parentS[u] == -1) {
                parentS[u] = v;
                q.push(u);
            }
        }
    }

    for (int v : orderS) {
        if (v == coreRoot || inInitialCore[v]) continue;
        int u = parentS[v];

        if (u == coreRoot) continue;

        if (!inInitialCore[u]) {
            int helper = initialCore[0];
            applyOperation(
                {v, u, coreRoot, helper},
                {{v, coreRoot}, {u, coreRoot}, {coreRoot, helper}}
            );
        } else if (u == initialCore[0] || u == initialCore[2]) {
            int helper = (u == initialCore[0] ? initialCore[2]
                                              : initialCore[0]);
            applyOperation(
                {v, u, coreRoot, helper},
                {{v, coreRoot}, {u, coreRoot}, {coreRoot, helper}}
            );
        } else {
            int middle = initialCore[2];
            applyOperation(
                {v, u, middle, coreRoot},
                {{v, coreRoot}, {u, middle}, {middle, coreRoot}}
            );
        }
    }

    // Choose a connected four-vertex set B in T containing coreRoot.
    vector<int> B;
    vector<bool> inB(n + 1, false);
    B.push_back(coreRoot);
    inB[coreRoot] = true;

    while ((int)B.size() < 4) {
        bool added = false;
        for (int u : B) {
            for (int v : tAdj[u]) {
                if (!inB[v]) {
                    inB[v] = true;
                    B.push_back(v);
                    added = true;
                    break;
                }
            }
            if (added) break;
        }
    }

    // Change the core set from initialCore to B.
    while (true) {
        int x = -1, y = -1;
        for (int v = 1; v <= n; ++v) {
            if (isCore[v] && !inB[v]) {
                x = v;
                break;
            }
        }
        for (int v = 1; v <= n; ++v) {
            if (inB[v] && !isCore[v]) {
                y = v;
                break;
            }
        }

        if (x == -1) break;

        swapCoreVertex(x, y);
        isCore[x] = false;
        isCore[y] = true;
    }

    // Root T at coreRoot and process non-core vertices bottom-up.
    vector<int> parentT(n + 1, -1), orderT;
    queue<int> qt;
    parentT[coreRoot] = coreRoot;
    qt.push(coreRoot);

    while (!qt.empty()) {
        int v = qt.front();
        qt.pop();
        orderT.push_back(v);
        for (int u : tAdj[v]) {
            if (parentT[u] == -1) {
                parentT[u] = v;
                qt.push(u);
            }
        }
    }

    for (int i = (int)orderT.size() - 1; i >= 0; --i) {
        int v = orderT[i];
        if (v == coreRoot || isCore[v]) continue;
        attachSubtree(v, parentT[v]);
    }

    // Finally replace the core path by T induced on B.
    array<int, 4> currentCore;
    for (int i = 0; i < 4; ++i) currentCore[i] = corePath[i];

    bool sameCore = true;
    for (int i = 0; i < 3; ++i) {
        if (!target[currentCore[i]][currentCore[i + 1]]) {
            sameCore = false;
            break;
        }
    }

    if (!sameCore) {
        vector<pair<int, int>> desired;
        for (int i = 0; i < 4; ++i) {
            for (int j = i + 1; j < 4; ++j) {
                int u = corePath[i], v = corePath[j];
                if (target[u][v]) desired.push_back({u, v});
            }
        }

        applyOperation(
            currentCore,
            {desired[0], desired[1], desired[2]}
        );
    }

    cout << "YES\n";
    cout << operations.size() << '\n';
    for (const auto& op : operations) {
        cout << op.path[0] << ' ' << op.path[1] << ' '
             << op.path[2] << ' ' << op.path[3] << '\n';
        cout << op.edges[0].first << ' ' << op.edges[0].second << ' '
             << op.edges[1].first << ' ' << op.edges[1].second << ' '
             << op.edges[2].first << ' ' << op.edges[2].second << '\n';
    }

    return 0;
}

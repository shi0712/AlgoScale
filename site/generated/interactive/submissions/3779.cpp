#include <bits/stdc++.h>
using namespace std;

struct DSU {
    vector<int> p, sz;

    DSU() = default;
    explicit DSU(int n) { init(n); }

    void init(int n) {
        p.resize(n);
        sz.assign(n, 1);
        iota(p.begin(), p.end(), 0);
    }

    int find(int x) {
        while (x != p[x]) {
            p[x] = p[p[x]];
            x = p[x];
        }
        return x;
    }

    bool unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return false;
        if (sz[a] < sz[b]) swap(a, b);
        p[b] = a;
        sz[a] += sz[b];
        return true;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    if (!(cin >> n >> m)) return 0;

    vector<int> U(m), V(m);
    for (int i = 0; i < m; ++i) {
        cin >> U[i] >> V[i];
    }

    auto finish = [&](const vector<int>& ans) {
        cout << '!';
        for (int e : ans) cout << ' ' << e;
        cout << '\n';
        cout.flush();
    };

    // If the graph itself is a tree, there is only one spanning tree.
    if (m == n - 1) {
        vector<int> ans(m);
        iota(ans.begin(), ans.end(), 0);
        finish(ans);
        return 0;
    }

    auto ask = [&](const vector<int>& edges) -> int {
        cout << '?';
        for (int e : edges) cout << ' ' << e;
        cout << '\n';
        cout.flush();

        int res;
        if (!(cin >> res)) exit(0);
        if (res < 0) exit(0);
        return res;
    };

    // Build an arbitrary spanning tree Z.
    DSU baseDSU(n);
    vector<int> zEdges;
    vector<char> inZ(m, false);

    for (int e = 0; e < m; ++e) {
        if ((int)zEdges.size() == n - 1) break;
        if (baseDSU.unite(U[e], V[e])) {
            zEdges.push_back(e);
            inZ[e] = true;
        }
    }

    // Build adjacency of Z.
    vector<vector<pair<int,int>>> treeAdj(n);
    for (int i = 0; i < n - 1; ++i) {
        int e = zEdges[i];
        treeAdj[U[e]].push_back({V[e], i});
        treeAdj[V[e]].push_back({U[e], i});
    }

    vector<int> parent(n, -1), depth(n, 0), parentEdge(n, -1);
    vector<int> tin(n, 0), tout(n, 0);
    int timer = 0;

    function<void(int,int)> dfs = [&](int u, int p) {
        parent[u] = p;
        tin[u] = timer++;
        for (auto [v, idx] : treeAdj[u]) {
            if (v == p) continue;
            depth[v] = depth[u] + 1;
            parentEdge[v] = idx;
            dfs(v, u);
        }
        tout[u] = timer - 1;
    };
    dfs(0, -1);

    int c = ask(zEdges);
    if (c < 0) return 0;
    if (c == n - 1) {
        finish(zEdges);
        return 0;
    }

    // yZ[i] is whether zEdges[i] is royal. -1 means unknown.
    vector<int8_t> yZ(n - 1, -1);

    // yOut[e] is known status for edges outside Z. -1 means unknown.
    vector<int8_t> yOut(m, -1);

    auto swapQuery = [&](int zIndex, int outsideEdge) -> int {
        vector<int> tree;
        tree.reserve(n - 1);
        for (int i = 0; i < n - 1; ++i) {
            if (i != zIndex) tree.push_back(zEdges[i]);
        }
        tree.push_back(outsideEdge);
        return ask(tree);
    };

    /*
       Build the incidence structure between tree edges and chords.
       Two tree edges are joined if some chord's fundamental cycle contains both.
       This produces the graphic-matroid components of the tree edges.
       Also reservoir-sample chords crossing each tree edge for anchor search.
    */
    constexpr int SAMPLE_K = 40;
    DSU matDSU(n - 1);
    vector<vector<int>> samples(n - 1);
    vector<int> crossingCount(n - 1, 0);
    vector<vector<pair<int,int>>> matAdj(n - 1); // (other tree edge, chord)

    uint64_t seed = chrono::steady_clock::now().time_since_epoch().count();
    seed ^= (uint64_t)(uintptr_t)&seed;
    mt19937_64 rng(seed);

    vector<int> path;
    path.reserve(n);

    for (int e = 0; e < m; ++e) {
        if (inZ[e]) continue;

        int a = U[e], b = V[e];
        path.clear();

        while (depth[a] > depth[b]) {
            path.push_back(parentEdge[a]);
            a = parent[a];
        }
        while (depth[b] > depth[a]) {
            path.push_back(parentEdge[b]);
            b = parent[b];
        }
        while (a != b) {
            path.push_back(parentEdge[a]);
            path.push_back(parentEdge[b]);
            a = parent[a];
            b = parent[b];
        }

        // Reservoir-sample this chord for every tree edge on its path.
        for (int f : path) {
            ++crossingCount[f];
            if ((int)samples[f].size() < SAMPLE_K) {
                samples[f].push_back(e);
            } else {
                uint64_t r = rng();
                if ((int)(r % (uint64_t)crossingCount[f]) < SAMPLE_K) {
                    samples[f][r % SAMPLE_K] = e;
                }
            }
        }

        // Connect all tree edges on this fundamental cycle.
        if (path.size() >= 2) {
            int f0 = path[0];
            for (size_t j = 1; j < path.size(); ++j) {
                int fj = path[j];
                if (matDSU.unite(f0, fj)) {
                    matAdj[f0].push_back({fj, e});
                    matAdj[fj].push_back({f0, e});
                }
            }
        }
    }

    // Group tree edges by matroid component.
    vector<vector<int>> components(n - 1);
    for (int i = 0; i < n - 1; ++i) {
        components[matDSU.find(i)].push_back(i);
    }

    // Singleton matroid components are bridges and hence always royal.
    vector<vector<int>> cyclicComponents;
    for (int i = 0; i < n - 1; ++i) {
        if (components[i].empty()) continue;
        if (components[i].size() == 1) {
            yZ[components[i][0]] = 1;
        } else {
            cyclicComponents.push_back(components[i]);
        }
    }

    auto inferByTotal = [&]() -> bool {
        int knownOnes = 0;
        int unknown = 0;
        for (int i = 0; i < n - 1; ++i) {
            if (yZ[i] == 1) ++knownOnes;
            else if (yZ[i] == -1) ++unknown;
        }
        if (unknown == 0) return false;

        if (knownOnes == c) {
            for (int i = 0; i < n - 1; ++i)
                if (yZ[i] == -1) yZ[i] = 0;
            return true;
        }
        if (knownOnes + unknown == c) {
            for (int i = 0; i < n - 1; ++i)
                if (yZ[i] == -1) yZ[i] = 1;
            return true;
        }
        return false;
    };

    inferByTotal();

    auto isInSubtree = [&](int root, int v) -> bool {
        return tin[root] <= tin[v] && tin[v] <= tout[root];
    };

    // Determine the child endpoint corresponding to each tree edge.
    vector<int> childOfTreeEdge(n - 1, -1);
    for (int v = 1; v < n; ++v) {
        if (parentEdge[v] != -1) childOfTreeEdge[parentEdge[v]] = v;
    }

    auto chordCrossesTreeEdge = [&](int treeIndex, int edgeLabel) -> bool {
        int child = childOfTreeEdge[treeIndex];
        if (child == -1) return false;
        bool a = isInSubtree(child, U[edgeLabel]);
        bool b = isInSubtree(child, V[edgeLabel]);
        return a != b;
    };

    // Resolve every cyclic component independently.
    for (auto& comp : cyclicComponents) {
        // Global count inference may have resolved everything.
        bool alreadyResolved = true;
        for (int f : comp) {
            if (yZ[f] == -1) {
                alreadyResolved = false;
                break;
            }
        }
        if (alreadyResolved) continue;
        if (inferByTotal()) continue;

        int anchorF = -1;
        int anchorE = -1;
        int anchorDelta = 0;

        // First try reservoir-sampled chords round-robin.
        for (int round = 0; round < SAMPLE_K && anchorF == -1; ++round) {
            for (int f : comp) {
                if (round >= (int)samples[f].size()) continue;
                int e = samples[f][round];

                int q = swapQuery(f, e);
                int d = q - c; // y(e) - y(f)

                if (d != 0) {
                    anchorF = f;
                    anchorE = e;
                    anchorDelta = d;
                    break;
                }
            }
        }

        // Deterministic exhaustive fallback.
        if (anchorF == -1) {
            bool found = false;
            for (int f : comp) {
                for (int e = 0; e < m; ++e) {
                    if (inZ[e]) continue;
                    if (!chordCrossesTreeEdge(f, e)) continue;

                    int q = swapQuery(f, e);
                    int d = q - c;

                    if (d != 0) {
                        anchorF = f;
                        anchorE = e;
                        anchorDelta = d;
                        found = true;
                        break;
                    }
                }
                if (found) break;
            }
        }

        // A non-uniform component must contain a nonzero exchange.
        if (anchorF == -1) {
            // Should be unreachable for a valid instance.
            return 0;
        }

        if (anchorDelta == 1) {
            yZ[anchorF] = 0;
            yOut[anchorE] = 1;
        } else { // anchorDelta == -1
            yZ[anchorF] = 1;
            yOut[anchorE] = 0;
        }

        // Propagate known statuses through the matroid component.
        vector<char> visited(n - 1, false);
        queue<int> qu;
        visited[anchorF] = true;
        qu.push(anchorF);

        while (!qu.empty()) {
            int f = qu.front();
            qu.pop();

            for (auto [g, e] : matAdj[f]) {
                if (visited[g]) continue;

                int ye;
                if (yOut[e] != -1) {
                    ye = yOut[e];
                } else {
                    int q = swapQuery(f, e);
                    int d = q - c; // y(e) - y(f)
                    ye = (int)yZ[f] + d;
                    yOut[e] = (int8_t)ye;
                }

                int qg = swapQuery(g, e);
                int dg = qg - c; // y(e) - y(g)
                int yg = ye - dg;
                yZ[g] = (int8_t)yg;

                visited[g] = true;
                qu.push(g);
            }
        }

        inferByTotal();
    }

    // Any remaining unknown statuses are determined by the total count.
    inferByTotal();

    // Remaining hidden edges outside Z that have not yet been found.
    int remainingHidden = (n - 1) - c;
    for (int e = 0; e < m; ++e) {
        if (!inZ[e] && yOut[e] == 1) {
            --remainingHidden;
        }
    }

    // Query the number of royal roads in an arbitrary forest F,
    // using known-status edges of Z to complete it to a spanning tree.
    auto queryForestCount = [&](const vector<int>& forest) -> int {
        DSU d(n);
        vector<int> tree;
        tree.reserve(n - 1);
        int knownContribution = 0;

        for (int e : forest) {
            if (d.unite(U[e], V[e])) {
                tree.push_back(e);
            }
        }

        for (int i = 0; i < n - 1; ++i) {
            int e = zEdges[i];
            if (d.unite(U[e], V[e])) {
                tree.push_back(e);
                knownContribution += (int)yZ[i];
                if ((int)tree.size() == n - 1) break;
            }
        }

        int q = ask(tree);
        return q - knownContribution;
    };

    function<void(const vector<int>&, int)> recoverForest =
        [&](const vector<int>& edges, int cnt) {
            if (cnt <= 0 || remainingHidden <= 0) return;

            if (cnt == (int)edges.size()) {
                for (int e : edges) {
                    if (yOut[e] == -1) {
                        yOut[e] = 1;
                        --remainingHidden;
                    }
                }
                return;
            }

            if (edges.size() == 1) {
                if (cnt == 1) {
                    yOut[edges[0]] = 1;
                    --remainingHidden;
                }
                return;
            }

            int mid = (int)edges.size() / 2;
            vector<int> left(edges.begin(), edges.begin() + mid);
            vector<int> right(edges.begin() + mid, edges.end());

            int leftCnt = queryForestCount(left);
            int rightCnt = cnt - leftCnt;

            if (leftCnt > 0) recoverForest(left, leftCnt);
            if (rightCnt > 0 && remainingHidden > 0)
                recoverForest(right, rightCnt);
        };

    // Partition all unresolved non-tree edges into forests by repeatedly
    // taking a maximal forest of the remaining graph.
    vector<int> remaining;
    remaining.reserve(m);
    for (int e = 0; e < m; ++e) {
        if (!inZ[e] && yOut[e] == -1) {
            remaining.push_back(e);
        }
    }

    while (!remaining.empty() && remainingHidden > 0) {
        DSU d(n);
        vector<int> group;
        vector<int> next;
        group.reserve(n - 1);
        next.reserve(remaining.size());

        for (int e : remaining) {
            if (d.unite(U[e], V[e])) {
                group.push_back(e);
            } else {
                next.push_back(e);
            }
        }

        if (!group.empty()) {
            int cnt = queryForestCount(group);
            if (cnt > 0) {
                recoverForest(group, cnt);
            }
        }

        remaining.swap(next);
    }

    // Collect the final royal spanning tree.
    vector<int> answer;
    answer.reserve(n - 1);

    for (int i = 0; i < n - 1; ++i) {
        if (yZ[i] == 1) answer.push_back(zEdges[i]);
    }
    for (int e = 0; e < m; ++e) {
        if (!inZ[e] && yOut[e] == 1) answer.push_back(e);
    }

    finish(answer);
    return 0;
}

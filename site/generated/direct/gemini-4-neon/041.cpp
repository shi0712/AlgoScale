#include <algorithm>
#include <array>
#include <iostream>
#include <queue>
#include <set>
#include <utility>
#include <vector>

using namespace std;

struct Op {
    array<int, 4> rem;
    array<pair<int, int>, 3> add;
};

int n;
vector<set<int>> adjS, adjT;
vector<Op> ops;

void apply_op(int x, int y, int z, int w, array<pair<int, int>, 3> add_edges) {
    adjS[x].erase(y); adjS[y].erase(x);
    adjS[y].erase(z); adjS[z].erase(y);
    adjS[z].erase(w); adjS[w].erase(z);

    for (auto [u, v] : add_edges) {
        adjS[u].insert(v);
        adjS[v].insert(u);
    }
    ops.push_back({{x, y, z, w}, add_edges});
}

void get_bfs(const vector<set<int>>& adj, int root, vector<int>& parent, vector<int>& depth) {
    parent.assign(n + 1, 0);
    depth.assign(n + 1, -1);
    queue<int> q;
    depth[root] = 0;
    q.push(root);
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        for (int v : adj[u]) {
            if (depth[v] == -1) {
                depth[v] = depth[u] + 1;
                parent[v] = u;
                q.push(v);
            }
        }
    }
}

int star_center(const vector<set<int>>& adj) {
    for (int i = 1; i <= n; ++i) {
        if ((int)adj[i].size() == n - 1) return i;
    }
    return 0;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    adjS.assign(n + 1, {});
    adjT.assign(n + 1, {});

    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
        adjS[u].insert(v);
        adjS[v].insert(u);
    }
    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
        adjT[u].insert(v);
        adjT[v].insert(u);
    }

    if (adjS == adjT) {
        cout << "YES\n0\n";
        return 0;
    }

    if (star_center(adjS) != 0) {
        cout << "NO\n";
        return 0;
    }

    int target_star = star_center(adjT);
    int r = (target_star != 0) ? target_star : 1;

    // Phase 1: Transform S into a nearly-star centered at r.
    if (adjS[r].size() == 1) {
        int p = *adjS[r].begin();
        int u = -1, v = -1;
        for (int cand_u : adjS[p]) {
            if (cand_u == r) continue;
            for (int cand_v : adjS[cand_u]) {
                if (cand_v != p) {
                    u = cand_u;
                    v = cand_v;
                    break;
                }
            }
            if (u != -1) break;
        }
        apply_op(r, p, u, v, {{{r, p}, {r, u}, {u, v}}});
    }

    vector<int> parS, depS;
    while (true) {
        get_bfs(adjS, r, parS, depS);
        int cnt = 0;
        int u = -1;
        for (int i = 1; i <= n; ++i) {
            if (depS[i] >= 2) {
                ++cnt;
                if (depS[i] == 2) u = i;
            }
        }
        if (cnt <= 1) break;
        int p = parS[u];
        int w = -1;
        for (int nb : adjS[r]) {
            if (nb != p) {
                w = nb;
                break;
            }
        }
        apply_op(w, r, p, u, {{{r, w}, {r, p}, {r, u}}});
    }

    // If T is a star centered at r, finish in 1 operation.
    if (target_star != 0) {
        get_bfs(adjS, r, parS, depS);
        int u = -1;
        for (int i = 1; i <= n; ++i) {
            if (depS[i] == 2) u = i;
        }
        int p = parS[u];
        int w = -1;
        for (int nb : adjS[r]) {
            if (nb != p) {
                w = nb;
                break;
            }
        }
        apply_op(w, r, p, u, {{{r, w}, {r, p}, {r, u}}});
    } else {
        // Phase 2: Move the nearly-star handle (p, u) to (p_star, u_star).
        vector<int> parT, depT;
        get_bfs(adjT, r, parT, depT);

        int u_star = 1;
        for (int i = 1; i <= n; ++i) {
            if (depT[i] > depT[u_star]) u_star = i;
        }
        int p_star = parT[u_star];

        get_bfs(adjS, r, parS, depS);
        int u = -1;
        for (int i = 1; i <= n; ++i) {
            if (depS[i] == 2) u = i;
        }
        int p = parS[u];

        if (p == p_star && u == u_star) {
            // Already aligned.
        } else if (p == p_star) {
            apply_op(u_star, r, p, u, {{{r, u}, {r, p}, {p, u_star}}});
        } else if (u == u_star) {
            apply_op(p_star, r, p, u, {{{r, p}, {r, p_star}, {p_star, u}}});
        } else if (p == u_star && u == p_star) {
            int w = -1;
            for (int nb : adjS[r]) {
                if (nb != p) {
                    w = nb;
                    break;
                }
            }
            apply_op(w, r, p, u, {{{r, w}, {r, u}, {u, p}}});
        } else if (u_star != p) {
            apply_op(u_star, r, p, u, {{{r, u}, {r, p}, {p, u_star}}});
            apply_op(p_star, r, p, u_star, {{{r, p}, {r, p_star}, {p_star, u_star}}});
        } else {
            // u_star == p and p_star != u
            apply_op(p_star, r, p, u, {{{r, u}, {r, p_star}, {p_star, p}}});
        }

        // Phase 3: Build T bottom-up.
        vector<int> order;
        for (int i = 1; i <= n; ++i) {
            if (depT[i] >= 2 && i != u_star) order.push_back(i);
        }
        sort(order.begin(), order.end(), [&](int a, int b) {
            return depT[a] > depT[b];
        });

        for (int v : order) {
            int q = parT[v];
            int c = -1;
            for (int nb : adjS[v]) {
                if (nb != r) {
                    c = nb;
                    break;
                }
            }
            if (c != -1) {
                apply_op(q, r, v, c, {{{r, q}, {q, v}, {v, c}}});
                continue;
            }

            int c2 = -1;
            for (int nb : adjS[q]) {
                if (nb != r) {
                    c2 = nb;
                    break;
                }
            }
            if (c2 != -1) {
                apply_op(v, r, q, c2, {{{q, r}, {q, v}, {q, c2}}});
                continue;
            }

            // Both v and q are leaves of r; borrow an existing depth-2 branch (y, x).
            int y = -1, x = -1;
            for (int nb : adjS[r]) {
                if (nb == v || nb == q) continue;
                for (int child : adjS[nb]) {
                    if (child != r) {
                        y = nb;
                        x = child;
                        break;
                    }
                }
                if (y != -1) break;
            }
            apply_op(x, y, r, v, {{{y, x}, {y, r}, {y, v}}});
            apply_op(q, r, y, v, {{{r, y}, {r, q}, {q, v}}});
        }
    }

    cout << "YES\n" << ops.size() << "\n";
    for (const auto& op : ops) {
        cout << op.rem[0] << " " << op.rem[1] << " " << op.rem[2] << " " << op.rem[3] << "\n";
        cout << op.add[0].first << " " << op.add[0].second << " "
             << op.add[1].first << " " << op.add[1].second << " "
             << op.add[2].first << " " << op.add[2].second << "\n";
    }

    return 0;
}

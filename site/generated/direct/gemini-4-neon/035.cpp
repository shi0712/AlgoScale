#include <algorithm>
#include <cstdint>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;

static constexpr int INF = 1e9;

struct Top2 {
    int v1, id1, v2, id2;
};

inline Top2 merge2(const Top2& a, const Top2& b) {
    if (a.v1 < b.v1) {
        if (a.v2 < b.v1) return a;
        return {a.v1, a.id1, b.v1, b.id1};
    } else {
        if (b.v2 < a.v1) return b;
        return {b.v1, b.id1, a.v1, a.id1};
    }
}

struct SegNode {
    int bd, bu;
    bool cd, cu;
};

static constexpr SegNode ID_SEG = {INF, INF, true, true};

inline SegNode merge_seg(const SegNode& L, const SegNode& R) {
    SegNode M;
    M.cd = L.cd && R.cd;
    M.bd = L.cd ? min(L.bd, R.bd) : L.bd;
    M.cu = R.cu && L.cu;
    M.bu = R.cu ? min(R.bu, L.bu) : R.bu;
    return M;
}

void solve() {
    int n;
    cin >> n;
    vector<int> pos_init(n + 1);
    for (int i = 1; i <= n; ++i) {
        cin >> pos_init[i];
    }

    if (n == 1) {
        cout << "1\n";
        return;
    }

    vector<vector<int>> adj(n + 1);
    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    // Iterative BFS + HLD
    vector<int> par(n + 1, 0), dep(n + 1, 0), sz(n + 1, 0), heavy(n + 1, 0);
    vector<int> order;
    order.reserve(n);
    order.push_back(1);
    for (int i = 0; i < n; ++i) {
        int u = order[i];
        for (int v : adj[u]) {
            if (v == par[u]) continue;
            par[v] = u;
            dep[v] = dep[u] + 1;
            order.push_back(v);
        }
    }
    for (int i = n - 1; i >= 0; --i) {
        int u = order[i];
        sz[u] = 1;
        int best_sz = 0;
        for (int v : adj[u]) {
            if (v == par[u]) continue;
            sz[u] += sz[v];
            if (sz[v] > best_sz) {
                best_sz = sz[v];
                heavy[u] = v;
            }
        }
    }

    vector<int> top(n + 1, 0), dfn(n + 1, 0), inv_dfn(n, 0), bot_dfn(n + 1, 0);
    int timer = 0;
    vector<pair<int, int>> stk;
    stk.reserve(n);
    stk.push_back({1, 1});
    while (!stk.empty()) {
        auto [u, t] = stk.back();
        stk.pop_back();
        top[u] = t;
        dfn[u] = timer;
        inv_dfn[timer] = u;
        ++timer;
        if (heavy[u] == 0) {
            bot_dfn[t] = dfn[u];
        }
        for (int v : adj[u]) {
            if (v == par[u] || v == heavy[u]) continue;
            stk.push_back({v, v});
        }
        if (heavy[u] != 0) {
            stk.push_back({heavy[u], t});
        }
    }

    // Flat iterative segment trees for light children of each vertex
    vector<int> light_cnt(n + 1, 0), light_off(n + 1, 0), light_pos(n + 1, 0);
    for (int u = 2; u <= n; ++u) {
        if (u == top[u]) {
            int p = par[u];
            light_pos[u] = light_cnt[p]++;
        }
    }
    int total_light = 0;
    for (int u = 1; u <= n; ++u) {
        light_off[u] = total_light;
        total_light += 2 * light_cnt[u];
    }
    vector<Top2> light_tree(total_light, {INF, 0, INF, 0});
    vector<int> cur_down_top(n + 1, INF);

    auto set_light = [&](int p, int c, int val) {
        int k = light_cnt[p];
        Top2* base = light_tree.data() + light_off[p];
        int pos = k + light_pos[c];
        base[pos] = (val < INF) ? Top2{val, n + c, INF, 0} : Top2{INF, 0, INF, 0};
        for (pos >>= 1; pos >= 1; pos >>= 1) {
            base[pos] = merge2(base[pos << 1], base[pos << 1 | 1]);
        }
    };

    auto min_light = [&](int u, int forbidden_id) -> int {
        if (light_cnt[u] == 0) return INF;
        const Top2& t = light_tree[light_off[u] + 1];
        return (t.id1 != forbidden_id) ? t.v1 : t.v2;
    };

    // Local chain DSU over global node IDs in [1, 4*n]:
    //   at u: parent edge = u, child edge to c = n + c, START = 2*n + u, END = 3*n + u
    int tot_nodes = 4 * n + 1;
    vector<int> dsu_p(tot_nodes), dsu_sz(tot_nodes, 1), ch_head(tot_nodes);
    for (int i = 0; i < tot_nodes; ++i) {
        dsu_p[i] = i;
        ch_head[i] = i;
    }
    vector<uint8_t> has_prv(tot_nodes, 0), has_nxt(tot_nodes, 0);
    vector<int> avail_cnt(n + 1);
    for (int u = 1; u <= n; ++u) {
        avail_cnt[u] = static_cast<int>(adj[u].size());
    }

    auto dsu_find = [&](int x) -> int {
        while (dsu_p[x] != x) {
            dsu_p[x] = dsu_p[dsu_p[x]];
            x = dsu_p[x];
        }
        return x;
    };

    auto get_head = [&](int x) -> int {
        return ch_head[dsu_find(x)];
    };

    auto dsu_merge = [&](int x, int y) {
        int rx = dsu_find(x);
        int ry = dsu_find(y);
        int new_head = ch_head[rx];
        if (dsu_sz[rx] < dsu_sz[ry]) swap(rx, ry);
        dsu_p[ry] = rx;
        dsu_sz[rx] += dsu_sz[ry];
        ch_head[rx] = new_head;
    };

    auto forbidden_out = [&](int u, int in_node) -> int {
        int h = get_head(in_node);
        int st = 2 * n + u;
        if (h != st) return h;
        int en = 3 * n + u;
        if (has_prv[en] && avail_cnt[u] > 1) {
            return get_head(en);
        }
        return -1;
    };

    auto can_stop = [&](int u, int in_node) -> bool {
        int en = 3 * n + u;
        if (has_prv[en]) return false;
        if (get_head(in_node) == 2 * n + u && avail_cnt[u] > 0) return false;
        return true;
    };

    // Power-of-2 iterative segment tree for heavy paths
    int S = 1;
    while (S < n) S <<= 1;
    vector<SegNode> seg(2 * S, ID_SEG);

    auto seg_update = [&](int pos, const SegNode& val) {
        pos += S;
        seg[pos] = val;
        for (pos >>= 1; pos >= 1; pos >>= 1) {
            seg[pos] = merge_seg(seg[pos << 1], seg[pos << 1 | 1]);
        }
    };

    auto seg_query = [&](int l, int r) -> SegNode {
        SegNode resL = ID_SEG, resR = ID_SEG;
        for (l += S, r += S + 1; l < r; l >>= 1, r >>= 1) {
            if (l & 1) resL = merge_seg(resL, seg[l++]);
            if (r & 1) resR = merge_seg(seg[--r], resR);
        }
        return merge_seg(resL, resR);
    };

    auto query_down = [&](int v) -> int {
        return seg_query(dfn[v], bot_dfn[top[v]]).bd;
    };

    auto make_leaf = [&](int u) -> SegNode {
        SegNode res{INF, INF, false, false};
        // Arriving from parent
        if (par[u] != 0 && !has_nxt[u]) {
            int F = forbidden_out(u, u);
            int best = min_light(u, F);
            if (can_stop(u, u)) best = min(best, u);
            res.bd = best;
            if (heavy[u] != 0 && !has_prv[n + heavy[u]] && (n + heavy[u]) != F) {
                res.cd = true;
            }
        }
        // Arriving from heavy child
        if (heavy[u] != 0 && !has_nxt[n + heavy[u]]) {
            int in_node = n + heavy[u];
            int F = forbidden_out(u, in_node);
            int best = min_light(u, F);
            if (can_stop(u, in_node)) best = min(best, u);
            res.bu = best;
            if (par[u] != 0 && !has_prv[u] && u != F) {
                res.cu = true;
            }
        }
        return res;
    };

    // Bottom-up initialization
    for (int pos = n - 1; pos >= 0; --pos) {
        int u = inv_dfn[pos];
        seg_update(pos, make_leaf(u));
        if (u == top[u] && par[u] != 0) {
            int nd = query_down(u);
            cur_down_top[u] = nd;
            set_light(par[u], u, nd);
        }
    }

    auto find_best = [&](int s) -> int {
        int ans = INF;
        int u = s;
        int in_node = 2 * n + s;
        while (true) {
            int F = forbidden_out(u, in_node);
            if (in_node != 2 * n + u && can_stop(u, in_node)) {
                ans = min(ans, u);
            }
            ans = min(ans, min_light(u, F));
            if (heavy[u] != 0 && !has_prv[n + heavy[u]] && (n + heavy[u]) != F) {
                ans = min(ans, query_down(heavy[u]));
            }
            int p = par[u];
            if (p == 0 || has_prv[u] || u == F) break;
            if (heavy[p] != u) {
                in_node = n + u;
                u = p;
            } else {
                int t = top[p];
                SegNode res = seg_query(dfn[t], dfn[p]);
                ans = min(ans, res.bu);
                if (!res.cu) break;
                in_node = n + t;
                u = par[t];
            }
        }
        return ans;
    };

    auto edge_node = [&](int u, int nb) -> int {
        return (nb == par[u]) ? u : (n + nb);
    };

    auto add_link = [&](int u, int x, int y) {
        has_nxt[x] = 1;
        has_prv[y] = 1;
        dsu_merge(x, y);
        if (y != 3 * n + u) {
            avail_cnt[u]--;
            if (y > n && y <= 2 * n) {
                int c = y - n;
                if (c != heavy[u]) {
                    set_light(u, c, INF);
                }
            }
        }
    };

    auto update_up_to_root = [&](int u) {
        while (u != 0) {
            seg_update(dfn[u], make_leaf(u));
            int t = top[u];
            int p = par[t];
            if (p == 0) break;
            if (has_prv[n + t]) break;
            int nd = query_down(t);
            if (nd == cur_down_top[t]) break;
            cur_down_top[t] = nd;
            set_light(p, t, nd);
            u = p;
        }
    };

    vector<int> ans(n + 1);
    vector<int> up, dn;
    for (int i = 1; i <= n; ++i) {
        int s = pos_init[i];
        int t = find_best(s);
        ans[i] = t;

        up.clear();
        dn.clear();
        int x = s, y = t;
        while (x != y) {
            if (dep[x] >= dep[y]) {
                up.push_back(x);
                x = par[x];
            } else {
                dn.push_back(y);
                y = par[y];
            }
        }
        up.push_back(x);
        for (int j = static_cast<int>(dn.size()) - 1; j >= 0; --j) {
            up.push_back(dn[j]);
        }

        int k = static_cast<int>(up.size()) - 1;
        add_link(up[0], 2 * n + up[0], edge_node(up[0], up[1]));
        for (int j = 1; j < k; ++j) {
            add_link(up[j], edge_node(up[j], up[j - 1]), edge_node(up[j], up[j + 1]));
        }
        add_link(up[k], edge_node(up[k], up[k - 1]), 3 * n + up[k]);

        for (int v : up) {
            update_up_to_root(v);
        }
    }

    for (int i = 1; i <= n; ++i) {
        if (i > 1) cout << ' ';
        cout << ans[i];
    }
    cout << '\n';
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int T;
    if (cin >> T) {
        while (T--) {
            solve();
        }
    }
    return 0;
}

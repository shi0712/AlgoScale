#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <map>
#include <queue>
#include <cstdint>

using namespace std;

static constexpr int LOGN = 19;

int n, m;
vector<vector<int>> adj;

// Tree rooted at R
int R;
vector<int> parent_v, depth_v, height_v, heavy_c;
vector<int> down_id, fR;
vector<long long> pref_fR;
vector<vector<int>> up_tbl;

// Long-path + branching decomposition
vector<int> seg_top, seg_pos, lp_arr;

// Compute down_id for a forest defined by roots and an optional blocked edge
void compute_down_ids(const vector<int>& roots, int block_u, int block_v, vector<int>& out_id, vector<int>& out_h) {
    vector<int> par(n + 1, 0), order;
    order.reserve(n);
    for (int rt : roots) {
        vector<int> st = {rt};
        par[rt] = -1;
        while (!st.empty()) {
            int u = st.back();
            st.pop_back();
            order.push_back(u);
            for (int v : adj[u]) {
                if (v == par[u]) continue;
                if ((u == block_u && v == block_v) || (u == block_v && v == block_u)) continue;
                par[v] = u;
                st.push_back(v);
            }
        }
    }

    int max_h = 0;
    out_h.assign(n + 1, 0);
    for (int i = (int)order.size() - 1; i >= 0; --i) {
        int u = order[i];
        int h = 0;
        for (int v : adj[u]) {
            if (par[v] == u) {
                h = max(h, out_h[v] + 1);
            }
        }
        out_h[u] = h;
        max_h = max(max_h, h);
    }

    vector<vector<int>> by_h(max_h + 1);
    for (int u : order) by_h[out_h[u]].push_back(u);

    out_id.assign(n + 1, 0);
    int cur_id = 1;

    struct TrieNode {
        map<int, int> ch;
        vector<int> verts;
    };

    for (int h = 0; h <= max_h; ++h) {
        if (by_h[h].empty()) continue;
        if (h == 0) {
            for (int u : by_h[h]) out_id[u] = cur_id;
            cur_id++;
            continue;
        }
        vector<TrieNode> trie(1);
        vector<int> cids;
        for (int u : by_h[h]) {
            cids.clear();
            for (int v : adj[u]) {
                if (par[v] == u) cids.push_back(out_id[v]);
            }
            sort(cids.begin(), cids.end(), greater<int>());
            int node = 0;
            for (int id : cids) {
                auto it = trie[node].ch.find(id);
                if (it == trie[node].ch.end()) {
                    int nxt = (int)trie.size();
                    trie[node].ch[id] = nxt;
                    trie.emplace_back();
                    node = nxt;
                } else {
                    node = it->second;
                }
            }
            trie[node].verts.push_back(u);
        }

        // Iterative DFS on trie in increasing order of child keys
        vector<pair<int, map<int, int>::iterator>> stk;
        stk.reserve(trie.size());
        if (!trie[0].verts.empty()) {
            for (int u : trie[0].verts) out_id[u] = cur_id;
            cur_id++;
        }
        stk.push_back({0, trie[0].ch.begin()});
        while (!stk.empty()) {
            auto& [node, it] = stk.back();
            if (it == trie[node].ch.end()) {
                stk.pop_back();
                continue;
            }
            int nxt = it->second;
            ++it;
            if (!trie[nxt].verts.empty()) {
                for (int u : trie[nxt].verts) out_id[u] = cur_id;
                cur_id++;
            }
            stk.push_back({nxt, trie[nxt].ch.begin()});
        }
    }
}

pair<int, vector<int>> bfs_farthest(int start) {
    vector<int> dist(n + 1, -1), par(n + 1, 0);
    queue<int> q;
    q.push(start);
    dist[start] = 0;
    int far = start;
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        if (dist[u] > dist[far]) far = u;
        for (int v : adj[u]) {
            if (dist[v] == -1) {
                dist[v] = dist[u] + 1;
                par[v] = u;
                q.push(v);
            }
        }
    }
    return {far, par};
}

int get_lca(int u, int v) {
    if (depth_v[u] < depth_v[v]) swap(u, v);
    int diff = depth_v[u] - depth_v[v];
    for (int k = 0; k < LOGN; ++k) {
        if ((diff >> k) & 1) u = up_tbl[k][u];
    }
    if (u == v) return u;
    for (int k = LOGN - 1; k >= 0; --k) {
        if (up_tbl[k][u] != up_tbl[k][v]) {
            u = up_tbl[k][u];
            v = up_tbl[k][v];
        }
    }
    return up_tbl[0][u];
}

int kth_anc(int u, int k) {
    for (int i = 0; i < LOGN; ++i) {
        if ((k >> i) & 1) u = up_tbl[i][u];
    }
    return u;
}

// Number of z in P(R, x) \ {R} with down_id[z] > val
int count_anc_gt(int x, int val) {
    if (x == R) return 0;
    if (down_id[x] > val) return depth_v[x];
    int cur = x;
    for (int k = LOGN - 1; k >= 0; --k) {
        int anc = up_tbl[k][cur];
        if (anc != R && down_id[anc] <= val) {
            cur = anc;
        }
    }
    int p = parent_v[cur];
    return depth_v[p];
}

// f(x, y) for y not in P(R, x)
int get_f_caseB(int x, int y) {
    return fR[y] + depth_v[x] - count_anc_gt(x, down_id[y]);
}

// Deepest vertex on downward path [top_v, bot_v] with fR[v] <= r (0 if none)
int deepest_fR_le(int top_v, int bot_v, int r) {
    if (fR[top_v] > r) return 0;
    if (fR[bot_v] <= r) return bot_v;
    int cur = bot_v;
    for (int k = LOGN - 1; k >= 0; --k) {
        int anc = up_tbl[k][cur];
        if (depth_v[anc] > depth_v[top_v] && fR[anc] > r) {
            cur = anc;
        }
    }
    return parent_v[cur];
}

// Number of a in [a_top, a_bot] with down_id[a] > val
int count_path_gt(int a_top, int a_bot, int val) {
    if (down_id[a_top] <= val) return 0;
    if (down_id[a_bot] > val) return depth_v[a_bot] - depth_v[a_top] + 1;
    int cur = a_bot;
    for (int k = LOGN - 1; k >= 0; --k) {
        int anc = up_tbl[k][cur];
        if (depth_v[anc] > depth_v[a_top] && down_id[anc] <= val) {
            cur = anc;
        }
    }
    int p = parent_v[cur];
    return depth_v[p] - depth_v[a_top] + 1;
}

struct Seg {
    int l, r;     // height range [l, r]
    int top_pos;  // seg_pos of vertex at height r
};

vector<Seg> segsA, segsB;

void extract_segs(int top_v, int bot_v, vector<Seg>& out) {
    out.clear();
    int cur = bot_v;
    while (depth_v[cur] >= depth_v[top_v]) {
        int t = (depth_v[seg_top[cur]] < depth_v[top_v]) ? top_v : seg_top[cur];
        out.push_back({height_v[cur], height_v[t], seg_pos[t]});
        cur = parent_v[t];
    }
}

// Count pairs (a in [a_top, a_bot], b in [b_top, b_bot]) with down_id[a] > down_id[b]
long long count_cross_pairs(int a_top, int a_bot, int b_top, int b_bot) {
    extract_segs(a_top, a_bot, segsA);
    extract_segs(b_top, b_bot, segsB);

    long long ans = 0;
    long long rem_A = depth_v[a_bot] - depth_v[a_top] + 1;
    int ia = 0, ib = 0;
    int na = (int)segsA.size(), nb = (int)segsB.size();

    int la = segsA[0].l, ha = segsA[0].r, pa = segsA[0].top_pos;
    int lb = segsB[0].l, hb = segsB[0].r, pb = segsB[0].top_pos;

    while (ia < na && ib < nb) {
        if (lb < la) {
            int hi = min(hb, la - 1);
            ans += (long long)(hi - lb + 1) * rem_A;
            lb = hi + 1;
            if (lb > hb) {
                ++ib;
                if (ib < nb) { lb = segsB[ib].l; hb = segsB[ib].r; pb = segsB[ib].top_pos; }
            }
        } else if (la < lb) {
            int hi = min(ha, lb - 1);
            rem_A -= (hi - la + 1);
            la = hi + 1;
            if (la > ha) {
                ++ia;
                if (ia < na) { la = segsA[ia].l; ha = segsA[ia].r; pa = segsA[ia].top_pos; }
            }
        } else {
            int hi = min(ha, hb);
            int len = hi - la + 1;
            ans += (long long)len * (len - 1) / 2;
            ans += (long long)len * (rem_A - len);

            int u_hi = lp_arr[pa + (ha - hi)];
            int v_hi = lp_arr[pb + (hb - hi)];
            if (down_id[u_hi] > down_id[v_hi]) {
                int u_lo = lp_arr[pa + (ha - la)];
                int v_lo = lp_arr[pb + (hb - la)];
                if (down_id[u_lo] > down_id[v_lo]) {
                    ans += len;
                } else {
                    int lo_bs = la, hi_bs = hi;
                    while (lo_bs < hi_bs) {
                        int mid = (lo_bs + hi_bs) >> 1;
                        int um = lp_arr[pa + (ha - mid)];
                        int vm = lp_arr[pb + (hb - mid)];
                        if (down_id[um] > down_id[vm]) hi_bs = mid;
                        else lo_bs = mid + 1;
                    }
                    ans += (hi - lo_bs + 1);
                }
            }

            rem_A -= len;
            la = hi + 1;
            lb = hi + 1;
            if (la > ha) {
                ++ia;
                if (ia < na) { la = segsA[ia].l; ha = segsA[ia].r; pa = segsA[ia].top_pos; }
            }
            if (lb > hb) {
                ++ib;
                if (ib < nb) { lb = segsB[ib].l; hb = segsB[ib].r; pb = segsB[ib].top_pos; }
            }
        }
    }
    return ans;
}

// Count (x in [a_top, a_bot], y in [b_top, b_bot]) with f(x, y) <= r
// Assumes [a_top, a_bot] and [b_top, b_bot] are in disjoint subtrees of L
long long solve_cross(int a_top, int a_bot, int b_top, int b_bot, int r) {
    int b2 = deepest_fR_le(b_top, b_bot, r);
    if (b2 == 0) return 0;

    int p = depth_v[a_bot] - depth_v[a_top] + 1;
    int q = depth_v[b_bot] - depth_v[b_top] + 1;
    int j2 = depth_v[b2] - depth_v[b_top] + 1;

    // Binary search largest j1 in [0, j2] with k(j1) + r - fR[b_j1] >= p
    int lo = 0, hi = j2;
    while (lo < hi) {
        int mid = (lo + hi + 1) >> 1;
        int bj = kth_anc(b_bot, q - mid);
        int kj = count_path_gt(a_top, a_bot, down_id[bj]);
        if ((long long)kj + r - fR[bj] >= p) lo = mid;
        else hi = mid - 1;
    }
    int j1 = lo;

    long long ans = (long long)j1 * p;
    if (j1 < j2) {
        int b_start = kth_anc(b_bot, q - (j1 + 1));
        long long sum_fR = pref_fR[b2] - pref_fR[parent_v[b_start]];
        ans += (long long)(j2 - j1) * r - sum_fR;
        ans += count_cross_pairs(a_top, a_bot, b_start, b2);
    }
    return ans;
}

long long solve_same_side(int top_v, int bot_v, int r) {
    long long len = depth_v[bot_v] - depth_v[top_v] + 1;
    long long k = min<long long>(len, r);
    // y ancestor of x (including x == y)
    long long ans = k * len - k * (k - 1) / 2;
    // x proper ancestor of y: f(x, y) = fR[y] <= r
    int y_star = deepest_fR_le(top_v, bot_v, r);
    if (y_star != 0) {
        long long m_cnt = depth_v[y_star] - depth_v[top_v];
        ans += m_cnt * (m_cnt + 1) / 2;
    }
    return ans;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    string unused_c;
    if (!(cin >> unused_c >> n)) return 0;

    adj.assign(n + 1, {});
    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    // 1. Find diameter and center R
    auto [u_end, _p1] = bfs_farthest(1);
    auto [v_end, par_d] = bfs_farthest(u_end);
    vector<int> diam;
    for (int cur = v_end; cur != 0; cur = par_d[cur]) diam.push_back(cur);
    int D = (int)diam.size() - 1;
    if (D % 2 == 0) {
        R = diam[D / 2];
    } else {
        int r1 = diam[D / 2], r2 = diam[D / 2 + 1];
        vector<int> tmp_id, tmp_h;
        compute_down_ids({r1, r2}, r1, r2, tmp_id, tmp_h);
        R = (tmp_id[r1] >= tmp_id[r2]) ? r1 : r2;
    }

    // 2. Compute down_id and height for tree rooted at R
    compute_down_ids({R}, -1, -1, down_id, height_v);

    // 3. BFS/DFS from R for parent, depth, binary lifting, heavy child, fR, pref_fR
    parent_v.assign(n + 1, 0);
    depth_v.assign(n + 1, 0);
    up_tbl.assign(LOGN, vector<int>(n + 1, R));

    vector<int> order;
    order.reserve(n);
    {
        vector<int> st = {R};
        while (!st.empty()) {
            int u = st.back();
            st.pop_back();
            order.push_back(u);
            for (int v : adj[u]) {
                if (v == parent_v[u]) continue;
                parent_v[v] = u;
                depth_v[v] = depth_v[u] + 1;
                up_tbl[0][v] = u;
                st.push_back(v);
            }
        }
    }
    for (int k = 1; k < LOGN; ++k) {
        for (int i = 1; i <= n; ++i) {
            up_tbl[k][i] = up_tbl[k - 1][up_tbl[k - 1][i]];
        }
    }

    // Compute fR[v]
    int max_id = 0;
    for (int i = 1; i <= n; ++i) if (i != R) max_id = max(max_id, down_id[i]);
    vector<int> id_cnt(max_id + 2, 0);
    for (int i = 1; i <= n; ++i) if (i != R) id_cnt[down_id[i]]++;
    vector<int> gt_cnt(max_id + 2, 0);
    for (int i = max_id; i >= 1; --i) gt_cnt[i] = gt_cnt[i + 1] + id_cnt[i + 1];

    fR.assign(n + 1, 0);
    fR[R] = 1;
    for (int i = 1; i <= n; ++i) if (i != R) fR[i] = 2 + gt_cnt[down_id[i]];

    pref_fR.assign(n + 1, 0);
    for (int u : order) {
        pref_fR[u] = fR[u] + (u == R ? 0 : pref_fR[parent_v[u]]);
    }

    // 4. Long-path + branching decomposition
    heavy_c.assign(n + 1, 0);
    for (int u : order) {
        int max_ch_h = -1, cnt_max = 0, hc = 0;
        for (int v : adj[u]) {
            if (parent_v[v] != u) continue;
            if (height_v[v] > max_ch_h) {
                max_ch_h = height_v[v];
                cnt_max = 1;
                hc = v;
            } else if (height_v[v] == max_ch_h) {
                cnt_max++;
            }
        }
        // Only link heavy child if u is NOT a branching vertex
        if (cnt_max == 1) heavy_c[u] = hc;
    }

    seg_top.assign(n + 1, 0);
    seg_pos.assign(n + 1, 0);
    lp_arr.reserve(n);
    for (int u : order) {
        if (u == R || heavy_c[parent_v[u]] != u) {
            for (int cur = u; cur != 0; cur = heavy_c[cur]) {
                seg_top[cur] = u;
                seg_pos[cur] = (int)lp_arr.size();
                lp_arr.push_back(cur);
            }
        }
    }

    // 5. Answer queries
    cin >> m;
    while (m--) {
        int s, t, ox, oy, r;
        cin >> s >> t >> ox >> oy >> r;

        if (s == t) {
            cout << 1 << '\n';
            continue;
        }

        int L = get_lca(s, t);

        if (ox == 0 && oy == 0) {
            int f_val;
            if (L == t) {
                f_val = 1 + depth_v[s] - depth_v[t];
            } else {
                f_val = get_f_caseB(s, t);
            }
            cout << (f_val <= r ? 1 : 0) << '\n';
        } else if (ox == 0 && oy == 1) {
            long long ans = min<long long>(depth_v[s] - depth_v[L] + 1, r);
            if (t != L) {
                int c_t = kth_anc(t, depth_v[t] - depth_v[L] - 1);
                if (get_f_caseB(s, c_t) <= r) {
                    int lo = 0, hi = depth_v[t] - depth_v[c_t];
                    while (lo < hi) {
                        int mid = (lo + hi + 1) >> 1;
                        int y = kth_anc(t, depth_v[t] - depth_v[c_t] - mid);
                        if (get_f_caseB(s, y) <= r) lo = mid;
                        else hi = mid - 1;
                    }
                    ans += lo + 1;
                }
            }
            cout << ans << '\n';
        } else if (ox == 1 && oy == 0) {
            long long ans = 1; // x == t
            if (t != L) {
                if (fR[t] <= r) ans += depth_v[t] - depth_v[L];
            }
            if (s != L) {
                if (t == L) {
                    ans += min<long long>(depth_v[s] - depth_v[L], r - 1);
                } else if (fR[t] <= r) {
                    int c_s = kth_anc(s, depth_v[s] - depth_v[L] - 1);
                    int k_gt = count_path_gt(c_s, s, down_id[t]);
                    ans += min<long long>(depth_v[s] - depth_v[L], (long long)k_gt + r - fR[t]);
                }
            }
            cout << ans << '\n';
        } else {
            long long ans = solve_same_side(L, s, r);
            if (t != L) {
                int c_t = kth_anc(t, depth_v[t] - depth_v[L] - 1);
                ans += solve_same_side(c_t, t, r);
                // x == L, y in B
                int y_star = deepest_fR_le(c_t, t, r);
                if (y_star != 0) ans += depth_v[y_star] - depth_v[c_t] + 1;
                // x in B, y == L
                ans += min<long long>(depth_v[t] - depth_v[L], r - 1);

                if (s != L) {
                    int c_s = kth_anc(s, depth_v[s] - depth_v[L] - 1);
                    ans += solve_cross(c_s, s, c_t, t, r);
                    ans += solve_cross(c_t, t, c_s, s, r);
                }
            }
            cout << ans << '\n';
        }
    }

    return 0;
}

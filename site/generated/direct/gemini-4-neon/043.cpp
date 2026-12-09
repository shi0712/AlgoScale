#include <array>
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <numeric>
#include <cstdint>
#include <cstring>

using namespace std;

struct Edge {
    uint16_t u, v;
};

int N_orig, N;
int16_t ans[3002][3002];

// Hopcroft-Karp bipartite matching on (m, m) vertices using CSR storage
struct BipartiteMatcher {
    int m;
    vector<int> start, cur;
    vector<uint16_t> to;
    vector<int> matchA, matchB, dist, q;

    void init(int m_, const vector<Edge>& edges) {
        m = m_;
        int E = (int)edges.size();
        start.assign(m + 1, 0);
        for (int i = 0; i < E; ++i) {
            start[edges[i].u + 1]++;
        }
        for (int i = 0; i < m; ++i) {
            start[i + 1] += start[i];
        }
        cur = start;
        to.resize(E);
        for (int i = 0; i < E; ++i) {
            to[cur[edges[i].u]++] = edges[i].v;
        }
        matchA.assign(m, -1);
        matchB.assign(m, -1);
        dist.resize(m);
        q.resize(m);
    }

    bool bfs() {
        int qh = 0, qt = 0;
        bool found = false;
        for (int u = 0; u < m; ++u) {
            if (matchA[u] == -1) {
                dist[u] = 0;
                q[qt++] = u;
            } else {
                dist[u] = -1;
            }
        }
        while (qh < qt) {
            int u = q[qh++];
            int du = dist[u] + 1;
            int end_u = start[u + 1];
            for (int e = start[u]; e < end_u; ++e) {
                int v = to[e];
                int u2 = matchB[v];
                if (u2 == -1) {
                    found = true;
                } else if (dist[u2] == -1) {
                    dist[u2] = du;
                    q[qt++] = u2;
                }
            }
        }
        return found;
    }

    bool dfs(int u) {
        int end_u = start[u + 1];
        for (int& e = cur[u]; e < end_u; ++e) {
            int v = to[e];
            int u2 = matchB[v];
            if (u2 == -1 || (dist[u2] == dist[u] + 1 && dfs(u2))) {
                matchA[u] = v;
                matchB[v] = u;
                return true;
            }
        }
        dist[u] = -1;
        return false;
    }

    void solve() {
        // Greedy initial matching
        for (int u = 0; u < m; ++u) {
            int end_u = start[u + 1];
            for (int e = start[u]; e < end_u; ++e) {
                int v = to[e];
                if (matchB[v] == -1) {
                    matchA[u] = v;
                    matchB[v] = u;
                    break;
                }
            }
        }
        while (bfs()) {
            for (int u = 0; u < m; ++u) cur[u] = start[u];
            for (int u = 0; u < m; ++u) {
                if (matchA[u] == -1) {
                    dfs(u);
                }
            }
        }
    }
};

// Euler tour splitter for even-degree regular bipartite graphs using CSR storage
struct EulerSplitter {
    vector<int> start, cur;
    vector<uint32_t> adj_eid;
    vector<uint8_t> used;
    vector<int> st_v, st_e;

    void split(int m, const vector<Edge>& edges, vector<Edge>& left_edges, vector<Edge>& right_edges) {
        int V = 2 * m;
        int E = (int)edges.size();
        start.assign(V + 1, 0);
        for (int i = 0; i < E; ++i) {
            start[edges[i].u + 1]++;
            start[m + edges[i].v + 1]++;
        }
        for (int i = 0; i < V; ++i) {
            start[i + 1] += start[i];
        }
        cur = start;
        adj_eid.resize(2 * E);
        for (int i = 0; i < E; ++i) {
            adj_eid[cur[edges[i].u]++] = (uint32_t)i;
            adj_eid[cur[m + edges[i].v]++] = (uint32_t)i;
        }
        for (int i = 0; i < V; ++i) cur[i] = start[i];
        used.assign(E, 0);

        left_edges.clear();
        right_edges.clear();
        left_edges.reserve(E / 2);
        right_edges.reserve(E / 2);

        st_v.clear();
        st_e.clear();

        int parity = 0;
        for (int s = 0; s < V; ++s) {
            while (cur[s] < start[s + 1] && used[adj_eid[cur[s]]]) cur[s]++;
            if (cur[s] == start[s + 1]) continue;
            st_v.push_back(s);
            st_e.push_back(-1);
            while (!st_v.empty()) {
                int u = st_v.back();
                int& p = cur[u];
                int end_u = start[u + 1];
                while (p < end_u && used[adj_eid[p]]) {
                    p++;
                }
                if (p < end_u) {
                    uint32_t eid = adj_eid[p++];
                    used[eid] = 1;
                    int v = (u < m) ? (m + (int)edges[eid].v) : (int)edges[eid].u;
                    st_v.push_back(v);
                    st_e.push_back((int)eid);
                } else {
                    int eid = st_e.back();
                    st_v.pop_back();
                    st_e.pop_back();
                    if (eid != -1) {
                        if (parity == 0) left_edges.push_back(edges[eid]);
                        else right_edges.push_back(edges[eid]);
                        parity ^= 1;
                    }
                }
            }
        }
    }
};

BipartiteMatcher matcher;
EulerSplitter splitter;
vector<int> A_nodes, B_nodes;

void color_regular_bipartite(int m, int d, vector<Edge>& edges, int color_start) {
    if (d == 0) return;
    if (d == 1) {
        for (const auto& e : edges) {
            int u = A_nodes[e.u];
            int v = B_nodes[e.v];
            ans[u][v] = ans[v][u] = (int16_t)color_start;
        }
        return;
    }
    if (d & 1) {
        matcher.init(m, edges);
        matcher.solve();
        vector<Edge> rem;
        rem.reserve(edges.size() - m);
        for (const auto& e : edges) {
            if (matcher.matchA[e.u] == e.v) {
                int u = A_nodes[e.u];
                int v = B_nodes[e.v];
                ans[u][v] = ans[v][u] = (int16_t)color_start;
                matcher.matchA[e.u] = -2;
            } else {
                rem.push_back(e);
            }
        }
        edges.swap(rem);
        vector<Edge>().swap(rem);
        d -= 1;
        color_start += 1;
    }
    vector<Edge> left_e, right_e;
    splitter.split(m, edges, left_e, right_e);
    vector<Edge>().swap(edges);
    color_regular_bipartite(m, d / 2, left_e, color_start);
    color_regular_bipartite(m, d / 2, right_e, color_start + d / 2);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> N_orig)) return 0;
    vector<string> S(N_orig);
    for (int i = 0; i < N_orig; ++i) {
        cin >> S[i];
    }

    // Build complement graph (2-regular)
    vector<array<int, 2>> comp_adj(N_orig + 1, {-1, -1});
    vector<int> deg(N_orig + 1, 0);
    for (int i = 0; i < N_orig; ++i) {
        for (int j = i + 1; j < N_orig; ++j) {
            if (S[i][j] == '0') {
                comp_adj[i][deg[i]++] = j;
                comp_adj[j][deg[j]++] = i;
            }
        }
    }
    vector<string>().swap(S);

    N = N_orig;
    int sub_u = -1, sub_v = -1;
    if (N_orig & 1) {
        // Subdivide one edge of the complement graph with dummy vertex N_orig
        sub_u = 0;
        sub_v = comp_adj[0][0];
        for (int k = 0; k < 2; ++k) {
            if (comp_adj[sub_u][k] == sub_v) comp_adj[sub_u][k] = N_orig;
            if (comp_adj[sub_v][k] == sub_u) comp_adj[sub_v][k] = N_orig;
        }
        comp_adj[N_orig][0] = sub_u;
        comp_adj[N_orig][1] = sub_v;
        N = N_orig + 1;
    }

    // Decompose the 2-regular complement graph into cycles
    vector<uint8_t> vis(N, 0);
    vector<vector<int>> even_cycles, odd_cycles;
    for (int i = 0; i < N; ++i) {
        if (!vis[i]) {
            vector<int> cyc;
            int cur = i, prev = -1;
            while (!vis[cur]) {
                vis[cur] = 1;
                cyc.push_back(cur);
                int nxt = (comp_adj[cur][0] == prev) ? comp_adj[cur][1] : comp_adj[cur][0];
                prev = cur;
                cur = nxt;
            }
            if (cyc.size() % 2 == 0) even_cycles.push_back(move(cyc));
            else odd_cycles.push_back(move(cyc));
        }
    }

    int m = N / 2;
    int p = (int)odd_cycles.size() / 2;
    A_nodes.clear();
    B_nodes.clear();
    vector<pair<int, int>> F_A, F_B;
    vector<uint8_t> in_FA(N, 0), in_FB(N, 0);

    for (const auto& cyc : even_cycles) {
        for (size_t i = 0; i < cyc.size(); ++i) {
            if (i % 2 == 0) A_nodes.push_back(cyc[i]);
            else B_nodes.push_back(cyc[i]);
        }
    }
    for (int idx = 0; idx < p; ++idx) {
        const auto& cycA = odd_cycles[idx];
        for (size_t i = 0; i < cycA.size(); ++i) {
            if (i % 2 == 0) A_nodes.push_back(cycA[i]);
            else B_nodes.push_back(cycA[i]);
        }
        F_A.push_back({cycA.front(), cycA.back()});
        in_FA[cycA.front()] = in_FA[cycA.back()] = 1;

        const auto& cycB = odd_cycles[p + idx];
        for (size_t i = 0; i < cycB.size(); ++i) {
            if (i % 2 == 0) B_nodes.push_back(cycB[i]);
            else A_nodes.push_back(cycB[i]);
        }
        F_B.push_back({cycB.front(), cycB.back()});
        in_FB[cycB.front()] = in_FB[cycB.back()] = 1;
    }

    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            ans[i][j] = -1;
        }
    }

    auto is_comp_edge = [&](int u, int v) {
        return comp_adj[u][0] == v || comp_adj[u][1] == v;
    };

    if (m % 2 == 0) {
        // Place F_A and F_B inside color 1 of the standard (m-1)-edge-coloring of K_m
        vector<int> posA(m, -1), posB(m, -1);
        vector<pair<int, int>> pairs;
        pairs.reserve(m / 2);
        pairs.push_back({0, m - 1});
        for (int d = 1; d < m / 2; ++d) {
            pairs.push_back({m - 1 - d, d});
        }
        for (int i = 0; i < p; ++i) {
            posA[pairs[i].first] = F_A[i].first;
            posA[pairs[i].second] = F_A[i].second;
            posB[pairs[i].first] = F_B[i].first;
            posB[pairs[i].second] = F_B[i].second;
        }
        int ptrA = 0, ptrB = 0;
        for (int i = 0; i < m; ++i) {
            if (posA[i] == -1) {
                while (in_FA[A_nodes[ptrA]]) ptrA++;
                posA[i] = A_nodes[ptrA++];
            }
            if (posB[i] == -1) {
                while (in_FB[B_nodes[ptrB]]) ptrB++;
                posB[i] = B_nodes[ptrB++];
            }
        }
        A_nodes = move(posA);
        B_nodes = move(posB);

        // Color G[A] and G[B] with colors 1..m-1
        for (int c = 0; c < m - 1; ++c) {
            int col = c + 1;
            auto add_pair = [&](int i, int j) {
                int uA = A_nodes[i], vA = A_nodes[j];
                if (!is_comp_edge(uA, vA)) ans[uA][vA] = ans[vA][uA] = (int16_t)col;
                int uB = B_nodes[i], vB = B_nodes[j];
                if (!is_comp_edge(uB, vB)) ans[uB][vB] = ans[vB][uB] = (int16_t)col;
            };
            add_pair(c, m - 1);
            for (int d = 1; d < m / 2; ++d) {
                int i = (c - d + m - 1) % (m - 1);
                int j = (c + d) % (m - 1);
                add_pair(i, j);
            }
        }

        // Color matching between V(F_A) and V(F_B) with color 1
        vector<int> removed_match(m, -1);
        for (int i = 0; i < p; ++i) {
            int p1 = pairs[i].first, p2 = pairs[i].second;
            ans[A_nodes[p1]][B_nodes[p1]] = ans[B_nodes[p1]][A_nodes[p1]] = 1;
            ans[A_nodes[p2]][B_nodes[p2]] = ans[B_nodes[p2]][A_nodes[p2]] = 1;
            removed_match[p1] = p1;
            removed_match[p2] = p2;
        }

        // Color remaining (m-2)-regular bipartite graph with colors m..2m-3
        vector<Edge> bip_edges;
        bip_edges.reserve(m * (m - 2));
        for (int i = 0; i < m; ++i) {
            int u = A_nodes[i];
            for (int j = 0; j < m; ++j) {
                if (removed_match[i] == j) continue;
                int v = B_nodes[j];
                if (!is_comp_edge(u, v)) {
                    bip_edges.push_back({(uint16_t)i, (uint16_t)j});
                }
            }
        }
        color_regular_bipartite(m, m - 2, bip_edges, m);
    } else {
        // m is odd (m >= 3)
        int a0_idx = -1, b0_idx = -1;
        for (int i = 0; i < m && a0_idx == -1; ++i) {
            if (in_FA[A_nodes[i]]) continue;
            for (int j = 0; j < m; ++j) {
                if (in_FB[B_nodes[j]]) continue;
                if (!is_comp_edge(A_nodes[i], B_nodes[j])) {
                    a0_idx = i;
                    b0_idx = j;
                    break;
                }
            }
        }

        swap(A_nodes[0], A_nodes[a0_idx]);
        swap(B_nodes[0], B_nodes[b0_idx]);

        // Extend (a0, b0) to a perfect matching M_all of G[A, B]
        vector<Edge> sub_edges;
        sub_edges.reserve((m - 1) * (m - 1));
        for (int i = 1; i < m; ++i) {
            int u = A_nodes[i];
            for (int j = 1; j < m; ++j) {
                int v = B_nodes[j];
                if (!is_comp_edge(u, v)) {
                    sub_edges.push_back({(uint16_t)(i - 1), (uint16_t)(j - 1)});
                }
            }
        }
        matcher.init(m - 1, sub_edges);
        matcher.solve();
        vector<Edge>().swap(sub_edges);

        vector<int> new_B(m);
        new_B[0] = B_nodes[0];
        for (int i = 1; i < m; ++i) {
            new_B[i] = B_nodes[matcher.matchA[i - 1] + 1];
        }
        B_nodes = move(new_B);

        // Color K_m \ F with colors 1..m so color 1 contains F and misses nodes[0],
        // and color c+1 misses nodes[c] for all 0 <= c < m
        auto color_half = [&](const vector<int>& nodes, const vector<pair<int, int>>& F, const vector<uint8_t>& in_F) {
            vector<int> temp_to_orig_idx(m, -1);
            vector<int> node_to_orig_idx(N, -1);
            for (int i = 0; i < m; ++i) node_to_orig_idx[nodes[i]] = i;

            temp_to_orig_idx[0] = 0;
            for (int d = 1; d <= p; ++d) {
                temp_to_orig_idx[d] = node_to_orig_idx[F[d - 1].first];
                temp_to_orig_idx[m - d] = node_to_orig_idx[F[d - 1].second];
            }
            int ptr = 1;
            for (int t = 1; t < m; ++t) {
                if (temp_to_orig_idx[t] == -1) {
                    while (in_F[nodes[ptr]]) ptr++;
                    temp_to_orig_idx[t] = ptr++;
                }
            }

            vector<int> tc_to_final(m);
            for (int tc = 0; tc < m; ++tc) {
                tc_to_final[tc] = temp_to_orig_idx[tc] + 1;
            }

            int half = (m + 1) / 2;
            for (int t1 = 0; t1 < m; ++t1) {
                int u = nodes[temp_to_orig_idx[t1]];
                for (int t2 = t1 + 1; t2 < m; ++t2) {
                    int v = nodes[temp_to_orig_idx[t2]];
                    if (is_comp_edge(u, v)) continue;
                    int tc = ((t1 + t2) * half) % m;
                    int col = tc_to_final[tc];
                    ans[u][v] = ans[v][u] = (int16_t)col;
                }
            }
        };

        color_half(A_nodes, F_A, in_FA);
        color_half(B_nodes, F_B, in_FB);

        // Color M_all: (A_nodes[i], B_nodes[i]) gets color i + 1
        for (int i = 0; i < m; ++i) {
            int u = A_nodes[i], v = B_nodes[i];
            ans[u][v] = ans[v][u] = (int16_t)(i + 1);
        }

        // Build matching M_0* between V(F_A) and V(F_B) disjoint from M_all, colored 1
        vector<int> fa_idx, fb_idx;
        for (int i = 0; i < m; ++i) {
            if (in_FA[A_nodes[i]]) fa_idx.push_back(i);
            if (in_FB[B_nodes[i]]) fb_idx.push_back(i);
        }

        vector<int> common, onlyA, onlyB;
        vector<uint8_t> is_fb_idx(m, 0), is_fa_idx(m, 0);
        for (int j : fb_idx) is_fb_idx[j] = 1;
        for (int i : fa_idx) {
            is_fa_idx[i] = 1;
            if (is_fb_idx[i]) common.push_back(i);
            else onlyA.push_back(i);
        }
        for (int j : fb_idx) {
            if (!is_fa_idx[j]) onlyB.push_back(j);
        }
        vector<int> ordA = common, ordB = common;
        ordA.insert(ordA.end(), onlyA.begin(), onlyA.end());
        ordB.insert(ordB.end(), onlyB.begin(), onlyB.end());

        vector<int> m0_match(m, -1);
        if (p > 0) {
            int sz = 2 * p;
            for (int k = 0; k < sz; ++k) {
                int i = ordA[k];
                int j = ordB[(k + 1) % sz];
                m0_match[i] = j;
                int u = A_nodes[i], v = B_nodes[j];
                ans[u][v] = ans[v][u] = 1;
            }
        }

        // Color remaining (m-3)-regular bipartite graph with colors m+1..2m-3
        vector<Edge> bip_edges;
        bip_edges.reserve(m * (m - 3));
        for (int i = 0; i < m; ++i) {
            int u = A_nodes[i];
            for (int j = 0; j < m; ++j) {
                if (i == j || m0_match[i] == j) continue;
                int v = B_nodes[j];
                if (!is_comp_edge(u, v)) {
                    bip_edges.push_back({(uint16_t)i, (uint16_t)j});
                }
            }
        }
        color_regular_bipartite(m, m - 3, bip_edges, m + 1);
    }

    if (N_orig & 1) {
        ans[sub_u][sub_v] = ans[sub_v][sub_u] = -1;
    }

    int C = N - 3;
    string out_buf;
    out_buf.reserve(N_orig * 6 + 32);
    cout << C << '\n';
    for (int i = 0; i < N_orig; ++i) {
        out_buf.clear();
        for (int j = 0; j < N_orig; ++j) {
            if (j) out_buf.push_back(' ');
            int val = ans[i][j];
            if (val == -1) {
                out_buf.push_back('-');
                out_buf.push_back('1');
            } else {
                char tmp[8];
                int len = 0;
                while (val > 0) {
                    tmp[len++] = char('0' + (val % 10));
                    val /= 10;
                }
                while (len--) out_buf.push_back(tmp[len]);
            }
        }
        out_buf.push_back('\n');
        cout.write(out_buf.data(), out_buf.size());
    }

    return 0;
}

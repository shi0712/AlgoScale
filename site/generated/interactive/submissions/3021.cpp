#include <bits/stdc++.h>
using namespace std;

int n, m;
vector<int> U, V;
vector<vector<pair<int,int>>> adj;

struct DSU {
    vector<int> p;
    DSU(int n = 0) { init(n); }
    void init(int n) {
        p.resize(n);
        iota(p.begin(), p.end(), 0);
    }
    int find(int x) { return p[x] == x ? x : p[x] = find(p[x]); }
    void unite(int a, int b) { p[find(a)] = find(b); }
};

vector<int> disc, low, parent, estack;
vector<vector<int>> blocks;
int timer = 0;

void dfs(int u, int pe) {
    disc[u] = low[u] = ++timer;
    int children = 0;
    for (auto [v, eid] : adj[u]) {
        if (eid == pe) continue;
        if (!disc[v]) {
            estack.push_back(eid);
            parent[v] = u;
            ++children;
            dfs(v, eid);
            low[u] = min(low[u], low[v]);
            if (low[v] >= disc[u]) {
                vector<int> block;
                while (true) {
                    int e = estack.back();
                    estack.pop_back();
                    block.push_back(e);
                    if (e == eid) break;
                }
                blocks.push_back(block);
            }
        } else if (disc[v] < disc[u]) {
            estack.push_back(eid);
            low[u] = min(low[u], disc[v]);
        }
    }
}

vector<int> edge_block_id;
vector<int> royal_edges;

vector<int> E_B, V_B;
vector<vector<pair<int,int>>> local_adj;
vector<int> F_B;
vector<vector<int>> T_v;
vector<int> e_v;
vector<bool> v_init;
vector<int> ans1, ans2;
vector<int> rel;
vector<bool> visited;

int do_query(int e, int v) {
    if (!v_init[v]) {
        vector<int> tree;
        vector<bool> vis(n, false);
        vis[v] = true;
        int start = -1;
        for (int u : V_B) {
            if (u != v) { start = u; break; }
        }
        stack<int> st;
        st.push(start);
        vis[start] = true;
        while (!st.empty()) {
            int u = st.top();
            st.pop();
            for (auto [w, eid] : local_adj[u]) {
                if (!vis[w]) {
                    vis[w] = true;
                    tree.push_back(eid);
                    st.push(w);
                }
            }
        }
        int ev = -1;
        for (auto [w, eid] : local_adj[v]) {
            ev = eid;
            break;
        }
        T_v[v] = tree;
        e_v[v] = ev;
        v_init[v] = true;
    }

    vector<int> qedges = T_v[v];
    auto it = find(qedges.begin(), qedges.end(), e_v[v]);
    if (it != qedges.end()) qedges.erase(it);
    qedges.push_back(e);
    qedges.insert(qedges.end(), F_B.begin(), F_B.end());

    string s = "?";
    for (int x : qedges) {
        s += " " + to_string(x);
    }
    s += "\n";
    fwrite(s.c_str(), 1, s.size(), stdout);
    fflush(stdout);

    int ans;
    scanf("%d", &ans);
    return ans;
}

int get_ans(int e, int v) {
    if (v == U[e]) {
        if (ans1[e] == -1) ans1[e] = do_query(e, v);
        return ans1[e];
    } else {
        if (ans2[e] == -1) ans2[e] = do_query(e, v);
        return ans2[e];
    }
}

void process_block(int bid, const vector<int>& block) {
    E_B = block;

    vector<bool> inV(n, false);
    V_B.clear();
    for (int e : E_B) {
        if (!inV[U[e]]) {
            inV[U[e]] = true;
            V_B.push_back(U[e]);
        }
        if (!inV[V[e]]) {
            inV[V[e]] = true;
            V_B.push_back(V[e]);
        }
    }

    local_adj.assign(n, {});
    for (int e : E_B) {
        int u = U[e], v = V[e];
        local_adj[u].push_back({v, e});
        local_adj[v].push_back({u, e});
    }

    F_B.clear();
    DSU dsu(n);
    int rootV = V_B[0];
    for (int v : V_B) dsu.unite(v, rootV);
    for (int e = 0; e < m; ++e) {
        if (edge_block_id[e] == bid) continue;
        int u = U[e], v = V[e];
        if (dsu.find(u) != dsu.find(v)) {
            dsu.unite(u, v);
            F_B.push_back(e);
        }
    }

    for (int e : E_B) {
        ans1[e] = ans2[e] = -1;
        rel[e] = 0;
        visited[e] = false;
    }
    v_init.assign(n, false);
    T_v.assign(n, {});
    e_v.assign(n, -1);

    queue<int> q;
    int e0 = E_B[0];
    rel[e0] = 0;
    visited[e0] = true;
    q.push(e0);

    vector<bool> expanded(n, false);

    while (!q.empty()) {
        int e = q.front();
        q.pop();

        for (int v : {U[e], V[e]}) {
            if (expanded[v]) continue;
            expanded[v] = true;

            if (!v_init[v]) {
                vector<int> tree;
                vector<bool> vis(n, false);
                vis[v] = true;
                int start = -1;
                for (int u : V_B) {
                    if (u != v) { start = u; break; }
                }
                stack<int> st;
                st.push(start);
                vis[start] = true;
                while (!st.empty()) {
                    int u = st.top();
                    st.pop();
                    for (auto [w, eid] : local_adj[u]) {
                        if (!vis[w]) {
                            vis[w] = true;
                            tree.push_back(eid);
                            st.push(w);
                        }
                    }
                }
                int ev = -1;
                for (auto [w, eid] : local_adj[v]) {
                    ev = eid;
                    break;
                }
                T_v[v] = tree;
                e_v[v] = ev;
                v_init[v] = true;
            }

            vector<int> unvisited_f;
            for (auto [w, f] : local_adj[v]) {
                if (!visited[f]) unvisited_f.push_back(f);
            }

            if (!unvisited_f.empty()) {
                int ans_e = get_ans(e, v);
                for (int f : unvisited_f) {
                    int ans_f = get_ans(f, v);
                    rel[f] = rel[e] + ans_f - ans_e;
                    visited[f] = true;
                    q.push(f);
                }
            }
        }
    }

    int sum_rel = 0;
    for (int e : E_B) sum_rel += rel[e];
    int sum_x = (int)V_B.size() - 1;
    int t = (sum_x - sum_rel) / (int)E_B.size();

    for (int e : E_B) {
        if (rel[e] + t == 1) {
            royal_edges.push_back(e);
        }
    }
}

int main() {
    scanf("%d %d", &n, &m);
    U.resize(m);
    V.resize(m);
    adj.assign(n, {});
    for (int i = 0; i < m; ++i) {
        int u, v;
        scanf("%d %d", &u, &v);
        U[i] = u;
        V[i] = v;
        adj[u].push_back({v, i});
        adj[v].push_back({u, i});
    }

    disc.assign(n, 0);
    low.assign(n, 0);
    parent.assign(n, -1);
    timer = 0;

    for (int i = 0; i < n; ++i) {
        if (!disc[i]) dfs(i, -1);
    }

    if (!estack.empty()) {
        vector<int> block;
        while (!estack.empty()) {
            block.push_back(estack.back());
            estack.pop_back();
        }
        blocks.push_back(block);
    }

    edge_block_id.assign(m, -1);
    for (int i = 0; i < (int)blocks.size(); ++i) {
        for (int e : blocks[i]) edge_block_id[e] = i;
    }

    ans1.assign(m, -1);
    ans2.assign(m, -1);
    rel.assign(m, 0);
    visited.assign(m, false);

    for (int i = 0; i < (int)blocks.size(); ++i) {
        process_block(i, blocks[i]);
    }

    string s = "!";
    for (int e : royal_edges) {
        s += " " + to_string(e);
    }
    s += "\n";
    fwrite(s.c_str(), 1, s.size(), stdout);
    fflush(stdout);

    return 0;
}

#include <bits/stdc++.h>
using namespace std;

const int MAXN = 505;
const int MAXM = 125005;

int n, m;
int U[MAXM], V[MAXM];
vector<int> adj[MAXN];
vector<vector<int>> blocks;

vector<int> disc, low, parent, parent_edge;
vector<int> edge_stack;
int timer;
vector<vector<int>> block_edges;

void dfs_tarjan(int u) {
    disc[u] = low[u] = timer++;
    for (int eid : adj[u]) {
        int v = (U[eid] == u) ? V[eid] : U[eid];
        if (eid == parent_edge[u]) continue;
        if (disc[v] == -1) {
            parent[v] = u;
            parent_edge[v] = eid;
            edge_stack.push_back(eid);
            dfs_tarjan(v);
            low[u] = min(low[u], low[v]);
            if (low[v] >= disc[u]) {
                vector<int> block;
                while (true) {
                    int top = edge_stack.back(); edge_stack.pop_back();
                    block.push_back(top);
                    if (top == eid) break;
                }
                block_edges.push_back(block);
            }
        } else if (disc[v] < disc[u]) {
            low[u] = min(low[u], disc[v]);
            edge_stack.push_back(eid);
        }
    }
}

struct DSU {
    vector<int> parent, val;
    DSU(int n) {
        parent.resize(n);
        val.resize(n, 0);
        iota(parent.begin(), parent.end(), 0);
    }
    int find(int i) {
        if (parent[i] == i) return i;
        int p = parent[i];
        int root = find(p);
        val[i] += val[p];
        parent[i] = root;
        return root;
    }
    void unite(int i, int j, int d) {
        int ri = find(i), rj = find(j);
        if (ri == rj) return;
        parent[ri] = rj;
        val[ri] = d - val[i] + val[j];
    }
};

vector<int> T_all_edges;
int base_ans;
bool royal[MAXM];

char outbuf[10000];
int outlen;
void append_int(int x) {
    if (x == 0) { outbuf[outlen++] = '0'; return; }
    char tmp[10]; int n=0;
    while (x) { tmp[n++] = '0' + x%10; x/=10; }
    while (n--) outbuf[outlen++] = tmp[n];
}

int ask_base() {
    outlen = 0;
    outbuf[outlen++] = '?';
    outbuf[outlen++] = ' ';
    for (int x : T_all_edges) {
        append_int(x);
        outbuf[outlen++] = ' ';
    }
    outbuf[outlen++] = '\n';
    fwrite(outbuf, 1, outlen, stdout);
    fflush(stdout);
    int ans;
    scanf("%d", &ans);
    return ans;
}

int ask_swap(int f, int e) {
    outlen = 0;
    outbuf[outlen++] = '?';
    outbuf[outlen++] = ' ';
    for (int x : T_all_edges) {
        if (x == f) continue;
        append_int(x);
        outbuf[outlen++] = ' ';
    }
    append_int(e);
    outbuf[outlen++] = '\n';
    fwrite(outbuf, 1, outlen, stdout);
    fflush(stdout);
    int ans;
    scanf("%d", &ans);
    return ans;
}

int main() {
    scanf("%d %d", &n, &m);
    for (int i = 0; i < m; ++i) {
        int u, v;
        scanf("%d %d", &u, &v);
        U[i] = u; V[i] = v;
        adj[u].push_back(i);
        adj[v].push_back(i);
    }
    if (m == n - 1) {
        printf("! ");
        for (int i = 0; i < m; ++i) {
            printf("%d ", i);
        }
        printf("\n");
        return 0;
    }
    disc.assign(n, -1);
    low.assign(n, 0);
    parent.assign(n, -1);
    parent_edge.assign(n, -1);
    timer = 0;
    edge_stack.clear();
    block_edges.clear();
    dfs_tarjan(0);
    for (int i = 0; i < n; ++i) {
        if (disc[i] == -1) {
            dfs_tarjan(i);
        }
    }
    vector<int> edge_block(m, -1);
    for (int bid = 0; bid < (int)block_edges.size(); ++bid) {
        for (int eid : block_edges[bid]) {
            edge_block[eid] = bid;
        }
    }
    
    vector<vector<int>> block_tree_edges(block_edges.size());
    vector<bool> in_T_all(m, false);
    for (int bid = 0; bid < (int)block_edges.size(); ++bid) {
        auto &edges = block_edges[bid];
        if (edges.size() == 1) {
            int eid = edges[0];
            block_tree_edges[bid].push_back(eid);
            in_T_all[eid] = true;
        } else {
            vector<bool> visited(n, false);
            vector<vector<pair<int,int>>> adjB(n);
            for (int eid : edges) {
                int u = U[eid], v = V[eid];
                adjB[u].push_back({v, eid});
                adjB[v].push_back({u, eid});
            }
            queue<int> q;
            q.push(U[edges[0]]);
            visited[U[edges[0]]] = true;
            while (!q.empty()) {
                int u = q.front(); q.pop();
                for (auto [v, eid] : adjB[u]) {
                    if (!visited[v]) {
                        visited[v] = true;
                        block_tree_edges[bid].push_back(eid);
                        in_T_all[eid] = true;
                        q.push(v);
                    }
                }
            }
        }
    }
    
    for (int i = 0; i < m; ++i) {
        if (in_T_all[i]) T_all_edges.push_back(i);
    }
    base_ans = ask_base();
    
    DSU dsu(m);
    vector<bool> is_tree(m, false);
    vector<int> par(n), par_edge(n), vis(n, 0);
    int vis_timer = 0;
    
    for (int bid = 0; bid < (int)block_edges.size(); ++bid) {
        auto &edges = block_edges[bid];
        if (edges.size() == 1) {
            royal[edges[0]] = true;
            continue;
        }
        for (int eid : block_tree_edges[bid]) is_tree[eid] = true;
        
        vector<vector<pair<int,int>>> adjT(n);
        for (int eid : block_tree_edges[bid]) {
            int u = U[eid], v = V[eid];
            adjT[u].push_back({v, eid});
            adjT[v].push_back({u, eid});
        }
        
        for (int e : edges) {
            if (is_tree[e]) continue;
            int u = U[e], v = V[e];
            vis_timer++;
            queue<int> q;
            q.push(u);
            vis[u] = vis_timer;
            par[u] = u;
            while (!q.empty()) {
                int x = q.front(); q.pop();
                if (x == v) break;
                for (auto [y, eid] : adjT[x]) {
                    if (vis[y] != vis_timer) {
                        vis[y] = vis_timer;
                        par[y] = x;
                        par_edge[y] = eid;
                        q.push(y);
                    }
                }
            }
            int cur = v;
            while (cur != u) {
                int f = par_edge[cur];
                if (dsu.find(e) != dsu.find(f)) {
                    int ans = ask_swap(f, e);
                    int d = ans - base_ans;
                    dsu.unite(e, f, d);
                }
                cur = par[cur];
            }
        }
        for (int eid : block_tree_edges[bid]) is_tree[eid] = false;
        
        int min_val = INT_MAX;
        for (int e : edges) {
            dsu.find(e);
            min_val = min(min_val, dsu.val[e]);
        }
        for (int e : edges) {
            int w = dsu.val[e] - min_val;
            if (w == 1) royal[e] = true;
        }
    }
    
    vector<int> ans_edges;
    for (int i = 0; i < m; ++i) {
        if (royal[i]) ans_edges.push_back(i);
    }
    printf("! ");
    for (int i = 0; i < (int)ans_edges.size(); ++i) {
        printf("%d ", ans_edges[i]);
    }
    printf("\n");
    fflush(stdout);
    return 0;
}

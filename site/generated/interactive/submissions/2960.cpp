#include <bits/stdc++.h>
using namespace std;

int m;
int query_count = 0;
vector<int> U;
vector<int> ans;
vector<bool> assigned_by_edge;

struct Node {
    int l, r;
    int p;
    int left, right;
};
vector<Node> tree;
int node_cnt = 0;

int read_res() {
    int res;
    scanf("%d", &res);
    if (res == -1) exit(0);
    return res;
}

int build(int l, int r) {
    int node_id = node_cnt++;
    tree[node_id].l = l;
    tree[node_id].r = r;
    int p = 0;
    for (int i = l; i <= r; ++i) {
        int e = U[i];
        int new_p = ++query_count;
        printf("? %d %d\n", p, e);
        fflush(stdout);
        int res = read_res();
        p = new_p;
    }
    tree[node_id].p = p;
    if (l == r) {
        tree[node_id].left = tree[node_id].right = -1;
    } else {
        int mid = (l + r) / 2;
        int left_id = build(l, mid);
        int right_id = build(mid + 1, r);
        tree[node_id].left = left_id;
        tree[node_id].right = right_id;
    }
    return node_id;
}

void search(int node_id, int e, vector<int>& cycle_edges) {
    int l = tree[node_id].l;
    int r = tree[node_id].r;
    int p = tree[node_id].p;
    printf("? %d %d\n", p, e);
    fflush(stdout);
    int res = read_res();
    ++query_count;
    if (res == 1) return;
    if (l == r) {
        cycle_edges.push_back(U[l]);
        return;
    }
    search(tree[node_id].left, e, cycle_edges);
    search(tree[node_id].right, e, cycle_edges);
}

void find(int node_id, int l, int r, int pos, int e, vector<int>& cycle_edges) {
    if (l == r) return;
    int mid = (l + r) / 2;
    if (pos <= mid) {
        int right_id = tree[node_id].right;
        search(right_id, e, cycle_edges);
        find(tree[node_id].left, l, mid, pos, e, cycle_edges);
    } else {
        int left_id = tree[node_id].left;
        search(left_id, e, cycle_edges);
        find(tree[node_id].right, mid + 1, r, pos, e, cycle_edges);
    }
}

int main() {
    scanf("%d", &m);
    ans.assign(m + 1, -1);
    vector<int> nonbridges;
    for (int e = 1; e <= m; ++e) {
        printf("? 0 %d\n", e);
        fflush(stdout);
        int res = read_res();
        ++query_count;
        if (res == 1) {
            nonbridges.push_back(e);
        } else {
            ans[e] = -1;
        }
    }
    U = nonbridges;
    int u = U.size();
    if (u > 0) {
        tree.resize(4 * u + 5);
        node_cnt = 0;
        int root = build(0, u - 1);
        assigned_by_edge.assign(m + 1, false);
        for (int i = 0; i < u; ++i) {
            int e = U[i];
            if (assigned_by_edge[e]) continue;
            vector<int> cycle_edges;
            cycle_edges.push_back(e);
            find(root, 0, u - 1, i, e, cycle_edges);
            int L = cycle_edges.size();
            int val = (L <= 14) ? L : 0;
            for (int edge : cycle_edges) {
                ans[edge] = val;
                assigned_by_edge[edge] = true;
            }
        }
    }
    printf("!");
    for (int e = 1; e <= m; ++e) {
        printf(" %d", ans[e]);
    }
    printf("\n");
    fflush(stdout);
    int res = read_res();
    return 0;
}

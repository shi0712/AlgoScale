#include <algorithm>
#include <iostream>
#include <vector>

using namespace std;

const int MAXN = 1000005;

int head[MAXN], to[2 * MAXN], nxt[2 * MAXN], edge_cnt;
int par[MAXN], order[MAXN];
int lc[MAXN], rc[MAXN], dist_heap[MAXN], heap[MAXN], h[MAXN];

inline void add_edge(int u, int v) {
    to[++edge_cnt] = v;
    nxt[edge_cnt] = head[u];
    head[u] = edge_cnt;
}

int merge_heap(int x, int y) {
    if (!x || !y) return x | y;
    if (h[x] < h[y]) swap(x, y);
    rc[x] = merge_heap(rc[x], y);
    if (dist_heap[lc[x]] < dist_heap[rc[x]]) swap(lc[x], rc[x]);
    dist_heap[x] = dist_heap[rc[x]] + 1;
    return x;
}

inline void push_heap(int u, int v) {
    lc[v] = rc[v] = 0;
    dist_heap[v] = 1;
    heap[u] = merge_heap(heap[u], v);
}

inline int pop_heap(int u) {
    int top = heap[u];
    heap[u] = merge_heap(lc[top], rc[top]);
    lc[top] = rc[top] = 0;
    dist_heap[top] = 1;
    return top;
}

void solve() {
    int n;
    if (!(cin >> n)) return;

    edge_cnt = 0;
    for (int i = 1; i <= n; ++i) {
        head[i] = 0;
        heap[i] = 0;
        lc[i] = rc[i] = 0;
        dist_heap[i] = 1;
        h[i] = 0;
        par[i] = 0;
    }

    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
        add_edge(u, v);
        add_edge(v, u);
    }

    if (n == 1) {
        cout << 0 << '\n';
        return;
    }

    // Iterative BFS/DFS to establish parent pointers and bottom-up order
    int ord_sz = 0;
    order[ord_sz++] = 1;
    par[1] = 0;
    for (int i = 0; i < ord_sz; ++i) {
        int u = order[i];
        for (int e = head[u]; e; e = nxt[e]) {
            int v = to[e];
            if (v != par[u]) {
                par[v] = u;
                order[ord_sz++] = v;
            }
        }
    }

    // Build initial leftist heaps bottom-up
    for (int i = ord_sz - 1; i >= 0; --i) {
        int u = order[i];
        h[u] = heap[u] ? h[heap[u]] + 1 : 0;
        if (par[u]) {
            push_heap(par[u], u);
        }
    }

    int root = 1;
    int folds = 0;
    vector<int> P, Q;

    while (heap[root]) {
        // Reroot toward the center/central edge
        while (true) {
            int u1 = heap[root];
            int h1 = h[u1];
            int h2 = -1;
            if (lc[u1]) h2 = max(h2, h[lc[u1]]);
            if (rc[u1]) h2 = max(h2, h[rc[u1]]);

            if (h1 >= h2 + 2) {
                pop_heap(root);
                h[root] = heap[root] ? h[heap[root]] + 1 : 0;
                push_heap(u1, root);
                h[u1] = h[heap[u1]] + 1;
                root = u1;
            } else {
                break;
            }
        }

        int u1 = heap[root];
        int h1 = h[u1];
        int h2 = -1;
        if (lc[u1]) h2 = max(h2, h[lc[u1]]);
        if (rc[u1]) h2 = max(h2, h[rc[u1]]);

        P.clear();
        Q.clear();

        if (h1 == h2) {
            // Even diameter: center is root
            int a = pop_heap(root);
            int b = pop_heap(root);
            P.push_back(a);
            Q.push_back(b);
            for (int i = 0; i < h1; ++i) {
                P.push_back(pop_heap(P.back()));
                Q.push_back(pop_heap(Q.back()));
            }
            for (int i = h1; i >= 0; --i) {
                int x = P[i], y = Q[i];
                heap[x] = merge_heap(heap[x], heap[y]);
                h[x] = heap[x] ? h[heap[x]] + 1 : 0;
                if (i > 0) {
                    push_heap(P[i - 1], x);
                }
            }
            push_heap(root, P[0]);
            h[root] = h[heap[root]] + 1;
        } else {
            // Odd diameter: central edge is (root, u1)
            int a = pop_heap(root);
            P.push_back(a);
            Q.push_back(root);
            for (int i = 0; i < h1; ++i) {
                P.push_back(pop_heap(P.back()));
                Q.push_back(pop_heap(Q.back()));
            }
            for (int i = h1; i >= 0; --i) {
                int x = P[i], y = Q[i];
                heap[x] = merge_heap(heap[x], heap[y]);
                h[x] = heap[x] ? h[heap[x]] + 1 : 0;
                if (i > 0) {
                    push_heap(P[i - 1], x);
                }
            }
            root = P[0];
        }
        ++folds;
    }

    cout << folds << '\n';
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

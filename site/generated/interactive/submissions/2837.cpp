#include <bits/stdc++.h>
using namespace std;

int m;
int query_cnt = 0;
vector<int> ans0;            // 1 = non-bridge, 0 = bridge
vector<int> full_minus_idx;  // query index after removing edge from full set
vector<bool> in_T;
vector<int> T_edges, R_edges;

struct Node {
    int query_idx;
    vector<int> edges;
    Node *left, *right;
    int leaf_edge;
    Node(int q, const vector<int>& e) : query_idx(q), edges(e), left(nullptr), right(nullptr), leaf_edge(-1) {
        if (edges.size() == 1) leaf_edge = edges[0];
    }
};

int make_query(int p, int e) {
    cout << "? " << p << " " << e << endl;
    cout.flush();
    int ans;
    if (!(cin >> ans)) exit(0);
    if (ans == -1) exit(0);
    query_cnt++;
    return query_cnt;
}

Node* build_tree(Node* node) {
    if (node->edges.size() <= 1) return node;
    int mid = node->edges.size() / 2;
    vector<int> A(node->edges.begin(), node->edges.begin() + mid);
    vector<int> B(node->edges.begin() + mid, node->edges.end());
    
    // left: T ∪ A
    int cur = node->query_idx;
    for (int e : B) {
        if (cur == 0) {
            cur = full_minus_idx[e];
        } else {
            cur = make_query(cur, e);
        }
    }
    node->left = new Node(cur, A);
    
    // right: T ∪ B
    cur = node->query_idx;
    for (int e : A) {
        if (cur == 0) {
            cur = full_minus_idx[e];
        } else {
            cur = make_query(cur, e);
        }
    }
    node->right = new Node(cur, B);
    
    build_tree(node->left);
    build_tree(node->right);
    return node;
}

int find_r(Node* node, int f) {
    while (node->edges.size() > 1) {
        int ans = make_query(node->left->query_idx, f);
        if (ans == 1) {
            node = node->left;
        } else {
            node = node->right;
        }
    }
    return node->leaf_edge;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    cin >> m;
    ans0.assign(m+1, 0);
    full_minus_idx.assign(m+1, -1);
    
    // Initial bridge check
    for (int e = 1; e <= m; e++) {
        cout << "? 0 " << e << endl;
        cout.flush();
        int ans;
        if (!(cin >> ans)) return 0;
        if (ans == -1) return 0;
        ans0[e] = ans;
        query_cnt++;
        full_minus_idx[e] = query_cnt;
    }
    
    in_T.assign(m+1, false);
    int current = 0;
    for (int e = 1; e <= m; e++) {
        if (ans0[e] == 0) {
            // bridge
            in_T[e] = true;
            T_edges.push_back(e);
        } else {
            int ans;
            if (current == 0) {
                ans = ans0[e];
                if (ans == 1) {
                    current = full_minus_idx[e];
                    in_T[e] = false;
                    R_edges.push_back(e);
                } else {
                    in_T[e] = true;
                    T_edges.push_back(e);
                }
            } else {
                ans = make_query(current, e);
                if (ans == 1) {
                    current = query_cnt;
                    in_T[e] = false;
                    R_edges.push_back(e);
                } else {
                    in_T[e] = true;
                    T_edges.push_back(e);
                }
            }
        }
    }
    
    vector<int> assigned_r(m+1, -1);
    if (!R_edges.empty()) {
        Node* root = new Node(0, R_edges);
        build_tree(root);
        
        for (int f : T_edges) {
            if (ans0[f] == 1) {
                int r = find_r(root, f);
                assigned_r[f] = r;
            }
        }
    }
    
    vector<int> cnt(m+1, 0);
    for (int f : T_edges) {
        if (ans0[f] == 1) {
            cnt[assigned_r[f]]++;
        }
    }
    
    vector<int> ans(m+1);
    for (int e = 1; e <= m; e++) {
        if (ans0[e] == 0) {
            ans[e] = -1;
        } else if (!in_T[e]) { // e in R
            int len = cnt[e] + 1;
            ans[e] = (len <= 14 ? len : 0);
        } else { // e in T and non-bridge
            int r = assigned_r[e];
            int len = cnt[r] + 1;
            ans[e] = (len <= 14 ? len : 0);
        }
    }
    
    cout << "!";
    for (int e = 1; e <= m; e++) {
        cout << " " << ans[e];
    }
    cout << endl;
    cout.flush();
    
    int confirm;
    cin >> confirm;
    return 0;
}

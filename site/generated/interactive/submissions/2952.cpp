#include <bits/stdc++.h>
using namespace std;

int N, K;
vector<int> winner;
vector<int> left_child, right_child, parent;
vector<int> leaf_node;
int root_node;

int query(int a, int b) {
    cout << "? " << a << " " << b << endl;
    int res;
    cin >> res;
    if (res == -1) exit(0);
    return res;
}

int build(int l, int r) {
    int node = winner.size();
    winner.push_back(-1);
    left_child.push_back(-1);
    right_child.push_back(-1);
    parent.push_back(-1);
    if (l == r) {
        winner[node] = l;
        leaf_node[l] = node;
        return node;
    }
    int mid = (l + r) / 2;
    int left = build(l, mid);
    int right = build(mid + 1, r);
    left_child[node] = left;
    right_child[node] = right;
    parent[left] = node;
    parent[right] = node;
    int w = query(winner[left], winner[right]);
    winner[node] = w;
    return node;
}

void delete_element(int x) {
    int node = leaf_node[x];
    winner[node] = -1;
    node = parent[node];
    while (node != -1) {
        int l = left_child[node];
        int r = right_child[node];
        int wl = winner[l];
        int wr = winner[r];
        if (wl == -1) {
            winner[node] = wr;
        } else if (wr == -1) {
            winner[node] = wl;
        } else {
            winner[node] = query(wl, wr);
        }
        node = parent[node];
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    cin >> N >> K;
    winner.reserve(2 * N);
    left_child.reserve(2 * N);
    right_child.reserve(2 * N);
    parent.reserve(2 * N);
    leaf_node.resize(N + 1);
    root_node = build(1, N);
    vector<int> ans;
    ans.push_back(winner[root_node]);
    for (int i = 1; i < K; i++) {
        int x = winner[root_node];
        delete_element(x);
        ans.push_back(winner[root_node]);
    }
    cout << "!";
    for (int x : ans) cout << " " << x;
    cout << endl;
    return 0;
}

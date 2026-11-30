#include <bits/stdc++.h>
using namespace std;

struct BIT {
    int n;
    vector<int> bit;
    BIT(int n = 0) : n(n), bit(n + 1, 0) {}
    void add(int idx, int val) {
        for (; idx <= n; idx += idx & -idx) bit[idx] += val;
    }
    int sum(int idx) {
        int res = 0;
        for (; idx > 0; idx -= idx & -idx) res += bit[idx];
        return res;
    }
    int range_sum(int l, int r) { return sum(r) - sum(l - 1); }
};

struct Node {
    int l, r;
    int sum = 0;                // judge's sum at query time
    int flips_at_query = 0;     // BIT sum in [l, r] at query time
    bool known = false;
    int left = -1, right = -1;  // indices of children
};

vector<Node> seg;
BIT* bit_ptr = nullptr;

int build(int l, int r) {
    int idx = seg.size();
    seg.push_back({});
    seg[idx].l = l;
    seg[idx].r = r;
    if (l == r) return idx;
    int mid = (l + r) / 2;
    seg[idx].left = build(l, mid);
    seg[idx].right = build(mid + 1, r);
    return idx;
}

// Returns current sum of node's range, querying judge if necessary.
int get_sum(int idx) {
    Node& node = seg[idx];
    if (node.known) {
        int cur_flips = bit_ptr->range_sum(node.l, node.r);
        return node.sum + (cur_flips - node.flips_at_query);
    } else {
        cout << "? " << node.l << ' ' << node.r << endl;
        int s;
        cin >> s;
        if (s == -1) exit(0);
        node.sum = s;
        node.flips_at_query = bit_ptr->range_sum(node.l, node.r);
        node.known = true;
        return s;
    }
}

// Finds the position of the k-th zero in the subtree rooted at idx.
int find_kth(int idx, int k) {
    Node& node = seg[idx];
    if (node.l == node.r) return node.l;

    int left_idx = node.left;
    int left_sum = get_sum(left_idx);
    Node& left_node = seg[left_idx];
    int left_zeros = (left_node.r - left_node.l + 1) - left_sum;

    if (k <= left_zeros) {
        return find_kth(left_idx, k);
    } else {
        return find_kth(node.right, k - left_zeros);
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, t;
    cin >> n >> t;

    BIT bit(n);
    bit_ptr = &bit;

    seg.reserve(4 * n);
    int root = build(1, n);

    for (int round = 0; round < t; ++round) {
        int k;
        cin >> k;
        int x = find_kth(root, k);
        cout << "! " << x << endl;
        bit.add(x, 1);
    }
    return 0;
}

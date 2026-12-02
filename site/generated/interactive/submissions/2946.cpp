#include <bits/stdc++.h>
using namespace std;

vector<int> tree;

int query(int node, int l, int r) {
    if (tree[node] != -1) return tree[node];
    cout << "? " << l << " " << r << '\n' << flush;
    int res;
    cin >> res;
    if (res == -1) exit(0);
    tree[node] = res;
    return res;
}

int findKth(int node, int l, int r, int k) {
    if (l == r) return l;
    int mid = (l + r) >> 1;
    int leftNode = node << 1;
    int onesLeft = query(leftNode, l, mid);
    int zerosLeft = (mid - l + 1) - onesLeft;
    if (k <= zerosLeft) return findKth(leftNode, l, mid, k);
    else return findKth(leftNode | 1, mid + 1, r, k - zerosLeft);
}

void update(int node, int l, int r, int pos) {
    if (l == r) {
        if (tree[node] != -1) ++tree[node];
        else tree[node] = 1;
        return;
    }
    int mid = (l + r) >> 1;
    if (pos <= mid) update(node << 1, l, mid, pos);
    else update(node << 1 | 1, mid + 1, r, pos);
    if (tree[node] != -1) ++tree[node];
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n, t;
    if (!(cin >> n >> t)) return 0;
    tree.assign(4 * n + 5, -1);
    for (int round = 0; round < t; ++round) {
        int k;
        if (!(cin >> k)) return 0;
        if (k == -1) return 0;
        int ans = findKth(1, 1, n, k);
        cout << "! " << ans << '\n' << flush;
        update(1, 1, n, ans);
    }
    return 0;
}

#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int n;
    if (!(cin >> n)) return 0;
    vector<int> parent(n + 1, 0);
    vector<vector<int>> children(n + 1);
    for (int i = 2; i <= n; ++i) {
        cin >> parent[i];
        children[parent[i]].push_back(i);
    }

    // Iterative DFS to compute depth, Euler tour (tin, tout), and post-order
    vector<int> depth(n + 1, -1);
    vector<int> tin(n + 1), tout(n + 1);
    vector<int> post_order;
    int timer = 0;
    vector<int> stk;
    vector<int> iter(n + 1, 0);
    stk.push_back(1);
    depth[1] = 0;
    while (!stk.empty()) {
        int u = stk.back();
        if (iter[u] == 0) {
            tin[u] = timer++;
        }
        if (iter[u] < (int)children[u].size()) {
            int v = children[u][iter[u]++];
            depth[v] = depth[u] + 1;
            stk.push_back(v);
        } else {
            tout[u] = timer - 1;
            post_order.push_back(u);
            stk.pop_back();
        }
    }

    // Binary search for distance from root (1) to X
    int low = 0, high = n;
    int d;
    while (low < high) {
        int mid = (low + high) / 2;
        cout << "? 1 " << mid << endl;
        int res;
        cin >> res;
        if (res == -1) return 0;
        if (res == 1) high = mid;
        else low = mid + 1;
    }
    d = low;

    if (d == 0) {
        cout << "! 1" << endl;
        return 0;
    }

    // Candidates: all nodes at depth d
    vector<int> candidates;
    for (int i = 1; i <= n; ++i) {
        if (depth[i] == d) candidates.push_back(i);
    }
    int total = candidates.size();

    vector<int> cnt(n + 1);
    while (total > 1) {
        fill(cnt.begin(), cnt.end(), 0);
        for (int v : candidates) cnt[v] = 1;

        // Propagate counts up using post-order
        for (int u : post_order) {
            if (u != 1) cnt[parent[u]] += cnt[u];
        }

        // Find best node u that minimizes max(cnt[u], total - cnt[u])
        int best_u = -1, best_val = n + 1;
        for (int u = 1; u <= n; ++u) {
            if (cnt[u] > 0) {
                int val = max(cnt[u], total - cnt[u]);
                if (val < best_val) {
                    best_val = val;
                    best_u = u;
                }
            }
        }

        int k = d - depth[best_u];
        cout << "? " << best_u << ' ' << k << endl;
        int res;
        cin >> res;
        if (res == -1) return 0;

        vector<int> new_cand;
        new_cand.reserve(total);
        if (res == 1) {
            for (int v : candidates) {
                if (tin[best_u] <= tin[v] && tout[v] <= tout[best_u])
                    new_cand.push_back(v);
            }
        } else {
            for (int v : candidates) {
                if (!(tin[best_u] <= tin[v] && tout[v] <= tout[best_u]))
                    new_cand.push_back(v);
            }
        }
        candidates.swap(new_cand);
        total = candidates.size();
    }

    cout << "! " << candidates[0] << endl;
    return 0;
}

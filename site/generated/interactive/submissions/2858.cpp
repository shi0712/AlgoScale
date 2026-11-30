#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int n;
    if (!(cin >> n)) return 0;
    vector<vector<int>> adj(n + 1);
    for (int i = 0; i < n - 1; i++) {
        int u, v;
        cin >> u >> v;
        adj[u].push_back(v);
        adj[v].push_back(u);
    }
    
    vector<int> f(n + 1);
    // Query f(i) for all i
    for (int i = 1; i <= n; i++) {
        cout << "? 1 1 " << i << "\n" << flush;
        int res;
        if (!(cin >> res)) return 0;
        f[i] = res;
    }
    
    long long S = 0;
    for (int i = 1; i <= n; i++) S += f[i];
    
    struct Candidate {
        int root;
        vector<int> val; // 1-indexed
        vector<int> sz;  // 1-indexed
    };
    vector<Candidate> candidates;
    
    for (int r = 1; r <= n; r++) {
        vector<int> parent(n + 1, 0);
        vector<int> val(n + 1, 0);
        vector<int> order;
        order.reserve(n);
        queue<int> q;
        q.push(r);
        parent[r] = -1;
        val[r] = f[r];
        order.push_back(r);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            for (int v : adj[u]) {
                if (v == parent[u]) continue;
                parent[v] = u;
                val[v] = f[v] - f[u];
                q.push(v);
                order.push_back(v);
            }
        }
        bool ok = true;
        for (int i = 1; i <= n; i++) {
            if (val[i] != 1 && val[i] != -1) {
                ok = false;
                break;
            }
        }
        if (!ok) continue;
        vector<int> sz(n + 1, 1);
        for (int i = (int)order.size() - 1; i >= 0; i--) {
            int u = order[i];
            if (parent[u] > 0) sz[parent[u]] += sz[u];
        }
        Candidate c;
        c.root = r;
        c.val = val;
        c.sz = sz;
        candidates.push_back(c);
    }
    
    if (candidates.size() == 1) {
        cout << "! ";
        for (int i = 1; i <= n; i++) {
            cout << candidates[0].val[i];
            if (i < n) cout << " ";
        }
        cout << "\n" << flush;
        return 0;
    }
    
    vector<int> flipped_count(n + 1, 0);
    
    while (candidates.size() > 1) {
        int best_u = -1;
        int best_max_group = INT_MAX;
        // Find best node to flip
        for (int u = 1; u <= n; u++) {
            unordered_map<long long, int> groups;
            for (const auto& c : candidates) {
                int cur_val = c.val[u] * (flipped_count[u] % 2 ? -1 : 1);
                long long value = (long long)cur_val * c.sz[u];
                groups[value]++;
            }
            int max_group = 0;
            for (auto &p : groups) {
                if (p.second > max_group) max_group = p.second;
            }
            if (max_group < (int)candidates.size() && max_group < best_max_group) {
                best_max_group = max_group;
                best_u = u;
            }
        }
        if (best_u == -1) {
            // Fallback: find any u that splits
            for (int u = 1; u <= n; u++) {
                unordered_map<long long, int> groups;
                for (const auto& c : candidates) {
                    int cur_val = c.val[u] * (flipped_count[u] % 2 ? -1 : 1);
                    long long value = (long long)cur_val * c.sz[u];
                    groups[value]++;
                }
                if (groups.size() >= 2) {
                    best_u = u;
                    break;
                }
            }
            if (best_u == -1) best_u = 1; // should not happen
        }
        
        int u = best_u;
        // Flip u
        cout << "? 2 " << u << "\n" << flush;
        flipped_count[u]++;
        
        // Query total sum
        cout << "? 1 " << n;
        for (int i = 1; i <= n; i++) cout << " " << i;
        cout << "\n" << flush;
        long long S_new;
        if (!(cin >> S_new)) return 0;
        long long delta = S_new - S;
        S = S_new;
        
        vector<Candidate> new_candidates;
        for (const auto& c : candidates) {
            int cur_val_before = c.val[u] * ((flipped_count[u] - 1) % 2 ? -1 : 1);
            long long expected_delta = -2LL * cur_val_before * c.sz[u];
            if (expected_delta == delta) {
                new_candidates.push_back(c);
            }
        }
        candidates.swap(new_candidates);
    }
    
    const Candidate& c = candidates[0];
    cout << "! ";
    for (int i = 1; i <= n; i++) {
        int final_val = c.val[i] * (flipped_count[i] % 2 ? -1 : 1);
        cout << final_val;
        if (i < n) cout << " ";
    }
    cout << "\n" << flush;
    return 0;
}

#include <bits/stdc++.h>
using namespace std;

int N;
vector<vector<pair<int, int>>> adj;
int node_count; // next available ID for internal nodes

void add_edge(int u, int v, int len) {
    adj[u].push_back({v, len});
    adj[v].push_back({u, len});
}

void remove_edge(int u, int v) {
    for (auto it = adj[u].begin(); it != adj[u].end(); ++it) {
        if (it->first == v) {
            adj[u].erase(it);
            break;
        }
    }
    for (auto it = adj[v].begin(); it != adj[v].end(); ++it) {
        if (it->first == u) {
            adj[v].erase(it);
            break;
        }
    }
}

int get_edge_len(int u, int v) {
    for (auto [to, len] : adj[u]) {
        if (to == v) return len;
    }
    return -1; // should not happen
}

vector<int> find_path(int u, int v) {
    vector<int> path;
    function<bool(int, int)> dfs = [&](int cur, int par) {
        if (cur == v) {
            path.push_back(cur);
            return true;
        }
        for (auto [next, len] : adj[cur]) {
            if (next == par) continue;
            if (dfs(next, cur)) {
                path.push_back(cur);
                return true;
            }
        }
        return false;
    };
    dfs(u, -1);
    reverse(path.begin(), path.end());
    return path;
}

void additivePhylogeny(vector<vector<long long>>& D, vector<int>& ids) {
    int n = ids.size();
    if (n == 2) {
        int u = ids[0], v = ids[1];
        add_edge(u, v, (int)D[0][1]);
        return;
    }

    // limb length for the last leaf (index n-1)
    long long limb = LLONG_MAX;
    for (int i = 0; i < n - 1; ++i) {
        for (int j = i + 1; j < n - 1; ++j) {
            long long val = (D[i][n-1] + D[j][n-1] - D[i][j]) / 2;
            if (val < limb) limb = val;
        }
    }

    // subtract limb length from distances to the last leaf
    for (int j = 0; j < n - 1; ++j) {
        D[j][n-1] -= limb;
        D[n-1][j] -= limb;
    }

    // find i, k such that D[i][k] == D[i][n-1] + D[n-1][k]
    int i_idx = -1, k_idx = -1;
    long long x = -1;
    for (int i = 0; i < n - 1; ++i) {
        for (int k = 0; k < n - 1; ++k) {
            if (i == k) continue;
            if (D[i][k] == D[i][n-1] + D[n-1][k]) {
                i_idx = i;
                k_idx = k;
                x = D[i][n-1];
                break;
            }
        }
        if (i_idx != -1) break;
    }

    // build reduced matrix
    vector<vector<long long>> D2(n - 1, vector<long long>(n - 1));
    for (int a = 0; a < n - 1; ++a)
        for (int b = 0; b < n - 1; ++b)
            D2[a][b] = D[a][b];

    vector<int> ids2 = ids;
    ids2.pop_back();

    additivePhylogeny(D2, ids2);

    // attach the removed leaf
    int leaf_node = ids[n-1];
    int u = ids[i_idx];
    int v = ids[k_idx];
    vector<int> path = find_path(u, v);

    long long dist_so_far = 0;
    int attach_node = -1;
    for (int idx = 0; idx < (int)path.size() - 1; ++idx) {
        int a = path[idx];
        int b = path[idx + 1];
        int edge_len = get_edge_len(a, b);
        if (dist_so_far + edge_len < x) {
            dist_so_far += edge_len;
        } else if (dist_so_far + edge_len == x) {
            attach_node = b;
            break;
        } else {
            int new_node = node_count++;
            if (new_node >= (int)adj.size()) adj.resize(new_node + 1);
            remove_edge(a, b);
            int len1 = (int)(x - dist_so_far);
            int len2 = edge_len - len1;
            add_edge(a, new_node, len1);
            add_edge(new_node, b, len2);
            attach_node = new_node;
            break;
        }
    }
    add_edge(leaf_node, attach_node, (int)limb);
}

int compute_ecc(int u) {
    int maxd = 0;
    function<void(int, int, int)> dfs = [&](int cur, int par, int dist) {
        if (cur < N) {
            if (dist > maxd) maxd = dist;
        }
        for (auto [next, len] : adj[cur]) {
            if (next == par) continue;
            dfs(next, cur, dist + len);
        }
    };
    dfs(u, -1, 0);
    return maxd;
}

bool is_balanced(int u) {
    for (auto [v, len] : adj[u]) {
        int cnt = 0;
        function<void(int, int)> dfs = [&](int cur, int par) {
            if (cur < N) cnt++;
            for (auto [next, l] : adj[cur]) {
                if (next == par) continue;
                dfs(next, cur);
            }
        };
        dfs(v, u);
        if (cnt > N / 2) return false;
    }
    return true;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> N)) return 0;

    vector<vector<long long>> dist(N, vector<long long>(N, 0));
    for (int i = 0; i < N; ++i) {
        for (int j = i + 1; j < N; ++j) {
            cout << "? " << i << " " << j << endl;
            long long d;
            cin >> d;
            if (d == -1) return 0;
            dist[i][j] = dist[j][i] = d;
        }
    }

    adj.clear();
    adj.resize(2 * N + 5);
    node_count = N;

    vector<int> ids(N);
    iota(ids.begin(), ids.end(), 0);
    additivePhylogeny(dist, ids);

    int R = INT_MAX;
    for (int u = N; u < node_count; ++u) {
        int ecc = compute_ecc(u);
        if (ecc < R) R = ecc;
    }

    bool balanced = false;
    for (int u = N; u < node_count; ++u) {
        if (compute_ecc(u) == R && is_balanced(u)) {
            balanced = true;
            break;
        }
    }

    int ans = balanced ? R : -R;
    cout << "! " << ans << endl;

    return 0;
}

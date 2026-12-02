#include <bits/stdc++.h>
using namespace std;

int n;
vector<vector<int>> adj;
vector<int> f;
vector<bool> inC, inR;
vector<bool> toggled;

struct Group {
    vector<int> nodes;
    int cand_count;
};

vector<Group> getGroups(int u) {
    vector<Group> groups;
    vector<bool> visited(n + 1, false);
    for (int v : adj[u]) {
        if (inC[v] && !visited[v]) {
            vector<int> comp;
            stack<int> st;
            st.push(v);
            visited[v] = true;
            while (!st.empty()) {
                int x = st.top();
                st.pop();
                comp.push_back(x);
                for (int y : adj[x]) {
                    if (y != u && inC[y] && !visited[y]) {
                        visited[y] = true;
                        st.push(y);
                    }
                }
            }
            int cnt = 0;
            for (int x : comp) {
                if (inR[x]) ++cnt;
            }
            if (cnt > 0) {
                groups.push_back({comp, cnt});
            }
        }
    }
    return groups;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    adj.assign(n + 1, {});
    for (int i = 0; i < n - 1; ++i) {
        int a, b;
        cin >> a >> b;
        adj[a].push_back(b);
        adj[b].push_back(a);
    }

    f.assign(n + 1, 0);
    for (int v = 1; v <= n; ++v) {
        cout << "? 1 1 " << v << endl;
        if (!(cin >> f[v])) return 0;
    }

    inC.assign(n + 1, true);
    inR.assign(n + 1, false);
    vector<int> R;
    for (int v = 1; v <= n; ++v) {
        if (f[v] == 1 || f[v] == -1) {
            inR[v] = true;
            R.push_back(v);
        }
    }

    toggled.assign(n + 1, false);
    int root = -1;

    while ((int)R.size() > 1) {
        int total_cand = (int)R.size();

        int best_u = -1;
        int best_max = n + 1;
        int best_g = n + 1;
        vector<Group> best_groups;

        for (int u = 1; u <= n; ++u) {
            if (!inC[u]) continue;
            auto groups = getGroups(u);
            int max_comp = 0;
            for (const auto& g : groups) {
                max_comp = max(max_comp, g.cand_count);
            }
            int g_count = (int)groups.size() + (inR[u] ? 1 : 0);

            if (max_comp <= total_cand / 2) {
                if (max_comp < best_max ||
                    (max_comp == best_max && g_count < best_g)) {
                    best_max = max_comp;
                    best_g = g_count;
                    best_u = u;
                    best_groups = groups;
                }
            }
        }

        int u = best_u;
        auto groups = best_groups;

        cout << "? 2 " << u << endl;
        toggled[u] = true;

        if (inR[u]) {
            vector<int> S;
            for (const auto& g : groups) {
                for (int x : g.nodes) S.push_back(x);
            }
            long long base = 0;
            for (int x : S) base += f[x];

            cout << "? 1 " << S.size();
            for (int x : S) cout << ' ' << x;
            cout << endl;

            long long y;
            if (!(cin >> y)) return 0;
            long long delta_abs = llabs(y - base);

            if (delta_abs == 2LL * (long long)S.size()) {
                root = u;
                break;
            }
        }

        int low = 0, high = (int)groups.size() - 1;
        while (low < high) {
            int mid = (low + high) / 2;
            vector<int> S;
            for (int i = low; i <= mid; ++i) {
                for (int x : groups[i].nodes) S.push_back(x);
            }

            long long base = 0;
            for (int x : S) base += f[x];

            cout << "? 1 " << S.size();
            for (int x : S) cout << ' ' << x;
            cout << endl;

            long long y;
            if (!(cin >> y)) return 0;
            long long delta_abs = llabs(y - base);

            if (delta_abs < 2LL * (long long)S.size()) {
                high = mid;
            } else {
                low = mid + 1;
            }
        }

        fill(inC.begin(), inC.end(), false);
        fill(inR.begin(), inR.end(), false);
        R.clear();

        for (int x : groups[low].nodes) {
            inC[x] = true;
            if (f[x] == 1 || f[x] == -1) {
                inR[x] = true;
                R.push_back(x);
            }
        }
    }

    if (root == -1) {
        root = R[0];
    }

    vector<int> parent(n + 1, -1);
    vector<bool> vis(n + 1, false);
    queue<int> q;
    q.push(root);
    vis[root] = true;
    parent[root] = 0;

    while (!q.empty()) {
        int u = q.front();
        q.pop();
        for (int v : adj[u]) {
            if (!vis[v]) {
                vis[v] = true;
                parent[v] = u;
                q.push(v);
            }
        }
    }

    vector<int> x(n + 1, 0);
    x[root] = f[root];
    for (int v = 1; v <= n; ++v) {
        if (v == root) continue;
        x[v] = f[v] - f[parent[v]];
    }

    for (int v = 1; v <= n; ++v) {
        if (toggled[v]) x[v] = -x[v];
    }

    cout << '!';
    for (int v = 1; v <= n; ++v) {
        cout << ' ' << x[v];
    }
    cout << endl;

    return 0;
}

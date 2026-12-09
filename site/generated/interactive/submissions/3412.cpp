#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    auto query = [&](const vector<int>& s) -> int {
        if (s.size() <= 1) return 0;
        cout << "? " << s.size() << '\n';
        for (size_t i = 0; i < s.size(); ++i) {
            if (i) cout << ' ';
            cout << s[i];
        }
        cout << '\n';
        cout.flush();
        int res;
        if (!(cin >> res) || res == -1) {
            exit(0);
        }
        return res;
    };

    vector<int> dp(n + 1, 1e9), split_sz(n + 1, 1);
    vector<double> exp_dp(n + 1, 1e18);
    dp[1] = 0;
    exp_dp[1] = 0.0;
    for (int m = 2; m <= n; ++m) {
        for (int m1 = 1; m1 < m; ++m1) {
            int m2 = m - m1;
            int cost_here = (m1 == 1 ? 1 : 2);
            int wc = cost_here + max(dp[m1], dp[m2]);
            double ec = cost_here + (m1 * exp_dp[m1] + m2 * exp_dp[m2]) / m;
            if (wc < dp[m] || (wc == dp[m] && ec < exp_dp[m] - 1e-12)) {
                dp[m] = wc;
                exp_dp[m] = ec;
                split_sz[m] = m1;
            }
        }
    }

    auto find_neighbors = [&](auto& self, int v, const vector<int>& S, int k, vector<int>& found) -> void {
        int m = (int)S.size();
        if (k == 0) return;
        if (k == m) {
            for (int u : S) found.push_back(u);
            return;
        }
        int m1 = (k == 1 || k == m - 1) ? split_sz[m] : m / 2;
        vector<int> S1(S.begin(), S.begin() + m1);
        vector<int> S2(S.begin() + m1, S.end());
        int e1 = query(S1);
        vector<int> S1v = S1;
        S1v.push_back(v);
        int e1v = query(S1v);
        int k1 = e1v - e1;
        int k2 = k - k1;
        if (k1 > 0) self(self, v, S1, k1, found);
        if (k2 > 0) self(self, v, S2, k2, found);
    };

    vector<int> parent(n + 1, 0), depth(n + 1, 0), color(n + 1, -1);
    vector<int> U;
    for (int i = 2; i <= n; ++i) U.push_back(i);

    color[1] = 0;
    queue<int> q;
    q.push(1);

    int eU = query(U);

    while (!q.empty() && !U.empty()) {
        int v = q.front();
        q.pop();

        vector<int> Uv = U;
        Uv.push_back(v);
        int eUv = query(Uv);
        int k = eUv - eU;

        if (k > 0) {
            vector<int> found;
            find_neighbors(find_neighbors, v, U, k, found);
            vector<char> is_found(n + 1, 0);
            for (int u : found) {
                is_found[u] = 1;
                parent[u] = v;
                depth[u] = depth[v] + 1;
                color[u] = 1 - color[v];
                q.push(u);
            }
            vector<int> next_U;
            next_U.reserve(U.size() - found.size());
            for (int u : U) {
                if (!is_found[u]) next_U.push_back(u);
            }
            U.swap(next_U);
            if (!U.empty() && !q.empty()) {
                eU = query(U);
            }
        }
    }

    vector<int> C0, C1;
    for (int i = 1; i <= n; ++i) {
        if (color[i] == 0) C0.push_back(i);
        else C1.push_back(i);
    }

    auto find_edge = [&](auto& self, vector<int> S) -> pair<int, int> {
        while (S.size() > 2) {
            int m = (int)S.size();
            int m1 = m / 2;
            vector<int> L(S.begin(), S.begin() + m1);
            vector<int> R(S.begin() + m1, S.end());
            if (query(L) > 0) {
                S.swap(L);
                continue;
            }
            if (query(R) > 0) {
                S.swap(R);
                continue;
            }
            while (L.size() > 1) {
                int lm = (int)L.size() / 2;
                vector<int> L1(L.begin(), L.begin() + lm);
                vector<int> L2(L.begin() + lm, L.end());
                vector<int> L1R = L1;
                L1R.insert(L1R.end(), R.begin(), R.end());
                if (query(L1R) > 0) L.swap(L1);
                else L.swap(L2);
            }
            int x = L[0];
            while (R.size() > 1) {
                int rm = (int)R.size() / 2;
                vector<int> R1(R.begin(), R.begin() + rm);
                vector<int> R2(R.begin() + rm, R.end());
                vector<int> xR1 = R1;
                xR1.push_back(x);
                if (query(xR1) > 0) R.swap(R1);
                else R.swap(R2);
            }
            return {x, R[0]};
        }
        return {S[0], S[1]};
    };

    int bad_x = -1, bad_y = -1;
    if (query(C0) > 0) {
        auto [x, y] = find_edge(find_edge, C0);
        bad_x = x;
        bad_y = y;
    } else if (query(C1) > 0) {
        auto [x, y] = find_edge(find_edge, C1);
        bad_x = x;
        bad_y = y;
    }

    if (bad_x == -1) {
        cout << "Y " << C0.size() << '\n';
        for (size_t i = 0; i < C0.size(); ++i) {
            if (i) cout << ' ';
            cout << C0[i];
        }
        cout << '\n';
        cout.flush();
    } else {
        vector<int> px, py;
        int u = bad_x, v = bad_y;
        while (depth[u] > depth[v]) {
            px.push_back(u);
            u = parent[u];
        }
        while (depth[v] > depth[u]) {
            py.push_back(v);
            v = parent[v];
        }
        while (u != v) {
            px.push_back(u);
            py.push_back(v);
            u = parent[u];
            v = parent[v];
        }
        px.push_back(u);
        reverse(py.begin(), py.end());
        px.insert(px.end(), py.begin(), py.end());

        cout << "N " << px.size() << '\n';
        for (size_t i = 0; i < px.size(); ++i) {
            if (i) cout << ' ';
            cout << px[i];
        }
        cout << '\n';
        cout.flush();
    }

    return 0;
}

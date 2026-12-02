#include <bits/stdc++.h>
using namespace std;

int query1(const vector<int>& nodes) {
    cout << "? 1 " << nodes.size();
    for (int u : nodes) cout << " " << u;
    cout << endl;
    int res;
    cin >> res;
    if (res == -1) exit(0);
    return res;
}

void flip(int u) {
    cout << "? 2 " << u << endl;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    cin >> n;
    for (int i = 0; i < n - 1; i++) {
        int u, v;
        cin >> u >> v;
    }

    vector<int> S(n + 1);
    for (int u = 1; u <= n; u++) {
        S[u] = query1({u});
    }

    if (S[1] % 2 != 0) {
        // root is node 1
        vector<int> ans(n + 1);
        ans[1] = S[1];
        for (int u = 2; u <= n; u++) {
            ans[u] = S[u] - ans[1];
        }
        cout << "!";
        for (int u = 1; u <= n; u++) cout << " " << ans[u];
        cout << endl;
        return 0;
    } else {
        // root is not node 1
        flip(1);
        int S1_new = query1({1});
        int delta = S1_new - S[1];
        int v1_init = -delta / 2;

        vector<int> candidates;
        for (int u = 2; u <= n; u++) candidates.push_back(u);

        while (candidates.size() > 1) {
            int mid = candidates.size() / 2;
            vector<int> Q1(candidates.begin(), candidates.begin() + mid);
            vector<int> Q2(candidates.begin() + mid, candidates.end());

            int res = query1(Q1);
            int sumS = 0;
            for (int u : Q1) sumS += S[u];
            int expected = sumS - 2 * v1_init * (int)Q1.size();

            if (res == expected) {
                candidates = Q2;
            } else {
                candidates = Q1;
            }
        }

        int r = candidates[0];
        vector<int> ans(n + 1);
        ans[r] = S[r];
        ans[1] = S[1] - ans[r];
        for (int u = 2; u <= n; u++) {
            if (u != r) {
                ans[u] = S[u] - S[1];
            }
        }
        // we flipped node 1 once, so its final value is negated
        ans[1] = -ans[1];

        cout << "!";
        for (int u = 1; u <= n; u++) cout << " " << ans[u];
        cout << endl;
        return 0;
    }
}

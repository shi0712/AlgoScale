#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    cin >> n >> m;

    vector<vector<int>> G(n + 2, vector<int>(n + 2, 0));
    for (int i = 1; i <= n; ++i) {
        for (int j = 1; j <= n; ++j) {
            cin >> G[i][j];
        }
    }

    vector<int> R(n + 1, 0);
    for (int j = 1; j <= n; ++j) {
        R[j] = max(R[j - 1], G[1][j]);
    }

    const int INF = 1e9;
    vector<vector<int>> minPathMax(n + 1, vector<int>(2 * n + 2, INF));

    vector<vector<int>> dp_prev(n + 2, vector<int>(n + 2, INF));
    vector<vector<int>> dp_cur(n + 2, vector<int>(n + 2, INF));

    for (int i = 1; i <= n; ++i) {
        for (int j = 1; j <= n; ++j) {
            dp_prev[i][j] = G[i][j];
            int s = i + j;
            if (G[i][j] < minPathMax[1][s]) {
                minPathMax[1][s] = G[i][j];
            }
        }
    }

    for (int len = 2; len <= n; ++len) {
        for (int i = 1; i <= n; ++i) {
            for (int j = 1; j <= n; ++j) {
                int best = INF;
                if (i > 1) best = min(best, dp_prev[i - 1][j]);
                if (j > 1) best = min(best, dp_prev[i][j - 1]);
                if (best < INF) {
                    dp_cur[i][j] = max(G[i][j], best);
                } else {
                    dp_cur[i][j] = INF;
                }
            }
        }
        for (int i = 1; i <= n; ++i) {
            for (int j = 1; j <= n; ++j) {
                int s = i + j;
                if (dp_cur[i][j] < minPathMax[len][s]) {
                    minPathMax[len][s] = dp_cur[i][j];
                }
            }
        }
        swap(dp_prev, dp_cur);
    }

    struct Pair {
        int lb, l, T;
        bool operator<(const Pair& other) const {
            return lb < other.lb;
        }
    };

    vector<Pair> pairs;
    pairs.reserve(n * (2 * n - 1));

    for (int l = 1; l <= n; ++l) {
        for (int T = 1; T <= 2 * n - 1; ++T) {
            int lb;
            if (T == 1) {
                lb = R[l];
            } else if (T <= l) {
                int val1 = R[l - T + 1];
                int val2 = minPathMax[T - 1][T + 1];
                lb = max(val1, val2);
            } else {
                lb = minPathMax[l][T + 1];
            }
            pairs.push_back({lb, l, T});
        }
    }

    sort(pairs.begin(), pairs.end());

    priority_queue<int> heap;
    int queries = 0;

    for (const auto& p : pairs) {
        if ((int)heap.size() == m && p.lb >= heap.top()) {
            break;
        }

        int v;
        if (p.T == 1) {
            v = R[p.l];
        } else if (p.T == 2) {
            if (p.l == 1) {
                v = G[2][1];
            } else {
                v = max(R[p.l - 1], G[2][1]);
            }
        } else {
            cout << "? " << p.l << " " << p.T << endl;
            cin >> v;
            ++queries;
        }

        if ((int)heap.size() < m) {
            heap.push(v);
        } else {
            if (v < heap.top()) {
                heap.pop();
                heap.push(v);
            }
        }
    }

    vector<int> ans;
    ans.reserve(heap.size());
    while (!heap.empty()) {
        ans.push_back(heap.top());
        heap.pop();
    }
    sort(ans.begin(), ans.end());

    cout << "!";
    for (int i = 0; i < m; ++i) {
        cout << " " << ans[i];
    }
    cout << endl;

    return 0;
}

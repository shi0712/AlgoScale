#include <bits/stdc++.h>
using namespace std;

const int INF = 1e9;

int main() {
    int n, m;
    if (scanf("%d %d", &n, &m) != 2) return 0;
    vector<vector<int>> G(n, vector<int>(n));
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            scanf("%d", &G[i][j]);

    // row0Pref[c] = max_{j=0..c} G[0][j]
    vector<int> row0Pref(n);
    row0Pref[0] = G[0][0];
    for (int c = 1; c < n; ++c)
        row0Pref[c] = max(row0Pref[c-1], G[0][c]);

    // row0Max1[c] = max_{j=1..c} G[0][j]
    vector<int> row0Max1(n, 0);
    for (int c = 1; c < n; ++c)
        row0Max1[c] = max(row0Max1[c-1], G[0][c]);

    // P[T] = min possible max over first T cells of any valid path
    vector<int> P(n+1, 0);
    P[1] = G[0][0];

    vector<vector<int>> dp_prev(n, vector<int>(n, 0));
    vector<vector<int>> dp_cur(n, vector<int>(n, 0));

    struct Item {
        int L, l, T;
        bool operator<(const Item& other) const {
            return L < other.L;
        }
    };
    vector<Item> items;
    items.reserve(n * (2*n - 1));

    // --- l = 1 ---
    for (int r = 0; r < n; ++r)
        for (int c = 0; c < n; ++c)
            dp_cur[r][c] = G[r][c];

    vector<int> min_s(2*n, INF);
    for (int r = 1; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            int s = r + c;
            if (s >= 1 && s <= 2*n-2)
                min_s[s] = min(min_s[s], dp_cur[r][c]);
        }
    }

    items.push_back({row0Pref[0], 1, 1});  // T = 1
    for (int T = 2; T <= 2*n-1; ++T) {
        int s = T - 1;
        items.push_back({min_s[s], 1, T});
    }
    if (n >= 2)
        P[2] = max(G[0][0], dp_cur[1][0]);

    dp_prev.swap(dp_cur);  // dp_prev = dp[1]

    // --- l = 2 .. n ---
    for (int l = 2; l <= n; ++l) {
        // compute dp_cur = dp[l] from dp_prev = dp[l-1]
        for (int r = n-1; r >= 0; --r) {
            for (int c = n-1; c >= 0; --c) {
                int best = INF;
                if (r+1 < n) best = min(best, dp_prev[r+1][c]);
                if (c+1 < n) best = min(best, dp_prev[r][c+1]);
                if (best == INF) dp_cur[r][c] = INF;
                else dp_cur[r][c] = max(G[r][c], best);
            }
        }

        // min_s for dp_cur
        fill(min_s.begin(), min_s.end(), INF);
        for (int r = 1; r < n; ++r) {
            for (int c = 0; c < n; ++c) {
                int s = r + c;
                if (s >= 1 && s <= 2*n-2)
                    min_s[s] = min(min_s[s], dp_cur[r][c]);
            }
        }

        // T = l
        {
            int val = max(G[0][0], dp_prev[1][0]);
            items.push_back({val, l, l});
        }
        // T < l
        for (int T = 1; T < l; ++T) {
            int k = l - T;
            int R = (k >= 1) ? row0Max1[k] : 0;
            int val = max(R, P[T]);
            items.push_back({val, l, T});
        }
        // T > l
        for (int T = l+1; T <= 2*n-1; ++T) {
            int s = T - l;
            items.push_back({min_s[s], l, T});
        }

        if (l < n)
            P[l+1] = max(G[0][0], dp_cur[1][0]);

        dp_prev.swap(dp_cur);
    }

    sort(items.begin(), items.end());

    priority_queue<int> heap;  // max-heap of the m smallest values found
    for (const auto& item : items) {
        if ((int)heap.size() == m && item.L >= heap.top())
            break;

        int l = item.l, T = item.T;
        int v;
        if (T <= 2) {
            // Deterministic values, no query needed
            if (T == 1) {
                v = row0Pref[l-1];
            } else { // T == 2
                v = G[1][0];
                if (l >= 2) v = max(v, row0Pref[l-2]);
            }
        } else {
            printf("? %d %d\n", l, T);
            fflush(stdout);
            if (scanf("%d", &v) != 1) return 0;
            if (v == -1) return 0;
        }

        if ((int)heap.size() < m) {
            heap.push(v);
        } else if (v < heap.top()) {
            heap.pop();
            heap.push(v);
        }
    }

    vector<int> ans;
    while (!heap.empty()) {
        ans.push_back(heap.top());
        heap.pop();
    }
    sort(ans.begin(), ans.end());

    printf("! ");
    for (int i = 0; i < m; ++i) {
        if (i > 0) printf(" ");
        printf("%d", ans[i]);
    }
    printf("\n");
    fflush(stdout);

    return 0;
}

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <string>
#include <utility>

using namespace std;

static constexpr int64_t NEG_INF = -(1LL << 60);

// Returns {max_penalized_value, min_ops_achieving_it} for penalty lambda.
pair<int64_t, int> run_dp(const string& s, int lambda) {
    const int n = static_cast<int>(s.size());
    const int64_t M = n + 1;

    int64_t edge_w[6];
    for (int len = 3; len <= 5; ++len) {
        edge_w[len] = static_cast<int64_t>(len - lambda) * M - 1;
    }

    int64_t dp[8][3];
    for (int i = 0; i < 8; ++i) {
        dp[i][0] = dp[i][1] = dp[i][2] = NEG_INF;
    }
    dp[0][0] = 0;

    auto relax_interval = [&](int i, int len, char c, int64_t d0, int64_t d1, int64_t d2) {
        int64_t base = d1;
        if (i == 0 || s[i - 1] != c) {
            int64_t alt = (d0 > d2) ? d0 : d2;
            if (alt > base) base = alt;
        }
        if (base <= NEG_INF / 2) return;

        int next_idx = i + len;
        int next_state = (next_idx < n && s[next_idx] == c) ? 2 : 1;
        int64_t cand = base + edge_w[len];
        int slot = next_idx & 7;
        if (cand > dp[slot][next_state]) {
            dp[slot][next_state] = cand;
        }
    };

    for (int i = 0; i < n; ++i) {
        int cur = i & 7;
        int64_t d0 = dp[cur][0];
        int64_t d1 = dp[cur][1];
        int64_t d2 = dp[cur][2];
        dp[cur][0] = dp[cur][1] = dp[cur][2] = NEG_INF;

        // Skip character i (allowed from states 0 and 1).
        int64_t skip_val = (d0 > d1) ? d0 : d1;
        int next1 = (i + 1) & 7;
        if (skip_val > dp[next1][0]) {
            dp[next1][0] = skip_val;
        }

        // Length 3 intervals starting at i.
        if (i + 3 <= n) {
            if (s[i] == s[i + 1] || s[i] == s[i + 2]) {
                relax_interval(i, 3, s[i], d0, d1, d2);
            } else if (s[i + 1] == s[i + 2]) {
                relax_interval(i, 3, s[i + 1], d0, d1, d2);
            }
        }

        // Length 4 intervals starting at i (patterns ccXc or cXcc).
        if (i + 4 <= n) {
            if (s[i] == s[i + 3] && (s[i] == s[i + 1] || s[i] == s[i + 2])) {
                relax_interval(i, 4, s[i], d0, d1, d2);
            }
        }

        // Length 5 intervals starting at i (pattern ccXcc).
        if (i + 5 <= n) {
            if (s[i] == s[i + 1] && s[i] == s[i + 3] && s[i] == s[i + 4]) {
                relax_interval(i, 5, s[i], d0, d1, d2);
            }
        }
    }

    int end_slot = n & 7;
    int64_t best = max(dp[end_slot][0], dp[end_slot][1]);
    int64_t val = (best + n) / M;
    int cnt = static_cast<int>(val * M - best);
    return {val, cnt};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int T;
    if (!(cin >> T)) return 0;

    while (T--) {
        string s;
        int k;
        cin >> s >> k;

        int lo = 0, hi = 5;
        int64_t ans = 0;
        while (lo <= hi) {
            int mid = (lo + hi) / 2;
            auto [val, cnt] = run_dp(s, mid);
            if (cnt <= k) {
                ans = val + static_cast<int64_t>(mid) * k;
                hi = mid - 1;
            } else {
                lo = mid + 1;
            }
        }

        cout << ans << '\n';
    }

    return 0;
}

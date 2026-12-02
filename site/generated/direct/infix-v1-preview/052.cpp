#include <bits/stdc++.h>
using namespace std;

const long long INF = 1e18;

struct Item {
    int v;
    vector<int> bonus; // 1-indexed
};

int n, k;
vector<Item> items_by_weight[11];
vector<long long> f[11];
int m_w[11];

// Divide and conquer optimization for max-plus convolution with a concave sequence.
// Computes C[t] = max_{s} A[s] + P[t-s] for t in [l, r].
// The optimal s is nondecreasing in t.
void solve(int l, int r, int optL, int optR,
           const long long* A, const long long* P, long long* C) {
    if (l > r) return;
    int mid = (l + r) / 2;
    int best_s = optL;
    long long best_val = -INF;
    int max_s = min(optR, mid);
    for (int s = optL; s <= max_s; ++s) {
        long long val = A[s] + P[mid - s];
        if (val > best_val) {
            best_val = val;
            best_s = s;
        }
    }
    C[mid] = best_val;
    solve(l, mid - 1, optL, best_s, A, P, C);
    solve(mid + 1, r, best_s, optR, A, P, C);
}

// Apply a weight class u to the DP array.
// new_dp[s] = max_{c} dp[s - u*c] + f[u][c]
void apply_weight(vector<long long>& dp, int u, int K,
                  vector<long long>& A_buf, vector<long long>& P_buf,
                  vector<long long>& C_buf) {
    int m_u = m_w[u];
    for (int r = 0; r < u; ++r) {
        int L = 0;
        for (int s = 0; r + u * s <= K; ++s) {
            A_buf[L++] = dp[r + u * s];
        }
        if (L == 0) continue;
        for (int c = 0; c < L; ++c) {
            if (c <= m_u) P_buf[c] = f[u][c];
            else P_buf[c] = -INF;
        }
        solve(0, L - 1, 0, L - 1, A_buf.data(), P_buf.data(), C_buf.data());
        for (int s = 0; s < L; ++s) {
            dp[r + u * s] = C_buf[s];
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(0);

    cin >> n >> k;
    if (k == 0) {
        cout << 0 << '\n';
        return 0;
    }

    long long total_sum = 0;
    long long total_v = 0;

    for (int i = 0; i < n; ++i) {
        int p;
        cin >> p;
        vector<int> w(p + 1);
        for (int j = 1; j <= p; ++j) {
            cin >> w[j];
        }
        int v = w[p];
        Item item;
        item.v = v;
        item.bonus = w;
        items_by_weight[p].push_back(item);
        total_sum += p;
        total_v += v;
    }

    if (total_sum <= k) {
        cout << total_v << '\n';
        return 0;
    }

    int K = k + 10; // maximum total weight we need to consider (d <= 9)

    // Prepare prefix sums for each weight class.
    for (int w = 1; w <= 10; ++w) {
        if (items_by_weight[w].empty()) continue;
        auto& vec = items_by_weight[w];
        sort(vec.begin(), vec.end(), [](const Item& a, const Item& b) {
            return a.v > b.v;
        });
        m_w[w] = vec.size();
        f[w].resize(m_w[w] + 1);
        f[w][0] = 0;
        for (int i = 1; i <= m_w[w]; ++i) {
            f[w][i] = f[w][i - 1] + vec[i - 1].v;
        }
    }

    vector<long long> A_buf(K + 1), P_buf(K + 1), C_buf(K + 1);

    // DP using all weight classes.
    vector<long long> dp_all(K + 1, -INF);
    dp_all[0] = 0;
    for (int w = 1; w <= 10; ++w) {
        if (!items_by_weight[w].empty()) {
            apply_weight(dp_all, w, K, A_buf, P_buf, C_buf);
        }
    }

    // DP excluding each weight class w.
    vector<long long> excl_dp[11];
    for (int w = 1; w <= 10; ++w) {
        if (items_by_weight[w].empty()) continue;
        vector<long long> dp(K + 1, -INF);
        dp[0] = 0;
        for (int u = 1; u <= 10; ++u) {
            if (u != w && !items_by_weight[u].empty()) {
                apply_weight(dp, u, K, A_buf, P_buf, C_buf);
            }
        }
        excl_dp[w] = move(dp);
    }

    long long ans = -INF;

    // d = 0: no partial bonus, just full bonuses for total weight exactly k.
    ans = max(ans, dp_all[k]);

    // d = 1 .. 9: one item is the crossing item with partial bonus.
    for (int d = 1; d <= 9; ++d) {
        for (int w = d + 1; w <= 10; ++w) {
            if (items_by_weight[w].empty()) continue;
            int m = m_w[w];
            auto& vec = items_by_weight[w];

            vector<long long> u_val(m + 1);
            vector<long long> delta(m + 1);
            for (int i = 1; i <= m; ++i) {
                int v = vec[i - 1].v;
                int u = vec[i - 1].bonus[w - d]; // w - d >= 1 because d < w
                u_val[i] = u;
                delta[i] = u - v;
            }

            vector<long long> suff(m + 2, -INF);
            for (int i = m; i >= 1; --i) {
                suff[i] = max(suff[i + 1], u_val[i]);
            }

            long long pref = -INF;
            for (int c = 1; c <= m; ++c) {
                pref = max(pref, delta[c]);
                long long val1 = f[w][c] + pref;
                long long val2 = f[w][c - 1] + suff[c + 1];
                long long g = max(val1, val2);

                int weight_needed = k + d - w * c;
                if (weight_needed >= 0 && weight_needed <= K) {
                    long long total = g + excl_dp[w][weight_needed];
                    if (total > ans) ans = total;
                }
            }
        }
    }

    cout << ans << '\n';
    return 0;
}

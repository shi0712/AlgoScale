#include <algorithm>
#include <array>
#include <iostream>
#include <vector>

using namespace std;

constexpr long long NEG_INF = -1'000'000'000'000'000'000LL;

struct Item {
    int p;
    array<int, 11> w{};
};

// Adds all items of weight p (with concave prefix sums pref[0..m]) to dp[0..k].
void apply_weight(vector<long long>& dp, int k, int p, const vector<long long>& pref) {
    int m = static_cast<int>(pref.size()) - 1;
    if (m == 0) return;

    vector<long long> A, B;
    for (int rem = 0; rem < p; ++rem) {
        if (rem > k) break;
        int L = (k - rem) / p;
        A.resize(L + 1);
        B.assign(L + 1, NEG_INF);
        for (int u = 0; u <= L; ++u) {
            A[u] = dp[u * p + rem];
        }

        auto solve = [&](auto& self, int l, int r, int opt_l, int opt_r) -> void {
            if (l > r) return;
            int mid = (l + r) >> 1;
            int u_start = max(opt_l, mid - m);
            int u_end = min(opt_r, mid);

            long long best_val = NEG_INF;
            int best_u = -1;
            for (int u = u_start; u <= u_end; ++u) {
                if (A[u] == NEG_INF) continue;
                long long cand = A[u] + pref[mid - u];
                if (cand > best_val) {
                    best_val = cand;
                    best_u = u;
                }
            }

            B[mid] = best_val;
            if (best_u != -1) {
                self(self, l, mid - 1, opt_l, best_u);
                self(self, mid + 1, r, best_u, opt_r);
            } else {
                self(self, l, mid - 1, opt_l, min(opt_r, mid - 1));
                self(self, mid + 1, r, max(opt_l, mid + 1), opt_r);
            }
        };

        solve(solve, 0, L, 0, L);
        for (int v = 0; v <= L; ++v) {
            dp[v * p + rem] = B[v];
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    if (!(cin >> n >> k)) return 0;

    array<vector<Item>, 11> by_p;
    for (int i = 0; i < n; ++i) {
        Item it;
        cin >> it.p;
        for (int j = 1; j <= it.p; ++j) {
            cin >> it.w[j];
        }
        by_p[it.p].push_back(it);
    }

    array<vector<long long>, 11> pref;
    for (int p = 1; p <= 10; ++p) {
        sort(by_p[p].begin(), by_p[p].end(), [p](const Item& a, const Item& b) {
            return a.w[p] > b.w[p];
        });
        int m = static_cast<int>(by_p[p].size());
        pref[p].resize(m + 1, 0);
        for (int j = 1; j <= m; ++j) {
            pref[p][j] = pref[p][j - 1] + by_p[p][j - 1].w[p];
        }
    }

    array<vector<long long>, 11> dp_without;
    vector<long long> init_dp(k + 1, NEG_INF);
    init_dp[0] = 0;

    // Divide-and-conquer over p in [1..10] to compute DP excluding each weight P.
    auto dnc = [&](auto& self, int l, int r, const vector<long long>& cur_dp) -> void {
        if (l == r) {
            dp_without[l] = cur_dp;
            return;
        }
        int mid = (l + r) >> 1;

        vector<long long> left_dp = cur_dp;
        for (int p = mid + 1; p <= r; ++p) {
            apply_weight(left_dp, k, p, pref[p]);
        }
        self(self, l, mid, left_dp);

        vector<long long> right_dp = cur_dp;
        for (int p = l; p <= mid; ++p) {
            apply_weight(right_dp, k, p, pref[p]);
        }
        self(self, mid + 1, r, right_dp);
    };

    dnc(dnc, 1, 10, init_dp);

    // Case 1: No partially upgraded boundary item.
    vector<long long> dp_all = dp_without[1];
    apply_weight(dp_all, k, 1, pref[1]);
    long long ans = 0;
    for (int s = 0; s <= k; ++s) {
        ans = max(ans, dp_all[s]);
    }

    // Case 2: Exactly one partially upgraded boundary item b of weight P.
    for (int P = 2; P <= 10; ++P) {
        int m = static_cast<int>(by_p[P].size());
        if (m == 0) continue;

        // pref_diff[c][r] = max_{1 <= x <= c} (w_{x, r} - w_{x, P}) (1-indexed x)
        vector<array<long long, 11>> pref_diff(m + 1);
        for (int r = 1; r < P; ++r) {
            pref_diff[0][r] = NEG_INF;
            for (int x = 1; x <= m; ++x) {
                long long diff = static_cast<long long>(by_p[P][x - 1].w[r]) - by_p[P][x - 1].w[P];
                pref_diff[x][r] = max(pref_diff[x - 1][r], diff);
            }
        }

        // suff_w[c][r] = max_{c <= x <= m} w_{x, r} (1-indexed x)
        vector<array<long long, 11>> suff_w(m + 2);
        for (int r = 1; r < P; ++r) {
            suff_w[m + 1][r] = NEG_INF;
            for (int x = m; x >= 1; --x) {
                suff_w[x][r] = max(suff_w[x + 1][r], static_cast<long long>(by_p[P][x - 1].w[r]));
            }
        }

        const auto& base_dp = dp_without[P];
        for (int c = 0; c < m; ++c) {
            long long used_w = 1LL * c * P;
            if (used_w >= k) break;
            for (int r = 1; r < P; ++r) {
                long long rem_s = k - used_w - r;
                if (rem_s < 0) break;
                if (base_dp[rem_s] == NEG_INF) continue;

                // Subcase A: boundary item index x > c
                long long cand_after = base_dp[rem_s] + pref[P][c] + suff_w[c + 1][r];
                ans = max(ans, cand_after);

                // Subcase B: boundary item index x <= c
                if (c >= 1) {
                    long long cand_before = base_dp[rem_s] + pref[P][c + 1] + pref_diff[c][r];
                    ans = max(ans, cand_before);
                }
            }
        }
    }

    cout << ans << '\n';
    return 0;
}

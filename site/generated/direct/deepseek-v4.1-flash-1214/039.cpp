#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

static constexpr int MAX_T = 13;
static constexpr int CAP_C = 18;   // Sufficient bound on |c_t| for an optimal solution
static constexpr int CAP_K = 60;   // Sufficient bound on useful doublings
static constexpr int MAX_SUM_T = 91;
static constexpr int BAL_LIM = CAP_C * MAX_SUM_T;
static constexpr int64 NEG = -(1LL << 60);

struct Option {
    int absC;
    int cost;
    int64 value;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, kInput;
    cin >> n >> kInput;

    vector<vector<int64>> groups(MAX_T + 1);

    for (int i = 0; i < n; ++i) {
        int64 v;
        int t;
        cin >> v >> t;
        groups[t].push_back(v);
    }

    const int K = min(kInput, CAP_K);
    const int stride = K + 1;
    const int W = 2 * BAL_LIM + 1;

    vector<int64> dp(W * stride, NEG);
    vector<int64> ndp(W * stride, NEG);

    // At balance 0, using at most d doublings gives value 0.
    for (int d = 0; d <= K; ++d) {
        dp[BAL_LIM * stride + d] = 0;
    }

    int curB = 0;
    int curK = 0;

    for (int t = 1; t <= MAX_T; ++t) {
        int N = static_cast<int>(groups[t].size());
        if (N == 0) continue;

        sort(groups[t].begin(), groups[t].end(), greater<int64>());

        vector<int64> pref(N + 1, 0);
        for (int i = 1; i <= N; ++i) {
            pref[i] = pref[i - 1] + groups[t][i - 1];
        }

        // best[a][d] = best value in this group with |c| = a and minimum cost d.
        vector<vector<int64>> best(CAP_C + 1, vector<int64>(K + 1, NEG));

        // Select 0 cards.
        best[0][0] = 0;

        // Select exactly 1 card: c = ±1 with cost 0, or c = ±2 with cost 1.
        best[1][0] = max(best[1][0], pref[1]);
        if (CAP_C >= 2 && K >= 1) {
            best[2][1] = max(best[2][1], pref[1]);
        }

        // Select m >= 2 cards.
        for (int m = 2; m <= N; ++m) {
            int64 val = pref[m];
            int maxA = min(CAP_C, 2 * m);

            for (int a = 0; a <= maxA; ++a) {
                int d;
                if (a > m) {
                    d = a - m;
                } else {
                    d = (m - a) & 1;
                }

                if (d <= K) {
                    best[a][d] = max(best[a][d], val);
                }
            }
        }

        // Remove dominated options for each absolute coefficient.
        vector<Option> options;
        int maxAUsed = 0;
        int maxQUsed = 0;

        for (int a = 0; a <= CAP_C; ++a) {
            int64 bestSoFar = NEG;
            for (int d = 0; d <= K; ++d) {
                if (best[a][d] > bestSoFar) {
                    bestSoFar = best[a][d];
                    options.push_back({a, d, bestSoFar});
                    maxAUsed = max(maxAUsed, a);
                    maxQUsed = max(maxQUsed, d);
                }
            }
        }

        fill(ndp.begin(), ndp.end(), NEG);

        for (const Option &opt : options) {
            const int a = opt.absC;
            const int q = opt.cost;
            const int64 val = opt.value;

            if (q > K) continue;

            const int lim = min(curK, K - q);
            if (lim < 0) continue;

            if (a == 0) {
                for (int b = -curB; b <= curB; ++b) {
                    const int idx = b + BAL_LIM;
                    const int64 *src = &dp[idx * stride];
                    int64 *dst = &ndp[idx * stride];

                    for (int d = 0; d <= lim; ++d) {
                        int64 cand = src[d] + val;
                        int nd = d + q;
                        if (cand > dst[nd]) dst[nd] = cand;
                    }
                }
            } else {
                const int shift = t * a;

                for (int b = -curB; b <= curB; ++b) {
                    const int idx = b + BAL_LIM;
                    const int64 *src = &dp[idx * stride];

                    int64 *dstPlus = &ndp[(idx + shift) * stride];
                    int64 *dstMinus = &ndp[(idx - shift) * stride];

                    for (int d = 0; d <= lim; ++d) {
                        int64 cand = src[d] + val;
                        int nd = d + q;

                        if (cand > dstPlus[nd]) dstPlus[nd] = cand;
                        if (cand > dstMinus[nd]) dstMinus[nd] = cand;
                    }
                }
            }
        }

        int newB = curB + t * maxAUsed;
        int newK = min(K, curK + maxQUsed);

        // Convert to "at most d doublings" form.
        for (int b = -newB; b <= newB; ++b) {
            int64 *row = &ndp[(b + BAL_LIM) * stride];
            for (int d = 1; d <= K; ++d) {
                if (row[d - 1] > row[d]) row[d] = row[d - 1];
            }
        }

        dp.swap(ndp);
        curB = newB;
        curK = newK;
    }

    int64 answer = dp[BAL_LIM * stride + K];
    if (answer < 0) answer = 0;

    cout << answer << '\n';
    return 0;
}

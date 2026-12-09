#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

using namespace std;

static constexpr int MAX_W = 525;
static constexpr int OFFSET = MAX_W;
static constexpr int S_LEN = 2 * MAX_W + 1;
static constexpr int MAX_K = 90;
static constexpr long long NEG_INF = -(1LL << 58);
static constexpr long long NEG_INF_HALF = NEG_INF / 2;

static long long dp[MAX_K + 1][S_LEN];
static long long ndp[MAX_K + 1][S_LEN];
static long long tmp_row[S_LEN];
static int dq_idx[S_LEN];
static long long dq_val[S_LEN];

inline int floor_div(int a, int b) {
    return a >= 0 ? a / b : -((-a + b - 1) / b);
}

inline int ceil_div(int a, int b) {
    return a >= 0 ? (a + b - 1) / b : -((-a) / b);
}

// Updates dst[i_new] = max(dst[i_new], max_{k in [0, M]} src[i_new - t*M + 2*t*k] + baseV)
static void slide_parity(const long long* src, long long* dst, int t, int M, long long baseV) {
    const int step = 2 * t;
    const int tM = t * M;
    for (int r = 0; r < step && r < S_LEN; ++r) {
        const int L = (S_LEN - 1 - r) / step + 1;
        const int j_lo_min = ceil_div(-r - tM, step);
        const int j_lo_max = floor_div(S_LEN - 1 - r - tM, step);
        if (j_lo_min > j_lo_max) continue;

        int head = 0, tail = 0;
        int ptr = 0;
        for (int j_lo = j_lo_min; j_lo <= j_lo_max; ++j_lo) {
            const int push_end = min(L - 1, j_lo + M);
            while (ptr <= push_end) {
                const long long val = src[r + ptr * step];
                if (val > NEG_INF_HALF) {
                    while (head < tail && dq_val[tail - 1] <= val) --tail;
                    dq_idx[tail] = ptr;
                    dq_val[tail] = val;
                    ++tail;
                }
                ++ptr;
            }
            while (head < tail && dq_idx[head] < j_lo) ++head;
            if (head < tail) {
                const int i_new = r + tM + j_lo * step;
                const long long cand = dq_val[head] + baseV;
                if (cand > dst[i_new]) dst[i_new] = cand;
            }
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    if (!(cin >> n >> k)) return 0;

    vector<long long> cards[14];
    for (int i = 0; i < n; ++i) {
        long long v;
        int t;
        cin >> v >> t;
        cards[t].push_back(v);
    }

    const int K = min(k, MAX_K);
    for (int d = 0; d <= K; ++d) {
        fill(dp[d], dp[d] + S_LEN, NEG_INF);
    }
    dp[0][OFFSET] = 0;
    int cur_max_d = 0;

    for (int t = 1; t <= 13; ++t) {
        auto& vec = cards[t];
        if (vec.empty()) continue;

        sort(vec.begin(), vec.end(), greater<long long>());
        const int cnt = static_cast<int>(vec.size());

        int M = 0;
        while (M + 2 <= cnt && vec[M] + vec[M + 1] > 0) {
            ++M;
        }

        if (M > 0) {
            long long baseV = 0;
            for (int i = 0; i < M; ++i) baseV += vec[i];

            const int new_max_d = min(K, cur_max_d + M);
            for (int d = 0; d <= K; ++d) {
                fill(ndp[d], ndp[d] + S_LEN, NEG_INF);
            }

            // Range 1a: s in [-M, M], s == M (mod 2), Delta d = 0
            for (int d = 0; d <= cur_max_d; ++d) {
                slide_parity(dp[d], ndp[d], t, M, baseV);
            }

            // Range 1b: s in [-(M-1), M-1], s != M (mod 2), Delta d = 1 (only when M >= 2)
            if (M >= 2 && K >= 1) {
                const int d_lim = min(K, cur_max_d + 1);
                for (int d = 1; d <= d_lim; ++d) {
                    slide_parity(dp[d - 1], ndp[d], t, M - 1, baseV);
                }
            }

            // Range 2 & Range 3: |s| = M + r for r in [1, M], Delta d = r
            if (K >= 1) {
                const int tM = t * M;
                const int max_d_old_allowed = min(cur_max_d, K - 1);

                // Range 2: s = +(M + r), constant c = i_old - t * d_old
                {
                    const int c_min = -t * max_d_old_allowed;
                    const int c_max = S_LEN - 1 - tM - t;
                    for (int c = c_min; c <= c_max; ++c) {
                        const int d_old_min = max(0, ceil_div(-c, t));
                        const int d_old_max = min(max_d_old_allowed, floor_div(S_LEN - 1 - c, t));
                        const int d_new_min = max(1, ceil_div(-c - tM, t));
                        const int d_new_max = min(new_max_d, floor_div(S_LEN - 1 - c - tM, t));
                        if (d_old_min > d_old_max || d_new_min > d_new_max) continue;

                        int head = 0, tail = 0;
                        int ptr = d_old_min;
                        for (int d_new = d_new_min; d_new <= d_new_max; ++d_new) {
                            const int push_end = min(d_old_max, d_new - 1);
                            while (ptr <= push_end) {
                                const long long val = dp[ptr][c + t * ptr];
                                if (val > NEG_INF_HALF) {
                                    while (head < tail && dq_val[tail - 1] <= val) --tail;
                                    dq_idx[tail] = ptr;
                                    dq_val[tail] = val;
                                    ++tail;
                                }
                                ++ptr;
                            }
                            while (head < tail && dq_idx[head] < d_new - M) ++head;
                            if (head < tail) {
                                const int i_new = c + tM + t * d_new;
                                const long long cand = dq_val[head] + baseV;
                                if (cand > ndp[d_new][i_new]) ndp[d_new][i_new] = cand;
                            }
                        }
                    }
                }

                // Range 3: s = -(M + r), constant c = i_old + t * d_old
                {
                    const int c_min = tM + t;
                    const int c_max = S_LEN - 1 + t * max_d_old_allowed;
                    for (int c = c_min; c <= c_max; ++c) {
                        const int d_old_min = max(0, ceil_div(c - (S_LEN - 1), t));
                        const int d_old_max = min(max_d_old_allowed, floor_div(c, t));
                        const int d_new_min = max(1, ceil_div(c - tM - (S_LEN - 1), t));
                        const int d_new_max = min(new_max_d, floor_div(c - tM, t));
                        if (d_old_min > d_old_max || d_new_min > d_new_max) continue;

                        int head = 0, tail = 0;
                        int ptr = d_old_min;
                        for (int d_new = d_new_min; d_new <= d_new_max; ++d_new) {
                            const int push_end = min(d_old_max, d_new - 1);
                            while (ptr <= push_end) {
                                const long long val = dp[ptr][c - t * ptr];
                                if (val > NEG_INF_HALF) {
                                    while (head < tail && dq_val[tail - 1] <= val) --tail;
                                    dq_idx[tail] = ptr;
                                    dq_val[tail] = val;
                                    ++tail;
                                }
                                ++ptr;
                            }
                            while (head < tail && dq_idx[head] < d_new - M) ++head;
                            if (head < tail) {
                                const int i_new = c - tM - t * d_new;
                                const long long cand = dq_val[head] + baseV;
                                if (cand > ndp[d_new][i_new]) ndp[d_new][i_new] = cand;
                            }
                        }
                    }
                }
            }

            memcpy(dp, ndp, sizeof(long long) * (K + 1) * S_LEN);
            cur_max_d = new_max_d;
        }

        // Process extra cards beyond the forced prefix M
        const int B_t = min(80, 500 / t);
        const int limit = min(cnt, max(M + 1, B_t));
        const int t2 = 2 * t;

        for (int idx = M; idx < limit; ++idx) {
            const long long v = vec[idx];
            const int next_max_d = min(K, cur_max_d + 1);

            for (int d = next_max_d; d >= 0; --d) {
                const long long* cur = dp[d];
                memcpy(tmp_row, cur, sizeof(long long) * S_LEN);

                for (int i = t; i < S_LEN; ++i) {
                    const long long cand = cur[i - t] + v;
                    if (cand > tmp_row[i]) tmp_row[i] = cand;
                }
                for (int i = 0; i < S_LEN - t; ++i) {
                    const long long cand = cur[i + t] + v;
                    if (cand > tmp_row[i]) tmp_row[i] = cand;
                }
                if (d > 0) {
                    const long long* prev = dp[d - 1];
                    for (int i = t2; i < S_LEN; ++i) {
                        const long long cand = prev[i - t2] + v;
                        if (cand > tmp_row[i]) tmp_row[i] = cand;
                    }
                    for (int i = 0; i < S_LEN - t2; ++i) {
                        const long long cand = prev[i + t2] + v;
                        if (cand > tmp_row[i]) tmp_row[i] = cand;
                    }
                }

                memcpy(dp[d], tmp_row, sizeof(long long) * S_LEN);
            }

            cur_max_d = next_max_d;
        }
    }

    long long ans = 0;
    for (int d = 0; d <= cur_max_d; ++d) {
        if (dp[d][OFFSET] > ans) ans = dp[d][OFFSET];
    }
    cout << ans << '\n';

    return 0;
}

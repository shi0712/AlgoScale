#include <algorithm>
#include <cstring>
#include <iostream>
#include <vector>

using namespace std;

struct Player {
    int e;
    int t; // 1 = junior, 2 = senior
};

struct Trans {
    int e;
    int r1, r2;
    long long w1, w2;
    int c1, c2;
    bool has1, has2;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m, d;
    if (!(cin >> n >> m >> d)) return 0;

    vector<int> l(n + 1);
    for (int i = 1; i <= n; ++i) {
        cin >> l[i];
    }
    sort(l.begin() + 1, l.end());

    vector<Player> raw;
    raw.reserve(m);
    for (int i = 0; i < m; ++i) {
        int e, t;
        cin >> e >> t;
        if (e <= l[n]) {
            raw.push_back({e, t});
        }
    }

    auto output_impossible = [&]() {
        for (int k = 0; k <= 2 * n; ++k) {
            if (k) cout << ' ';
            cout << -1;
        }
        cout << '\n';
    };

    if ((int)raw.size() < 2 * n) {
        output_impossible();
        return 0;
    }

    sort(raw.begin(), raw.end(), [](const Player& a, const Player& b) {
        if (a.e != b.e) return a.e < b.e;
        return a.t < b.t;
    });

    int M = (int)raw.size();
    vector<Player> players(M + 1);
    for (int i = 1; i <= M; ++i) {
        players[i] = raw[i - 1];
    }

    vector<int> b(M + 1), prev1(M + 1, 0), prev2(M + 1, 0);
    int last1 = 0, last2 = 0;
    for (int i = 1; i <= M; ++i) {
        b[i] = int(lower_bound(l.begin() + 1, l.end(), players[i].e) - l.begin());
        prev1[i] = last1;
        prev2[i] = last2;
        if (players[i].t == 1) last1 = i;
        else last2 = i;
    }

    // Prune players to O(n) candidates
    vector<char> in_jj(M + 1, 0), in_ss(M + 1, 0), keep(M + 1, 0);
    vector<char> used(M + 1, 0);

    // 1. JJ pruning
    for (int i = 1; i <= M; ++i) {
        if (players[i].t == 1) {
            int p = prev1[i];
            if (p > 0 && b[p] < b[i] && players[i].e - players[p].e <= d) {
                in_jj[p] = in_jj[i] = 1;
            }
        }
    }
    {
        int quota = 0, cur_b = n;
        for (int i = M; i >= 1; --i) {
            while (cur_b >= b[i]) {
                quota += 2;
                --cur_b;
            }
            if (players[i].t == 1 && quota > 0) {
                int p = prev1[i];
                if (p > 0 && b[p] == b[i] && players[i].e - players[p].e <= d && !used[p] && !used[i]) {
                    used[p] = used[i] = 1;
                    --quota;
                    in_jj[p] = in_jj[i] = 1;
                    if (prev1[p] > 0 && players[p].e - players[prev1[p]].e <= d) {
                        in_jj[prev1[p]] = 1;
                    }
                }
            }
        }
    }

    // 2. SS pruning
    for (int i = 1; i <= M; ++i) {
        if (players[i].t == 2) {
            int p = prev2[i];
            if (p > 0 && b[p] < b[i] && players[i].e - players[p].e <= d) {
                in_ss[p] = in_ss[i] = 1;
            }
        }
    }
    {
        fill(used.begin(), used.end(), 0);
        int quota = 0, cur_b = n;
        for (int i = M; i >= 1; --i) {
            while (cur_b >= b[i]) {
                quota += 2;
                --cur_b;
            }
            if (players[i].t == 2 && quota > 0) {
                int p = prev2[i];
                if (p > 0 && b[p] == b[i] && players[i].e - players[p].e <= d && !used[p] && !used[i]) {
                    used[p] = used[i] = 1;
                    --quota;
                    in_ss[p] = in_ss[i] = 1;
                    if (prev2[p] > 0 && players[p].e - players[prev2[p]].e <= d) {
                        in_ss[prev2[p]] = 1;
                    }
                }
            }
        }
    }

    for (int i = 1; i <= M; ++i) {
        keep[i] = (in_jj[i] || in_ss[i]) ? 1 : 0;
    }

    // Precompute the largest 2 players in the same run & bucket not in in_jj/in_ss
    vector<int> last_free(M + 1, 0), last_free2(M + 1, 0);
    int f1 = 0, f2 = 0;
    for (int i = 1; i <= M; ++i) {
        if (i == 1 || players[i].t != players[i - 1].t || b[i] != b[i - 1]) {
            f1 = 0;
            f2 = 0;
        }
        bool same_kept = (players[i].t == 1 ? in_jj[i] : in_ss[i]) != 0;
        if (!same_kept) {
            f2 = f1;
            f1 = i;
        }
        last_free[i] = f1;
        last_free2[i] = f2;
    }

    // 3. JS pruning (boundary-crossing)
    vector<int> best_cross1(n + 1, 0), best_cross2(n + 1, 0);
    for (int i = 1; i <= M; ++i) {
        if (players[i].t == 1) {
            int p = prev2[i];
            if (p > 0 && b[p] < b[i] && players[i].e - players[p].e <= d) {
                best_cross1[b[i]] = i;
            }
        } else {
            int p = prev1[i];
            if (p > 0 && b[p] < b[i] && players[i].e - players[p].e <= d) {
                best_cross2[b[i]] = i;
            }
        }
    }
    for (int bk = 1; bk <= n; ++bk) {
        if (int i = best_cross1[bk]; i > 0) {
            keep[prev2[i]] = keep[i] = 1;
            if (last_free[i] > 0) keep[last_free[i]] = 1;
            if (last_free2[i] > 0) keep[last_free2[i]] = 1;
        }
        if (int i = best_cross2[bk]; i > 0) {
            keep[prev1[i]] = keep[i] = 1;
            if (last_free[i] > 0) keep[last_free[i]] = 1;
            if (last_free2[i] > 0) keep[last_free2[i]] = 1;
        }
    }

    // 4. JS pruning (within-bucket)
    {
        fill(used.begin(), used.end(), 0);
        int quota = 0, cur_b = n;
        for (int i = M; i >= 1; --i) {
            while (cur_b >= b[i]) {
                quota += 2;
                --cur_b;
            }
            if (quota > 0) {
                int p = (players[i].t == 1 ? prev2[i] : prev1[i]);
                if (p > 0 && b[p] == b[i] && players[i].e - players[p].e <= d && !used[p] && !used[i]) {
                    used[p] = used[i] = 1;
                    --quota;
                    keep[p] = keep[i] = 1;
                    int pp = (players[p].t == 1 ? prev2[p] : prev1[p]);
                    if (pp > 0 && players[p].e - players[pp].e <= d) {
                        keep[pp] = 1;
                    }
                    if (last_free[i] > 0) keep[last_free[i]] = 1;
                    if (last_free2[i] > 0) keep[last_free2[i]] = 1;
                }
            }
        }
    }

    // Build reduced player list U (1-indexed)
    vector<Player> U;
    U.push_back({0, 0});
    for (int i = 1; i <= M; ++i) {
        if (keep[i]) U.push_back(players[i]);
    }
    int K = (int)U.size() - 1;
    if (K < 2 * n) {
        output_impossible();
        return 0;
    }

    // Compress to only valid right-endpoint rows
    vector<int> row_id(K + 1, 0);
    vector<Trans> trans(1); // 1-indexed
    int u_last1 = 0, u_last2 = 0;
    for (int i = 1; i <= K; ++i) {
        int p1 = u_last1;
        int p2 = u_last2;
        bool ok1 = (p1 > 0 && U[i].e - U[p1].e <= d);
        bool ok2 = (p2 > 0 && U[i].e - U[p2].e <= d);
        if (ok1 || ok2) {
            Trans tr{};
            tr.e = U[i].e;
            tr.has1 = ok1;
            tr.r1 = ok1 ? row_id[p1 - 1] : 0;
            tr.w1 = ok1 ? (long long)U[p1].e + U[i].e : 0;
            tr.c1 = 1 + (U[i].t == 1);
            tr.has2 = ok2;
            tr.r2 = ok2 ? row_id[p2 - 1] : 0;
            tr.w2 = ok2 ? (long long)U[p2].e + U[i].e : 0;
            tr.c2 = (U[i].t == 1);
            trans.push_back(tr);
            row_id[i] = (int)trans.size() - 1;
        } else {
            row_id[i] = (int)trans.size() - 1;
        }
        if (U[i].t == 1) u_last1 = i;
        else u_last2 = i;
    }

    int R = (int)trans.size() - 1;
    vector<int> lim(n + 1, 0);
    int ptr = 0;
    for (int j = 1; j <= n; ++j) {
        while (ptr < R && trans[ptr + 1].e <= l[j]) {
            ++ptr;
        }
        lim[j] = ptr;
        if (lim[j] == 0) {
            output_impossible();
            return 0;
        }
    }

    constexpr long long NEG_INF = -(1LL << 60);
    const size_t stride = (size_t)(2 * n + 1);
    const size_t one_table_bytes = (size_t)(R + 1) * stride * sizeof(long long);

    vector<long long> ans(2 * n + 1, NEG_INF);

    if (one_table_bytes * 2 <= 200ULL * 1024 * 1024) {
        // Two-table rolling DP (single pass per match j, cache-friendly)
        vector<long long> dp_prev(R + 1, 0);
        vector<long long> dp_cur;
        dp_cur.reserve((size_t)(R + 1) * stride);
        int prev_lim = R;

        for (int j = 1; j <= n; ++j) {
            int cur_lim = lim[j];
            int prev_w = 2 * (j - 1) + 1;
            int cur_w = 2 * j + 1;

            dp_cur.resize((size_t)(cur_lim + 1) * cur_w);
            fill(dp_cur.begin(), dp_cur.begin() + cur_w, NEG_INF);

            for (int r = 1; r <= cur_lim; ++r) {
                long long* dst = dp_cur.data() + (size_t)r * cur_w;
                const long long* left = dp_cur.data() + (size_t)(r - 1) * cur_w;
                memcpy(dst, left, (size_t)cur_w * sizeof(long long));

                const Trans& tr = trans[r];
                if (tr.has1) {
                    int pr = min(tr.r1, prev_lim);
                    const long long* src = dp_prev.data() + (size_t)pr * prev_w;
                    long long w = tr.w1;
                    int c = tr.c1;
                    for (int k = 0; k < prev_w; ++k) {
                        long long v = src[k] + w;
                        if (v > dst[k + c]) dst[k + c] = v;
                    }
                }
                if (tr.has2) {
                    int pr = min(tr.r2, prev_lim);
                    const long long* src = dp_prev.data() + (size_t)pr * prev_w;
                    long long w = tr.w2;
                    int c = tr.c2;
                    for (int k = 0; k < prev_w; ++k) {
                        long long v = src[k] + w;
                        if (v > dst[k + c]) dst[k + c] = v;
                    }
                }
            }

            dp_prev.swap(dp_cur);
            prev_lim = cur_lim;
        }

        const long long* final_row = dp_prev.data() + (size_t)prev_lim * (2 * n + 1);
        for (int k = 0; k <= 2 * n; ++k) {
            ans[k] = final_row[k];
        }
    } else {
        // Single-table in-place DP fallback (reverse update + forward prefix max)
        vector<long long> dp((size_t)(R + 1) * stride, NEG_INF);
        for (int r = 0; r <= R; ++r) {
            dp[(size_t)r * stride] = 0;
        }
        int prev_lim = R;

        for (int j = 1; j <= n; ++j) {
            int cur_lim = lim[j];
            int prev_w = 2 * (j - 1) + 1;
            int cur_w = 2 * j + 1;

            for (int r = cur_lim; r >= 1; --r) {
                long long* dst = dp.data() + (size_t)r * stride;
                fill(dst, dst + cur_w, NEG_INF);

                const Trans& tr = trans[r];
                if (tr.has1) {
                    int pr = min(tr.r1, prev_lim);
                    const long long* src = dp.data() + (size_t)pr * stride;
                    long long w = tr.w1;
                    int c = tr.c1;
                    for (int k = 0; k < prev_w; ++k) {
                        long long v = src[k] + w;
                        if (v > dst[k + c]) dst[k + c] = v;
                    }
                }
                if (tr.has2) {
                    int pr = min(tr.r2, prev_lim);
                    const long long* src = dp.data() + (size_t)pr * stride;
                    long long w = tr.w2;
                    int c = tr.c2;
                    for (int k = 0; k < prev_w; ++k) {
                        long long v = src[k] + w;
                        if (v > dst[k + c]) dst[k + c] = v;
                    }
                }
            }

            fill(dp.data(), dp.data() + cur_w, NEG_INF);

            for (int r = 1; r <= cur_lim; ++r) {
                long long* dst = dp.data() + (size_t)r * stride;
                const long long* left = dp.data() + (size_t)(r - 1) * stride;
                for (int k = 0; k < cur_w; ++k) {
                    if (left[k] > dst[k]) dst[k] = left[k];
                }
            }

            prev_lim = cur_lim;
        }

        const long long* final_row = dp.data() + (size_t)prev_lim * stride;
        for (int k = 0; k <= 2 * n; ++k) {
            ans[k] = final_row[k];
        }
    }

    for (int k = 0; k <= 2 * n; ++k) {
        if (k) cout << ' ';
        if (ans[k] < 0) cout << -1;
        else cout << ans[k];
    }
    cout << '\n';

    return 0;
}

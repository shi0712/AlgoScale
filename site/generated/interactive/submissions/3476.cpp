#include <bits/stdc++.h>
using namespace std;

struct Node {
    int val;
    int is_seg; // 0 = known exact value, 1 = unqueried segment [A, B]
    int l;
    int A;
    int B;
    bool operator>(const Node& o) const {
        if (val != o.val) return val > o.val;
        if (is_seg != o.is_seg) return is_seg > o.is_seg;
        if (l != o.l) return l > o.l;
        return A > o.A;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    if (!(cin >> n >> m)) return 0;

    int maxT = 2 * n - 1;
    vector<vector<int>> G(n + 1, vector<int>(n + 1));
    vector<pair<int, int>> pos(n * n + 1);
    for (int i = 1; i <= n; ++i) {
        for (int j = 1; j <= n; ++j) {
            cin >> G[i][j];
            pos[G[i][j]] = {i, j};
        }
    }

    // Prefix maximum of row 1: pref1[k] = max_{1 <= y <= k} G[1][y]
    vector<int> pref1(n + 1, 0);
    for (int j = 1; j <= n; ++j) {
        pref1[j] = max(pref1[j - 1], G[1][j]);
    }

    // Compute exact minimax path value from diagonal t1 to diagonal t2 (2 <= t1 <= t2 <= maxT)
    // staying in rows r >= 2.
    const int INF = 1e9;
    vector<vector<int>> minimax(maxT + 1, vector<int>(maxT + 1, INF));
    vector<int> dp(n + 1), ndp(n + 1);

    for (int t1 = 2; t1 <= maxT; ++t1) {
        fill(dp.begin(), dp.end(), INF);
        int r_lo = max(2, t1 + 1 - n);
        int r_hi = min(n, t1);
        int mn = INF;
        for (int r = r_lo; r <= r_hi; ++r) {
            int c = t1 + 1 - r;
            dp[r] = G[r][c];
            mn = min(mn, dp[r]);
        }
        minimax[t1][t1] = mn;

        for (int t2 = t1 + 1; t2 <= maxT; ++t2) {
            int nr_lo = max(2, t2 + 1 - n);
            int nr_hi = min(n, t2);
            mn = INF;
            for (int r = nr_lo; r <= nr_hi; ++r) {
                int c = t2 + 1 - r;
                int best_prev = min(dp[r], dp[r - 1]);
                if (best_prev < INF) {
                    ndp[r] = max(G[r][c], best_prev);
                    mn = min(mn, ndp[r]);
                } else {
                    ndp[r] = INF;
                }
            }
            for (int r = nr_lo; r <= nr_hi; ++r) dp[r] = ndp[r];
            // Clear positions outside [nr_lo, nr_hi] that might be read in next iteration
            if (nr_lo > 2) dp[nr_lo - 1] = INF;
            if (nr_hi < n) dp[nr_hi + 1] = INF;
            minimax[t1][t2] = mn;
        }
    }

    // Lower bounds LB[l][T]
    vector<vector<int>> LB(n + 1, vector<int>(maxT + 1, 0));
    for (int l = 1; l <= n; ++l) {
        LB[l][1] = pref1[l];
        LB[l][2] = max(G[2][1], pref1[l - 1]);
        for (int T = 3; T <= maxT; ++T) {
            int lb = 0;
            int start_t = T - l + 1;
            if (start_t <= 1) {
                // Initial body cells (1, 1) .. (1, l - T + 1)
                lb = max(lb, pref1[l - T + 1]);
            }
            int t1 = max(2, start_t);
            lb = max(lb, minimax[t1][T]);
            LB[l][T] = lb;
        }
    }

    // Track known head positions for each snake l
    vector<vector<int>> known_val(n + 1, vector<int>(maxT + 1, 0));
    vector<map<int, pair<int, int>>> known_pts(n + 1);
    for (int l = 1; l <= n; ++l) {
        known_val[l][2] = G[2][1];
        known_pts[l][2] = {2, 1};
        known_val[l][maxT] = G[n][n];
        known_pts[l][maxT] = {n, n};
    }

    auto propagate_cell = [&](int l, int t, int val) {
        int lo = max(1, t);
        int hi = min(maxT, t + l - 1);
        for (int T = lo; T <= hi; ++T) {
            if (LB[l][T] < val) LB[l][T] = val;
        }
    };

    auto add_known_point = [&](int l, int t, int r, int c) {
        if (t < 2 || t > maxT || known_val[l][t] != 0) return;
        known_val[l][t] = G[r][c];
        propagate_cell(l, t, G[r][c]);
        auto [it, inserted] = known_pts[l].emplace(t, make_pair(r, c));

        // Check predecessor for forced straight segment
        if (it != known_pts[l].begin()) {
            auto prev_it = prev(it);
            auto [r1, c1] = prev_it->second;
            if (r1 == r) {
                for (int cc = c1 + 1; cc < c; ++cc) {
                    int tt = r + cc - 1;
                    if (known_val[l][tt] == 0) {
                        known_val[l][tt] = G[r][cc];
                        propagate_cell(l, tt, G[r][cc]);
                        known_pts[l][tt] = {r, cc};
                    }
                }
            } else if (c1 == c) {
                for (int rr = r1 + 1; rr < r; ++rr) {
                    int tt = rr + c - 1;
                    if (known_val[l][tt] == 0) {
                        known_val[l][tt] = G[rr][c];
                        propagate_cell(l, tt, G[rr][c]);
                        known_pts[l][tt] = {rr, c};
                    }
                }
            }
        }

        // Check successor for forced straight segment
        auto next_it = next(it);
        if (next_it != known_pts[l].end()) {
            auto [r2, c2] = next_it->second;
            if (r == r2) {
                for (int cc = c + 1; cc < c2; ++cc) {
                    int tt = r + cc - 1;
                    if (known_val[l][tt] == 0) {
                        known_val[l][tt] = G[r][cc];
                        propagate_cell(l, tt, G[r][cc]);
                        known_pts[l][tt] = {r, cc};
                    }
                }
            } else if (c == c2) {
                for (int rr = r + 1; rr < r2; ++rr) {
                    int tt = rr + c - 1;
                    if (known_val[l][tt] == 0) {
                        known_val[l][tt] = G[rr][c];
                        propagate_cell(l, tt, G[rr][c]);
                        known_pts[l][tt] = {rr, c};
                    }
                }
            }
        }
    };

    // If n == 2, (2,1) and (2,2) are already adjacent, nothing to fill between them.
    // Initialize priority queue
    priority_queue<Node, vector<Node>, greater<Node>> pq;
    for (int l = 1; l <= n; ++l) {
        pq.push({LB[l][1], 0, l, 1, 1});
        pq.push({LB[l][2], 0, l, 2, 2});
        int endT = maxT;
        if (l == 1 && maxT >= 3) {
            pq.push({G[n][n], 0, 1, maxT, maxT});
            endT = maxT - 1;
        }
        for (int A = 3; A <= endT; A += l) {
            int B = min(endT, A + l - 1);
            int mn = INF;
            for (int T = A; T <= B; ++T) mn = min(mn, LB[l][T]);
            pq.push({mn, 1, l, A, B});
        }
    }

    auto check_exact = [&](int l, int T) -> int {
        int start_t = T - l + 1;
        int res = 0;
        if (start_t <= 1) {
            res = max(res, pref1[l - T + 1]);
        }
        for (int t = max(2, start_t); t <= T; ++t) {
            if (known_val[l][t] == 0) return 0;
            res = max(res, known_val[l][t]);
        }
        return res;
    };

    vector<int> ans;
    ans.reserve(m);

    while ((int)ans.size() < m && !pq.empty()) {
        Node cur = pq.top();
        pq.pop();

        if (cur.is_seg == 0) {
            ans.push_back(cur.val);
            continue;
        }

        int l = cur.l, A = cur.A, B = cur.B;
        int mn = INF;
        for (int T = A; T <= B; ++T) {
            if (LB[l][T] < mn) mn = LB[l][T];
        }
        if (mn > cur.val) {
            pq.push({mn, 1, l, A, B});
            continue;
        }

        // Pick the index T in [A, B] with LB[l][T] == mn closest to the midpoint
        int mid = (A + B) / 2;
        int bestT = -1;
        int bestDist = INF;
        for (int T = A; T <= B; ++T) {
            if (LB[l][T] == mn) {
                int d = abs(T - mid);
                if (d < bestDist) {
                    bestDist = d;
                    bestT = T;
                }
            }
        }

        int val = check_exact(l, bestT);
        if (val == 0) {
            cout << "? " << l << " " << bestT << "\n" << flush;
            if (!(cin >> val) || val == -1) return 0;
            auto [r, c] = pos[val];
            int tv = (r == 1 && c >= 2) ? (2 - c) : (r + c - 1);
            propagate_cell(l, tv, val);
            if (tv >= 2 && tv <= maxT) {
                add_known_point(l, tv, r, c);
            }
        }

        pq.push({val, 0, l, bestT, bestT});

        if (A <= bestT - 1) {
            int lmn = INF;
            for (int T = A; T <= bestT - 1; ++T) lmn = min(lmn, LB[l][T]);
            pq.push({lmn, 1, l, A, bestT - 1});
        }
        if (bestT + 1 <= B) {
            int rmn = INF;
            for (int T = bestT + 1; T <= B; ++T) rmn = min(rmn, LB[l][T]);
            pq.push({rmn, 1, l, bestT + 1, B});
        }
    }

    cout << "!";
    for (int i = 0; i < m; ++i) {
        cout << " " << ans[i];
    }
    cout << "\n" << flush;
    return 0;
}

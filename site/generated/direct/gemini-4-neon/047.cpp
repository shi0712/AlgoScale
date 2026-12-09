#pragma GCC optimize("O3,unroll-loops")
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <numeric>
#include <vector>

using namespace std;

struct Patient {
    int d0, d1, d2, d3;
    int u_val, v_val;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int L, N, T;
    if (!(cin >> L >> N >> T)) return 0;
    int M = T / 2;

    vector<Patient> P(N);
    long long total_min = 0;
    for (int i = 0; i < N; ++i) {
        int x, y;
        cin >> x >> y;
        P[i].d0 = (x - 1) + (y - 1);
        P[i].d1 = (x - 1) + (L - y);
        P[i].d2 = (L - x) + (y - 1);
        P[i].d3 = (L - x) + (L - y);
        P[i].u_val = x + y;
        P[i].v_val = x - y;
        int mn = min({P[i].d0, P[i].d1, P[i].d2, P[i].d3});
        if (mn > M) {
            cout << "No\n";
            return 0;
        }
        total_min += mn;
    }

    if (total_min > 4LL * M) {
        cout << "No\n";
        return 0;
    }

    vector<int> ord_u(N), ord_v(N);
    iota(ord_u.begin(), ord_u.end(), 0);
    iota(ord_v.begin(), ord_v.end(), 0);

    sort(ord_u.begin(), ord_u.end(), [&](int a, int b) {
        if (P[a].u_val != P[b].u_val) return P[a].u_val < P[b].u_val;
        return a < b;
    });
    sort(ord_v.begin(), ord_v.end(), [&](int a, int b) {
        if (P[a].v_val != P[b].v_val) return P[a].v_val < P[b].v_val;
        return a < b;
    });

    vector<int> pos_v(N);
    for (int i = 0; i < N; ++i) pos_v[ord_v[i]] = i;

    // Precompute prefix/suffix feasibility bounds for u
    vector<long long> pref_minA(N + 1, 0), suff_minB(N + 1, 0);
    int max_u = N, min_u = 0;
    for (int i = 0; i < N; ++i) {
        int id = ord_u[i];
        int mA = min({P[id].d0, P[id].d1, P[id].d2});
        if (mA > M && max_u == N) max_u = i;
        pref_minA[i + 1] = pref_minA[i] + mA;
    }
    for (int i = N - 1; i >= 0; --i) {
        int id = ord_u[i];
        int mB = min({P[id].d1, P[id].d2, P[id].d3});
        if (mB > M && min_u < i + 1) min_u = i + 1;
        suff_minB[i] = suff_minB[i + 1] + mB;
    }

    const int16_t INF = static_cast<int16_t>(M + 1);
    const int W = M + 1;

    vector<int16_t> f01_buf((N + 1) * W, 0);
    vector<int16_t> f13_buf((N + 1) * W, 0);
    vector<int16_t> f02_a(W, 0), f02_b(W, 0);
    vector<int16_t> f23_a(W, 0), f23_b(W, 0);

    auto dp_step = [&](const int16_t* __restrict__ prev, int16_t* __restrict__ cur,
                       int d_idx, int d_val, int& sum_idx) {
        int16_t dv = static_cast<int16_t>(min(d_val, M + 1));
        sum_idx = min(M + 1, sum_idx + d_idx);
        int lim = min(M, sum_idx - 1);
        int first_end = min(lim, d_idx - 1);
        for (int j = 0; j <= first_end; ++j) {
            int16_t a = prev[j] + dv;
            cur[j] = (a < INF ? a : INF);
        }
        for (int j = d_idx; j <= lim; ++j) {
            int16_t a = prev[j] + dv;
            if (a > INF) a = INF;
            int16_t b = prev[j - d_idx];
            cur[j] = (a < b ? a : b);
        }
        if (lim < M) {
            memset(cur + lim + 1, 0, (M - lim) * sizeof(int16_t));
        }
    };

    auto check_valid = [&](const int16_t* f01, const int16_t* f02,
                           const int16_t* f13, const int16_t* f23) -> bool {
        if (f01[M] > M || f02[M] > M || f13[M] > M || f23[M] > M) return false;
        if (f13[M - f01[M]] > M || f23[M - f02[M]] > M) return false;

        // Find smallest x in [0, M] such that f01[x] <= M and f13[M - f01[x]] <= M
        int lo = 0, hi = M, L_x = M + 1;
        while (lo <= hi) {
            int mid = (lo + hi) >> 1;
            if (f01[mid] <= M && f13[M - f01[mid]] <= M) {
                L_x = mid;
                hi = mid - 1;
            } else {
                lo = mid + 1;
            }
        }

        // Find largest x in [0, M] such that f02[M - x] <= M and f23[M - f02[M - x]] <= M
        lo = 0;
        hi = M;
        int R_x = -1;
        while (lo <= hi) {
            int mid = (lo + hi) >> 1;
            if (f02[M - mid] <= M && f23[M - f02[M - mid]] <= M) {
                R_x = mid;
                lo = mid + 1;
            } else {
                hi = mid - 1;
            }
        }

        if (L_x > R_x) return false;

        auto solve = [&](auto& self, int l, int r) -> bool {
            int min_poss = static_cast<int>(f13[M - f01[r]]) + static_cast<int>(f23[M - f02[M - l]]);
            if (min_poss > M) return false;
            if (r - l <= 16) {
                for (int x = l; x <= r; ++x) {
                    if (static_cast<int>(f13[M - f01[x]]) + static_cast<int>(f23[M - f02[M - x]]) <= M) {
                        return true;
                    }
                }
                return false;
            }
            int mid = (l + r) >> 1;
            if (static_cast<int>(f13[M - f01[mid]]) + static_cast<int>(f23[M - f02[M - mid]]) <= M) {
                return true;
            }
            return self(self, l, mid - 1) || self(self, mid + 1, r);
        };

        return solve(solve, L_x, R_x);
    };

    vector<uint8_t> in_A(N, 0);
    vector<int> idx_A(N + 1), idx_B(N + 1);

    for (int u = min_u; u <= max_u; ++u) {
        if (pref_minA[u] > 3LL * M || suff_minB[u] > 3LL * M ||
            pref_minA[u] + suff_minB[u] > 4LL * M) {
            continue;
        }

        fill(in_A.begin(), in_A.end(), 0);
        for (int i = 0; i < u; ++i) in_A[ord_u[i]] = 1;

        int v_lo = 0, v_hi = N;
        for (int i = 0; i < N; ++i) {
            int id = ord_v[i];
            if (in_A[id]) {
                if (min(P[id].d0, P[id].d1) > M) v_hi = min(v_hi, i);
                if (min(P[id].d0, P[id].d2) > M) v_lo = max(v_lo, i + 1);
            } else {
                if (min(P[id].d1, P[id].d3) > M) v_hi = min(v_hi, i);
                if (min(P[id].d2, P[id].d3) > M) v_lo = max(v_lo, i + 1);
            }
        }
        if (v_lo > v_hi) continue;

        int cntA = 0, cntB = 0;
        int sum_f01 = 0, sum_f13 = 0;
        memset(f01_buf.data(), 0, W * sizeof(int16_t));
        memset(f13_buf.data(), 0, W * sizeof(int16_t));

        idx_A[0] = 0;
        idx_B[0] = 0;
        for (int v = 0; v < v_hi; ++v) {
            int id = ord_v[v];
            if (in_A[id]) {
                dp_step(f01_buf.data() + cntA * W, f01_buf.data() + (cntA + 1) * W,
                        P[id].d0, P[id].d1, sum_f01);
                ++cntA;
            } else {
                dp_step(f13_buf.data() + cntB * W, f13_buf.data() + (cntB + 1) * W,
                        P[id].d1, P[id].d3, sum_f13);
                ++cntB;
            }
            idx_A[v + 1] = cntA;
            idx_B[v + 1] = cntB;
        }

        int16_t* f02_cur = f02_a.data();
        int16_t* f02_nxt = f02_b.data();
        int16_t* f23_cur = f23_a.data();
        int16_t* f23_nxt = f23_b.data();
        memset(f02_cur, 0, W * sizeof(int16_t));
        memset(f23_cur, 0, W * sizeof(int16_t));
        int sum_f02 = 0, sum_f23 = 0;

        for (int v = N; v >= v_lo; --v) {
            if (v <= v_hi) {
                if (check_valid(f01_buf.data() + idx_A[v] * W, f02_cur,
                                f13_buf.data() + idx_B[v] * W, f23_cur)) {
                    cout << "Yes\n";
                    return 0;
                }
            }
            if (v > v_lo) {
                int id = ord_v[v - 1];
                if (in_A[id]) {
                    dp_step(f02_cur, f02_nxt, P[id].d0, P[id].d2, sum_f02);
                    swap(f02_cur, f02_nxt);
                } else {
                    dp_step(f23_cur, f23_nxt, P[id].d2, P[id].d3, sum_f23);
                    swap(f23_cur, f23_nxt);
                }
            }
        }
    }

    cout << "No\n";
    return 0;
}

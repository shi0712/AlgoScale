#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

using namespace std;

static constexpr int MAXM = 18;
static constexpr int MAXMASK = 1 << MAXM;

alignas(32) static int64_t diff_arr[MAXMASK];
alignas(32) static int64_t need_arr[MAXMASK];
alignas(32) static int64_t balance_arr[MAXMASK];
alignas(32) static uint8_t ok_arr[MAXMASK];
alignas(32) static uint8_t valid_arr[MAXMASK];

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    if (!(cin >> n >> m)) return 0;

    vector<int> is_trump(n);
    for (int i = 0; i < n; ++i) {
        cin >> is_trump[i];
    }

    // Store ranks reversed: index b = 0 is rank m (highest), b = m - 1 is rank 1 (lowest).
    vector<vector<int64_t>> A(n, vector<int64_t>(m));
    vector<vector<int64_t>> D(n, vector<int64_t>(m));
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m; ++j) {
            cin >> A[i][m - 1 - j];
        }
    }
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m; ++j) {
            cin >> D[i][m - 1 - j];
        }
    }

    const int full = 1 << m;

    // Precompute total trump balance: sum_{s trump} (D[s][b] - A[s][b]).
    vector<int64_t> tr_delta(m, 0);
    for (int s = 0; s < n; ++s) {
        if (is_trump[s]) {
            for (int b = 0; b < m; ++b) {
                tr_delta[b] += D[s][b] - A[s][b];
            }
        }
    }

    balance_arr[0] = 0;
    for (int b = 0; b < m; ++b) {
        const int base = 1 << b;
        const int64_t d = tr_delta[b];
        int64_t* __restrict__ bal_dst = balance_arr + base;
        for (int sub = 0; sub < base; ++sub) {
            bal_dst[sub] = balance_arr[sub] + d;
        }
    }

    memset(valid_arr, 1, full);

    for (int s = 0; s < n; ++s) {
        bool has_attacker_cards = false;
        for (int b = 0; b < m; ++b) {
            if (A[s][b] > 0) {
                has_attacker_cards = true;
                break;
            }
        }
        if (!has_attacker_cards) continue;

        if (is_trump[s]) {
            diff_arr[0] = 0;
            ok_arr[0] = 1;
            for (int b = 0; b < m; ++b) {
                const int base = 1 << b;
                const int64_t a = A[s][b];
                const int64_t delta = a - D[s][b];
                int64_t* __restrict__ diff_dst = diff_arr + base;
                uint8_t* __restrict__ ok_dst = ok_arr + base;
                uint8_t* __restrict__ val_dst = valid_arr + base;
                for (int sub = 0; sub < base; ++sub) {
                    const int64_t pd = diff_arr[sub];
                    diff_dst[sub] = pd + delta;
                    const uint8_t cur_ok = ok_arr[sub] & static_cast<uint8_t>(pd + a <= 0);
                    ok_dst[sub] = cur_ok;
                    val_dst[sub] &= cur_ok;
                }
            }
        } else {
            diff_arr[0] = 0;
            need_arr[0] = 0;
            for (int b = 0; b < m; ++b) {
                const int base = 1 << b;
                const int64_t a = A[s][b];
                const int64_t delta = a - D[s][b];
                int64_t* __restrict__ diff_dst = diff_arr + base;
                int64_t* __restrict__ need_dst = need_arr + base;
                int64_t* __restrict__ bal_dst = balance_arr + base;
                for (int sub = 0; sub < base; ++sub) {
                    const int64_t pd = diff_arr[sub];
                    diff_dst[sub] = pd + delta;
                    const int64_t nd = max(need_arr[sub], pd + a);
                    need_dst[sub] = nd;
                    bal_dst[sub] -= nd;
                }
            }
        }
    }

    int losing_mask = 0;
    for (int mask = 1; mask < full; ++mask) {
        if (valid_arr[mask] && balance_arr[mask] >= 0) {
            losing_mask |= mask;
        }
    }

    int64_t ans = 0;
    for (int b = 0; b < m; ++b) {
        if (!((losing_mask >> b) & 1)) {
            for (int s = 0; s < n; ++s) {
                ans += A[s][b];
            }
        }
    }

    cout << ans << '\n';
    return 0;
}

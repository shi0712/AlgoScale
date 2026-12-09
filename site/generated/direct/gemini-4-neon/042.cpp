#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>

using namespace std;

static constexpr uint32_t MOD = 998244353;

uint32_t modpow(uint64_t a, uint64_t e) {
    uint64_t r = 1;
    a %= MOD;
    while (e > 0) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return static_cast<uint32_t>(r);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    if (!(cin >> n >> k)) return 0;

    uint32_t C[11][11] = {};
    for (int i = 0; i <= n; ++i) {
        C[i][0] = C[i][i] = 1;
        for (int j = 1; j < i; ++j) {
            C[i][j] = C[i - 1][j - 1] + C[i - 1][j];
        }
    }

    vector<uint32_t> inv(max(2, k));
    inv[1] = 1;
    for (int i = 2; i < k; ++i) {
        inv[i] = static_cast<uint32_t>(MOD - static_cast<uint64_t>(MOD / i) * inv[MOD % i] % MOD);
    }

    uint32_t w[11][11] = {};
    uint32_t hist0[16][11] = {};

    uint64_t pow_n = modpow(n, k);
    const uint64_t inv_n = modpow(n, MOD - 2);
    uint64_t fact = 1;

    // t = 0 contribution: n^k * 0! * [z^0] H_n(z) = n^k
    uint64_t ans = pow_n;

    for (int d = 1; d < k; ++d) {
        const uint32_t inv_d = inv[d];

        // Handle r = n (nonzero only when n divides d)
        if (d % n == 0) {
            uint32_t cur = (d == n) ? 1U : hist0[(d - n) & 15][n];
            const uint64_t r_inv_d = static_cast<uint64_t>(n) * inv_d % MOD;
            for (int j = n - 1; j >= 0; --j) {
                cur = static_cast<uint32_t>(r_inv_d * cur % MOD);
                w[n][j] = cur;
            }
            hist0[d & 15][n] = cur;
        } else {
            if (d % n == 1) {
                for (int j = 0; j < n; ++j) w[n][j] = 0;
            }
            hist0[d & 15][n] = 0;
        }

        // Handle r = n - 1 down to 1
        for (int r = n - 1; r >= 1; --r) {
            if (d < r) {
                hist0[d & 15][r] = 0;
                continue;
            }

            uint32_t cur;
            if (d == r) {
                cur = 1;
            } else {
                const uint32_t* h = hist0[(d - r) & 15];
                uint64_t sum = 0;
                for (int s = 0; s <= n - r; ++s) {
                    sum += static_cast<uint64_t>(C[n - r][s]) * h[r + s];
                }
                cur = static_cast<uint32_t>(sum % MOD);
            }

            const uint64_t r_inv_d = static_cast<uint64_t>(r) * inv_d % MOD;
            const uint64_t nr_inv_d = static_cast<uint64_t>(n - r) * inv_d % MOD;

            for (int j = r - 1; j >= 0; --j) {
                uint64_t val = nr_inv_d * (w[r][j] + MOD - w[r + 1][j + 1]) + r_inv_d * cur;
                cur = static_cast<uint32_t>(val % MOD);
                w[r][j] = cur;
            }
            hist0[d & 15][r] = cur;
        }

        uint64_t h_d = 0;
        for (int r = 1; r <= n; ++r) {
            h_d += static_cast<uint64_t>(C[n - 1][r - 1]) * w[r][0];
        }
        h_d %= MOD;

        pow_n = pow_n * inv_n % MOD;
        fact = fact * d % MOD;
        ans = (ans + pow_n * fact % MOD * h_d) % MOD;
    }

    cout << ans << '\n';
    return 0;
}

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>

using namespace std;

static uint32_t modpow(uint64_t base, uint64_t exp, uint32_t mod) {
    uint64_t res = 1;
    base %= mod;
    while (exp > 0) {
        if (exp & 1) res = (res * base) % mod;
        base = (base * base) % mod;
        exp >>= 1;
    }
    return static_cast<uint32_t>(res);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    uint32_t M;
    if (!(cin >> n >> M)) return 0;

    int max_X = n * n;
    int lim = max(max_X, n + 1);

    vector<uint32_t> fact(lim + 1), inv_fact(lim + 1);
    fact[0] = 1;
    for (int i = 1; i <= lim; ++i) {
        fact[i] = static_cast<uint32_t>((static_cast<uint64_t>(fact[i - 1]) * i) % M);
    }
    inv_fact[lim] = modpow(fact[lim], M - 2, M);
    for (int i = lim; i >= 1; --i) {
        inv_fact[i - 1] = static_cast<uint32_t>((static_cast<uint64_t>(inv_fact[i]) * i) % M);
    }

    auto binom = [&](int a, int b) -> uint32_t {
        if (b < 0 || b > a) return 0;
        return static_cast<uint32_t>(
            (static_cast<uint64_t>(fact[a]) * inv_fact[b] % M) * inv_fact[a - b] % M
        );
    };

    // B_rev[max_X - X] = binom(X, n) mod M
    vector<uint32_t> B_rev(max_X + 1, 0);
    for (int x = n; x <= max_X; ++x) {
        B_rev[max_X - x] = binom(x, n);
    }

    // A[t] = (-1)^t * binom(n, t) mod M
    vector<uint32_t> A(n + 1);
    for (int t = 0; t <= n; ++t) {
        uint32_t val = binom(n, t);
        A[t] = (t & 1) ? (val ? M - val : 0) : val;
    }

    // W[t] = (-1)^t * binom(n + 1, t) mod M
    vector<uint32_t> W(n + 1);
    for (int t = 0; t <= n; ++t) {
        uint32_t val = binom(n + 1, t);
        W[t] = (t & 1) ? (val ? M - val : 0) : val;
    }

    // H[k * n + m] accumulates h(n, m, k)
    vector<uint64_t> H(static_cast<size_t>(n) * n, 0);
    vector<uint64_t> c_row(n);
    vector<uint32_t> d_row(n);

    const uint32_t* A_ptr = A.data();
    const uint32_t* B_ptr = B_rev.data();

    for (int q = 1; q <= n; ++q) {
        fill(c_row.begin(), c_row.end(), 0ULL);

        for (int s = 1; s <= n; ++s) {
            int len = min(n - s + 1, s * (q - 1) + 1);
            int offset = max_X - (s * q + n - s);
            uint64_t* dst = c_row.data() + (s - 1);
            const uint32_t* b = B_ptr + offset;

            for (int t = 0; t < len; ++t) {
                dst[t] += static_cast<uint64_t>(A_ptr[t]) * b[t];
            }

            if ((s & 15) == 0) {
                for (int m = 0; m < n; ++m) c_row[m] %= M;
            }
        }
        for (int m = 0; m < n; ++m) c_row[m] %= M;

        d_row[0] = static_cast<uint32_t>(c_row[0]);
        for (int m = 1; m < n; ++m) {
            uint32_t cur = static_cast<uint32_t>(c_row[m]);
            uint32_t prv = static_cast<uint32_t>(c_row[m - 1]);
            d_row[m] = (cur >= prv) ? (cur - prv) : (cur + M - prv);
        }

        const uint32_t* d_ptr = d_row.data();
        for (int k = q - 1; k < n; ++k) {
            uint64_t coeff = W[k + 1 - q];
            uint64_t* h_ptr = H.data() + static_cast<size_t>(k) * n;
            for (int m = 0; m < n; ++m) {
                h_ptr[m] += coeff * d_ptr[m];
            }
        }

        if ((q & 15) == 0) {
            for (uint64_t& val : H) val %= M;
        }
    }

    for (uint64_t& val : H) val %= M;

    for (int m = 0; m < n; ++m) {
        for (int k = 0; k < n; ++k) {
            if (k) cout << ' ';
            cout << H[static_cast<size_t>(k) * n + m];
        }
        cout << '\n';
    }

    return 0;
}

#include <cstdint>
#include <iostream>

using namespace std;

static constexpr int MAXN = 2005;
static uint32_t A_diag[MAXN][MAXN]; // A_diag[s + m][s] = A(s, m)
static uint32_t B_col[MAXN][MAXN];  // B_col[m][n] = B(n, m)
static uint32_t T_arr[MAXN];
static uint32_t fact[MAXN], inv_fact[MAXN];

static uint64_t mod_pow(uint64_t base, uint64_t exp, uint64_t mod) {
    uint64_t res = 1;
    base %= mod;
    while (exp > 0) {
        if (exp & 1) res = (res * base) % mod;
        base = (base * base) % mod;
        exp >>= 1;
    }
    return res;
}

static inline uint32_t nCr(int n, int r, uint64_t P) {
    if (r < 0 || r > n) return 0;
    return static_cast<uint32_t>(
        (static_cast<uint64_t>(fact[n]) * inv_fact[r] % P) * inv_fact[n - r] % P
    );
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N;
    uint64_t P;
    if (!(cin >> N >> P)) return 0;

    if (N == 1) {
        cout << (1 % P) << '\n';
        return 0;
    }

    fact[0] = 1;
    for (int i = 1; i <= N; ++i) {
        fact[i] = static_cast<uint32_t>(static_cast<uint64_t>(fact[i - 1]) * i % P);
    }
    inv_fact[N] = static_cast<uint32_t>(mod_pow(fact[N], P - 2, P));
    for (int i = N; i >= 1; --i) {
        inv_fact[i - 1] = static_cast<uint32_t>(static_cast<uint64_t>(inv_fact[i]) * i % P);
    }

    T_arr[1] = 1;
    for (int m = 0; m <= N - 1; ++m) {
        B_col[m][1] = 1;
        A_diag[1 + m][1] = 0;
    }

    const uint64_t P2 = P * P;
    const uint64_t LIM = 8ULL * P2; // 16 * P^2 < 2^64 for P <= 1.01e9

    for (int n = 2; n <= N; ++n) {
        const int max_m = N - n;
        const uint64_t tn1 = T_arr[n - 1];
        const int end = n - 2;

        for (int m = 0; m <= max_m; ++m) {
            uint64_t acc = static_cast<uint64_t>(nCr(n + m - 2, m, P)) * tn1 % P;
            const uint32_t* a_ptr = A_diag[n + m - 1];
            const uint32_t* b_ptr = B_col[m];

            int s = 2;
            for (; s + 7 <= end; s += 8) {
                acc += static_cast<uint64_t>(a_ptr[s])     * b_ptr[n - s];
                acc += static_cast<uint64_t>(a_ptr[s + 1]) * b_ptr[n - s - 1];
                acc += static_cast<uint64_t>(a_ptr[s + 2]) * b_ptr[n - s - 2];
                acc += static_cast<uint64_t>(a_ptr[s + 3]) * b_ptr[n - s - 3];
                acc += static_cast<uint64_t>(a_ptr[s + 4]) * b_ptr[n - s - 4];
                acc += static_cast<uint64_t>(a_ptr[s + 5]) * b_ptr[n - s - 5];
                acc += static_cast<uint64_t>(a_ptr[s + 6]) * b_ptr[n - s - 6];
                acc += static_cast<uint64_t>(a_ptr[s + 7]) * b_ptr[n - s - 7];
                if (acc >= LIM) acc -= LIM;
            }
            for (; s <= end; ++s) {
                acc += static_cast<uint64_t>(a_ptr[s]) * b_ptr[n - s];
            }
            B_col[m][n] = static_cast<uint32_t>(acc % P);
        }

        T_arr[n] = B_col[0][n];
        const uint64_t tn = T_arr[n];
        const int max_m_a = N - 1 - n;
        for (int m = 0; m <= max_m_a; ++m) {
            uint64_t total = static_cast<uint64_t>(nCr(n + m - 1, m, P)) * tn % P;
            uint32_t bval = B_col[m][n];
            A_diag[n + m][n] = static_cast<uint32_t>(
                (total >= bval) ? (total - bval) : (total + P - bval)
            );
        }
    }

    cout << T_arr[N] << '\n';
    return 0;
}

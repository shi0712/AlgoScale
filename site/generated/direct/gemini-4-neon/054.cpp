#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>

using namespace std;

static constexpr uint32_t MOD = 998244353;
static constexpr int MAXN = 405;

int a[MAXN], b[MAXN];
int g_base[MAXN][MAXN];
int h_base[MAXN][MAXN];
uint32_t dp[MAXN][MAXN];
uint32_t P[MAXN][MAXN];
uint32_t S[MAXN][MAXN];
uint32_t pref[MAXN];
uint64_t buf[MAXN];

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    for (int i = 1; i <= n; ++i) {
        cin >> a[i] >> b[i];
    }

    // Allocate compact flat pools for G[L][R][A] (1 <= A < L < R <= n)
    // and H[L][R][B] (1 <= L < R < B <= n).
    // Front padding guarantees shifted base indices are always >= 0.
    vector<uint32_t> G_pool;
    vector<uint32_t> H_pool;

    size_t g_total = 1;
    size_t h_total = static_cast<size_t>(n + 1);
    for (int L = 1; L < n; ++L) {
        for (int R = L + 1; R <= n; ++R) {
            if (L >= 2) g_total += static_cast<size_t>(L - 1);
            if (R < n) h_total += static_cast<size_t>(n - R);
        }
    }
    G_pool.assign(g_total, 0);
    H_pool.assign(h_total, 0);

    size_t g_cur = 1;
    size_t h_cur = static_cast<size_t>(n + 1);
    for (int L = 1; L < n; ++L) {
        for (int R = L + 1; R <= n; ++R) {
            if (L >= 2) {
                g_base[L][R] = static_cast<int>(g_cur) - 1;
                g_cur += static_cast<size_t>(L - 1);
            }
            if (R < n) {
                h_base[L][R] = static_cast<int>(h_cur) - (R + 1);
                h_cur += static_cast<size_t>(n - R);
            }
        }
    }

    // Base cases: len = R - L = 1
    for (int L = 1; L < n; ++L) {
        int R = L + 1;
        if (L >= 2) {
            uint32_t* g_ptr = G_pool.data() + g_base[L][R];
            for (int A = 1; A < L; ++A) g_ptr[A] = 1;
        }
        if (R < n) {
            uint32_t* h_ptr = H_pool.data() + h_base[L][R];
            for (int B = R + 1; B <= n; ++B) h_ptr[B] = 1;
        }
    }

    // Compute G and H in increasing order of interval length len = R - L
    for (int len = 2; len < n; ++len) {
        for (int L = 1; L + len <= n; ++L) {
            int R = L + len;

            // Compute G(A, L, R) for 1 <= A < L
            if (L >= 2) {
                for (int A = 1; A < L; ++A) buf[A] = 1;
                int cnt = 0;
                for (int x = L + 1; x < R; ++x) {
                    if (a[x] > 1 && a[x] <= L && b[x] < R) {
                        uint64_t val = H_pool[h_base[L][x] + R];
                        if (val == 0) continue;
                        const uint32_t* gx = G_pool.data() + g_base[x][R];
                        int lim = a[x];
                        for (int A = 1; A < lim; ++A) {
                            buf[A] += val * gx[A];
                        }
                        if (++cnt == 15) {
                            for (int A = 1; A < L; ++A) buf[A] %= MOD;
                            cnt = 0;
                        }
                    }
                }
                uint32_t* g_ptr = G_pool.data() + g_base[L][R];
                for (int A = 1; A < L; ++A) {
                    g_ptr[A] = static_cast<uint32_t>(buf[A] % MOD);
                }
            }

            // Compute H(L, R, B) for R < B <= n
            if (R < n) {
                for (int B = R + 1; B <= n; ++B) buf[B] = 1;
                int cnt = 0;
                for (int x = L + 1; x < R; ++x) {
                    if (a[x] > L && b[x] >= R && b[x] < n) {
                        uint64_t val = G_pool[g_base[x][R] + L];
                        if (val == 0) continue;
                        const uint32_t* hx = H_pool.data() + h_base[L][x];
                        for (int B = b[x] + 1; B <= n; ++B) {
                            buf[B] += val * hx[B];
                        }
                        if (++cnt == 15) {
                            for (int B = R + 1; B <= n; ++B) buf[B] %= MOD;
                            cnt = 0;
                        }
                    }
                }
                uint32_t* h_ptr = H_pool.data() + h_base[L][R];
                for (int B = R + 1; B <= n; ++B) {
                    h_ptr[B] = static_cast<uint32_t>(buf[B] % MOD);
                }
            }
        }
    }

    // Initialize dp with singletons {i}
    for (int i = 1; i <= n; ++i) {
        dp[i][b[i]] = 1;
    }

    uint32_t ans = 0;

    for (int L = 1; L <= n; ++L) {
        pref[L - 1] = 0;
        for (int B = L; B <= n; ++B) {
            pref[B] = pref[B - 1] + dp[L][B];
            if (pref[B] >= MOD) pref[B] -= MOD;
        }
        ans += pref[n];
        if (ans >= MOD) ans -= MOD;

        if (L == n) break;

        // Transition 1: direct step to x in (L, B] with a[x] <= L
        for (int B = L; B <= n; ++B) {
            uint32_t ways = dp[L][B];
            if (ways == 0) continue;
            for (int x = L + 1; x <= B; ++x) {
                if (a[x] <= L) {
                    int nb = B > b[x] ? B : b[x];
                    dp[x][nb] += ways;
                    if (dp[x][nb] >= MOD) dp[x][nb] -= MOD;
                }
            }
        }

        // Transition 2: excursion over non-empty T in (L, R) to R with a[R] <= L
        if (L + 2 <= n) {
            // R = L + 1: P[L + 1][M] = 0
            for (int M = L + 1; M <= n; ++M) {
                P[L + 1][M] = 0;
                uint32_t sum_dp = pref[M] >= pref[L] ? pref[M] - pref[L] : pref[M] + MOD - pref[L];
                S[L + 1][M] = sum_dp;
            }

            for (int R = L + 2; R <= n; ++R) {
                for (int M = R; M <= n; ++M) buf[M] = 0;
                int cnt = 0;
                for (int x = L + 1; x < R; ++x) {
                    if (a[x] > L && b[x] >= R) {
                        uint64_t val = G_pool[g_base[x][R] + L];
                        if (val == 0) continue;
                        const uint32_t* sx = S[x];
                        for (int M = b[x]; M <= n; ++M) {
                            buf[M] += val * sx[M];
                        }
                        if (++cnt == 15) {
                            for (int M = R; M <= n; ++M) buf[M] %= MOD;
                            cnt = 0;
                        }
                    }
                }

                for (int M = R; M <= n; ++M) {
                    P[R][M] = static_cast<uint32_t>(buf[M] % MOD);
                }

                if (R < n) {
                    uint32_t p_rm1 = pref[R - 1];
                    for (int M = R; M <= n; ++M) {
                        uint32_t sum_dp = pref[M] >= p_rm1 ? pref[M] - p_rm1 : pref[M] + MOD - p_rm1;
                        uint32_t s = P[R][M] + sum_dp;
                        if (s >= MOD) s -= MOD;
                        S[R][M] = s;
                    }
                }

                if (a[R] <= L) {
                    uint32_t prev = 0;
                    for (int M = R; M <= n; ++M) {
                        uint32_t cur = P[R][M];
                        uint32_t q = cur >= prev ? cur - prev : cur + MOD - prev;
                        prev = cur;
                        if (q == 0) continue;
                        int nb = M > b[R] ? M : b[R];
                        dp[R][nb] += q;
                        if (dp[R][nb] >= MOD) dp[R][nb] -= MOD;
                    }
                }
            }
        }
    }

    cout << ans << '\n';
    return 0;
}

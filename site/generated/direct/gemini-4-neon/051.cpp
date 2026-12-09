#include <algorithm>
#include <cstring>
#include <iostream>
#include <string>

using namespace std;

static constexpr int MOD = 1000000007;
static constexpr int MAXN = 1005;
static constexpr int STRIDE = 1008;

static inline int add_mod(int a, int b) {
    int s = a + b - MOD;
    return s + ((s >> 31) & MOD);
}

alignas(32) static int buf[6][MAXN][STRIDE];
static int F[MAXN][MAXN];
static int Rect[MAXN][MAXN];
static int Tri_i[MAXN][MAXN];
static int Tri_j[MAXN][MAXN];

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, Q;
    if (!(cin >> n >> Q)) return 0;
    string s;
    cin >> s;

    bool possible = true;
    for (int i = 0; i + 1 < n; ++i) {
        if (s[i] != '?' && s[i + 1] != '?' && s[i] == s[i + 1]) {
            possible = false;
            break;
        }
    }

    int K = 0;
    if (possible) {
        int (*dp[3])[STRIDE];
        int (*ndp[3])[STRIDE];
        for (int c = 0; c < 3; ++c) {
            dp[c] = buf[c];
            ndp[c] = buf[c + 3];
        }

        bool alive[3] = {false, false, false};

        if (s[0] == '?') {
            K = 1;
            dp[0][0][0] = 0; dp[0][0][1] = 0; dp[0][1][0] = 1;
            dp[1][0][0] = 0; dp[1][1][0] = 0; dp[1][0][1] = 1;
            dp[2][0][0] = 1; dp[2][0][1] = 0; dp[2][1][0] = 0;
            alive[0] = alive[1] = alive[2] = true;
        } else {
            K = 0;
            int c = s[0] - 'a';
            dp[c][0][0] = 1;
            alive[c] = true;
        }

        for (int idx = 1; idx < n; ++idx) {
            if (s[idx] != '?') {
                int c = s[idx] - 'a';
                int c1 = (c + 1) % 3;
                int c2 = (c + 2) % 3;
                if (!alive[c1] && !alive[c2]) {
                    possible = false;
                    break;
                } else if (alive[c1] && !alive[c2]) {
                    swap(dp[c], dp[c1]);
                } else if (!alive[c1] && alive[c2]) {
                    swap(dp[c], dp[c2]);
                } else {
                    for (int a = 0; a <= K; ++a) {
                        const int* __restrict__ r1 = dp[c1][a];
                        const int* __restrict__ r2 = dp[c2][a];
                        int* __restrict__ dst = ndp[c][a];
                        int lim = K - a;
                        for (int b = 0; b <= lim; ++b) {
                            dst[b] = add_mod(r1[b], r2[b]);
                        }
                    }
                    swap(dp[c], ndp[c]);
                }
                alive[0] = alive[1] = alive[2] = false;
                alive[c] = true;
            } else {
                int nk = K + 1;
                if (alive[0] && alive[1] && alive[2]) {
                    memset(ndp[0][0], 0, (nk + 1) * sizeof(int));
                    for (int a = 0; a <= nk; ++a) {
                        ndp[1][a][0] = 0;
                        ndp[2][a][nk - a] = 0;
                    }
                    for (int a = 0; a <= K; ++a) {
                        const int* __restrict__ r0 = dp[0][a];
                        const int* __restrict__ r1 = dp[1][a];
                        const int* __restrict__ r2 = dp[2][a];
                        int* __restrict__ n0 = ndp[0][a + 1];
                        int* __restrict__ n1 = ndp[1][a] + 1;
                        int* __restrict__ n2 = ndp[2][a];
                        int lim = K - a;
                        for (int b = 0; b <= lim; ++b) {
                            int v0 = r0[b];
                            int v1 = r1[b];
                            int v2 = r2[b];
                            n0[b] = add_mod(v1, v2);
                            n1[b] = add_mod(v0, v2);
                            n2[b] = add_mod(v0, v1);
                        }
                    }
                    swap(dp[0], ndp[0]);
                    swap(dp[1], ndp[1]);
                    swap(dp[2], ndp[2]);
                } else {
                    bool nalive[3] = {false, false, false};
                    for (int t = 0; t < 3; ++t) {
                        int u = (t + 1) % 3;
                        int v = (t + 2) % 3;
                        if (!alive[u] && !alive[v]) continue;
                        nalive[t] = true;
                        if (t == 0) {
                            memset(ndp[0][0], 0, (nk + 1) * sizeof(int));
                        } else if (t == 1) {
                            for (int a = 0; a <= nk; ++a) ndp[1][a][0] = 0;
                        } else {
                            for (int a = 0; a <= nk; ++a) ndp[2][a][nk - a] = 0;
                        }
                        int da = (t == 0 ? 1 : 0);
                        int db = (t == 1 ? 1 : 0);
                        if (alive[u] && alive[v]) {
                            for (int a = 0; a <= K; ++a) {
                                const int* __restrict__ ru = dp[u][a];
                                const int* __restrict__ rv = dp[v][a];
                                int* __restrict__ nt = ndp[t][a + da] + db;
                                int lim = K - a;
                                for (int b = 0; b <= lim; ++b) {
                                    nt[b] = add_mod(ru[b], rv[b]);
                                }
                            }
                        } else {
                            int src = alive[u] ? u : v;
                            for (int a = 0; a <= K; ++a) {
                                memcpy(ndp[t][a + da] + db, dp[src][a], (K - a + 1) * sizeof(int));
                            }
                        }
                    }
                    for (int t = 0; t < 3; ++t) {
                        if (nalive[t]) swap(dp[t], ndp[t]);
                        alive[t] = nalive[t];
                    }
                }
                K = nk;
            }
        }

        if (possible) {
            for (int c = 0; c < 3; ++c) {
                if (!alive[c]) continue;
                for (int a = 0; a <= K; ++a) {
                    int lim = K - a;
                    for (int b = 0; b <= lim; ++b) {
                        F[a][b] = add_mod(F[a][b], dp[c][a][b]);
                    }
                }
            }

            // Build Tri_i[x][M] = sum_{i >= x, j >= 0, i + j <= M} F[i][j]
            for (int d = 0; d <= K; ++d) {
                int cur = 0;
                for (int i = d; i >= 0; --i) {
                    cur = add_mod(cur, F[i][d - i]);
                    Tri_i[i][d] = cur;
                }
            }
            for (int x = 0; x <= K; ++x) {
                for (int M = 1; M <= K; ++M) {
                    Tri_i[x][M] = add_mod(Tri_i[x][M], Tri_i[x][M - 1]);
                }
            }

            // Build Tri_j[y][M] = sum_{i >= 0, j >= y, i + j <= M} F[i][j]
            for (int d = 0; d <= K; ++d) {
                int cur = 0;
                for (int j = d; j >= 0; --j) {
                    cur = add_mod(cur, F[d - j][j]);
                    Tri_j[j][d] = cur;
                }
            }
            for (int y = 0; y <= K; ++y) {
                for (int M = 1; M <= K; ++M) {
                    Tri_j[y][M] = add_mod(Tri_j[y][M], Tri_j[y][M - 1]);
                }
            }

            // Build Rect[x][y] = sum_{0 <= i <= x, 0 <= j <= y} F[i][j]
            for (int a = 0; a <= K; ++a) {
                int row_sum = 0;
                for (int b = 0; b <= K; ++b) {
                    row_sum = add_mod(row_sum, F[a][b]);
                    Rect[a][b] = (a > 0) ? add_mod(Rect[a - 1][b], row_sum) : row_sum;
                }
            }
        }
    }

    while (Q--) {
        int qx, qy, qz;
        cin >> qx >> qy >> qz;
        if (!possible || qx + qy + qz < K) {
            cout << 0 << '\n';
            continue;
        }
        int x = min(qx, K);
        int y = min(qy, K);
        int z = min(qz, K);
        int L = K - z;
        int ans = Rect[x][y];
        if (L > 0) {
            int M = L - 1;
            long long sub = (long long)Tri_i[0][M] - Tri_i[x + 1][M] - Tri_j[y + 1][M];
            long long res = (ans - sub) % MOD;
            if (res < 0) res += MOD;
            ans = (int)res;
        }
        cout << ans << '\n';
    }

    return 0;
}

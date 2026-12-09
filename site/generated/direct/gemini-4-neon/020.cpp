#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>

using namespace std;

static constexpr int MOD = 1000000007;

static inline int add_mod(int a, int b) {
    a += b;
    return a >= MOD ? a - MOD : a;
}

static inline int sub_mod(int a, int b) {
    a -= b;
    return a < 0 ? a + MOD : a;
}

static int power_mod(long long base, long long exp) {
    long long res = 1;
    base %= MOD;
    while (exp > 0) {
        if (exp & 1) res = (res * base) % MOD;
        base = (base * base) % MOD;
        exp >>= 1;
    }
    return static_cast<int>(res);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<vector<int>> adj(n + 1);
    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    // Precompute factorials, inverse factorials, binomials, and L_coeff[x][r]
    vector<int> fact(n + 2, 1), inv_fact(n + 2, 1);
    for (int i = 1; i <= n + 1; ++i) {
        fact[i] = static_cast<int>(1LL * fact[i - 1] * i % MOD);
    }
    inv_fact[n + 1] = power_mod(fact[n + 1], MOD - 2);
    for (int i = n; i >= 0; --i) {
        inv_fact[i] = static_cast<int>(1LL * inv_fact[i + 1] * (i + 1) % MOD);
    }

    vector<vector<int>> C(n + 2, vector<int>(n + 2, 0));
    for (int i = 0; i <= n + 1; ++i) {
        C[i][0] = 1;
        for (int j = 1; j <= i; ++j) {
            C[i][j] = add_mod(C[i - 1][j - 1], C[i - 1][j]);
        }
    }

    // L_coeff[x][r] = (-1)^(x-r) * C(x-1, r-1) / r!
    vector<vector<int>> L_coeff(n + 1, vector<int>(n + 1, 0));
    for (int x = 1; x <= n; ++x) {
        for (int r = 1; r <= x; ++r) {
            int val = static_cast<int>(1LL * C[x - 1][r - 1] * inv_fact[r] % MOD);
            if ((x - r) & 1) val = sub_mod(0, val);
            L_coeff[x][r] = val;
        }
    }

    // Build rooted tree at vertex 1 and post-order traversal
    vector<int> parent(n + 1, 0), order;
    order.reserve(n);
    vector<vector<int>> children(n + 1);
    order.push_back(1);
    for (int idx = 0; idx < n; ++idx) {
        int u = order[idx];
        for (int v : adj[u]) {
            if (v != parent[u]) {
                parent[v] = u;
                children[u].push_back(v);
                order.push_back(v);
            }
        }
    }

    vector<int> sz(n + 1, 1);
    vector<vector<int>> f(n + 1);

    // Process vertices in bottom-up (reverse BFS) order
    for (int idx = n - 1; idx >= 0; --idx) {
        int u = order[idx];
        auto& ch = children[u];
        if (ch.empty()) {
            f[u] = {0, 1};
            continue;
        }

        // Identify heavy child and place it at ch[0]
        int heavy_pos = 0;
        for (int i = 0; i < static_cast<int>(ch.size()); ++i) {
            sz[u] += sz[ch[i]];
            if (sz[ch[i]] > sz[ch[heavy_pos]]) {
                heavy_pos = i;
            }
        }
        swap(ch[0], ch[heavy_pos]);

        int c1 = ch[0];
        int w1 = sz[c1];
        int L = sz[u] - w1;  // Total size of light children + {u}

        // Collect light children of size >= 2 and count size-1 components (including {u})
        int cnt1 = 1;
        vector<int> light_big;
        for (int i = 1; i < static_cast<int>(ch.size()); ++i) {
            if (sz[ch[i]] == 1) {
                ++cnt1;
            } else {
                light_big.push_back(ch[i]);
            }
        }

        // Compute P_light[y][r] and Q_light[y][r]
        vector<vector<int>> P_light(L + 1, vector<int>(L + 1, 0));
        vector<vector<int>> Q_light(L + 1, vector<int>(L, 0));

        if (light_big.empty()) {
            // Only size-1 light components: P = (1 + XY)^L, Q = L*X*(1 + XY)^(L-1)
            for (int r = 0; r <= L; ++r) {
                P_light[r][r] = C[L][r];
            }
            for (int r = 0; r < L; ++r) {
                Q_light[r + 1][r] = static_cast<int>(1LL * L * C[L - 1][r] % MOD);
            }
        } else {
            int nb = static_cast<int>(light_big.size());
            // Precompute A_tab[i][r][x] and B_tab[i][r][y] for each big light child
            vector<vector<vector<int>>> A_tab(nb), B_tab(nb);
            for (int i = 0; i < nb; ++i) {
                int v = light_big[i];
                int w = sz[v];
                A_tab[i].assign(w + 1, vector<int>(w + 1, 0));
                for (int r = 1; r <= w; ++r) {
                    for (int x = r; x <= w; ++x) {
                        int perm = static_cast<int>(1LL * fact[w] * inv_fact[w - x] % MOD);
                        A_tab[i][r][x] = static_cast<int>(1LL * perm * L_coeff[x][r] % MOD);
                    }
                }

                // Compute S(y, r) via Pascal recurrence in O(w^2)
                vector<int> h(w + 1, 0);
                for (int b = 1; b <= w; ++b) {
                    h[b] = static_cast<int>(1LL * f[v][b] * fact[w - b] % MOD);
                }
                B_tab[i].assign(w, vector<int>(w + 1, 0));
                vector<int> prev_S(w + 1, 0), cur_S(w + 1, 0);
                for (int y = 1; y <= w; ++y) {
                    cur_S[0] = sub_mod(h[y], prev_S[0]);
                    for (int r = 1; r < y; ++r) {
                        cur_S[r] = sub_mod(prev_S[r - 1], prev_S[r]);
                    }
                    int inv_wy = inv_fact[w - y];
                    for (int r = 0; r < y; ++r) {
                        B_tab[i][r][y] = static_cast<int>(
                            1LL * cur_S[r] * inv_wy % MOD * inv_fact[r] % MOD);
                    }
                    swap(prev_S, cur_S);
                }
            }

            // Evaluate P_light(x0, Y) and Q_light(x0, Y) for x0 = 0..L
            vector<vector<int>> P_val(L + 1, vector<int>(L + 1, 0));
            vector<vector<int>> Q_val(L, vector<int>(L + 1, 0));
            P_val[0][0] = 1;

            vector<int> pw(L + 1, 1);
            vector<int> dp0(L + 1), dp1(L + 1), ndp0(L + 1), ndp1(L + 1);
            vector<int> A_val(L + 1), B_val(L + 1);

            for (int x0 = 1; x0 <= L; ++x0) {
                pw[0] = 1;
                for (int k = 1; k <= L; ++k) {
                    pw[k] = static_cast<int>(1LL * pw[k - 1] * x0 % MOD);
                }

                // Initialize with the cnt1 size-1 components
                int cur_deg = cnt1;
                for (int r = 0; r <= cnt1; ++r) {
                    dp0[r] = static_cast<int>(1LL * C[cnt1][r] * pw[r] % MOD);
                }
                for (int r = 0; r < cnt1; ++r) {
                    dp1[r] = static_cast<int>(1LL * cnt1 * C[cnt1 - 1][r] % MOD * pw[r + 1] % MOD);
                }

                // Merge each light child of size >= 2
                for (int i = 0; i < nb; ++i) {
                    int w = sz[light_big[i]];
                    A_val[0] = 1;
                    for (int r = 1; r <= w; ++r) {
                        uint64_t acc = 0;
                        const auto& row = A_tab[i][r];
                        for (int x = r; x <= w; ++x) {
                            acc += 1ULL * row[x] * pw[x];
                            if ((x & 15) == 15) acc %= MOD;
                        }
                        A_val[r] = static_cast<int>(acc % MOD);
                    }
                    for (int r = 0; r < w; ++r) {
                        uint64_t acc = 0;
                        const auto& row = B_tab[i][r];
                        for (int y = r + 1; y <= w; ++y) {
                            acc += 1ULL * row[y] * pw[y];
                            if ((y & 15) == 15) acc %= MOD;
                        }
                        B_val[r] = static_cast<int>(acc % MOD);
                    }

                    int new_deg = cur_deg + w;
                    for (int s = 0; s <= new_deg; ++s) {
                        int lo = max(0, s - w);
                        int hi = min(cur_deg, s);
                        uint64_t acc = 0;
                        for (int a = lo; a <= hi; ++a) {
                            acc += 1ULL * dp0[a] * A_val[s - a];
                            if ((a & 15) == 15) acc %= MOD;
                        }
                        ndp0[s] = static_cast<int>(acc % MOD);
                    }
                    for (int s = 0; s < new_deg; ++s) {
                        uint64_t acc = 0;
                        int lo1 = max(0, s - w);
                        int hi1 = min(cur_deg - 1, s);
                        for (int a = lo1; a <= hi1; ++a) {
                            acc += 1ULL * dp1[a] * A_val[s - a];
                            if ((a & 15) == 15) acc %= MOD;
                        }
                        acc %= MOD;
                        int lo2 = max(0, s - (w - 1));
                        int hi2 = min(cur_deg, s);
                        for (int a = lo2; a <= hi2; ++a) {
                            acc += 1ULL * dp0[a] * B_val[s - a];
                            if ((a & 15) == 15) acc %= MOD;
                        }
                        ndp1[s] = static_cast<int>(acc % MOD);
                    }

                    for (int s = 0; s <= new_deg; ++s) dp0[s] = ndp0[s];
                    for (int s = 0; s < new_deg; ++s) dp1[s] = ndp1[s];
                    cur_deg = new_deg;
                }

                for (int r = 0; r <= L; ++r) P_val[r][x0] = dp0[r];
                for (int r = 0; r < L; ++r) Q_val[r][x0] = dp1[r];
            }

            // Build Lagrange interpolation matrix E_T[y][k] for nodes 0..L
            vector<int> W(L + 2, 0);
            W[0] = 1;
            for (int k = 0; k <= L; ++k) {
                for (int d = k + 1; d >= 1; --d) {
                    W[d] = sub_mod(W[d - 1], static_cast<int>(1LL * W[d] * k % MOD));
                }
                W[0] = sub_mod(0, static_cast<int>(1LL * W[0] * k % MOD));
            }

            vector<vector<int>> E_T(L + 1, vector<int>(L + 1, 0));
            vector<int> q(L + 1);
            for (int k = 0; k <= L; ++k) {
                int ck = static_cast<int>(1LL * inv_fact[k] * inv_fact[L - k] % MOD);
                if ((L - k) & 1) ck = sub_mod(0, ck);
                q[L] = W[L + 1];
                for (int y = L - 1; y >= 0; --y) {
                    q[y] = add_mod(W[y + 1], static_cast<int>(1LL * k * q[y + 1] % MOD));
                }
                for (int y = 0; y <= L; ++y) {
                    E_T[y][k] = static_cast<int>(1LL * ck * q[y] % MOD);
                }
            }

            // Interpolate P_light[y][r] (for y >= r) and Q_light[y][r] (for y >= r + 1)
            for (int r = 0; r <= L; ++r) {
                const auto& pv = P_val[r];
                int k_start = (r == 0 ? 0 : 1);
                for (int y = r; y <= L; ++y) {
                    const auto& er = E_T[y];
                    uint64_t acc = 0;
                    for (int k = k_start; k <= L; ++k) {
                        acc += 1ULL * pv[k] * er[k];
                        if ((k & 15) == 15) acc %= MOD;
                    }
                    P_light[y][r] = static_cast<int>(acc % MOD);
                }
            }
            for (int r = 0; r < L; ++r) {
                const auto& qv = Q_val[r];
                for (int y = r + 1; y <= L; ++y) {
                    const auto& er = E_T[y];
                    uint64_t acc = 0;
                    for (int k = 1; k <= L; ++k) {
                        acc += 1ULL * qv[k] * er[k];
                        if ((k & 15) == 15) acc %= MOD;
                    }
                    Q_light[y][r] = static_cast<int>(acc % MOD);
                }
            }
        }

        // Combine heavy child c1 with P_light and Q_light into f[u]
        f[u].assign(sz[u] + 1, 0);

        // Part 1: B_1 * P_light via H1[r2][y1]
        vector<int> h1(w1 + 1, 0);
        for (int b = 1; b <= w1; ++b) {
            h1[b] = static_cast<int>(1LL * f[c1][b] * fact[w1 - b] % MOD);
        }

        vector<vector<int>> H1(L + 1, vector<int>(w1 + 1, 0));
        for (int r2 = 0; r2 <= L; ++r2) {
            int fr2 = fact[r2];
            for (int y1 = 1; y1 <= w1; ++y1) {
                int lim = min(r2, y1 - 1);
                uint64_t acc = 0;
                for (int x1 = 0; x1 <= lim; ++x1) {
                    acc += 1ULL * C[r2][x1] * h1[y1 - x1];
                    if ((x1 & 15) == 15) acc %= MOD;
                }
                H1[r2][y1] = static_cast<int>((acc % MOD) * fr2 % MOD * inv_fact[w1 - y1] % MOD);
            }
        }

        for (int y2 = 0; y2 <= L; ++y2) {
            for (int r2 = 0; r2 <= y2; ++r2) {
                int p = P_light[y2][r2];
                if (!p) continue;
                const auto& hrow = H1[r2];
                for (int y1 = 1; y1 <= w1; ++y1) {
                    f[u][y1 + y2] = static_cast<int>(
                        (f[u][y1 + y2] + 1LL * p * hrow[y1]) % MOD);
                }
            }
        }

        // Part 2: A_{w1} * Q_light via G1(x1, r2)
        for (int y2 = 1; y2 <= L; ++y2) {
            for (int r2 = 0; r2 < y2; ++r2) {
                int qv = Q_light[y2][r2];
                if (!qv) continue;
                int base = static_cast<int>(1LL * qv * fact[r2] % MOD * fact[w1] % MOD);
                int lim = min(w1, r2 + 1);
                for (int x1 = 0; x1 <= lim; ++x1) {
                    int val = static_cast<int>(
                        1LL * base * inv_fact[w1 - x1] % MOD * C[r2 + 1][x1] % MOD);
                    f[u][x1 + y2] = add_mod(f[u][x1 + y2], val);
                }
            }
        }
    }

    cout << f[1][n] << '\n';
    return 0;
}

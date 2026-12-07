#include <bits/stdc++.h>
using namespace std;

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("O3")
#endif

#if defined(__GNUC__) || defined(__clang__)
#define RESTRICT __restrict__
#else
#define RESTRICT
#endif

static constexpr int MOD = 1'000'000'007;

static inline int addmod(int x, int y) {
    int s = x + y;
    s -= (s >= MOD ? MOD : 0);
    return s;
}

static void copyTri(int* dst, const int* src, int t, int W) {
    for (int i = 0; i <= t; ++i) {
        memcpy(dst + i * W, src + i * W,
               static_cast<size_t>(t - i + 1) * sizeof(int));
    }
}

static void addTri(int* dst, const int* a, const int* b, int t, int W) {
    for (int i = 0; i <= t; ++i) {
        int* RESTRICT d = dst + i * W;
        const int* RESTRICT x = a + i * W;
        const int* RESTRICT y = b + i * W;
        const int len = t - i + 1;
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC ivdep
#endif
        for (int j = 0; j < len; ++j) {
            int s = x[j] + y[j];
            s -= (s >= MOD ? MOD : 0);
            d[j] = s;
        }
    }
}

static void copyShiftTri(int* dst, const int* src, int t,
                         int rowShift, int colShift, int W) {
    for (int i = 0; i <= t; ++i) {
        memcpy(dst + (i + rowShift) * W + colShift, src + i * W,
               static_cast<size_t>(t - i + 1) * sizeof(int));
    }
}

static void addShiftTri(int* dst, const int* a, const int* b, int t,
                        int rowShift, int colShift, int W) {
    for (int i = 0; i <= t; ++i) {
        int* RESTRICT d = dst + (i + rowShift) * W + colShift;
        const int* RESTRICT x = a + i * W;
        const int* RESTRICT y = b + i * W;
        const int len = t - i + 1;
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC ivdep
#endif
        for (int j = 0; j < len; ++j) {
            int s = x[j] + y[j];
            s -= (s >= MOD ? MOD : 0);
            d[j] = s;
        }
    }
}

static void buildSuffix(vector<int>& table, int D) {
    for (int i = D - 1; i >= 0; --i) {
        int rowSum = 0;
        for (int j = D - 1; j >= 0; --j) {
            rowSum = addmod(rowSum, table[i * D + j]);
            int below = (i + 1 < D ? table[(i + 1) * D + j] : 0);
            table[i * D + j] = addmod(rowSum, below);
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, Q;
    cin >> n >> Q;

    string s;
    cin >> s;

    int m = 0;
    for (char ch : s) {
        m += (ch == '?');
    }

    const int W = m + 1;
    const size_t cells = static_cast<size_t>(W) * W;

    // dp[set][ending color][count_a * W + count_b]
    vector<int> dp[2][3];
    for (int set = 0; set < 2; ++set) {
        for (int color = 0; color < 3; ++color) {
            dp[set][color].assign(cells, 0);
        }
    }

    int cur = 0;
    int degree = 0;
    bool nonzero[3] = {false, false, false};

    // Initialize the first position separately.
    if (s[0] == '?') {
        dp[0][0][1 * W + 0] = 1; // a
        dp[0][1][0 * W + 1] = 1; // b
        dp[0][2][0 * W + 0] = 1; // c
        nonzero[0] = nonzero[1] = nonzero[2] = true;
        degree = 1;
    } else {
        int color = s[0] - 'a';
        dp[0][color][0] = 1;
        nonzero[color] = true;
    }

    for (int pos = 1; pos < n; ++pos) {
        char ch = s[pos];

        if (ch != '?') {
            int color = ch - 'a';
            int s1 = (color + 1) % 3;
            int s2 = (color + 2) % 3;

            if (nonzero[s1] && nonzero[s2]) {
                addTri(dp[cur][color].data(), dp[cur][s1].data(),
                       dp[cur][s2].data(), degree, W);
                nonzero[color] = true;
            } else if (nonzero[s1]) {
                copyTri(dp[cur][color].data(), dp[cur][s1].data(), degree, W);
                nonzero[color] = true;
            } else if (nonzero[s2]) {
                copyTri(dp[cur][color].data(), dp[cur][s2].data(), degree, W);
                nonzero[color] = true;
            } else {
                nonzero[color] = false;
            }

            nonzero[s1] = false;
            nonzero[s2] = false;
            continue;
        }

        int next = cur ^ 1;

        if (nonzero[0] && nonzero[1] && nonzero[2]) {
            // Common fast path: all three ending-color polynomials are present.
            const int* RESTRICT oldA = dp[cur][0].data();
            const int* RESTRICT oldB = dp[cur][1].data();
            const int* RESTRICT oldC = dp[cur][2].data();

            int* RESTRICT newA = dp[next][0].data();
            int* RESTRICT newB = dp[next][1].data();
            int* RESTRICT newC = dp[next][2].data();

            // Choosing a or b shifts the corresponding count.
            fill(newA, newA + degree + 2, 0);
            for (int i = 0; i <= degree + 1; ++i) {
                newB[i * W] = 0;
            }

            for (int i = 0; i <= degree; ++i) {
                const int* RESTRICT pa = oldA + i * W;
                const int* RESTRICT pb = oldB + i * W;
                const int* RESTRICT pc = oldC + i * W;

                int* RESTRICT da = newA + (i + 1) * W;
                int* RESTRICT db = newB + i * W + 1;
                int* RESTRICT dc = newC + i * W;

                const int len = degree - i + 1;
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC ivdep
#endif
                for (int j = 0; j < len; ++j) {
                    int a = pa[j];
                    int b = pb[j];
                    int c = pc[j];

                    int vA = b + c;
                    vA -= (vA >= MOD ? MOD : 0);

                    int vB = a + c;
                    vB -= (vB >= MOD ? MOD : 0);

                    int vC = a + b;
                    vC -= (vC >= MOD ? MOD : 0);

                    da[j] = vA;
                    db[j] = vB;
                    dc[j] = vC;
                }
            }

            ++degree;
            cur = next;
            continue;
        }

        bool nextNonzero[3] = {false, false, false};

        for (int color = 0; color < 3; ++color) {
            int s1 = (color + 1) % 3;
            int s2 = (color + 2) % 3;

            int rowShift = (color == 0);
            int colShift = (color == 1);

            if (nonzero[s1] && nonzero[s2]) {
                addShiftTri(dp[next][color].data(), dp[cur][s1].data(),
                            dp[cur][s2].data(), degree, rowShift, colShift, W);
                nextNonzero[color] = true;
            } else if (nonzero[s1]) {
                copyShiftTri(dp[next][color].data(), dp[cur][s1].data(),
                             degree, rowShift, colShift, W);
                nextNonzero[color] = true;
            } else if (nonzero[s2]) {
                copyShiftTri(dp[next][color].data(), dp[cur][s2].data(),
                             degree, rowShift, colShift, W);
                nextNonzero[color] = true;
            }

            if (nextNonzero[color]) {
                if (color == 0) {
                    fill(dp[next][0].begin(),
                         dp[next][0].begin() + degree + 2, 0);
                } else if (color == 1) {
                    for (int i = 0; i <= degree + 1; ++i) {
                        dp[next][1][i * W] = 0;
                    }
                }
            }
        }

        nonzero[0] = nextNonzero[0];
        nonzero[1] = nextNonzero[1];
        nonzero[2] = nextNonzero[2];
        ++degree;
        cur = next;
    }

    // Exact-count tables:
    // sab[a][b], sac[a][c], sbc[b][c].
    const int D = m + 2;
    vector<int> sab(static_cast<size_t>(D) * D, 0);
    vector<int> sac(static_cast<size_t>(D) * D, 0);
    vector<int> sbc(static_cast<size_t>(D) * D, 0);

    for (int color = 0; color < 3; ++color) {
        if (!nonzero[color]) continue;

        const int* poly = dp[cur][color].data();
        for (int a = 0; a <= degree; ++a) {
            for (int b = 0; b <= degree - a; ++b) {
                int c = degree - a - b;
                int value = poly[a * W + b];

                sab[a * D + b] = addmod(sab[a * D + b], value);
                sac[a * D + c] = addmod(sac[a * D + c], value);
                sbc[b * D + c] = addmod(sbc[b * D + c], value);
            }
        }
    }

    buildSuffix(sab, D);
    buildSuffix(sac, D);
    buildSuffix(sbc, D);

    const int total = sab[0];

    auto suffix = [&](const vector<int>& table, int i, int j) {
        i = min(i, D - 1);
        j = min(j, D - 1);
        return table[i * D + j];
    };

    while (Q--) {
        int x, y, z;
        cin >> x >> y >> z;

        int ax = min(x + 1, D - 1);
        int by = min(y + 1, D - 1);
        int cz = min(z + 1, D - 1);

        long long answer = total;
        answer -= suffix(sab, ax, 0); // too many a
        answer -= suffix(sab, 0, by); // too many b
        answer -= suffix(sac, 0, cz); // too many c

        answer += suffix(sab, ax, by); // too many a and b
        answer += suffix(sac, ax, cz); // too many a and c
        answer += suffix(sbc, by, cz); // too many b and c

        // The triple violation is impossible because x + y + z >= m.
        answer %= MOD;
        if (answer < 0) answer += MOD;
        cout << answer << '\n';
    }

    return 0;
}

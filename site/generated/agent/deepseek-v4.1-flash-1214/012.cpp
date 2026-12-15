#include <bits/stdc++.h>
using namespace std;

using int64 = long long;
using i128 = __int128_t;

/*
    Let g_m be the number of permutations of length m whose "reset" count is 0
    in the stack process obtained after removing the forced prefix 1,2 of a
    valid DFS order.  The required answer for n >= 2 is g_{n-1}; also g_0 = 1.

    Define ordinary power series
        G(z) = sum_{m>=0} g_m z^m / m!      (we store its ordinary coefficients)
        V(y,z) = 1 / (1 + y (E(y,z) - 1))
    where E(y,z) is the EGF of all permutations by their number of resets.
    From the decomposition at the minimum element one obtains
        y V_z + (y-1)(1 + y G(z)) V = -1,     V(0,z)=1,
    and the combinatorial condition is  [y^j] V(y,z) = O(z^j).

    Writing V_j(z) = [y^j] V(y,z):
        V_0 = 1,
        V_1 = 1 - G,
        V_j = V_{j-1}' + V_{j-1} - G (V_{j-1} - V_{j-2})   (j >= 2).
    The coefficient of z^k in G appears linearly for the first time on diagonal
    d = k+1 (m+j = d), and the condition that V_j starts at z^j determines it.
    We process diagonals d = 2,3,... and compute all needed coefficients.
*/

static int64 mod_pow(int64 a, int64 e, int64 mod) {
    int64 r = 1 % mod;
    while (e > 0) {
        if (e & 1) r = (int64)((i128)r * a % mod);
        a = (int64)((i128)a * a % mod);
        e >>= 1;
    }
    return r;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    int64 P;
    cin >> n >> P;

    if (n == 1) {
        cout << (1 % P) << '\n';
        return 0;
    }

    const int N = n - 1;       // we need g_N
    const int D = N + 1;       // maximum diagonal needed
    const int K = D / 2 + 1;

    // V[j][m] = coefficient of z^m in V_j(z), modulo P.
    vector<vector<int64>> V(K + 2, vector<int64>(N + 2, 0));
    vector<int64> G(N + 2, 0); // G[i] = ordinary coefficient of z^i in G
    G[0] = 1;
    V[0][0] = 1;               // V_0(z) = 1

    vector<int64> tc(K + 2, 0), tf(K + 2, 0);

    for (int d = 2; d <= D; ++d) {
        const int jc = d / 2 + 1;

        // For j = 1 on this diagonal: coefficient is a_{1,d-1} = -g_{d-1}.
        // Keep its representation as const + coef * g_{d-1}.
        int64 const_prev = 0;
        int64 coef_prev = (P - 1) % P; // -1

        for (int j = 2; j <= jc; ++j) {
            const int m = d - j;

            const int64* Ap = V[j - 1].data();
            const int64* Bp = V[j - 2].data();

            const int rlo = max(0, j - 3);
            i128 acc = 0;
            for (int r = rlo; r <= m; ++r) {
                int64 diff = Ap[r] - Bp[r];
                if (diff != 0) {
                    acc += (i128)G[m - r] * diff;
                }
            }
            int64 conv = (int64)(acc % P);
            if (conv < 0) conv += P;

            // a_{j,m} = (m+1) * a_{j-1,m+1} + a_{j-1,m} - conv
            int64 cst = ((int64)((i128)(m + 1) * const_prev % P) + Ap[m] - conv) % P;
            if (cst < 0) cst += P;
            int64 cf = (int64)((i128)(m + 1) * coef_prev % P);

            const_prev = cst;
            coef_prev = cf;
            tc[j] = cst;
            tf[j] = cf;
        }

        // At j = jc we require the coefficient to be zero:
        // const + coef * g_{d-1} = 0.
        const int64 tconst = const_prev;
        const int64 tcoef = coef_prev;
        int64 inv = mod_pow(tcoef, P - 2, P);
        int64 newg = (int64)((i128)((tconst == 0) ? 0 : (P - tconst)) * inv % P);

        G[d - 1] = newg;
        V[1][d - 1] = (newg == 0 ? 0 : P - newg);

        for (int j = 2; j <= jc; ++j) {
            const int m = d - j;
            int64 val = (tc[j] + (int64)((i128)tf[j] * newg % P)) % P;
            V[j][m] = val;
        }
    }

    int64 fact = 1;
    for (int i = 1; i <= N; ++i) {
        fact = (int64)((i128)fact * i % P);
    }
    int64 ans = (int64)((i128)G[N] * fact % P);
    cout << ans << '\n';
    return 0;
}

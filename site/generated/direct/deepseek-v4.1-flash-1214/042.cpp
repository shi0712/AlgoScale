#include <bits/stdc++.h>
using namespace std;

static constexpr int MOD = 998244353;

long long modPow(long long a, long long e) {
    long long r = 1;
    while (e > 0) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return r;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    cin >> n >> k;

    // Factorials and inverse factorials up to k.
    // We only need invfact[t] = 1/t! for t <= k and k! itself.
    vector<int> invfact(k + 1);
    long long factK = 1;
    for (int i = 1; i <= k; ++i) {
        factK = factK * i % MOD;
    }
    invfact[k] = (int)modPow(factK, MOD - 2);
    for (int i = k; i >= 1; --i) {
        invfact[i - 1] = (int)((long long)invfact[i] * i % MOD);
    }

    // Small factorials / inverses up to n.
    int invSmall[12]{};
    int invFactSmall[12]{};
    int factSmallN = 1;

    invSmall[1] = 1;
    for (int i = 2; i <= n; ++i) {
        invSmall[i] = MOD - (int)((long long)(MOD / i) * invSmall[MOD % i] % MOD);
    }

    invFactSmall[0] = 1;
    for (int i = 1; i <= n; ++i) {
        invFactSmall[i] = (int)((long long)invFactSmall[i - 1] * invSmall[i] % MOD);
        factSmallN = (int)((long long)factSmallN * i % MOD);
    }

    /*
       E_t(x) = sum_{c=0}^t x^c / c!

       Let C_m(t, d) = [x^d] E_t(x)^m.
       We store H_m(t, d) = C_m(t, d) / m!.

       For fixed m, let r_m = n - m.
       At time t, the "main" degree is d_m(t) = k - r_m * t.
       We store offsets s = 0..r_m:
           H_m(t, d_m(t) - s).
    */

    int H[2][12][12]{};
    int prev = 0, cur = 1;

    // Initialization at t = 0: E_0(x) = 1.
    // H_m(0, d) = 1/m! if d = 0, otherwise 0.
    for (int m = 1; m <= n; ++m) {
        int r = n - m;
        for (int s = 0; s <= r; ++s) {
            int degree = k - s; // d_m(0) - s = k - s
            H[prev][m][s] = (degree == 0 ? invFactSmall[m] : 0);
        }
    }

    int sumH = 0; // sum of H_n(t, k) for t = 0..k-1 (t=0 term is zero)

    // b[j] = a^j / j!, where a = 1/t!
    int b[12];

    for (int t = 1; t <= k - 1; ++t) {
        int a = invfact[t];

        b[0] = 1;
        for (int j = 1; j <= n; ++j) {
            b[j] = (int)((unsigned long long)b[j - 1] * a % MOD
                         * invSmall[j] % MOD);
        }

        for (int m = 1; m <= n; ++m) {
            int r = n - m;
            int d = k - r * t; // main degree for H_m at time t

            if (d < 0) {
                for (int s = 0; s <= r; ++s) {
                    H[cur][m][s] = 0;
                }
                continue;
            }

            // E_t = E_{t-1} + a*x^t, hence
            // H_m(t, D) = sum_j (a^j/j!) H_{m-j}(t-1, D-jt).
            unsigned long long acc = 0;

            for (int j = 0; j <= m; ++j) {
                int p = m - j;
                int value;

                if (p == 0) {
                    // H_0 is 1 at degree 0 and 0 elsewhere.
                    // The queried degree is k - n*t.
                    value = (k - n * t == 0 ? 1 : 0);
                } else {
                    int rp = n - p;
                    value = H[prev][p][rp];
                }

                acc += (unsigned long long)b[j] * value;
            }

            H[cur][m][0] = (int)(acc % MOD);

            // Compute negative offsets using the differential identity
            // E_t'(x) = E_t(x) - a*x^t:
            //
            // H_m(D) = ( (D+1) H_m(D+1) + a H_{m-1}(D-t) ) / m.
            for (int s = 1; s <= r; ++s) {
                int D = d - s;
                if (D < 0) {
                    H[cur][m][s] = 0;
                    continue;
                }

                int lower;
                if (m - 1 == 0) {
                    // H_0 coefficient at degree k - n*t - s.
                    lower = (k - n * t - s == 0 ? 1 : 0);
                } else {
                    lower = H[cur][m - 1][s];
                }

                unsigned long long numerator =
                    (unsigned long long)(D + 1) * H[cur][m][s - 1]
                    + (unsigned long long)a * lower;

                int reduced = (int)(numerator % MOD);
                H[cur][m][s] =
                    (int)((unsigned long long)reduced * invSmall[m] % MOD);
            }
        }

        // For m = n, r = 0, so H[cur][n][0] = [x^k] E_t^n / n!.
        sumH += H[cur][n][0];
        if (sumH >= MOD) sumH -= MOD;

        swap(prev, cur);
    }

    /*
       N_t = number of sequences whose every box count is at most t
           = k! * [x^k] E_t^n
           = k! * n! * H_n(t, k).

       Sum of maxima over all n^k sequences:
           sum_t (n^k - N_t), t = 0..k-1
         = k*n^k - sum_t N_t.
    */

    long long nPowK = modPow(n, k);

    long long subtract = factK * factSmallN % MOD * sumH % MOD;
    long long answer = ((long long)k * nPowK - subtract) % MOD;
    if (answer < 0) answer += MOD;

    cout << answer << '\n';
    return 0;
}

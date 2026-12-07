#include <bits/stdc++.h>
using namespace std;

static constexpr int MOD = 998244353;

int mod_pow(int a, int e) {
    long long r = 1;
    long long x = a;
    while (e > 0) {
        if (e & 1) r = r * x % MOD;
        x = x * x % MOD;
        e >>= 1;
    }
    return (int)r;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int T;
    cin >> T;

    while (T--) {
        int n;
        cin >> n;

        vector<int> p(n + 1);
        bool sorted = true;
        for (int i = 1; i <= n; i++) {
            cin >> p[i];
            if (i > 1 && p[i - 1] > p[i]) sorted = false;
        }

        if (sorted) {
            cout << 0 << '\n';
            continue;
        }

        // q = 1 / (n - 1)
        int q = mod_pow(n - 1, MOD - 2);

        int stride = n + 1;

        // f0[b] = F0(0, b) = (1 + q)^b
        vector<int> f0(stride);
        f0[0] = 1;
        int one_plus_q = 1 + q;
        if (one_plus_q >= MOD) one_plus_q -= MOD;
        for (int b = 1; b <= n; b++) {
            f0[b] = (long long)f0[b - 1] * one_plus_q % MOD;
        }

        // f1[a][b] = F1(a, b)
        vector<int> f1((size_t)stride * stride);
        vector<int> col(stride, 0);

        for (int a = 0; a <= n; a++) {
            int row = 0;
            for (int b = 0; b <= n; b++) {
                int t = col[b] + row;
                if (t >= MOD) t -= MOD;
                t += f0[b];
                if (t >= MOD) t -= MOD;

                int v = (long long)q * t % MOD;
                f1[(size_t)a * stride + b] = v;

                row += v;
                if (row >= MOD) row -= MOD;

                col[b] += v;
                if (col[b] >= MOD) col[b] -= MOD;
            }
        }

        vector<char> one(n + 1, 0);
        vector<int> pref(n + 1, 0);

        int l = 1;
        int r = 0;
        int sumW = 0;

        // Split n always sorts the whole permutation, so its contribution is zero.
        for (int i = 1; i < n; i++) {
            int x = p[i];
            one[x] = 1;

            // pref[v] = number of prefix values <= v
            for (int v = x; v <= n; v++) {
                ++pref[v];
            }

            while (l <= n && one[l]) ++l;
            if (x > r) r = x;

            if (l >= r) continue;

            for (int s = l; s < r; s++) {
                if (one[s]) continue;

                int optionalOnes = pref[r - 1] - pref[s];
                int value;

                if (s == l) {
                    value = f0[optionalOnes];
                } else {
                    int optionalZeros =
                        (s - l - 1) - (pref[s - 1] - pref[l]);
                    value = f1[(size_t)optionalZeros * stride + optionalOnes];
                }

                sumW += value;
                if (sumW >= MOD) sumW -= MOD;
            }
        }

        int answer = (1 + (long long)q * sumW) % MOD;
        cout << answer << '\n';
    }

    return 0;
}

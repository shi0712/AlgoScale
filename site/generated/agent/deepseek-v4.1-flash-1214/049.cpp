#include <bits/stdc++.h>
using namespace std;

static const int MOD = 998244353;

long long modpow(long long a, long long e) {
    long long r = 1 % MOD;
    a %= MOD;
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

    int T;
    if (!(cin >> T)) return 0;
    vector<int> out;
    while (T--) {
        int n;
        cin >> n;
        vector<int> p(n);
        for (int &x : p) cin >> x;

        bool sorted = true;
        for (int i = 0; i < n; ++i) {
            if (p[i] != i + 1) { sorted = false; break; }
        }
        if (sorted) {
            out.push_back(0);
            continue;
        }

        // n >= 2 here
        long long inv_d = modpow(n - 1, MOD - 2);
        long long x = inv_d;
        long long a = (1 + x) % MOD;
        long long b = (1 + 2 * x) % MOD;
        long long a2 = a * a % MOD;
        long long ab = a * b % MOD;
        long long c1 = a;
        long long c2 = 2 * a % MOD;
        long long c3 = (b + a2) % MOD;
        long long c4 = a2;
        long long c5 = ab;

        int W = n + 1;
        vector<int> S((size_t)W * W, 0);
        for (int c = 0; c <= n; ++c) {
            int max_t = n - c;
            size_t base = (size_t)c * W;
            for (int t = 0; t <= max_t; ++t) {
                long long rhs = 0;
                if (c == 0 && t == 0) rhs = 1;
                else if (c == 0 && t == 1) rhs = -1;
                long long val = rhs;
                if (c >= 1) val += 1LL * c1 * S[(size_t)(c - 1) * W + t];
                if (t >= 1) val += 1LL * c2 * S[base + t - 1];
                if (c >= 1 && t >= 1) val -= 1LL * c3 * S[(size_t)(c - 1) * W + t - 1];
                if (t >= 2) val -= 1LL * c4 * S[base + t - 2];
                if (c >= 1 && t >= 2) val += 1LL * c5 * S[(size_t)(c - 1) * W + t - 2];
                val %= MOD;
                if (val < 0) val += MOD;
                S[base + t] = (int)val;
            }
        }

        vector<int> powbx(n + 1);
        powbx[0] = 1;
        long long bx = (1 + x) % MOD;
        for (int i = 1; i <= n; ++i) {
            powbx[i] = (int)(1LL * powbx[i - 1] * bx % MOD);
        }

        long long nx = 1LL * n * x % MOD;
        long long nxx2 = (long long)nx * x % MOD;

        long long total = 0; // sum of f over all bad cuts

        // decompose into blocks at good cuts
        int Lprev = 0; // previous good cut (0-index position count)
        int prefmax = 0;
        for (int i = 1; i <= n; ++i) {
            prefmax = max(prefmax, p[i - 1]);
            if (prefmax == i) {
                int R = i;
                int m = R - Lprev;
                if (m >= 2) {
                    vector<char> seen(m + 1, 0);
                    int A = 0, M = 0;
                    // local positions 1..m correspond to p indices Lprev..R-1
                    for (int s = 1; s < m; ++s) {
                        int v = p[Lprev + s - 1] - Lprev;
                        seen[v] = 1;
                        if (v > M) M = v;
                        while (A + 1 <= m && seen[A + 1]) ++A;

                        int l = A + 1;
                        int r = M;
                        int seenInterior = s - A - 1;

                        long long sm = 0;
                        int cntUnseen = 0;
                        int cntSeen = 0;
                        for (int val = l + 1; val < r; ++val) {
                            if (!seen[val]) {
                                int t = seenInterior - cntSeen;
                                sm += S[(size_t)cntUnseen * W + t];
                                ++cntUnseen;
                            } else {
                                ++cntSeen;
                            }
                        }
                        long long res = nx * powbx[s - A - 1] % MOD;
                        res += nxx2 * (sm % MOD) % MOD;
                        if (res >= MOD) res -= MOD;
                        total += res;
                        if (total >= MOD) total -= MOD;
                    }
                }
                Lprev = R;
            }
        }

        long long inv_n = modpow(n, MOD - 2);
        long long ans = (1 + total * inv_n) % MOD;
        out.push_back((int)ans);
    }

    for (int v : out) cout << v << '\n';
    return 0;
}

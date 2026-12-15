#include <bits/stdc++.h>
using namespace std;

static constexpr int MOD = 998244353;

int mod_pow(long long a, int e) {
    long long r = 1;
    while (e > 0) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return (int)r;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    vector<int> cnt(6001, 0);
    for (int i = 0; i < n; ++i) {
        int x;
        cin >> x;
        ++cnt[x];
    }

    // Small primes: p^2 <= 6000 (all primes <= 73, 21 of them)
    vector<int> small;
    vector<bool> is_prime(6001, true);
    is_prime[0] = is_prime[1] = false;
    for (int i = 2; i * i <= 6000; ++i) {
        if (is_prime[i]) {
            for (int j = i * i; j <= 6000; j += i) is_prime[j] = false;
        }
    }
    for (int i = 2; i <= 6000; ++i) {
        if (is_prime[i] && 1LL * i * i <= 6000) small.push_back(i);
    }
    const int K = (int)small.size(); // 21
    const int N = 1 << K;

    vector<int> inv(6001, 0);
    inv[1] = 1;
    for (int i = 2; i <= 6000; ++i) {
        inv[i] = MOD - (int)((long long)(MOD / i) * inv[MOD % i] % MOD);
    }

    vector<int> F(N, 1);                 // base factors for elements without a large prime
    vector<vector<pair<int,int>>> grp(6001); // large prime -> list of (small mask, (1+v)^cnt)
    vector<int> grp_k(6001, 0);

    for (int v = 1; v <= 6000; ++v) {
        if (cnt[v] == 0) continue;
        int x = v;
        int mask = 0;
        for (int i = 0; i < K; ++i) {
            int q = small[i];
            if (x % q == 0) {
                mask |= (1 << i);
                while (x % q == 0) x /= q;
            }
        }
        int factor = mod_pow(1 + v, cnt[v]);
        if (x == 1) {
            F[mask] = (int)((long long)F[mask] * factor % MOD);
        } else {
            // x is the unique prime factor > 73, and it occurs to exponent 1
            int p = x;
            grp[p].push_back({mask, factor});
            int bits = 0;
            if (mask) bits = 32 - __builtin_clz((unsigned)mask);
            if (bits > grp_k[p]) grp_k[p] = bits;
        }
    }

    // Multiplicative subset zeta transform for elements without a large prime.
    for (int bit = 1; bit < N; bit <<= 1) {
        for (int base = 0; base < N; base += (bit << 1)) {
            int* a = F.data() + base;
            int* b = a + bit;
            for (int j = 0; j < bit; ++j) {
                b[j] = (int)((long long)b[j] * a[j] % MOD);
            }
        }
    }

    vector<vector<int>> H(K + 1);
    vector<int> temp(N);
    long long scalar = 1;

    for (int p = 74; p <= 6000; ++p) {
        if (grp[p].empty()) continue;
        int k = grp_k[p];
        int sz = 1 << k;
        fill(temp.begin(), temp.begin() + sz, 1);
        for (auto &e : grp[p]) {
            int mask = e.first;
            int factor = e.second;
            temp[mask] = (int)((long long)temp[mask] * factor % MOD);
        }
        // Multiplicative subset zeta transform over the first k bits.
        for (int bit = 1; bit < sz; bit <<= 1) {
            for (int base = 0; base < sz; base += (bit << 1)) {
                int* a = temp.data() + base;
                int* b = a + bit;
                for (int j = 0; j < bit; ++j) {
                    b[j] = (int)((long long)b[j] * a[j] % MOD);
                }
            }
        }
        if (H[k].empty()) H[k].assign(sz, 1);
        int* hk = H[k].data();
        int pm1 = p - 1;
        for (int m = 0; m < sz; ++m) {
            int num = (int)((long long)pm1 * temp[m] % MOD) + 1;
            if (num >= MOD) num -= MOD;
            hk[m] = (int)((long long)hk[m] * num % MOD);
        }
        scalar = scalar * inv[p] % MOD;
    }

    // Build G(X) = product over k of H_k(low k bits) via prefix extension.
    temp[0] = H[0].empty() ? 1 : H[0][0];
    for (int k = 1; k <= K; ++k) {
        int half = 1 << (k - 1);
        if (H[k].empty()) {
            memcpy(temp.data() + half, temp.data(), sizeof(int) * half);
        } else {
            int* hk = H[k].data();
            int* t = temp.data();
            for (int m = 0; m < half; ++m) {
                int old = t[m];
                t[m + half] = (int)((long long)old * hk[m + half] % MOD);
                t[m] = (int)((long long)old * hk[m] % MOD);
            }
        }
    }

    // Coefficients c(X) = scalar * prod_{q in X}(q-1)/q * prod_{q not in X}1/q
    vector<int> C(N);
    long long c0 = scalar;
    for (int q : small) c0 = c0 * inv[q] % MOD;
    C[0] = (int)c0;
    for (int k = 0; k < K; ++k) {
        int bit = 1 << k;
        long long w = small[k] - 1;
        for (int m = 0; m < bit; ++m) {
            C[bit + m] = (int)((long long)C[m] * w % MOD);
        }
    }

    int ans = 0;
    for (int m = 0; m < N; ++m) {
        long long term = (long long)F[m] * temp[m] % MOD * C[m] % MOD;
        ans += (int)term;
        if (ans >= MOD) ans -= MOD;
    }
    cout << ans << '\n';
    return 0;
}

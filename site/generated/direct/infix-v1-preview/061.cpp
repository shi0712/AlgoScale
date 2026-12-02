#include <bits/stdc++.h>
using namespace std;

const long long MOD = 998244353;
const int MAXN = 4005;

long long fact[MAXN], invfact[MAXN], pow2[MAXN];

long long modpow(long long a, long long e) {
    long long res = 1;
    while (e) {
        if (e & 1) res = res * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return res;
}

void precompute() {
    fact[0] = 1;
    for (int i = 1; i < MAXN; i++) fact[i] = fact[i-1] * i % MOD;
    invfact[MAXN-1] = modpow(fact[MAXN-1], MOD-2);
    for (int i = MAXN-2; i >= 0; i--) invfact[i] = invfact[i+1] * (i+1) % MOD;
    pow2[0] = 1;
    for (int i = 1; i < MAXN; i++) pow2[i] = pow2[i-1] * 2 % MOD;
}

long long C(int n, int k) {
    if (k < 0 || k > n) return 0;
    return fact[n] * invfact[k] % MOD * invfact[n-k] % MOD;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(0);
    precompute();
    int T;
    cin >> T;
    while (T--) {
        int n, m;
        cin >> n >> m;
        int N = 2 * m;
        vector<int> a(n);
        for (int i = 0; i < n; i++) cin >> a[i];
        int half = N / 2;
        vector<long long> sumC(half + 1, 0);
        for (int x : a) {
            int lim = min(x, half);
            for (int k = 0; k <= lim; k++) {
                sumC[k] = (sumC[k] + C(x, k)) % MOD;
            }
        }
        vector<long long> g(half + 1, 0);
        for (int k = 1; k <= half; k++) {
            long long f = sumC[k] * fact[k] % MOD * fact[N-k] % MOD * invfact[N] % MOD;
            g[k] = (1 - f + MOD) % MOD;
        }
        long long gN;
        if (n == 1) gN = 0;
        else gN = 1;
        vector<long long> R(half + 1, 0);
        if (half >= 1) R[1] = 0;
        for (int k = 2; k <= half; k++) {
            long long base = fact[k] * fact[N-k] % MOD * fact[half] % MOD * invfact[N] % MOD;
            long long sum = 0;
            for (int m = 1; m <= k/2; m++) {
                int kp = k - m;
                long long P = base;
                P = P * invfact[m] % MOD;
                P = P * invfact[k-2*m] % MOD;
                int arg = (N - 2*k + 2*m) / 2;
                P = P * invfact[arg] % MOD;
                P = P * pow2[k-2*m] % MOD;
                sum = (sum + P * R[kp]) % MOD;
            }
            long long P0 = base;
            P0 = P0 * invfact[0] % MOD;
            P0 = P0 * invfact[k] % MOD;
            int arg0 = (N - 2*k) / 2;
            P0 = P0 * invfact[arg0] % MOD;
            P0 = P0 * pow2[k] % MOD;
            long long denom = (1 - P0 + MOD) % MOD;
            long long invdenom = modpow(denom, MOD-2);
            R[k] = (g[k] + sum) % MOD * invdenom % MOD;
        }
        long long ans = (gN + R[half]) % MOD;
        cout << ans << '\n';
    }
    return 0;
}

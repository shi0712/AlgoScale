#include <bits/stdc++.h>
using namespace std;

const int MOD = 998244353;
using u64 = unsigned long long;
using u128 = __uint128_t;

u64 mul_mod(u64 a, u64 b, u64 mod) {
    return (u64)((u128)a * b % mod);
}

u64 pow_mod(u64 a, u64 d, u64 mod) {
    u64 res = 1;
    while (d) {
        if (d & 1) res = mul_mod(res, a, mod);
        a = mul_mod(a, a, mod);
        d >>= 1;
    }
    return res;
}

bool isPrime(u64 n) {
    if (n < 2) return false;
    for (u64 p : {2,3,5,7,11,13,17,19,23,29,31,37}) {
        if (n % p == 0) return n == p;
    }
    u64 d = n - 1;
    int s = 0;
    while ((d & 1) == 0) { d >>= 1; s++; }
    for (u64 a : {2,3,5,7,11,13,17}) {
        if (a >= n) continue;
        u64 x = pow_mod(a, d, n);
        if (x == 1 || x == n - 1) continue;
        bool composite = true;
        for (int r = 1; r < s; r++) {
            x = mul_mod(x, x, n);
            if (x == n - 1) { composite = false; break; }
        }
        if (composite) return false;
    }
    return true;
}

u64 pollard(u64 n) {
    if (n % 2 == 0) return 2;
    if (n % 3 == 0) return 3;
    u64 c = 1;
    while (true) {
        u64 x = 2, y = 2, d = 1;
        auto f = [&](u64 v) { return (mul_mod(v, v, n) + c) % n; };
        while (d == 1) {
            x = f(x);
            y = f(f(y));
            u64 diff = x > y ? x - y : y - x;
            d = std::gcd(diff, n);
        }
        if (d != n) return d;
        c++;
    }
}

void factor(u64 n, vector<u64>& fac) {
    if (n == 1) return;
    if (isPrime(n)) {
        fac.push_back(n);
        return;
    }
    u64 d = pollard(n);
    factor(d, fac);
    factor(n/d, fac);
}

vector<int> small_primes;
void init_small() {
    const int LIM = 1000;
    vector<bool> comp(LIM+1, false);
    for (int i=2; i<=LIM; i++) {
        if (!comp[i]) {
            small_primes.push_back(i);
            if ((long long)i*i <= LIM)
                for (int j=i*i; j<=LIM; j+=i) comp[j]=true;
        }
    }
}

int modpow_int(int a, int e) {
    long long res = 1, base = a;
    while (e) {
        if (e & 1) res = res * base % MOD;
        base = base * base % MOD;
        e >>= 1;
    }
    return (int)res;
}

struct Info {
    u64 p;
    int e;
    vector<int> h;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    init_small();
    int T;
    cin >> T;
    while (T--) {
        u64 n, m;
        cin >> n >> m;
        if (n == 1) {
            cout << 1 << '\n';
            continue;
        }
        u64 temp = n;
        vector<u64> fac;
        for (int p : small_primes) {
            while (temp % p == 0) {
                fac.push_back(p);
                temp /= p;
            }
        }
        if (temp > 1) {
            factor(temp, fac);
        }
        sort(fac.begin(), fac.end());
        vector<pair<u64,int>> pf;
        for (u64 p : fac) {
            if (pf.empty() || pf.back().first != p) pf.push_back({p,1});
            else pf.back().second++;
        }
        vector<Info> infos;
        long long F_n = 1;
        for (auto [p, e] : pf) {
            int pe = p % MOD;
            int pow_pe_minus_1 = modpow_int(pe, e-1);
            int term = (pe - 1 + MOD) % MOD;
            int F0 = (long long)pow_pe_minus_1 * term % MOD;
            vector<int> F(e+1);
            F[0] = F0;
            for (int v = 1; v <= e; v++) {
                if (2*v < e) {
                    F[v] = (long long)(2*v+1) * pow_pe_minus_1 % MOD * term % MOD;
                } else {
                    int inside = (pe + (long long)e * term) % MOD;
                    F[v] = (long long)pow_pe_minus_1 * inside % MOD;
                }
            }
            vector<int> h(e+1);
            h[0] = F[0];
            for (int j = 1; j <= e; j++) {
                h[j] = (F[j] - F[j-1] + MOD) % MOD;
            }
            F_n = F_n * F[e] % MOD;
            infos.push_back({p, e, move(h)});
        }
        long long ans = F_n;
        auto dfs = [&](auto&& self, int idx, u64 q, int H) -> void {
            if (q > m) return;
            if (idx == (int)infos.size()) {
                ans = (ans + (long long)H * ((m / q) % MOD)) % MOD;
                return;
            }
            const Info& info = infos[idx];
            u64 pow_p = 1;
            for (int j = 0; j <= info.e; j++) {
                u64 new_q = q * pow_p;
                if (new_q > m) break;
                int new_H = (long long)H * info.h[j] % MOD;
                self(self, idx+1, new_q, new_H);
                pow_p *= info.p;
            }
        };
        dfs(dfs, 0, 1, 1);
        cout << ans % MOD << '\n';
    }
    return 0;
}

#include <bits/stdc++.h>
using namespace std;

using u64 = uint64_t;
using u128 = __uint128_t;
using i64 = long long;

static constexpr u64 MOD = 998244353ULL;

u64 mod_pow(u64 a, u64 e, u64 mod) {
    u64 r = 1 % mod;
    a %= mod;
    while (e) {
        if (e & 1) r = (u64)((u128)r * a % mod);
        a = (u64)((u128)a * a % mod);
        e >>= 1;
    }
    return r;
}

bool is_prime(u64 n) {
    if (n < 2) return false;
    for (u64 p : {2ULL, 3ULL, 5ULL, 7ULL, 11ULL, 13ULL, 17ULL, 19ULL, 23ULL, 29ULL, 31ULL, 37ULL}) {
        if (n % p == 0) return n == p;
    }
    u64 d = n - 1, s = 0;
    while ((d & 1) == 0) { d >>= 1; ++s; }
    static const u64 bases[] = {2ULL, 325ULL, 9375ULL, 28178ULL, 450775ULL, 9780504ULL, 1795265022ULL};
    for (u64 a : bases) {
        if (a % n == 0) continue;
        u64 x = mod_pow(a % n, d, n);
        if (x == 1 || x == n - 1) continue;
        bool comp = true;
        for (u64 r = 1; r < s; ++r) {
            x = (u64)((u128)x * x % n);
            if (x == n - 1) { comp = false; break; }
        }
        if (comp) return false;
    }
    return true;
}

mt19937_64 rng(chrono::steady_clock::now().time_since_epoch().count());

u64 pollard(u64 n) {
    if ((n & 1) == 0) return 2;
    if (n % 3 == 0) return 3;
    while (true) {
        u64 c = uniform_int_distribution<u64>(1, n - 1)(rng);
        u64 x = uniform_int_distribution<u64>(0, n - 1)(rng);
        u64 y = x, d = 1;
        auto f = [&](u64 v) -> u64 {
            return (u64)(((u128)v * v + c) % n);
        };
        while (d == 1) {
            x = f(x);
            y = f(f(y));
            u64 diff = x > y ? x - y : y - x;
            d = std::gcd(diff, n);
        }
        if (d != n) return d;
    }
}

void factor_rec(u64 n, vector<u64>& fac) {
    if (n == 1) return;
    if (is_prime(n)) { fac.push_back(n); return; }
    u64 d = pollard(n);
    factor_rec(d, fac);
    factor_rec(n / d, fac);
}

struct PrimeData {
    u64 p;
    int e;
    vector<u64> h; // h[t] for t=1..e
    u64 C;          // A(e)
};

vector<PrimeData> pdata;
u64 cur_m;
u64 answer_aux;

void dfs_div(int idx, u64 d, u64 hval) {
    if (idx == (int)pdata.size()) {
        u64 q = cur_m / d;
        answer_aux = (answer_aux + (u64)((u128)hval * (q % MOD) % MOD)) % MOD;
        return;
    }
    const auto& pd = pdata[idx];
    // exponent 0
    {
        u64 nh = (u64)((u128)hval * pd.h[0] % MOD);
        if (nh != 0) dfs_div(idx + 1, d, nh);
    }
    u64 nd = d;
    for (int t = 1; t <= pd.e; ++t) {
        if (nd > cur_m / pd.p) break;
        nd *= pd.p;
        if (nd > cur_m) break;
        u64 nh = (u64)((u128)hval * pd.h[t] % MOD);
        if (nh != 0) dfs_div(idx + 1, nd, nh);
    }
}

u64 solve_case(u64 n, u64 m) {
    vector<u64> fac;
    factor_rec(n, fac);
    sort(fac.begin(), fac.end());

    pdata.clear();
    u64 f_n = 1;
    for (size_t i = 0; i < fac.size(); ) {
        size_t j = i;
        while (j < fac.size() && fac[j] == fac[i]) ++j;
        u64 p = fac[i];
        int e = (int)(j - i);
        i = j;

        u64 pm = p % MOD;
        u64 p_em1 = mod_pow(pm, e - 1, MOD);
        u64 phi = (u64)((u128)p_em1 * ((pm + MOD - 1) % MOD) % MOD);
        u64 term = (u64)(((u128)(e + 1) * pm + MOD - (u64)e) % MOD);
        u64 C = (u64)((u128)p_em1 * term % MOD);
        f_n = (u64)((u128)f_n * C % MOD);

        vector<u64> h(e + 1, 0);
        h[0] = phi; // A(0)
        u64 prev = phi;
        for (int t = 1; t <= e; ++t) {
            u64 At;
            if (2 * t < e) At = (u64)((u128)((2ULL * t + 1) % MOD) * phi % MOD);
            else At = C;
            h[t] = (At + MOD - prev) % MOD;
            prev = At;
        }
        pdata.push_back({p, e, std::move(h), C});
    }

    cur_m = m;
    answer_aux = 0;
    if (m >= 1) dfs_div(0, 1, 1);
    u64 ans = (answer_aux + f_n) % MOD;
    return ans;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int T;
    cin >> T;
    while (T--) {
        u64 n, m;
        cin >> n >> m;
        cout << solve_case(n, m) << '\n';
    }
    return 0;
}

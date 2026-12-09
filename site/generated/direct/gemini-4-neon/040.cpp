#include <algorithm>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <vector>

using namespace std;

constexpr uint64_t MOD = 998244353;
constexpr int LIM = 1000000;

int spf[LIM + 1];
vector<int> primes;

void init_sieve() {
    primes.reserve(80000);
    for (int i = 2; i <= LIM; ++i) {
        if (spf[i] == 0) {
            spf[i] = i;
            primes.push_back(i);
        }
        for (int p : primes) {
            if ((long long)i * p > LIM) break;
            spf[i * p] = p;
            if (i % p == 0) break;
        }
    }
}

struct Mont {
    uint64_t n, inv, one, minus_one, r2;
    explicit Mont(uint64_t n_) : n(n_) {
        inv = n;
        for (int i = 0; i < 5; ++i) inv *= 2 - n * inv;
        one = (-n) % n;
        minus_one = n - one;
        r2 = (uint64_t)((unsigned __int128)one * one % n);
    }
    uint64_t reduce(unsigned __int128 x) const {
        uint64_t q = (uint64_t)x * inv;
        uint64_t m = ((unsigned __int128)q * n) >> 64;
        uint64_t h = x >> 64;
        return h < m ? h - m + n : h - m;
    }
    uint64_t mul(uint64_t a, uint64_t b) const {
        return reduce((unsigned __int128)a * b);
    }
    uint64_t to_mont(uint64_t a) const {
        return mul(a, r2);
    }
    uint64_t pow(uint64_t a, uint64_t e) const {
        uint64_t res = one;
        while (e > 0) {
            if (e & 1) res = mul(res, a);
            a = mul(a, a);
            e >>= 1;
        }
        return res;
    }
};

bool is_prime(uint64_t n) {
    if (n <= LIM) return n >= 2 && spf[n] == (int)n;
    if ((n & 1) == 0) return false;
    Mont mont(n);
    uint64_t d = n - 1;
    int s = __builtin_ctzll(d);
    d >>= s;
    static constexpr uint64_t bases[] = {2, 3, 5, 7, 11, 13, 17};
    for (uint64_t a : bases) {
        if (a % n == 0) continue;
        uint64_t x = mont.pow(mont.to_mont(a), d);
        if (x == mont.one || x == mont.minus_one) continue;
        bool composite = true;
        for (int r = 1; r < s; ++r) {
            x = mont.mul(x, x);
            if (x == mont.minus_one) {
                composite = false;
                break;
            }
        }
        if (composite) return false;
    }
    return true;
}

uint64_t pollard_rho(uint64_t n) {
    Mont mont(n);
    auto f = [&](uint64_t x, uint64_t c) {
        uint64_t res = mont.mul(x, x) + c;
        return res >= n ? res - n : res;
    };
    for (uint64_t c = 1; ; ++c) {
        uint64_t cc = c % n;
        if (cc == 0) continue;
        uint64_t y = mont.one;
        uint64_t r = 1, q = mont.one;
        uint64_t x = y, ys = y;
        uint64_t g = 1;
        constexpr uint64_t M = 128;
        while (g == 1) {
            x = y;
            for (uint64_t i = 0; i < r; ++i) y = f(y, cc);
            uint64_t k = 0;
            while (k < r && g == 1) {
                ys = y;
                uint64_t lim = min(M, r - k);
                for (uint64_t i = 0; i < lim; ++i) {
                    y = f(y, cc);
                    uint64_t diff = x > y ? x - y : y - x;
                    q = mont.mul(q, diff);
                }
                g = gcd(q, n);
                k += M;
            }
            r <<= 1;
        }
        if (g == n) {
            do {
                ys = f(ys, cc);
                uint64_t diff = x > ys ? x - ys : ys - x;
                g = gcd(diff, n);
            } while (g == 1);
        }
        if (g != n) return g;
    }
}

void factor_large(uint64_t n, vector<uint64_t>& fac) {
    if (n <= LIM) {
        while (n > 1) {
            uint64_t p = spf[n];
            fac.push_back(p);
            n /= p;
        }
        return;
    }
    if (is_prime(n)) {
        fac.push_back(n);
        return;
    }
    uint64_t d = pollard_rho(n);
    factor_large(d, fac);
    factor_large(n / d, fac);
}

uint64_t mod_pow(uint64_t a, uint64_t e) {
    uint64_t res = 1;
    a %= MOD;
    while (e > 0) {
        if (e & 1) res = res * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return res;
}

struct PrimeInfo {
    uint64_t p;
    int r;
    uint64_t c0, cmid, clast, tot;
};

uint64_t solve_case(uint64_t n, uint64_t m) {
    vector<uint64_t> fac;
    if (n > LIM) {
        int tz = __builtin_ctzll(n);
        for (int i = 0; i < tz; ++i) fac.push_back(2);
        n >>= tz;
        for (int i = 1; i < 25 && n > LIM; ++i) {
            uint64_t p = primes[i];
            while (n % p == 0) {
                fac.push_back(p);
                n /= p;
            }
        }
    }
    if (n > 1) factor_large(n, fac);

    sort(fac.begin(), fac.end(), greater<uint64_t>());

    vector<PrimeInfo> pf;
    for (size_t i = 0; i < fac.size(); ) {
        size_t j = i;
        while (j < fac.size() && fac[j] == fac[i]) ++j;
        uint64_t p = fac[i];
        int e = (int)(j - i);
        int r = (e + 1) / 2;
        uint64_t pm = p % MOD;
        uint64_t p_e1 = mod_pow(pm, e - 1);
        uint64_t p_e = p_e1 * pm % MOD;
        uint64_t phi = (p_e + MOD - p_e1) % MOD;
        uint64_t c0 = phi;
        uint64_t cmid = (phi * 2) % MOD;
        uint64_t clast = (e & 1) ? p_e : (p_e + phi) % MOD;
        uint64_t tot = (p_e + (uint64_t)e * phi) % MOD;
        pf.push_back({p, r, c0, cmid, clast, tot});
        i = j;
    }

    int t = (int)pf.size();
    vector<uint64_t> suf(t + 1, 1);
    for (int i = t - 1; i >= 0; --i) {
        suf[i] = suf[i + 1] * pf[i].tot % MOD;
    }

    uint64_t ans = 0;
    auto dfs = [&](auto&& self, int idx, uint64_t rem, uint64_t cur_c) -> void {
        if (rem == 0) {
            ans += cur_c * suf[idx] % MOD;
            if (ans >= MOD) ans -= MOD;
            return;
        }
        if (idx == t) {
            ans += cur_c * ((rem + 1) % MOD) % MOD;
            if (ans >= MOD) ans -= MOD;
            return;
        }
        const auto& info = pf[idx];
        uint64_t p = info.p;
        int r = info.r;
        self(self, idx + 1, rem, cur_c * info.c0 % MOD);
        if (r > 1) {
            uint64_t c_mid = cur_c * info.cmid % MOD;
            if (p == 2) {
                for (int v = 1; v < r; ++v) {
                    rem >>= 1;
                    self(self, idx + 1, rem, c_mid);
                }
            } else {
                for (int v = 1; v < r; ++v) {
                    rem /= p;
                    self(self, idx + 1, rem, c_mid);
                }
            }
        }
        if (p == 2) rem >>= 1;
        else rem /= p;
        self(self, idx + 1, rem, cur_c * info.clast % MOD);
    };

    dfs(dfs, 0, m, 1);
    return ans;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    init_sieve();

    int T;
    if (!(cin >> T)) return 0;
    while (T--) {
        uint64_t n, m;
        cin >> n >> m;
        cout << solve_case(n, m) << '\n';
    }
    return 0;
}

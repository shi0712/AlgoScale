#include <bits/stdc++.h>
using namespace std;

using u64 = uint64_t;
using u128 = __uint128_t;

static constexpr u64 MOD = 998244353;

// ---------- Modular arithmetic ----------

u64 mod_pow(u64 a, u64 e) {
    u64 r = 1;
    while (e) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return r;
}

u64 mul_mod_n(u64 a, u64 b, u64 mod) {
    return static_cast<u64>((static_cast<u128>(a) * b) % mod);
}

u64 pow_mod_n(u64 a, u64 e, u64 mod) {
    u64 r = 1;
    while (e) {
        if (e & 1) r = mul_mod_n(r, a, mod);
        a = mul_mod_n(a, a, mod);
        e >>= 1;
    }
    return r;
}

// ---------- Primality testing ----------

bool is_prime(u64 n) {
    if (n < 2) return false;

    static constexpr u64 small_primes[] = {
        2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37
    };
    for (u64 p : small_primes) {
        if (n % p == 0) return n == p;
    }

    u64 d = n - 1;
    int s = 0;
    while ((d & 1) == 0) {
        d >>= 1;
        ++s;
    }

    // Deterministic for all 64-bit unsigned integers.
    static constexpr u64 bases[] = {
        2, 325, 9375, 28178, 450775, 9780504, 1795265022
    };

    for (u64 a : bases) {
        a %= n;
        if (a == 0) continue;

        u64 x = pow_mod_n(a, d, n);
        if (x == 1 || x == n - 1) continue;

        bool reached_minus_one = false;
        for (int i = 1; i < s; ++i) {
            x = mul_mod_n(x, x, n);
            if (x == n - 1) {
                reached_minus_one = true;
                break;
            }
        }
        if (!reached_minus_one) return false;
    }
    return true;
}

// ---------- Pollard-Rho ----------

mt19937_64 rng(0x9E3779B97F4A7C15ULL);

u64 pollard_rho(u64 n) {
    if (n % 2 == 0) return 2;
    if (n % 3 == 0) return 3;

    while (true) {
        u64 y = rng() % (n - 1) + 1;
        u64 c = rng() % (n - 1) + 1;

        auto f = [&](u64 x) -> u64 {
            return (mul_mod_n(x, x, n) + c) % n;
        };

        u64 x = 0, ys = 0;
        u64 g = 1, r = 1;
        constexpr u64 BATCH = 128;

        do {
            x = y;
            for (u64 i = 0; i < r; ++i) y = f(y);

            u64 k = 0;
            while (k < r && g == 1) {
                ys = y;
                u64 len = min(BATCH, r - k);
                u64 product = 1;

                for (u64 i = 0; i < len; ++i) {
                    y = f(y);
                    u64 diff = x > y ? x - y : y - x;
                    product = mul_mod_n(product, diff, n);
                }

                g = gcd(product, n);
                k += len;
            }
            r <<= 1;
        } while (g == 1);

        if (g == n) {
            do {
                ys = f(ys);
                u64 diff = x > ys ? x - ys : ys - x;
                g = gcd(diff, n);
            } while (g == 1);
        }

        if (g > 1 && g < n) return g;
    }
}

void factor_recursive(u64 n, vector<u64>& factors) {
    if (n == 1) return;
    if (is_prime(n)) {
        factors.push_back(n);
        return;
    }

    u64 d = pollard_rho(n);
    factor_recursive(d, factors);
    factor_recursive(n / d, factors);
}

// ---------- Factorization ----------

vector<int> primes;

void build_primes() {
    constexpr int LIMIT = 10000;
    vector<bool> composite(LIMIT + 1, false);

    for (int i = 2; i <= LIMIT; ++i) {
        if (!composite[i]) {
            primes.push_back(i);
            if (1LL * i * i <= LIMIT) {
                for (int j = i * i; j <= LIMIT; j += i) {
                    composite[j] = true;
                }
            }
        }
    }
}

vector<pair<u64, int>> factorize(u64 n) {
    vector<u64> raw;

    // Afterwards, the remainder has at most two prime factors.
    for (int pi : primes) {
        u64 p = pi;
        if (p * p * p > n) break;

        if (n % p == 0) {
            do {
                n /= p;
                raw.push_back(p);
            } while (n % p == 0);
        }
    }

    if (n > 1) factor_recursive(n, raw);

    sort(raw.begin(), raw.end());

    vector<pair<u64, int>> result;
    for (size_t i = 0; i < raw.size();) {
        size_t j = i;
        while (j < raw.size() && raw[j] == raw[i]) ++j;
        result.push_back({raw[i], static_cast<int>(j - i)});
        i = j;
    }
    return result;
}

struct Term {
    u64 d;
    u64 coefficient;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    build_primes();

    int T;
    cin >> T;

    while (T--) {
        u64 n, m;
        cin >> n >> m;

        vector<pair<u64, int>> factors = factorize(n);

        // Process smaller expansion factors first.
        sort(factors.begin(), factors.end(),
             [](const auto& x, const auto& y) {
                 return (x.second + 1) / 2 < (y.second + 1) / 2;
             });

        vector<Term> terms;
        terms.push_back({1, 1});

        for (auto [p, e] : factors) {
            int h = (e + 1) / 2;

            u64 pmod = p % MOD;
            u64 pe1 = mod_pow(pmod, e - 1);
            u64 A = (pmod + MOD - 1) % MOD * pe1 % MOD;

            vector<u64> local(h + 1);
            local[0] = A;
            for (int j = 1; j < h; ++j) {
                local[j] = 2 * A % MOD;
            }

            if (e & 1) {
                local[h] = pmod * pe1 % MOD;
            } else {
                u64 two_p_minus_one = (2 * pmod % MOD + MOD - 1) % MOD;
                local[h] = two_p_minus_one * pe1 % MOD;
            }

            vector<Term> next;
            next.reserve(terms.size() * static_cast<size_t>(h + 1));

            u64 pp = 1;
            for (int j = 0; j <= h; ++j) {
                for (const Term& term : terms) {
                    next.push_back({
                        term.d * pp,
                        term.coefficient * local[j] % MOD
                    });
                }
                if (j < h) pp *= p;
            }

            terms.swap(next);
        }

        u64 answer = 0;
        for (const Term& term : terms) {
            u64 multiples = m / term.d + 1; // Includes k = 0.
            answer = (answer + term.coefficient * (multiples % MOD)) % MOD;
        }

        cout << answer << '\n';
    }

    return 0;
}

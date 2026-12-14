#include <bits/stdc++.h>
using namespace std;

using u64 = uint64_t;
using u128 = __uint128_t;
using i64 = long long;

static constexpr i64 MOD = 998244353;

// ---------- Modular arithmetic for the answer ----------

i64 mod_pow_answer(i64 a, int e) {
    i64 r = 1;
    while (e > 0) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return r;
}

// ---------- 64-bit factorization: Miller-Rabin + Pollard-Rho ----------

u64 mul_mod_u64(u64 a, u64 b, u64 mod) {
    return static_cast<u64>((u128)a * b % mod);
}

u64 pow_mod_u64(u64 a, u64 e, u64 mod) {
    u64 r = 1 % mod;
    while (e > 0) {
        if (e & 1) r = mul_mod_u64(r, a, mod);
        a = mul_mod_u64(a, a, mod);
        e >>= 1;
    }
    return r;
}

bool is_prime(u64 n) {
    if (n < 2) return false;

    static const u64 small[] = {
        2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37
    };
    for (u64 p : small) {
        if (n % p == 0) return n == p;
    }

    u64 d = n - 1;
    int s = 0;
    while ((d & 1) == 0) {
        d >>= 1;
        ++s;
    }

    // Deterministic for all 64-bit integers.
    static const u64 bases[] = {
        2, 325, 9375, 28178, 450775, 9780504, 1795265022
    };

    for (u64 a : bases) {
        a %= n;
        if (a == 0) continue;

        u64 x = pow_mod_u64(a, d, n);
        if (x == 1 || x == n - 1) continue;

        bool passed = false;
        for (int r = 1; r < s; ++r) {
            x = mul_mod_u64(x, x, n);
            if (x == n - 1) {
                passed = true;
                break;
            }
        }
        if (!passed) return false;
    }
    return true;
}

mt19937_64 rng(chrono::steady_clock::now().time_since_epoch().count());

u64 pollard_rho(u64 n) {
    if (n % 2 == 0) return 2;
    if (n % 3 == 0) return 3;

    while (true) {
        u64 y = rng() % (n - 1) + 1;
        u64 c = rng() % (n - 1) + 1;
        const u64 batch = 128;

        u64 g = 1;
        u64 r = 1;
        u64 q = 1;
        u64 x = 0;
        u64 ys = 0;

        auto f = [&](u64 v) -> u64 {
            return (mul_mod_u64(v, v, n) + c) % n;
        };

        while (g == 1) {
            x = y;
            for (u64 i = 0; i < r; ++i) y = f(y);

            u64 k = 0;
            while (k < r && g == 1) {
                ys = y;
                q = 1;
                u64 lim = min(batch, r - k);

                for (u64 i = 0; i < lim; ++i) {
                    y = f(y);
                    u64 diff = (x > y ? x - y : y - x);
                    q = mul_mod_u64(q, diff, n);
                }

                g = std::gcd(q, n);
                k += lim;
            }
            r <<= 1;
        }

        if (g == n) {
            do {
                ys = f(ys);
                u64 diff = (x > ys ? x - ys : ys - x);
                g = std::gcd(diff, n);
            } while (g == 1);
        }

        if (g != n) return g;
    }
}

void factor_rec(u64 n, vector<u64>& factors) {
    if (n == 1) return;
    if (is_prime(n)) {
        factors.push_back(n);
        return;
    }

    u64 d = pollard_rho(n);
    factor_rec(d, factors);
    factor_rec(n / d, factors);
}

vector<int> small_primes;

void init_small_primes() {
    constexpr int LIM = 1000;
    vector<bool> composite(LIM + 1, false);

    for (int i = 2; i <= LIM; ++i) {
        if (!composite[i]) {
            small_primes.push_back(i);
            if (1LL * i * i <= LIM) {
                for (int j = i * i; j <= LIM; j += i) {
                    composite[j] = true;
                }
            }
        }
    }
}

vector<pair<u64, int>> factorize(u64 n) {
    vector<u64> raw;

    for (int p : small_primes) {
        if (1ULL * p * p > n) break;
        while (n % p == 0) {
            raw.push_back(static_cast<u64>(p));
            n /= p;
        }
    }

    if (n > 1) {
        factor_rec(n, raw);
    }

    sort(raw.begin(), raw.end());

    vector<pair<u64, int>> result;
    for (u64 p : raw) {
        if (result.empty() || result.back().first != p) {
            result.push_back({p, 1});
        } else {
            ++result.back().second;
        }
    }
    return result;
}

// ---------- Main solution ----------

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    init_small_primes();

    int T;
    cin >> T;

    unordered_map<u64, vector<pair<u64, int>>> cache;
    cache.reserve(static_cast<size_t>(T) * 2 + 10);

    while (T--) {
        u64 n, m;
        cin >> n >> m;

        auto it = cache.find(n);
        if (it == cache.end()) {
            auto factors = factorize(n);
            it = cache.emplace(n, std::move(factors)).first;
        }
        const auto& factors = it->second;

        // cur stores pairs (d, coefficient), representing
        // h_n(k) = sum_{d | ...} coefficient * [d | k].
        vector<pair<u64, i64>> cur;
        cur.push_back({1, 1});

        for (auto [p, e] : factors) {
            i64 pm = static_cast<i64>(p % MOD);
            i64 p_pow = mod_pow_answer(pm, e - 1);

            // Base value: p^(e-1) * (p - 1)
            i64 base = p_pow * ((pm - 1 + MOD) % MOD) % MOD;

            int r = (e + 1) / 2;  // ceil(e / 2)

            // Z = p^(e-1) * ((e+1)p - e)
            i64 inside = ((static_cast<i64>(e + 1) * pm) % MOD - e) % MOD;
            if (inside < 0) inside += MOD;
            i64 zero_val = p_pow * inside % MOD;

            // Value just before reaching valuation threshold r:
            // A_{r-1} = (2r - 1) * base
            i64 prev = (static_cast<i64>(2 * r - 1) * base) % MOD;
            i64 delta_last = (zero_val - prev + MOD) % MOD;

            vector<pair<u64, i64>> local;
            local.reserve(r + 1);

            // j = 0: coefficient base, divisor power 1
            if (base != 0) {
                local.push_back({1, base});
            }

            u64 power = 1;
            i64 step_coeff = (2 * base) % MOD;

            // j = 1 .. r-1: coefficient 2*base, divisor power p^j
            for (int j = 1; j < r; ++j) {
                power *= p;
                if (step_coeff != 0) {
                    local.push_back({power, step_coeff});
                }
            }

            // j = r: coefficient delta_last, divisor power p^r
            power *= p;
            if (delta_last != 0) {
                local.push_back({power, delta_last});
            }

            if (local.empty()) {
                cur.clear();
                break;
            }

            vector<pair<u64, i64>> nxt;
            nxt.reserve(cur.size() * local.size());

            for (auto [d1, c1] : cur) {
                for (auto [d2, c2] : local) {
                    nxt.push_back({
                        d1 * d2,
                        static_cast<i64>((__int128)c1 * c2 % MOD)
                    });
                }
            }

            cur.swap(nxt);
        }

        i64 answer = 0;

        // Number of multiples of d in [0, m] is floor(m/d) + 1.
        for (auto [d, coeff] : cur) {
            u64 count = m / d + 1;
            i64 count_mod = static_cast<i64>(count % MOD);
            answer = (answer + static_cast<i64>((__int128)coeff * count_mod % MOD)) % MOD;
        }

        cout << answer << '\n';
    }

    return 0;
}

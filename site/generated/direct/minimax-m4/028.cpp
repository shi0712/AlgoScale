#include <bits/stdc++.h>
using namespace std;

using u32 = uint32_t;
using u64 = uint64_t;

constexpr int MAXA = 6000;
constexpr int SMALL_LIMIT = 77;
constexpr u32 MOD = 998244353;

static inline u32 mul(u32 a, u32 b) {
    return static_cast<u32>(static_cast<u64>(a) * b % MOD);
}

static u32 mod_pow(u32 a, u32 e) {
    u32 r = 1;
    while (e > 0) {
        if (e & 1) r = mul(r, a);
        a = mul(a, a);
        e >>= 1;
    }
    return r;
}

/*
If initially a[mask] is the factor attached to exactly mask,
after this transform:
    a[mask] = product_{submask subseteq mask} initial[submask].
*/
static void subset_product_zeta(vector<u32>& a, int bits) {
    int n = 1 << bits;

    for (int bit = 1; bit < n; bit <<= 1) {
        int step = bit << 1;
        for (int start = 0; start < n; start += step) {
            for (int j = 0; j < bit; ++j) {
                a[start + bit + j] =
                    mul(a[start + bit + j], a[start + j]);
            }
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    cin >> n;

    vector<int> cnt(MAXA + 1, 0);
    for (int i = 0; i < n; ++i) {
        int x;
        cin >> x;
        ++cnt[x];
    }

    // Smallest prime factors.
    vector<int> spf(MAXA + 1, 0);
    for (int i = 2; i <= MAXA; ++i) {
        if (spf[i] != 0) continue;
        spf[i] = i;
        if (1LL * i * i <= MAXA) {
            for (int j = i * i; j <= MAXA; j += i) {
                if (spf[j] == 0) spf[j] = i;
            }
        }
    }

    vector<int> small_primes;
    vector<int> small_index(MAXA + 1, -1);

    for (int p = 2; p <= SMALL_LIMIT; ++p) {
        if (spf[p] == p) {
            small_index[p] = static_cast<int>(small_primes.size());
            small_primes.push_back(p);
        }
    }

    const int K = static_cast<int>(small_primes.size());
    const int N = 1 << K;

    // Small-prime support mask and possible large prime factor.
    vector<int> mask_of(MAXA + 1, 0);
    vector<int> large_of(MAXA + 1, 0);

    for (int x = 1; x <= MAXA; ++x) {
        int y = x;
        int mask = 0;
        int large_prime = 0;

        while (y > 1) {
            int p = spf[y];

            if (p <= SMALL_LIMIT) {
                mask |= 1 << small_index[p];
            } else {
                large_prime = p;
            }

            while (y % p == 0) y /= p;
        }

        mask_of[x] = mask;
        large_of[x] = large_prime;
    }

    /*
    no_large[mask] initially stores the product of (1+a_i) over all
    input values with no large prime and with this small-prime mask.
    */
    vector<u32> no_large(N, 1);

    // Values containing a fixed large prime.
    vector<vector<pair<int, u32>>> groups(MAXA + 1);

    bool has_no_large = false;

    for (int x = 1; x <= MAXA; ++x) {
        if (cnt[x] == 0) continue;

        u32 factor = mod_pow(
            static_cast<u32>(x + 1),
            static_cast<u32>(cnt[x])
        );

        if (large_of[x] == 0) {
            has_no_large = true;
            no_large[mask_of[x]] = mul(no_large[mask_of[x]], factor);
        } else {
            groups[large_of[x]].push_back({mask_of[x], factor});
        }
    }

    if (has_no_large) {
        subset_product_zeta(no_large, K);
    }

    // Modular inverses of all possible prime factors.
    vector<u32> inv(MAXA + 1, 0);
    inv[1] = 1;
    for (int i = 2; i <= MAXA; ++i) {
        inv[i] = MOD - mul(MOD / static_cast<u32>(i),
                           inv[MOD % static_cast<u32>(i)]);
    }

    /*
    H is the product of zeta transforms of all large-prime correction
    factors. It is built incrementally because a factor for prime p
    depends only on the first r_p small-prime bits.
    */
    vector<u32> H;
    H.reserve(N);
    H.push_back(1);

    int current_bits = 0;

    auto extend_to = [&](int bits) {
        while (current_bits < bits) {
            int old_size = 1 << current_bits;
            H.resize(old_size * 2);

            for (int mask = 0; mask < old_size; ++mask) {
                H[old_size + mask] = H[mask];
            }

            ++current_bits;
        }
    };

    vector<u32> q;

    // Descending p gives nondecreasing r_p.
    for (int p = MAXA; p > SMALL_LIMIT; --p) {
        if (groups[p].empty()) continue;

        int limit = MAXA / p;
        int r = static_cast<int>(
            upper_bound(small_primes.begin(), small_primes.end(), limit)
            - small_primes.begin()
        );

        extend_to(r);

        q.assign(1 << r, 1);

        for (const auto& entry : groups[p]) {
            int mask = entry.first;
            u32 factor = entry.second;
            q[mask] = mul(q[mask], factor);
        }

        subset_product_zeta(q, r);

        u32 inv_p = inv[p];
        u32 correction = mul(static_cast<u32>(p - 1), inv_p);

        for (int mask = 0; mask < (1 << r); ++mask) {
            u32 h = inv_p + mul(correction, q[mask]);
            if (h >= MOD) h -= MOD;
            H[mask] = mul(H[mask], h);
        }
    }

    extend_to(K);

    /*
    Transpose of the subset Möbius transform:
        weight[T] = product_{p in T}(p-1) / product_{all small p} p.
    */
    u32 denominator = 1;
    for (int p : small_primes) {
        denominator = mul(denominator, static_cast<u32>(p));
    }

    vector<u32> weight(N);
    weight[0] = mod_pow(denominator, MOD - 2);

    for (int mask = 1; mask < N; ++mask) {
        int bit = __builtin_ctz(static_cast<unsigned>(mask));
        int previous = mask ^ (1 << bit);

        weight[mask] = mul(
            weight[previous],
            static_cast<u32>(small_primes[bit] - 1)
        );
    }

    u32 answer = 0;

    for (int mask = 0; mask < N; ++mask) {
        u32 zeta_value = mul(no_large[mask], H[mask]);
        answer += mul(zeta_value, weight[mask]);
        if (answer >= MOD) answer -= MOD;
    }

    cout << answer << '\n';
    return 0;
}

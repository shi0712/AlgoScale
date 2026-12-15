#include <bits/stdc++.h>
using namespace std;

using u32 = uint32_t;
using u64 = uint64_t;
using i64 = int64_t;
using u128 = __uint128_t;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N;
    u64 MOD;
    if (!(cin >> N >> MOD)) return 0;

    // Barrett reduction: for x < 2^62 this gives x mod MOD with at most
    // two corrections (all products we use are < 2^60).
    const u64 mu = (u64)(((u128)1 << 64) / MOD);
    auto reduce = [&](u64 x) -> u64 {
        u64 q = (u64)(((u128)x * mu) >> 64);
        u64 r = x - q * MOD;
        if (r >= MOD) r -= MOD;
        if (r >= MOD) r -= MOD;
        return r;
    };

    auto modpow = [&](u64 a, u64 e) -> u64 {
        u64 r = 1;
        while (e) {
            if (e & 1) r = (u64)((u128)r * a % MOD);
            a = (u64)((u128)a * a % MOD);
            e >>= 1;
        }
        return r;
    };

    vector<u64> fact(N + 1), ifact(N + 1);
    fact[0] = 1;
    for (int i = 1; i <= N; ++i) fact[i] = fact[i - 1] * i % MOD;
    ifact[N] = modpow(fact[N], MOD - 2);
    for (int i = N; i >= 1; --i) ifact[i - 1] = ifact[i] * i % MOD;

    vector<u64> binom(N + 1);
    for (int d = 0; d <= N; ++d)
        binom[d] = fact[N] * ifact[d] % MOD * ifact[N - d] % MOD;

    vector<u64> inv(N + 2, 0);
    inv[1] = 1;
    for (int i = 2; i <= N + 1; ++i)
        inv[i] = MOD - (MOD / i) * inv[MOD % i] % MOD;

    /*
        Mathematical identity used:

        H_N(x,y) = sum_{d=0}^N C(N,d) (1-y)^{N-d} R_d(x,y),

        where
            R_d(x,y) = sum_{pi in S_d} x^{des(pi)} y^{d - des(pi^{-1})}
        is the two-sided Eulerian polynomial (with y reversed).

        R_d is computed from R_{d-1} by the partial differential recurrence
        obtained from R_d = (1-x)^{d+1}(1-y)^{d+1} sum_{s,m>=1} x^{s-1} y^m C(sm,d).
        Coefficient-wise it only uses a 2x2 neighborhood.
    */

    const int W = N + 2;
    vector<u32> R((size_t)W * W, 0), R2((size_t)W * W, 0);
    vector<int> lo(W, 0), hi(W, -1), lo2(W, 0), hi2(W, -1);

    const int AW = N + 1;                 // y degree stored 0..N
    vector<u32> A((size_t)N * AW, 0);     // x degree 0..N-1

    R[0] = 1;
    lo[0] = hi[0] = 0;

    for (int d = 0; d <= N; ++d) {
        // A *= (1 - y)
        int maxi = min(d - 1, N - 1);
        for (int i = 0; i <= maxi; ++i) {
            u32 *row = &A[(size_t)i * AW];
            for (int j = d; j >= 1; --j) {
                u32 v = row[j] - row[j - 1];
                if ((int32_t)v < 0) v += (u32)MOD;
                row[j] = v;
            }
        }

        // A += C(N,d) * R_d
        u64 sc = binom[d];
        if (d == 0) {
            u64 v = A[0] + sc;
            if (v >= MOD) v -= MOD;
            A[0] = (u32)v;
        } else {
            int maxix = min(d - 1, N - 1);
            for (int i = 0; i <= maxix; ++i) {
                int l = lo[i], h = hi[i];
                if (l < 1) l = 1;
                if (h > d) h = d;
                if (l > h) continue;
                u32 *row = &A[(size_t)i * AW];
                const u32 *rr = &R[(size_t)i * W];
                for (int j = l; j <= h; ++j) {
                    u32 rv = rr[j];
                    if (rv) {
                        u64 add = reduce(sc * (u64)rv);
                        u64 nv = row[j] + add;
                        if (nv >= MOD) nv -= MOD;
                        row[j] = (u32)nv;
                    }
                }
            }
        }

        if (d == N) break;

        // Build R_{d+1} from R_d.
        const int nd = d + 1;
        const u64 invd1 = inv[nd];
        const int oldmax = (d == 0 ? 0 : d - 1);

        for (int i = 0; i <= d; ++i) {
            int l = 1000000, h = -1;
            if (i <= oldmax && hi[i] >= lo[i]) {
                l = min(l, lo[i]);
                h = max(h, hi[i]);
            }
            if (i - 1 >= 0 && i - 1 <= oldmax && hi[i - 1] >= lo[i - 1]) {
                l = min(l, lo[i - 1]);
                h = max(h, hi[i - 1]);
            }
            if (h < 0) {
                lo2[i] = 0;
                hi2[i] = -1;
            } else {
                lo2[i] = l;
                hi2[i] = min(h + 1, d + 1);
            }
        }

        for (int i = 0; i <= d; ++i) {
            int l = lo2[i], h = hi2[i];
            if (l > h) continue;
            u32 *out = &R2[(size_t)i * W];
            const u32 *rowi = (i <= oldmax) ? &R[(size_t)i * W] : nullptr;
            const u32 *rowim = (i - 1 >= 0 && i - 1 <= oldmax)
                                   ? &R[(size_t)(i - 1) * W]
                                   : nullptr;
            for (int j = l; j <= h; ++j) {
                u64 rij = rowi ? rowi[j] : 0;
                u64 rij1 = (rowi && j > 0) ? rowi[j - 1] : 0;
                u64 rim = rowim ? rowim[j] : 0;
                u64 rim1 = (rowim && j > 0) ? rowim[j - 1] : 0;

                i64 n1 = (i64)j * (i64)rij + (i64)(d + 2 - j) * (i64)rij1;
                i64 n0 = (i64)j * (i64)rim + (i64)(d + 2 - j) * (i64)rim1;
                i64 dif = (i64)rij - (i64)rim - (i64)rij1 + (i64)rim1;
                i64 num = (i64)(i + 1) * n1 + (i64)(d + 1 - i) * n0
                          - (i64)d * dif;

                u64 ux = num < 0 ? (u64)(-num) : (u64)num;
                u64 r = reduce(ux);
                if (num < 0 && r) r = MOD - r;
                out[j] = (u32)reduce(r * invd1);
            }
        }

        // Clear the unused positions of the newly built array, so that later
        // reads outside the support always see zero.
        int maxj = min(d + 2, W - 1);
        int maxrow = min(d + 1, N + 1);
        for (int i = 0; i <= maxrow; ++i) {
            u32 *out = &R2[(size_t)i * W];
            int l = (i <= d) ? lo2[i] : 0;
            int h = (i <= d) ? hi2[i] : -1;
            for (int j = 0; j <= maxj; ++j)
                if (j < l || j > h) out[j] = 0;
        }

        R.swap(R2);
        lo.swap(lo2);
        hi.swap(hi2);
    }

    // Output n rows of n values: h(N, i-1, j-1).
    string out;
    out.reserve((size_t)N * N * 11);
    for (int i = 0; i < N; ++i) {
        const u32 *row = &A[(size_t)i * AW];
        for (int j = 0; j < N; ++j) {
            out += to_string(row[j]);
            out += (j + 1 == N ? '\n' : ' ');
        }
    }
    cout << out;
    return 0;
}

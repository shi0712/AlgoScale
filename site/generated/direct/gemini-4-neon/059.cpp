#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <vector>

using namespace std;

// Fixed-width normalized high-precision floating point: 11 * 64 = 704 bits of mantissa.
struct BigFloat {
    static constexpr int W = 11;

    uint64_t w[W]; // Little-endian mantissa words; if sign != 0, bit 63 of w[W - 1] is 1.
    int32_t exp;   // Value = sign * (sum w[i] * 2^(64*i)) * 2^(exp - 64*W).
    int8_t sign;   // -1, 0, or +1.

    static BigFloat zero() {
        BigFloat res;
        for (int i = 0; i < W; ++i) res.w[i] = 0;
        res.exp = 0;
        res.sign = 0;
        return res;
    }

    static BigFloat from_u64(uint64_t x) {
        if (x == 0) return zero();
        BigFloat res = zero();
        int lz = __builtin_clzll(x);
        res.w[W - 1] = x << lz;
        res.exp = 64 - lz;
        res.sign = 1;
        return res;
    }

    BigFloat mul_u64(uint64_t x) const {
        if (sign == 0 || x == 0) return zero();
        uint64_t t[W];
        uint64_t carry = 0;
        for (int i = 0; i < W; ++i) {
            __uint128_t cur = (__uint128_t)w[i] * x + carry;
            t[i] = (uint64_t)cur;
            carry = (uint64_t)(cur >> 64);
        }
        BigFloat res;
        res.sign = sign;
        if (carry == 0) {
            for (int i = 0; i < W; ++i) res.w[i] = t[i];
            res.exp = exp;
        } else {
            int lz = __builtin_clzll(carry);
            int shift = 64 - lz;
            if (lz == 0) {
                for (int i = 0; i < W - 1; ++i) res.w[i] = t[i + 1];
                res.w[W - 1] = carry;
            } else {
                for (int i = 0; i < W - 1; ++i) {
                    res.w[i] = (t[i + 1] << lz) | (t[i] >> shift);
                }
                res.w[W - 1] = (carry << lz) | (t[W - 1] >> shift);
            }
            res.exp = exp + shift;
        }
        return res;
    }

    BigFloat div_u64(uint64_t x) const {
        if (sign == 0) return zero();
        uint64_t q[W + 1];
        uint64_t rem = 0;
        for (int i = W - 1; i >= 0; --i) {
            __uint128_t cur = ((__uint128_t)rem << 64) | w[i];
            q[i + 1] = (uint64_t)(cur / x);
            rem = (uint64_t)(cur % x);
        }
        q[0] = (uint64_t)(((__uint128_t)rem << 64) / x);

        BigFloat res;
        res.sign = sign;
        if (q[W] > 0) {
            int lz = __builtin_clzll(q[W]);
            if (lz == 0) {
                for (int i = 0; i < W; ++i) res.w[i] = q[i + 1];
                res.exp = exp;
            } else {
                int rlz = 64 - lz;
                for (int i = 0; i < W; ++i) {
                    res.w[i] = (q[i + 1] << lz) | (q[i] >> rlz);
                }
                res.exp = exp - lz;
            }
        } else {
            for (int i = 0; i < W; ++i) res.w[i] = q[i];
            res.exp = exp - 64;
        }
        return res;
    }

    static int cmp_abs(const BigFloat& a, const BigFloat& b) {
        if (a.exp != b.exp) return (a.exp < b.exp) ? -1 : 1;
        for (int i = W - 1; i >= 0; --i) {
            if (a.w[i] != b.w[i]) return (a.w[i] < b.w[i]) ? -1 : 1;
        }
        return 0;
    }

    static BigFloat add_same_sign(const BigFloat& a, const BigFloat& b) {
        if (a.sign == 0) return b;
        if (b.sign == 0) return a;
        const BigFloat* hi = &a;
        const BigFloat* lo = &b;
        if (hi->exp < lo->exp) swap(hi, lo);
        int32_t diff = hi->exp - lo->exp;
        if (diff >= 64 * W) return *hi;

        int wd = diff >> 6;
        int bd = diff & 63;
        BigFloat res;
        res.sign = hi->sign;
        res.exp = hi->exp;
        uint64_t carry = 0;

        if (bd == 0) {
            for (int i = 0; i < W; ++i) {
                uint64_t lv = (i + wd < W) ? lo->w[i + wd] : 0;
                __uint128_t s = (__uint128_t)hi->w[i] + lv + carry;
                res.w[i] = (uint64_t)s;
                carry = (uint64_t)(s >> 64);
            }
        } else {
            int rbd = 64 - bd;
            for (int i = 0; i < W; ++i) {
                uint64_t lv = 0;
                if (i + wd < W) lv = lo->w[i + wd] >> bd;
                if (i + wd + 1 < W) lv |= lo->w[i + wd + 1] << rbd;
                __uint128_t s = (__uint128_t)hi->w[i] + lv + carry;
                res.w[i] = (uint64_t)s;
                carry = (uint64_t)(s >> 64);
            }
        }

        if (carry) {
            for (int i = 0; i < W - 1; ++i) {
                res.w[i] = (res.w[i] >> 1) | (res.w[i + 1] << 63);
            }
            res.w[W - 1] = (res.w[W - 1] >> 1) | (1ULL << 63);
            res.exp += 1;
        }
        return res;
    }

    static BigFloat add(const BigFloat& a, const BigFloat& b) {
        if (a.sign == 0) return b;
        if (b.sign == 0) return a;
        if (a.sign == b.sign) return add_same_sign(a, b);

        int c = cmp_abs(a, b);
        if (c == 0) return zero();
        const BigFloat* hi = (c > 0) ? &a : &b;
        const BigFloat* lo = (c > 0) ? &b : &a;

        int32_t diff = hi->exp - lo->exp;
        if (diff >= 64 * W) return *hi;

        int wd = diff >> 6;
        int bd = diff & 63;
        int rbd = 64 - bd;

        BigFloat res;
        res.sign = hi->sign;
        res.exp = hi->exp;
        uint64_t borrow = 0;

        for (int i = 0; i < W; ++i) {
            uint64_t lv = 0;
            if (bd == 0) {
                if (i + wd < W) lv = lo->w[i + wd];
            } else {
                if (i + wd < W) lv = lo->w[i + wd] >> bd;
                if (i + wd + 1 < W) lv |= lo->w[i + wd + 1] << rbd;
            }
            __uint128_t sub_val = (__uint128_t)lv + borrow;
            if ((__uint128_t)hi->w[i] >= sub_val) {
                res.w[i] = (uint64_t)((__uint128_t)hi->w[i] - sub_val);
                borrow = 0;
            } else {
                res.w[i] = (uint64_t)((((__uint128_t)1 << 64) + hi->w[i]) - sub_val);
                borrow = 1;
            }
        }

        int top = W - 1;
        while (top >= 0 && res.w[top] == 0) --top;
        if (top < 0) return zero();

        int lz = __builtin_clzll(res.w[top]);
        int wshift = (W - 1) - top;
        if (wshift > 0 || lz > 0) {
            uint64_t tmp[W] = {};
            if (lz == 0) {
                for (int i = W - 1; i >= wshift; --i) {
                    tmp[i] = res.w[i - wshift];
                }
            } else {
                int rlz = 64 - lz;
                for (int i = W - 1; i >= wshift; --i) {
                    uint64_t v = res.w[i - wshift] << lz;
                    if (i - wshift - 1 >= 0) v |= res.w[i - wshift - 1] >> rlz;
                    tmp[i] = v;
                }
            }
            for (int i = 0; i < W; ++i) res.w[i] = tmp[i];
            res.exp -= wshift * 64 + lz;
        }
        return res;
    }

    static BigFloat mul(const BigFloat& a, const BigFloat& b) {
        if (a.sign == 0 || b.sign == 0) return zero();
        uint64_t p[2 * W] = {};
        for (int i = 0; i < W; ++i) {
            if (a.w[i] == 0) continue;
            uint64_t carry = 0;
            for (int j = 0; j < W; ++j) {
                __uint128_t cur = (__uint128_t)a.w[i] * b.w[j] + p[i + j] + carry;
                p[i + j] = (uint64_t)cur;
                carry = (uint64_t)(cur >> 64);
            }
            p[i + W] += carry;
        }
        BigFloat res;
        res.sign = a.sign * b.sign;
        if (p[2 * W - 1] >> 63) {
            for (int i = 0; i < W; ++i) res.w[i] = p[i + W];
            res.exp = a.exp + b.exp;
        } else {
            for (int i = 0; i < W; ++i) {
                res.w[i] = (p[i + W] << 1) | (p[i + W - 1] >> 63);
            }
            res.exp = a.exp + b.exp - 1;
        }
        return res;
    }

    long double to_long_double() const {
        if (sign == 0) return 0.0L;
        long double v = ldexpl((long double)w[W - 1], exp - 64);
        if constexpr (W >= 2) {
            v += ldexpl((long double)w[W - 2], exp - 128);
        }
        return sign < 0 ? -v : v;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    uint64_t m;
    if (!(cin >> n >> m)) return 0;

    // Precompute Pascal's triangle C[i][j] up to n.
    vector<vector<BigFloat>> C(n + 1, vector<BigFloat>(n + 1, BigFloat::zero()));
    for (int i = 0; i <= n; ++i) {
        C[i][0] = BigFloat::from_u64(1);
        for (int j = 1; j <= i; ++j) {
            C[i][j] = BigFloat::add_same_sign(C[i - 1][j - 1], C[i - 1][j]);
        }
    }

    // Step 1: Compute A[r] = sum_{x >= 1} P(d_1 >= x, ..., d_r >= x) for r = 1..n.
    vector<BigFloat> A(n + 1, BigFloat::zero());
    vector<BigFloat> a(n + 1);

    for (int r = 1; r <= n; ++r) {
        uint64_t L = (m - (uint64_t)n) / (uint64_t)r;
        uint64_t q = (m - (uint64_t)n) % (uint64_t)r;
        int K = (int)min<uint64_t>((uint64_t)n, L);

        a[0] = BigFloat::from_u64(1);
        for (int j = 1; j <= n; ++j) {
            int hi = min(j, K);
            if (j <= K) {
                a[j] = a[j - 1].mul_u64((uint64_t)r * (uint64_t)j);
                hi = j - 1;
            }
            for (int k = hi; k >= 1; --k) {
                uint64_t rk = (uint64_t)r * (uint64_t)k;
                BigFloat t1 = a[k].mul_u64(q + (uint64_t)j + rk);
                BigFloat t2 = a[k - 1].mul_u64(rk);
                a[k] = BigFloat::add_same_sign(t1, t2);
            }
            a[0] = a[0].mul_u64(q + (uint64_t)j);
        }

        BigFloat binom = BigFloat::from_u64(L + 1); // C(L + 1, 1)
        BigFloat sum = BigFloat::zero();
        for (int k = 0; k <= K; ++k) {
            if (k > 0) {
                binom = binom.mul_u64(L + 1 - (uint64_t)k).div_u64((uint64_t)k + 1);
            }
            sum = BigFloat::add_same_sign(sum, BigFloat::mul(a[k], binom));
        }

        for (int j = 0; j < n; ++j) {
            sum = sum.div_u64(m - (uint64_t)j);
        }
        A[r] = sum;
    }

    // Step 2: Compute E[b_i] via inclusion-exclusion.
    vector<BigFloat> B(n + 1);
    for (int r = 1; r <= n; ++r) {
        B[r] = BigFloat::mul(C[n][r], A[r]);
    }

    vector<BigFloat> Eb(n + 1, BigFloat::zero());
    for (int k = 1; k <= n; ++k) {
        BigFloat val = BigFloat::zero();
        for (int r = k; r <= n; ++r) {
            BigFloat term = BigFloat::mul(C[r - 1][k - 1], B[r]);
            if ((r - k) & 1) term.sign = -term.sign;
            val = BigFloat::add(val, term);
        }
        Eb[n - k + 1] = val;
    }

    // Step 3: Prefix sums give E[c_i].
    cout << fixed << setprecision(10);
    BigFloat pref = BigFloat::zero();
    for (int i = 1; i <= n; ++i) {
        pref = BigFloat::add(pref, Eb[i]);
        cout << pref.to_long_double() << '\n';
    }

    return 0;
}

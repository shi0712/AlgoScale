#include <bits/stdc++.h>
using namespace std;

struct BigFloat {
    static constexpr int L = 16;          // 1024-bit significand
    static constexpr int BITS = 64 * L;

    int sign = 0;                         // -1, 0, +1
    long long exp = 0;                    // value = mantissa * 2^exp
    array<uint64_t, L> w{};

    BigFloat() = default;

    explicit BigFloat(long long v) {
        set(v);
    }

    void set(long long v) {
        if (v == 0) {
            sign = 0;
            exp = 0;
            w.fill(0);
            return;
        }
        sign = (v < 0 ? -1 : 1);
        unsigned long long x =
            (v < 0 ? (unsigned long long)(-(v + 1)) + 1ULL
                   : (unsigned long long)v);

        int bit = 63 - __builtin_clzll(x);
        int sh = (BITS - 1) - bit;

        w.fill(0);
        int word = sh / 64;
        int b = sh % 64;
        w[word] |= (uint64_t)(x << b);
        if (b != 0 && word + 1 < L) {
            w[word + 1] |= (uint64_t)(x >> (64 - b));
        }
        exp = -(long long)sh;
    }

    bool isZero() const { return sign == 0; }

    long long magnitudeBit() const {
        if (sign == 0) return LLONG_MIN / 4;
        return exp + BITS;
    }

    static void shiftRightToL(const array<uint64_t, L>& src,
                              long long delta, uint64_t* out) {
        fill(out, out + L, 0ULL);
        if (delta >= BITS) return;
        if (delta < 0) delta = 0;

        int ws = int(delta / 64);
        int bs = int(delta % 64);

        for (int j = 0; j < L; ++j) {
            int idx = j + ws;
            uint64_t lo = 0, hi = 0;
            if (idx < L) lo = src[idx] >> bs;
            if (bs != 0 && idx + 1 < L) hi = src[idx + 1] << (64 - bs);
            out[j] = lo | hi;
        }
    }

    // Normalizes an integer stored in raw[0..len-1], whose value is rawInt * 2^rawExp.
    // sign must already be set (unless rawInt is zero).
    void normalizeFrom(const uint64_t* raw, int len, long long rawExp) {
        int hi = len - 1;
        while (hi >= 0 && raw[hi] == 0) --hi;
        if (hi < 0) {
            sign = 0;
            exp = 0;
            w.fill(0);
            return;
        }

        int bit = 63 - __builtin_clzll(raw[hi]);
        long long h = (long long)hi * 64 + bit;
        long long sh = h - (BITS - 1);

        uint64_t out[L] = {};

        if (sh >= 0) {
            int ws = int(sh / 64);
            int bs = int(sh % 64);
            for (int j = 0; j < L; ++j) {
                int idx = ws + j;
                uint64_t lo = 0, hi2 = 0;
                if (idx < len) lo = raw[idx] >> bs;
                if (bs != 0 && idx + 1 < len) hi2 = raw[idx + 1] << (64 - bs);
                out[j] = lo | hi2;
            }
        } else {
            long long left = -sh;
            for (int i = 0; i < len; ++i) {
                if (raw[i] == 0) continue;
                long long dst = (long long)i * 64 + left;
                int word = int(dst / 64);
                int bs = int(dst % 64);
                if (word < L) out[word] |= raw[i] << bs;
                if (bs != 0 && word + 1 < L) out[word + 1] |= raw[i] >> (64 - bs);
            }
        }

        for (int i = 0; i < L; ++i) w[i] = out[i];
        exp = rawExp + sh;
    }

    BigFloat operator-() const {
        BigFloat r = *this;
        r.sign = -r.sign;
        return r;
    }

    BigFloat& operator+=(const BigFloat& b) {
        if (b.sign == 0) return *this;
        if (sign == 0) {
            *this = b;
            return *this;
        }

        long long eCommon = max(exp, b.exp);
        uint64_t A[L], B[L];
        shiftRightToL(this->w, eCommon - this->exp, A);
        shiftRightToL(b.w, eCommon - b.exp, B);

        BigFloat res;
        uint64_t raw[L + 1] = {};

        if (sign == b.sign) {
            unsigned __int128 carry = 0;
            for (int i = 0; i < L; ++i) {
                unsigned __int128 cur =
                    (unsigned __int128)A[i] + B[i] + carry;
                raw[i] = (uint64_t)cur;
                carry = cur >> 64;
            }
            raw[L] = (uint64_t)carry;
            res.sign = sign;
            res.normalizeFrom(raw, L + 1, eCommon);
        } else {
            int cmp = 0;
            for (int i = L - 1; i >= 0; --i) {
                if (A[i] != B[i]) {
                    cmp = (A[i] > B[i] ? 1 : -1);
                    break;
                }
            }
            if (cmp == 0) {
                *this = BigFloat();
                return *this;
            }

            const uint64_t* larger = (cmp > 0 ? A : B);
            const uint64_t* smaller = (cmp > 0 ? B : A);
            res.sign = (cmp > 0 ? sign : b.sign);

            unsigned __int128 borrow = 0;
            for (int i = 0; i < L; ++i) {
                unsigned __int128 lhs = larger[i];
                unsigned __int128 rhs = (unsigned __int128)smaller[i] + borrow;
                if (lhs >= rhs) {
                    raw[i] = (uint64_t)(lhs - rhs);
                    borrow = 0;
                } else {
                    raw[i] = (uint64_t)(((unsigned __int128)1 << 64) + lhs - rhs);
                    borrow = 1;
                }
            }
            raw[L] = 0;
            res.normalizeFrom(raw, L + 1, eCommon);
        }

        *this = res;
        return *this;
    }

    BigFloat& operator-=(const BigFloat& b) {
        return (*this += (-b));
    }

    BigFloat operator+(const BigFloat& b) const {
        BigFloat r = *this;
        r += b;
        return r;
    }

    BigFloat operator-(const BigFloat& b) const {
        BigFloat r = *this;
        r -= b;
        return r;
    }

    BigFloat operator*(const BigFloat& b) const {
        if (sign == 0 || b.sign == 0) return BigFloat();

        uint64_t raw[2 * L] = {};
        for (int i = 0; i < L; ++i) {
            unsigned __int128 carry = 0;
            for (int j = 0; j < L; ++j) {
                unsigned __int128 cur =
                    (unsigned __int128)w[i] * b.w[j] + raw[i + j] + carry;
                raw[i + j] = (uint64_t)cur;
                carry = cur >> 64;
            }
            raw[i + L] = (uint64_t)carry;
        }

        BigFloat r;
        r.sign = sign * b.sign;
        r.normalizeFrom(raw, 2 * L, exp + b.exp);
        return r;
    }

    // Multiply by a nonnegative integer d < 2^64.
    void mulSmall(uint64_t d) {
        if (sign == 0 || d == 0) {
            if (d == 0) {
                sign = 0;
                exp = 0;
                w.fill(0);
            }
            return;
        }
        if (d == 1) return;

        uint64_t raw[L + 1] = {};
        unsigned __int128 carry = 0;
        for (int i = 0; i < L; ++i) {
            unsigned __int128 cur = (unsigned __int128)w[i] * d + carry;
            raw[i] = (uint64_t)cur;
            carry = cur >> 64;
        }
        raw[L] = (uint64_t)carry;
        normalizeFrom(raw, L + 1, exp);
    }

    // Divide by a positive integer d < 2^64.
    void divSmall(uint64_t d) {
        if (sign == 0 || d == 1) return;

        uint64_t dividend[L + 1] = {};
        dividend[0] = 0;
        for (int i = 0; i < L; ++i) dividend[i + 1] = w[i];

        uint64_t quotient[L + 1] = {};
        uint64_t rem = 0;

        for (int i = L; i >= 0; --i) {
            unsigned __int128 cur =
                ((unsigned __int128)rem << 64) | dividend[i];
            quotient[i] = (uint64_t)(cur / d);
            rem = (uint64_t)(cur % d);
        }

        normalizeFrom(quotient, L + 1, exp - 64);
    }

    long double toLongDouble() const {
        if (sign == 0) return 0.0L;

        long double frac =
            ldexpl((long double)w[L - 1], -63) +
            ldexpl((long double)w[L - 2], -127);

        long double val = ldexpl(frac, exp + BITS - 1);
        return (sign > 0 ? val : -val);
    }
};

static inline void trackMax(const BigFloat& x, long long& mx) {
    if (!x.isZero()) mx = max(mx, x.magnitudeBit());
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    long long mInput;
    cin >> n >> mInput;
    uint64_t m = (uint64_t)mInput;

    // eM[k] = elementary symmetric polynomial of degree k
    // of 1/(m-i), i=0..n-1.
    vector<BigFloat> eM(n + 1);
    eM[0] = BigFloat(1);

    BigFloat invD(1);
    for (int i = 0; i < n; ++i) {
        uint64_t d = m - (uint64_t)i;

        for (int k = i + 1; k >= 1; --k) {
            BigFloat tmp = eM[k - 1];
            tmp.divSmall(d);
            eM[k] += tmp;
        }

        BigFloat rec(1);
        rec.divSmall(d);
        invD = invD * rec;
    }

    // Precompute elementary symmetric polynomials for consecutive
    // denominators [z-n+1, z], z = n .. 2n-1.
    vector<vector<BigFloat>> eZ(n, vector<BigFloat>(n + 1));

    eZ[0][0] = BigFloat(1);  // z = n, denominators 1..n
    for (int j = 1; j <= n; ++j) {
        for (int k = j; k >= 1; --k) {
            BigFloat tmp = eZ[0][k - 1];
            tmp.divSmall((uint64_t)j);
            eZ[0][k] += tmp;
        }
    }

    for (int z = n + 1; z <= 2 * n - 1; ++z) {
        int oldIdx = (z - 1) - n;
        int newIdx = z - n;
        uint64_t removed = (uint64_t)(z - n); // old smallest denominator
        uint64_t added = (uint64_t)z;

        vector<BigFloat> qpoly(n + 1);
        qpoly[0] = eZ[oldIdx][0];

        for (int k = 1; k <= n; ++k) {
            BigFloat tmp = qpoly[k - 1];
            tmp.divSmall(removed);
            qpoly[k] = eZ[oldIdx][k] - tmp;
        }

        eZ[newIdx][0] = qpoly[0];
        for (int k = 1; k <= n; ++k) {
            BigFloat tmp = qpoly[k - 1];
            tmp.divSmall(added);
            eZ[newIdx][k] = qpoly[k] + tmp;
        }
    }

    // Inverse factorials.
    vector<BigFloat> invFact(n + 2);
    invFact[0] = BigFloat(1);
    for (int i = 1; i <= n + 1; ++i) {
        invFact[i] = invFact[i - 1];
        invFact[i].divSmall((uint64_t)i);
    }

    // beta[k] = B_k / k! from x/(e^x-1).
    vector<BigFloat> beta(n + 2);
    beta[0] = BigFloat(1);
    for (int idx = 1; idx <= n + 1; ++idx) {
        BigFloat sum(0);
        for (int k = 0; k < idx; ++k) {
            sum += beta[k] * invFact[idx - k + 1];
        }
        beta[idx] = -sum;
    }

    // Factorials and gamma_r = beta_{r+1} * r! for odd r.
    vector<BigFloat> fact(n + 2);
    fact[0] = BigFloat(1);
    for (int i = 1; i <= n + 1; ++i) {
        fact[i] = fact[i - 1];
        fact[i].mulSmall((uint64_t)i);
    }

    vector<BigFloat> gamma(n + 1);
    for (int r = 1; r <= n; r += 2) {
        gamma[r] = beta[r + 1] * fact[r];
    }

    // Binomial coefficients C(i,j) as BigFloat.
    vector<vector<BigFloat>> comb(n + 1, vector<BigFloat>(n + 1));
    comb[0][0] = BigFloat(1);
    for (int i = 1; i <= n; ++i) {
        comb[i][0] = BigFloat(1);
        comb[i][i] = BigFloat(1);
        for (int j = 1; j < i; ++j) {
            comb[i][j] = comb[i - 1][j - 1] + comb[i - 1][j];
        }
    }

    auto directSum = [&](uint64_t s, uint64_t Q) -> BigFloat {
        if (Q == 0) return BigFloat(1);

        BigFloat sum(0);

        // For large s, computing the falling factorial directly is faster.
        if (2 * s > (uint64_t)n + 16) {
            for (uint64_t q = 0; q <= Q; ++q) {
                uint64_t z = m - s * q;
                BigFloat num(1);
                for (int i = 0; i < n; ++i) {
                    num.mulSmall(z - (uint64_t)i);
                }
                BigFloat cur = num * invD;
                sum += cur;
            }
            return sum;
        }

        // Ratio-based recurrence:
        // f(z-s)/f(z) =
        // product_{j=0}^{s-1}(z-n-s+1+j) / product_{j=0}^{s-1}(z-s+1+j).
        BigFloat cur(1);
        sum = BigFloat(1);
        uint64_t z = m;

        for (uint64_t q = 0; q < Q; ++q) {
            for (uint64_t j = 0; j < s; ++j) {
                uint64_t num = z - (uint64_t)n - s + 1 + j;
                uint64_t den = z - s + 1 + j;
                cur.mulSmall(num);
                cur.divSmall(den);
            }
            z -= s;
            sum += cur;
        }

        return sum;
    };

    // S[s] = (1 / C(m,n)) * sum_{q>=0} C(m-sq,n).
    vector<BigFloat> S(n + 1);

    for (int sInt = 1; sInt <= n; ++sInt) {
        uint64_t s = (uint64_t)sInt;
        uint64_t Q = (m - (uint64_t)n) / s;

        if (Q <= 30) {
            S[sInt] = directSum(s, Q);
            continue;
        }

        uint64_t z = m - s * Q; // n <= z <= n+s-1 <= 2n-1
        int zIdx = int(z - (uint64_t)n);

        // f(Q) = C(z,n)/C(m,n).
        BigFloat numerator(1);
        for (int i = 0; i < n; ++i) {
            numerator.mulSmall(z - (uint64_t)i);
        }
        BigFloat fQ = numerator * invD;

        long long maxTermBits = LLONG_MIN / 4;

        // Integral part:
        // Q * sum_k (-1)^k e_k * (sQ)^k / (k+1).
        BigFloat sumInt(0);
        BigFloat powSQ(1);
        uint64_t sQ = s * Q;

        for (int k = 0; k <= n; ++k) {
            BigFloat term = eM[k] * powSQ;
            term.divSmall((uint64_t)(k + 1));
            trackMax(term, maxTermBits);

            if (k & 1) sumInt -= term;
            else sumInt += term;

            if (k < n) powSQ.mulSmall(sQ);
        }

        BigFloat result = sumInt;
        result.mulSmall(Q);

        // Endpoint average (f(0)+f(Q))/2.
        BigFloat avg = BigFloat(1) + fQ;
        avg.divSmall(2);
        result += avg;

        // Euler-Maclaurin odd derivative corrections.
        BigFloat powS((long long)s); // s^r for r=1
        const uint64_t s2 = s * s;

        for (int r = 1; r <= n; r += 2) {
            BigFloat endpointPart = fQ * eZ[zIdx][r];
            BigFloat diff = eM[r] - endpointPart;

            BigFloat term = diff * powS;
            term = term * gamma[r];

            trackMax(term, maxTermBits);
            result += term;

            if (r + 2 <= n) powS.mulSmall(s2);
        }

        // If intermediate terms were too large, use direct summation
        // to avoid losing too many bits through cancellation.
        static constexpr long long LIMIT_BITS = 420;
        if (maxTermBits > LIMIT_BITS) {
            S[sInt] = directSum(s, Q);
        } else {
            S[sInt] = result;
        }
    }

    // T[s] = C(n,s) * S[s].
    vector<BigFloat> T(n + 1);
    for (int s = 1; s <= n; ++s) {
        T[s] = comb[n][s] * S[s];
    }

    // E[b_j], where k = n-j+1:
    // E[b_j] = sum_{s=k}^n (-1)^(s-k) C(s-1,k-1) C(n,s) S[s].
    vector<BigFloat> Eb(n + 1);
    for (int k = 1; k <= n; ++k) {
        BigFloat val(0);
        for (int s = k; s <= n; ++s) {
            BigFloat term = comb[s - 1][k - 1] * T[s];
            if ((s - k) & 1) val -= term;
            else val += term;
        }
        int j = n - k + 1;
        Eb[j] = val;
    }

    // c_i = b_1 + ... + b_i.
    BigFloat cumulative(0);
    cout << fixed << setprecision(10);

    for (int i = 1; i <= n; ++i) {
        cumulative += Eb[i];
        long double ans = cumulative.toLongDouble();
        if (fabsl(ans) < 1e-12L) ans = 0;
        cout << ans << '\n';
    }

    return 0;
}

#include <bits/stdc++.h>
using namespace std;

constexpr uint32_t MOD = 998244353;
constexpr int MAXN = 1000;

constexpr uint32_t get_neg_minv() {
    uint32_t inv = 1;
    for (int i = 0; i < 5; ++i) {
        inv *= 2u - MOD * inv;
    }
    return -inv; // MOD * (-inv) == -1 (mod 2^32)
}

constexpr uint32_t NEG_MINV = get_neg_minv();
constexpr uint32_t R_MOD = (1ULL << 32) % MOD;
constexpr uint32_t R2 = (uint64_t(R_MOD) * R_MOD) % MOD;

inline uint32_t reduce(uint64_t x) {
    uint32_t q = uint32_t(x) * NEG_MINV;
    uint32_t a = uint32_t((x + uint64_t(q) * MOD) >> 32);
    return a >= MOD ? a - MOD : a;
}

inline uint32_t to_mont(uint32_t x) {
    return reduce(uint64_t(x) * R2);
}

inline uint32_t from_mont(uint32_t x) {
    return reduce(x);
}

inline uint32_t mul(uint32_t a, uint32_t b) {
    return reduce(uint64_t(a) * b);
}

inline uint32_t add(uint32_t a, uint32_t b) {
    uint32_t s = a + b;
    return s >= MOD ? s - MOD : s;
}

inline uint32_t sub(uint32_t a, uint32_t b) {
    uint32_t s = a - b;
    return a < b ? s + MOD : s;
}

uint32_t mod_pow(uint32_t base, uint32_t exp) {
    uint32_t res = to_mont(1);
    while (exp > 0) {
        if (exp & 1) res = mul(res, base);
        base = mul(base, base);
        exp >>= 1;
    }
    return res;
}

// Fast I/O
namespace FastIO {
    constexpr size_t BUF_SIZE = 1 << 20;
    char ibuf[BUF_SIZE], obuf[BUF_SIZE];
    size_t ipos = 0, ilen = 0, opos = 0;

    inline char next_char() {
        if (ipos == ilen) {
            ilen = fread(ibuf, 1, BUF_SIZE, stdin);
            ipos = 0;
            if (ilen == 0) return EOF;
        }
        return ibuf[ipos++];
    }

    inline bool read_int(int &x) {
        char c = next_char();
        while (c != EOF && (c < '0' || c > '9')) c = next_char();
        if (c == EOF) return false;
        x = 0;
        while (c >= '0' && c <= '9') {
            x = x * 10 + (c - '0');
            c = next_char();
        }
        return true;
    }

    inline void flush() {
        if (opos) {
            fwrite(obuf, 1, opos, stdout);
            opos = 0;
        }
    }

    inline void write_uint(uint32_t x) {
        if (opos > BUF_SIZE - 32) flush();
        if (x == 0) {
            obuf[opos++] = '0';
            obuf[opos++] = '\n';
            return;
        }
        char tmp[16];
        int len = 0;
        while (x > 0) {
            tmp[len++] = char('0' + (x % 10));
            x /= 10;
        }
        while (len--) obuf[opos++] = tmp[len];
        obuf[opos++] = '\n';
    }
}

uint32_t F[MAXN + 1][MAXN + 1]; // F[m][n] = f(n, m) in Montgomery form
uint32_t P[MAXN + 1][MAXN + 1]; // P[n][j] = [m^j] f(n, m) in Montgomery form
uint32_t S[MAXN + 1][MAXN + 1]; // Signed Stirling numbers of the first kind (Montgomery)
uint32_t inv_mont[MAXN + 2];
uint32_t inv_fact[MAXN + 1];

void precompute() {
    const uint32_t ONE = to_mont(1);

    // Precompute modular inverses and inverse factorials in Montgomery form
    inv_mont[1] = ONE;
    for (int i = 2; i <= MAXN + 1; ++i) {
        inv_mont[i] = mul(to_mont(MOD - MOD / i), inv_mont[MOD % i]);
    }
    inv_fact[0] = ONE;
    for (int i = 1; i <= MAXN; ++i) {
        inv_fact[i] = mul(inv_fact[i - 1], inv_mont[i]);
    }

    // Compute F[m][n] for 1 <= m, n <= MAXN
    static uint32_t A[MAXN + 1], B[MAXN + 1];
    for (int m = 1; m <= MAXN; ++m) {
        uint32_t mm = to_mont(m);
        uint32_t pw = mm;
        A[0] = 0;
        for (int n = 1; n <= MAXN; ++n) {
            A[n] = pw;
            pw = mul(pw, mm);
        }

        for (int v = 1; v <= m; ++v) {
            int k = m - v;
            uint32_t km = to_mont(k);
            uint32_t ik = inv_mont[k + 1];
            const uint32_t* Fprev = F[v - 1];
            B[0] = 0;
            uint32_t prev_a = 0, prev_b = 0;
            for (int n = 1; n <= MAXN; ++n) {
                uint32_t cur_a = A[n];
                uint32_t t1 = mul(km, sub(prev_b, prev_a));
                uint32_t t2 = mul(ik, sub(Fprev[n - 1], prev_a));
                uint32_t cur_b = add(add(cur_a, t1), t2);
                B[n] = cur_b;
                prev_a = cur_a;
                prev_b = cur_b;
            }
            memcpy(A, B, (MAXN + 1) * sizeof(uint32_t));
        }
        memcpy(F[m], A, (MAXN + 1) * sizeof(uint32_t));
    }

    // Precompute signed Stirling numbers of the first kind
    S[0][0] = ONE;
    for (int k = 1; k <= MAXN; ++k) {
        uint32_t km1 = to_mont(k - 1);
        for (int j = 1; j <= k; ++j) {
            S[k][j] = sub(S[k - 1][j - 1], mul(km1, S[k - 1][j]));
        }
    }

    // Interpolate polynomials P[n][0..n]
    static uint32_t diff[MAXN + 1];
    for (int n = 1; n <= MAXN; ++n) {
        for (int m = 0; m <= n; ++m) {
            diff[m] = F[m][n];
        }
        for (int k = 1; k <= n; ++k) {
            for (int m = n; m >= k; --m) {
                diff[m] = sub(diff[m], diff[m - 1]);
            }
        }
        uint32_t* Pn = P[n];
        for (int k = 1; k <= n; ++k) {
            uint32_t c = mul(diff[k], inv_fact[k]);
            if (c == 0) continue;
            const uint32_t* Sk = S[k];
            for (int j = 1; j <= k; ++j) {
                Pn[j] = add(Pn[j], mul(c, Sk[j]));
            }
        }
    }
}

int main() {
    precompute();

    int T;
    if (!FastIO::read_int(T)) return 0;

    while (T--) {
        int n, m_raw;
        FastIO::read_int(n);
        FastIO::read_int(m_raw);

        uint32_t m = uint32_t(m_raw) % MOD;
        if (m == 0) {
            FastIO::write_uint(0);
            continue;
        }

        uint32_t m1 = to_mont(m);
        uint32_t m2 = mul(m1, m1);
        uint32_t m4 = mul(m2, m2);

        const uint32_t* coef = P[n];
        uint32_t r0 = 0, r1 = 0, r2 = 0, r3 = 0;
        int k = n;
        for (; k >= 4; k -= 4) {
            r0 = add(mul(r0, m4), coef[k]);
            r1 = add(mul(r1, m4), coef[k - 1]);
            r2 = add(mul(r2, m4), coef[k - 2]);
            r3 = add(mul(r3, m4), coef[k - 3]);
        }

        uint32_t res = add(mul(add(mul(add(mul(r0, m1), r1), m1), r2), m1), r3);
        for (; k >= 0; --k) {
            res = add(mul(res, m1), coef[k]);
        }

        FastIO::write_uint(from_mont(res));
    }

    FastIO::flush();
    return 0;
}

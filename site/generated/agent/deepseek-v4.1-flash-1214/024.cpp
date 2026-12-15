// Queue Sorting
//
// A sequence b is valid  <=>  b can be partitioned into 2 nondecreasing
// subsequences  <=>  b has no strictly decreasing subsequence of length 3.
// (Insert b into the 2 queues, then merge the two queues' contents; the output
// is forced to be the sorted multiset, so each queue must be nondecreasing.)
//
// Counting multiset permutations with content alpha = (a_1,...,a_n) avoiding a
// strictly decreasing subsequence of length 3:  RSK gives
//      answer = sum_{ q = 0 .. m/2 }  K_{(m-q, q), alpha} * f^{(m-q, q)}
// where K is a Kostka number and f is the number of SYT of the shape.
//
// For a two-row shape, K_{(m-q,q), alpha} equals the number of Gelfand-Tsetlin
// patterns, i.e. the multiplicity of the SL_2 irrep V_{m-2q} in the tensor
// product tensor_i V_{a_i}.  Writing chi_a(z) = z^a + z^{a-2} + ... + z^{-a},
//      P(z) = prod_i chi_{a_i}(z),
//      K_{(m-q,q),alpha} = [z^{m-2q}]P(z) - [z^{m-2q+2}]P(z).
// With w = z^2 and Q(w) = prod_i (1 + w + ... + w^{a_i}):
//      [z^{m-2q}] P(z) = [w^q] Q(w) =: R_q.
// Hence K_{(m-q,q),alpha} = R_q - R_{q-1}.
//
// Finally f^{(m-q,q)} = C(m,q) - C(m,q-1).
//
// Computing R:  Q(w) = prod_{i:a_i>=1} (1-w^{a_i+1})/(1-w), so with
// n' = #{i : a_i >= 1} and cnt[b] = #{i : a_i+1 = b},
//      log Q(w) = -n' log(1-w) + sum_b cnt[b] log(1-w^b)
//      [w^j] log Q = (1/j) * ( n' - sum_{b | j} cnt[b]*b ).
// Then Q = exp(log Q) via NTT (mod 998244353), truncated to degree m/2.

#include <bits/stdc++.h>
using namespace std;

static const int MOD = 998244353;
static const int PRIMITIVE_ROOT = 3;

static int mod_pow(long long a, long long e) {
    long long r = 1;
    a %= MOD;
    while (e) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return (int)r;
}

typedef vector<int> vi;

static vi rev_cache;
static vi roots_cache{0, 1};

static void ensure_rev(int n) {
    if ((int)rev_cache.size() == n) return;
    int k = __builtin_ctz(n);
    rev_cache.assign(n, 0);
    for (int i = 1; i < n; i++)
        rev_cache[i] = (rev_cache[i >> 1] >> 1) | ((i & 1) << (k - 1));
}

static void ensure_roots(int n) {
    if ((int)roots_cache.size() >= n) return;
    int k = __builtin_ctz((int)roots_cache.size());
    roots_cache.resize(n);
    while ((1 << k) < n) {
        int e = mod_pow(PRIMITIVE_ROOT, (MOD - 1) >> (k + 1));
        for (int i = 1 << (k - 1); i < (1 << k); i++) {
            roots_cache[2 * i] = roots_cache[i];
            roots_cache[2 * i + 1] = (long long)roots_cache[i] * e % MOD;
        }
        k++;
    }
}

static void ntt(vi &a, bool invert) {
    int n = (int)a.size();
    ensure_rev(n);
    ensure_roots(n);
    const vi &rev = rev_cache;
    const vi &roots = roots_cache;
    for (int i = 0; i < n; i++)
        if (i < rev[i]) swap(a[i], a[rev[i]]);
    for (int len = 1; len < n; len <<= 1) {
        for (int i = 0; i < n; i += 2 * len) {
            for (int j = 0; j < len; j++) {
                int z = (long long)a[i + j + len] * roots[len + j] % MOD;
                int x = a[i + j];
                int v = x - z; if (v < 0) v += MOD;
                int u = x + z; if (u >= MOD) u -= MOD;
                a[i + j + len] = v;
                a[i + j] = u;
            }
        }
    }
    if (invert) {
        reverse(a.begin() + 1, a.end());
        int inv_n = mod_pow(n, MOD - 2);
        for (int &x : a) x = (long long)x * inv_n % MOD;
    }
}

// multiply a and b, result truncated to at most `need` coefficients
static vi mul_trunc(const vi &a, const vi &b, int need) {
    if (a.empty() || b.empty() || need <= 0) return vi();
    int full = (int)a.size() + (int)b.size() - 1;
    int out = min(full, need);
    // small case: naive
    if (min(a.size(), b.size()) <= 32) {
        vi res(out, 0);
        for (size_t i = 0; i < a.size() && (int)i < out; i++) {
            long long ai = a[i];
            if (!ai) continue;
            int lim = (int)min((size_t)(out - i), b.size());
            for (int j = 0; j < lim; j++)
                res[i + j] = (res[i + j] + ai * b[j]) % MOD;
        }
        return res;
    }
    int n = 1;
    while (n < full) n <<= 1;
    vi fa(n, 0), fb(n, 0);
    copy(a.begin(), a.end(), fa.begin());
    copy(b.begin(), b.end(), fb.begin());
    ntt(fa, false);
    ntt(fb, false);
    for (int i = 0; i < n; i++) fa[i] = (long long)fa[i] * fb[i] % MOD;
    ntt(fa, true);
    fa.resize(out);
    return fa;
}

static vi inv_table; // modular inverses of 1..K

static vi poly_inv(const vi &a, int n) {
    // a[0] must be invertible
    vi b(1, mod_pow(a[0], MOD - 2));
    int m = 1;
    while (m < n) {
        int m2 = min(2 * m, n);
        vi f(min((int)a.size(), m2));
        for (int i = 0; i < (int)f.size(); i++) f[i] = a[i];
        vi fb = mul_trunc(f, b, m2);
        for (int &x : fb) if (x) x = MOD - x;
        fb.resize(max((int)fb.size(), 1), 0);
        fb[0] += 2; if (fb[0] >= MOD) fb[0] -= MOD;
        b = mul_trunc(b, fb, m2);
        b.resize(m2, 0);
        m = m2;
    }
    b.resize(n);
    return b;
}

static vi poly_log(const vi &a, int n) {
    // a[0] == 1 (or any invertible); returns log(a) mod x^n, requires a[0]==1
    if (n == 1) return vi(1, 0);
    int da = (int)min((size_t)(n - 1), (a.size() > 1 ? a.size() - 1 : (size_t)0));
    vi der(n - 1, 0);
    for (int i = 1; i <= da; i++) der[i - 1] = (long long)a[i] * i % MOD;
    vi inv = poly_inv(a, n);
    vi prod = mul_trunc(der, inv, n - 1);
    vi res(n, 0);
    for (int i = 1; i < n; i++)
        res[i] = (long long)prod[i - 1] * inv_table[i] % MOD;
    return res;
}

static vi poly_exp(const vi &f, int n) {
    // f[0] must be 0
    vi g(1, 1);
    int m = 1;
    while (m < n) {
        int m2 = min(2 * m, n);
        vi lg = poly_log(g, m2);
        vi h(m2, 0);
        for (int i = 0; i < m2; i++) {
            int fi = (i < (int)f.size()) ? f[i] : 0;
            int v = fi - lg[i];
            if (v < 0) v += MOD;
            h[i] = v;
        }
        h[0]++; if (h[0] >= MOD) h[0] -= MOD;
        g = mul_trunc(g, h, m2);
        g.resize(m2, 0);
        m = m2;
    }
    g.resize(n);
    return g;
}

int main() {
    // fast input
    static char buf[1 << 25];
    size_t len = fread(buf, 1, sizeof(buf), stdin);
    (void)len;
    int n = 0;
    size_t pos = 0;
    auto read_int = [&]() -> int {
        while (pos < len && (buf[pos] < '0' || buf[pos] > '9')) pos++;
        int x = 0;
        while (pos < len && buf[pos] >= '0' && buf[pos] <= '9') {
            x = x * 10 + (buf[pos] - '0');
            pos++;
        }
        return x;
    };
    n = read_int();

    long long m = 0;
    int nprime = 0;
    // We need cnt[b] for b = a_i + 1, only for b <= K = m/2, but m is not known
    // until all a_i are read.  Store the a_i values (<= 1e6 of them).
    vector<int> a(n);
    for (int i = 0; i < n; i++) {
        a[i] = read_int();
        m += a[i];
        if (a[i] >= 1) nprime++;
    }

    int K = (int)(m / 2);
    int N = K + 1; // polynomial size

    // inv_table up to N
    inv_table.assign(max(N, 2) + 1, 0);
    inv_table[1] = 1;
    for (int i = 2; i <= N; i++)
        inv_table[i] = (long long)(MOD - MOD / i) * inv_table[MOD % i] % MOD;

    // cnt[b] for b <= K
    vector<int> cnt(K + 2, 0);
    for (int i = 0; i < n; i++) {
        int b = a[i] + 1;
        if (b <= K) cnt[b]++;
    }
    // S[j] = sum_{b | j} cnt[b] * b
    vector<long long> S(N, 0);
    for (int b = 2; b <= K; b++) {
        if (!cnt[b]) continue;
        long long add = (long long)cnt[b] * b;
        for (int j = b; j <= K; j += b) S[j] += add;
    }

    // L[j] = (nprime - S[j]) / j   (mod MOD)
    vi Lp(N, 0);
    for (int j = 1; j <= K; j++) {
        long long v = (long long)nprime - S[j];
        v %= MOD;
        if (v < 0) v += MOD;
        Lp[j] = (long long)v * inv_table[j] % MOD;
    }

    vi R = poly_exp(Lp, N);

    // factorials up to m
    int M = (int)m;
    vector<int> fact(M + 1), invfact(M + 1);
    fact[0] = 1;
    for (int i = 1; i <= M; i++) fact[i] = (long long)fact[i - 1] * i % MOD;
    invfact[M] = mod_pow(fact[M], MOD - 2);
    for (int i = M; i >= 1; i--) invfact[i - 1] = (long long)invfact[i] * i % MOD;
    auto C = [&](int nn, int kk) -> int {
        if (kk < 0 || kk > nn) return 0;
        return (long long)fact[nn] * invfact[kk] % MOD * invfact[nn - kk] % MOD;
    };

    long long ans = 0;
    for (int q = 0; q <= K; q++) {
        int dq = R[q] - (q ? R[q - 1] : 0);
        if (dq < 0) dq += MOD;
        int fq = C(M, q) - C(M, q - 1);
        if (fq < 0) fq += MOD;
        ans += (long long)dq * fq % MOD;
        if (ans >= MOD) ans -= MOD;
    }
    printf("%lld\n", ans % MOD);
    return 0;
}

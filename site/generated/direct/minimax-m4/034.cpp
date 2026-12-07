#include <bits/stdc++.h>
using namespace std;

using u64 = unsigned long long;

const int MOD = 998244353;
const int PRIMITIVE_ROOT = 3;

int n;
u64 K;
vector<u64> A, B;
vector<int> factv, invfactv;
vector<u64> lowMask;

int mod_pow(int a, int e) {
    long long r = 1;
    long long x = a;
    while (e > 0) {
        if (e & 1) r = r * x % MOD;
        x = x * x % MOD;
        e >>= 1;
    }
    return (int)r;
}

vector<int> roots = {0, 1};
vector<int> invPow2;

void ensure_roots(int n) {
    int k = 1;
    while ((1 << k) < n) {
        int z = mod_pow(PRIMITIVE_ROOT, (MOD - 1) >> (k + 1));
        int old = 1 << k;
        roots.resize(old << 1);
        for (int i = old >> 1; i < old; ++i) {
            roots[2 * i] = roots[i];
            roots[2 * i + 1] = (int)(1LL * roots[i] * z % MOD);
        }
        ++k;
    }
}

void ntt(vector<int>& a, bool invert) {
    int n = (int)a.size();
    if (n == 1) return;

    ensure_roots(n);

    if (invert) {
        reverse(a.begin() + 1, a.end());
    }

    for (int i = 1, j = 0; i < n; ++i) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) swap(a[i], a[j]);
    }

    for (int len = 1; len < n; len <<= 1) {
        int step = len << 1;
        for (int i = 0; i < n; i += step) {
            for (int j = 0; j < len; ++j) {
                int u = a[i + j];
                int v = (int)(1LL * a[i + j + len] * roots[len + j] % MOD);
                int x = u + v;
                if (x >= MOD) x -= MOD;
                int y = u - v;
                if (y < 0) y += MOD;
                a[i + j] = x;
                a[i + j + len] = y;
            }
        }
    }

    if (invert) {
        int inv_n = invPow2[__builtin_ctz((unsigned)n)];
        for (int& x : a) {
            x = (int)(1LL * x * inv_n % MOD);
        }
    }
}

void trim(vector<int>& v) {
    while (v.size() > 1 && v.back() == 0) v.pop_back();
}

// Returns the first limit+1 coefficients of a*b.
vector<int> poly_mul(const vector<int>& a, const vector<int>& b, int limit) {
    if (a.empty() || b.empty()) return vector<int>{0};

    int la = min((int)a.size(), limit + 1);
    int lb = min((int)b.size(), limit + 1);
    int need = min(la + lb - 1, limit + 1);

    if (la == 1) {
        vector<int> c(need);
        for (int i = 0; i < need; ++i) {
            c[i] = (int)(1LL * a[0] * b[i] % MOD);
        }
        trim(c);
        return c;
    }

    if (lb == 1) {
        vector<int> c(need);
        for (int i = 0; i < need; ++i) {
            c[i] = (int)(1LL * a[i] * b[0] % MOD);
        }
        trim(c);
        return c;
    }

    if (1LL * la * lb <= 20000 || min(la, lb) <= 40) {
        vector<int> c(need);
        for (int i = 0; i < la; ++i) {
            if (a[i] == 0) continue;
            int maxj = min(lb, need - i);
            for (int j = 0; j < maxj; ++j) {
                c[i + j] = (int)((c[i + j] + 1LL * a[i] * b[j]) % MOD);
            }
        }
        trim(c);
        return c;
    }

    int full = la + lb - 1;
    int sz = 1;
    while (sz < full) sz <<= 1;

    vector<int> fa(sz), fb(sz);
    copy(a.begin(), a.begin() + la, fa.begin());
    copy(b.begin(), b.begin() + lb, fb.begin());

    ntt(fa, false);
    ntt(fb, false);
    for (int i = 0; i < sz; ++i) {
        fa[i] = (int)(1LL * fa[i] * fb[i] % MOD);
    }
    ntt(fa, true);

    fa.resize(need);
    trim(fa);
    return fa;
}

// Rook polynomial of a complete bipartite graph K_{p,q}.
vector<int> complete_poly(int p, int q) {
    int m = min(p, q);
    vector<int> res(m + 1);
    long long base = 1LL * factv[p] * factv[q] % MOD;

    for (int t = 0; t <= m; ++t) {
        long long v = base;
        v = v * invfactv[p - t] % MOD;
        v = v * invfactv[q - t] % MOD;
        v = v * invfactv[t] % MOD;
        res[t] = (int)v;
    }

    trim(res);
    return res;
}

// If f is the rook polynomial of the forbidden board in a p x q rectangle,
// returns the rook polynomial of its complement.
vector<int> complement_poly(const vector<int>& f, int p, int q) {
    int m = min(p, q);

    if (f.size() == 1) {
        vector<int> res = complete_poly(p, q);
        if (f[0] != 1) {
            for (int& x : res) {
                x = (int)(1LL * x * f[0] % MOD);
            }
        }
        return res;
    }

    int d = min((int)f.size(), m + 1);
    vector<int> transformed(d);

    for (int j = 0; j < d; ++j) {
        long long v = 1LL * f[j] * factv[p - j] % MOD;
        v = v * factv[q - j] % MOD;
        if (j & 1) v = (MOD - v) % MOD;
        transformed[j] = (int)v;
    }

    vector<int> conv = poly_mul(transformed, invfactv, m);

    vector<int> res(m + 1, 0);
    for (int x = 0; x <= m; ++x) {
        int v = (x < (int)conv.size() ? conv[x] : 0);
        long long cur = 1LL * v * invfactv[p - x] % MOD;
        cur = cur * invfactv[q - x] % MOD;
        res[x] = (int)cur;
    }

    trim(res);
    return res;
}

int split_pos(const vector<u64>& v, int l, int r, int bit) {
    auto it = partition_point(
        v.begin() + l,
        v.begin() + r,
        [bit](u64 x) {
            return ((x >> bit) & 1ULL) == 0;
        }
    );
    return (int)(it - v.begin());
}

// Counts values v[i] in [l,r) such that ((c xor v[i]) restricted to bits
// bit..0) is at least the corresponding suffix of K.
int count_ge(const vector<u64>& v, int l, int r, u64 c, int bit) {
    int ans = 0;

    while (l < r) {
        if (bit < 0 || (K & lowMask[bit]) == 0) {
            return ans + (r - l);
        }

        if (r - l <= 32) {
            u64 mask = lowMask[bit];
            u64 threshold = K & mask;
            for (int i = l; i < r; ++i) {
                if (((v[i] ^ c) & mask) >= threshold) ++ans;
            }
            return ans;
        }

        int mid = split_pos(v, l, r, bit);
        int cb = (int)((c >> bit) & 1ULL);
        int kb = (int)((K >> bit) & 1ULL);

        int x0 = cb;
        int x1 = cb ^ 1;

        if (x0 == kb) {
            // The bit-zero part continues; the bit-one part is resolved.
            if (x1 > kb) ans += r - mid;
            r = mid;
        } else {
            // The bit-zero part is resolved; the bit-one part continues.
            if (x0 > kb) ans += mid - l;
            l = mid;
        }

        --bit;
    }

    return ans;
}

struct Result {
    vector<int> ge; // edges with xor >= threshold
    vector<int> lt; // edges with xor < threshold
};

Result solve(int al, int ar, int bl, int br, int bit) {
    int p = ar - al;
    int q = br - bl;

    if (p == 0 || q == 0) {
        return Result{vector<int>{1}, vector<int>{1}};
    }

    if (bit < 0 || (K & lowMask[bit]) == 0) {
        return Result{complete_poly(p, q), vector<int>{1}};
    }

    // All rows have the same neighborhood.
    if (A[al] == A[ar - 1]) {
        int d = count_ge(B, bl, br, A[al], bit);
        return Result{complete_poly(p, d), complete_poly(p, q - d)};
    }

    // All columns have the same neighborhood.
    if (B[bl] == B[br - 1]) {
        int d = count_ge(A, al, ar, B[bl], bit);
        return Result{complete_poly(d, q), complete_poly(p - d, q)};
    }

    // Skip bits which are constant on both sides.
    while (true) {
        if (bit < 0 || (K & lowMask[bit]) == 0) {
            return Result{complete_poly(p, q), vector<int>{1}};
        }

        bool splitA = ((A[al] >> bit) & 1ULL) != ((A[ar - 1] >> bit) & 1ULL);
        bool splitB = ((B[bl] >> bit) & 1ULL) != ((B[br - 1] >> bit) & 1ULL);

        if (splitA || splitB) break;

        int xbit = (int)((A[al] ^ B[bl]) >> bit & 1ULL);
        int kbit = (int)((K >> bit) & 1ULL);

        if (xbit > kbit) {
            return Result{complete_poly(p, q), vector<int>{1}};
        }
        if (xbit < kbit) {
            return Result{vector<int>{1}, complete_poly(p, q)};
        }

        --bit;
    }

    int am = split_pos(A, al, ar, bit);
    int bm = split_pos(B, bl, br, bit);
    int kbit = (int)((K >> bit) & 1ULL);

    Result left, right;

    if (kbit == 0) {
        // The < relation is the disjoint union of the same-bit parts.
        left = solve(al, am, bl, bm, bit - 1);
        right = solve(am, ar, bm, br, bit - 1);

        Result res;
        res.lt = poly_mul(left.lt, right.lt, min(p, q));
        res.ge = complement_poly(res.lt, p, q);
        return res;
    } else {
        // The >= relation is the disjoint union of the opposite-bit parts.
        left = solve(al, am, bm, br, bit - 1);
        right = solve(am, ar, bl, bm, bit - 1);

        Result res;
        res.ge = poly_mul(left.ge, right.ge, min(p, q));
        res.lt = complement_poly(res.ge, p, q);
        return res;
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n >> K;

    A.resize(n);
    B.resize(n);
    for (int i = 0; i < n; ++i) cin >> A[i];
    for (int i = 0; i < n; ++i) cin >> B[i];

    sort(A.begin(), A.end());
    sort(B.begin(), B.end());

    factv.resize(n + 1);
    invfactv.resize(n + 1);
    factv[0] = 1;
    for (int i = 1; i <= n; ++i) {
        factv[i] = (int)(1LL * factv[i - 1] * i % MOD);
    }
    invfactv[n] = mod_pow(factv[n], MOD - 2);
    for (int i = n; i >= 1; --i) {
        invfactv[i - 1] = (int)(1LL * invfactv[i] * i % MOD);
    }

    lowMask.resize(60);
    lowMask[0] = 1;
    for (int i = 1; i < 60; ++i) {
        lowMask[i] = lowMask[i - 1] | (1ULL << i);
    }

    invPow2.resize(30);
    invPow2[0] = 1;
    const int inv2 = (MOD + 1) / 2;
    for (int i = 1; i < (int)invPow2.size(); ++i) {
        invPow2[i] = (int)(1LL * invPow2[i - 1] * inv2 % MOD);
    }

    Result ans = solve(0, n, 0, n, 59);
    ans.ge.resize(n + 1, 0);

    for (int i = 1; i <= n; ++i) {
        if (i > 1) cout << ' ';
        cout << ans.ge[i];
    }
    cout << '\n';

    return 0;
}

#include <bits/stdc++.h>
using namespace std;

using ull = unsigned long long;
using ll = long long;

static constexpr int MOD = 998244353;
static constexpr int PRIMITIVE_ROOT = 3;

int n;
ull K;
vector<ull> A, B;
vector<int> factv, invfactv;

int mod_pow(ll a, ll e) {
    ll r = 1;
    while (e > 0) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return (int)r;
}

/* ---------- NTT ---------- */

vector<int> roots = {0, 1};
int roots_base = 1;

void ensure_roots(int n) {
    if (n <= 1) return;
    int need = __builtin_ctz((unsigned)n);
    while (roots_base < need) {
        int z = mod_pow(PRIMITIVE_ROOT, (MOD - 1) >> (roots_base + 1));
        int from = 1 << (roots_base - 1);
        int to = 1 << roots_base;
        roots.resize(1 << (roots_base + 1));
        for (int i = from; i < to; ++i) {
            roots[2 * i] = roots[i];
            roots[2 * i + 1] = (ll)roots[i] * z % MOD;
        }
        ++roots_base;
    }
}

void ntt(vector<int>& a) {
    int n = (int)a.size();
    ensure_roots(n);

    for (int i = 1, j = 0; i < n; ++i) {
        int bit = n >> 1;
        while (j & bit) {
            j ^= bit;
            bit >>= 1;
        }
        j ^= bit;
        if (i < j) swap(a[i], a[j]);
    }

    for (int len = 1; len < n; len <<= 1) {
        for (int i = 0; i < n; i += 2 * len) {
            for (int j = 0; j < len; ++j) {
                int u = a[i + j];
                int v = (ll)a[i + j + len] * roots[len + j] % MOD;

                int x = u + v;
                if (x >= MOD) x -= MOD;
                int y = u - v;
                if (y < 0) y += MOD;

                a[i + j] = x;
                a[i + j + len] = y;
            }
        }
    }
}

vector<int> convolution(const vector<int>& a, const vector<int>& b) {
    int n = (int)a.size();
    int m = (int)b.size();
    if (n == 0 || m == 0) return {};

    if (n == 1) {
        vector<int> r(m);
        for (int i = 0; i < m; ++i) r[i] = (ll)a[0] * b[i] % MOD;
        return r;
    }
    if (m == 1) {
        vector<int> r(n);
        for (int i = 0; i < n; ++i) r[i] = (ll)b[0] * a[i] % MOD;
        return r;
    }

    int need = n + m - 1;
    int sz = 1, lg = 0;
    while (sz < need) {
        sz <<= 1;
        ++lg;
    }

    ll naive_ops = 1LL * n * m;
    if (naive_ops <= 2LL * sz * lg) {
        vector<int> res(need, 0);
        for (int i = 0; i < n; ++i) {
            if (a[i] == 0) continue;
            for (int j = 0; j < m; ++j) {
                res[i + j] = (res[i + j] + (ll)a[i] * b[j]) % MOD;
            }
        }
        return res;
    }

    vector<int> fa(sz, 0), fb(sz, 0);
    copy(a.begin(), a.end(), fa.begin());
    copy(b.begin(), b.end(), fb.begin());

    ntt(fa);
    ntt(fb);
    for (int i = 0; i < sz; ++i) {
        fa[i] = (ll)fa[i] * fb[i] % MOD;
    }

    // Inverse NTT via forward NTT after reversing indices 1..sz-1.
    reverse(fa.begin() + 1, fa.end());
    ntt(fa);

    int inv_sz = mod_pow(sz, MOD - 2);
    for (int& x : fa) x = (ll)x * inv_sz % MOD;

    fa.resize(need);
    return fa;
}

void trim(vector<int>& v) {
    while (v.size() > 1 && v.back() == 0) v.pop_back();
}

/* ---------- Matching polynomials ---------- */

// Matching polynomial of complete bipartite graph K_{p,q}.
vector<int> complete_poly(int p, int q) {
    int d = min(p, q);
    vector<int> res(d + 1);
    ll base = (ll)factv[p] * factv[q] % MOD;

    for (int m = 0; m <= d; ++m) {
        ll val = base * invfactv[m] % MOD;
        val = val * invfactv[p - m] % MOD;
        val = val * invfactv[q - m] % MOD;
        res[m] = (int)val;
    }
    return res;
}

// Given rook polynomial f of a graph G inside K_{p,q},
// returns the rook polynomial of its bipartite complement.
vector<int> complement_transform(const vector<int>& f, int p, int q) {
    int d = min(p, q);

    // Constant polynomial 1: complement is complete K_{p,q}.
    if (f.size() == 1) {
        return complete_poly(p, q);
    }

    int l = min((int)f.size(), d + 1);
    vector<int> va(l);

    for (int j = 0; j < l; ++j) {
        ll val = (ll)f[j] * factv[p - j] % MOD;
        val = val * factv[q - j] % MOD;
        if (j & 1) val = (val == 0 ? 0 : MOD - val);
        va[j] = (int)val;
    }

    vector<int> vb(d + 1);
    for (int i = 0; i <= d; ++i) vb[i] = invfactv[i];

    vector<int> conv = convolution(va, vb);

    vector<int> res(d + 1);
    for (int k = 0; k <= d; ++k) {
        ll val = (k < (int)conv.size() ? conv[k] : 0);
        val = val * invfactv[p - k] % MOD;
        val = val * invfactv[q - k] % MOD;
        res[k] = (int)val;
    }

    trim(res);
    return res;
}

/* ---------- Binary interval helpers ---------- */

// In a sorted interval sharing all bits above 'bit', return the first index
// whose bit at position 'bit' is 1.
int split_bit(const vector<ull>& arr, int l, int r, int bit) {
    if (l >= r) return l;

    ull mask = 1ULL << bit;
    bool left_one = (arr[l] & mask) != 0;
    bool right_one = (arr[r - 1] & mask) != 0;

    if (left_one == right_one) {
        return left_one ? l : r;
    }

    // Here left has bit 0 and right has bit 1.
    ull base = (arr[l] >> (bit + 1)) << (bit + 1);
    ull threshold = base | mask;

    return (int)(lower_bound(arr.begin() + l, arr.begin() + r, threshold)
                 - arr.begin());
}

// Count v in sorted arr[l..r) with (x xor v) >= k.
int count_xor_ge(const vector<ull>& arr, int l, int r, ull x, ull k) {
    if (l >= r) return 0;

    if (arr[l] == arr[r - 1]) {
        return ((x ^ arr[l]) >= k) ? (r - l) : 0;
    }

    int total = r - l;
    int less = 0;
    int L = l, R = r;

    for (int bit = 59; bit >= 0 && L < R; --bit) {
        int mid = split_bit(arr, L, R, bit);
        int cnt0 = mid - L;
        int cnt1 = R - mid;

        int xb = (int)((x >> bit) & 1ULL);
        int kb = (int)((k >> bit) & 1ULL);

        if (kb == 1) {
            // xor-bit 0 makes it smaller; continue with xor-bit 1.
            if (xb == 0) {
                less += cnt0;
                L = mid;       // continue with v bit 1
            } else {
                less += cnt1;
                R = mid;       // continue with v bit 0
            }
        } else {
            // xor-bit 1 makes it greater; continue with xor-bit 0.
            if (xb == 0) {
                R = mid;       // continue with v bit 0
            } else {
                L = mid;       // continue with v bit 1
            }
        }
    }

    return total - less;
}

/* ---------- Recursive trie-pair DP ---------- */

// Returns the matching polynomial for A[al..ar) x B[bl..br).
// want_comp = 0: original graph
// want_comp = 1: bipartite complement inside K_{p,q}
vector<int> solve_pair(int al, int ar, int bl, int br, int bit, int want_comp) {
    int p = ar - al;
    int q = br - bl;

    if (p == 0 || q == 0) return {1};

    // All bits matched => xor equals k, which is accepted (>= k).
    if (bit < 0) {
        if (want_comp) return {1};
        return complete_poly(p, q);
    }

    // If all values on one side are identical, one row/column type exists.
    if (A[al] == A[ar - 1]) {
        ull x = A[al];
        int q_ok = count_xor_ge(B, bl, br, x, K);
        if (want_comp) q_ok = q - q_ok;
        return complete_poly(p, q_ok);
    }

    if (B[bl] == B[br - 1]) {
        ull y = B[bl];
        int p_ok = count_xor_ge(A, al, ar, y, K);
        if (want_comp) p_ok = p - p_ok;
        return complete_poly(p_ok, q);
    }

    // Skip bit ranges where both intervals are unary.
    int dA = 63 - __builtin_clzll(A[al] ^ A[ar - 1]);
    int dB = 63 - __builtin_clzll(B[bl] ^ B[br - 1]);
    int next_bit = max(dA, dB);

    // Bits from next_bit+1 through bit are fixed on both sides.
    ull upper_mask = (1ULL << (bit + 1)) - 1;
    ull lower_mask = (next_bit >= 0)
                     ? ((1ULL << (next_bit + 1)) - 1)
                     : 0ULL;
    ull segment_mask = upper_mask ^ lower_mask;

    ull x = A[al] ^ B[bl];
    ull diff = (x ^ K) & segment_mask;

    if (diff != 0) {
        int h = 63 - __builtin_clzll(diff);
        bool xor_bit = ((x >> h) & 1ULL) != 0;

        // At this bit, xor differs from k for every pair in the node.
        bool original_complete = xor_bit; // xor bit 1, k bit 0

        if (original_complete) {
            if (want_comp) return {1};
            return complete_poly(p, q);
        } else {
            if (want_comp) return complete_poly(p, q);
            return {1};
        }
    }

    bit = next_bit;

    int am = split_bit(A, al, ar, bit);
    int bm = split_bit(B, bl, br, bit);

    int kbit = (int)((K >> bit) & 1ULL);

    vector<int> prod;

    if (kbit == 1) {
        // Original graph = G(A0,B1) disjoint union G(A1,B0).
        {
            vector<int> v1 = solve_pair(al, am, bm, br, bit - 1, 0);
            vector<int> v2 = solve_pair(am, ar, bl, bm, bit - 1, 0);
            prod = convolution(v1, v2);
            trim(prod);
        }

        if (want_comp) return complement_transform(prod, p, q);
        return prod;
    } else {
        // Complement graph = comp(G(A0,B0)) disjoint union comp(G(A1,B1)).
        {
            vector<int> v1 = solve_pair(al, am, bl, bm, bit - 1, 1);
            vector<int> v2 = solve_pair(am, ar, bm, br, bit - 1, 1);
            prod = convolution(v1, v2);
            trim(prod);
        }

        if (want_comp) return prod;
        return complement_transform(prod, p, q);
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
        factv[i] = (ll)factv[i - 1] * i % MOD;
    }

    invfactv[n] = mod_pow(factv[n], MOD - 2);
    for (int i = n; i >= 1; --i) {
        invfactv[i - 1] = (ll)invfactv[i] * i % MOD;
    }

    vector<int> answer = solve_pair(0, n, 0, n, 59, 0);

    for (int i = 1; i <= n; ++i) {
        if (i > 1) cout << ' ';
        cout << (i < (int)answer.size() ? answer[i] : 0);
    }
    cout << '\n';

    return 0;
}

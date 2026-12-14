#include <bits/stdc++.h>
using namespace std;

static constexpr int MOD = 998244353;
static constexpr int PRIMITIVE_ROOT = 3;
static constexpr int MAX_FACT = 400005;

int mod_pow(long long a, long long e) {
    long long r = 1;
    while (e > 0) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return (int)r;
}

vector<int> factv, invfactv;

void init_factorials() {
    factv.resize(MAX_FACT + 1);
    invfactv.resize(MAX_FACT + 1);

    factv[0] = 1;
    for (int i = 1; i <= MAX_FACT; ++i) {
        factv[i] = (long long)factv[i - 1] * i % MOD;
    }

    invfactv[MAX_FACT] = mod_pow(factv[MAX_FACT], MOD - 2);
    for (int i = MAX_FACT; i >= 1; --i) {
        invfactv[i - 1] = (long long)invfactv[i] * i % MOD;
    }
}

/* ---------------- NTT ---------------- */

void ntt_forward(vector<int>& a) {
    int n = (int)a.size();
    if (n == 1) return;

    static vector<int> rev;
    static vector<int> roots{0, 1};

    if ((int)roots.size() < n) {
        int k = __builtin_ctz((int)roots.size());
        roots.resize(n);
        while ((1 << k) < n) {
            int e = mod_pow(PRIMITIVE_ROOT, (MOD - 1) >> (k + 1));
            for (int i = 1 << (k - 1); i < (1 << k); ++i) {
                roots[2 * i] = roots[i];
                roots[2 * i + 1] = (long long)roots[i] * e % MOD;
            }
            ++k;
        }
    }

    if ((int)rev.size() != n) {
        rev.assign(n, 0);
        int lg = __builtin_ctz(n);
        for (int i = 1; i < n; ++i) {
            rev[i] = (rev[i >> 1] >> 1) | ((i & 1) << (lg - 1));
        }
    }

    for (int i = 0; i < n; ++i) {
        if (i < rev[i]) swap(a[i], a[rev[i]]);
    }

    for (int len = 1; len < n; len <<= 1) {
        for (int i = 0; i < n; i += 2 * len) {
            for (int j = 0; j < len; ++j) {
                int u = a[i + j];
                int v = (long long)a[i + j + len] * roots[len + j] % MOD;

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

void ntt(vector<int>& a, bool invert) {
    ntt_forward(a);
    if (invert) {
        if (a.size() > 1) reverse(a.begin() + 1, a.end());
        int inv_n = mod_pow((int)a.size(), MOD - 2);
        for (int& x : a) x = (long long)x * inv_n % MOD;
    }
}

/* ---------------- Polynomial operations ---------------- */

vector<int> multiply_poly(const vector<int>& a, const vector<int>& b) {
    if (a.empty() || b.empty()) return {};

    int n = (int)a.size();
    int m = (int)b.size();

    if ((long long)n * m <= 4096) {
        vector<int> c(n + m - 1, 0);
        for (int i = 0; i < n; ++i) {
            if (a[i] == 0) continue;
            for (int j = 0; j < m; ++j) {
                c[i + j] = (c[i + j] + (long long)a[i] * b[j]) % MOD;
            }
        }
        return c;
    }

    int sz = 1;
    while (sz < n + m - 1) sz <<= 1;

    vector<int> fa(sz, 0), fb(sz, 0);
    copy(a.begin(), a.end(), fa.begin());
    copy(b.begin(), b.end(), fb.begin());

    ntt(fa, false);
    ntt(fb, false);

    for (int i = 0; i < sz; ++i) {
        fa[i] = (long long)fa[i] * fb[i] % MOD;
    }

    ntt(fa, true);
    fa.resize(n + m - 1);
    return fa;
}

void trim_poly(vector<int>& a) {
    while (a.size() > 1 && a.back() == 0) a.pop_back();
}

vector<int> poly_inverse(const vector<int>& a, int need) {
    vector<int> res(1, mod_pow(a[0], MOD - 2));

    int cur = 1;
    while (cur < need) {
        int nxt = min(cur * 2, need);

        vector<int> f(nxt, 0);
        for (int i = 0; i < nxt && i < (int)a.size(); ++i) {
            f[i] = a[i];
        }

        vector<int> t = multiply_poly(f, res);
        t.resize(nxt, 0);

        for (int& x : t) {
            if (x != 0) x = MOD - x;
        }
        t[0] += 2;
        if (t[0] >= MOD) t[0] -= MOD;

        vector<int> nr = multiply_poly(res, t);
        nr.resize(nxt, 0);
        res.swap(nr);

        cur = nxt;
    }

    res.resize(need);
    return res;
}

// Returns f mod g. Here g is always monic.
vector<int> poly_mod(const vector<int>& f, const vector<int>& g) {
    if (f.size() < g.size()) return f;

    int df = (int)f.size() - 1;
    int dg = (int)g.size() - 1;

    if (dg == 0) return vector<int>{0};

    int quotient_len = df - dg + 1;

    // Naive long division for small cases.
    if ((long long)quotient_len * (dg + 1) <= 4096) {
        vector<int> r = f;

        for (int i = df; i >= dg; --i) {
            int coef = r[i]; // g is monic
            if (coef == 0) continue;

            int shift = i - dg;
            for (int j = 0; j <= dg; ++j) {
                int sub = (long long)coef * g[j] % MOD;
                int& dst = r[shift + j];
                dst -= sub;
                if (dst < 0) dst += MOD;
            }
        }

        r.resize(dg);
        if (r.empty()) r.push_back(0);
        trim_poly(r);
        return r;
    }

    vector<int> rf(quotient_len);
    for (int i = 0; i < quotient_len; ++i) {
        rf[i] = f[df - i];
    }

    int rg_len = min((int)g.size(), quotient_len);
    vector<int> rg(rg_len);
    for (int i = 0; i < rg_len; ++i) {
        rg[i] = g[dg - i];
    }

    vector<int> inv_rg = poly_inverse(rg, quotient_len);
    vector<int> qrev = multiply_poly(rf, inv_rg);
    qrev.resize(quotient_len);

    vector<int> q(quotient_len);
    for (int i = 0; i < quotient_len; ++i) {
        q[i] = qrev[quotient_len - 1 - i];
    }

    vector<int> prod = multiply_poly(q, g);

    vector<int> r(dg, 0);
    for (int i = 0; i < dg; ++i) {
        int val = f[i];
        if (i < (int)prod.size()) {
            val -= prod[i];
            if (val < 0) val += MOD;
        }
        r[i] = val;
    }

    if (r.empty()) r.push_back(0);
    trim_poly(r);
    return r;
}

/* ---------------- Multipoint evaluation on consecutive integers ---------------- */

static constexpr int POINT_BLOCK = 32;

void build_point_tree(
    int node,
    int bl,
    int br,
    int q,
    int base,
    vector<vector<int>>& tree
) {
    if (br - bl == 1) {
        int l = bl * POINT_BLOCK;
        int r = min(q, (bl + 1) * POINT_BLOCK);

        vector<int> p(1, 1);

        for (int i = l; i < r; ++i) {
            int x = (base + i) % MOD;

            vector<int> np(p.size() + 1, 0);
            for (int k = 0; k < (int)p.size(); ++k) {
                // coefficient of x^(k+1)
                np[k + 1] += p[k];
                if (np[k + 1] >= MOD) np[k + 1] -= MOD;

                // coefficient of x^k gets -x * p[k]
                int sub = (long long)x * p[k] % MOD;
                np[k] -= sub;
                if (np[k] < 0) np[k] += MOD;
            }
            p.swap(np);
        }

        tree[node] = move(p);
        return;
    }

    int mid = (bl + br) >> 1;
    build_point_tree(node << 1, bl, mid, q, base, tree);
    build_point_tree(node << 1 | 1, mid, br, q, base, tree);

    tree[node] = multiply_poly(tree[node << 1], tree[node << 1 | 1]);
}

void evaluate_point_tree(
    int node,
    int bl,
    int br,
    int q,
    int base,
    const vector<int>& rem,
    vector<int>& values,
    const vector<vector<int>>& tree
) {
    int point_l = bl * POINT_BLOCK;
    int point_r = min(q, br * POINT_BLOCK);

    if (rem.size() == 1) {
        for (int i = point_l; i < point_r; ++i) {
            values[i] = rem[0];
        }
        return;
    }

    if (br - bl == 1) {
        for (int i = point_l; i < point_r; ++i) {
            int x = (base + i) % MOD;
            long long val = 0;
            for (int k = (int)rem.size() - 1; k >= 0; --k) {
                val = (val * x + rem[k]) % MOD;
            }
            values[i] = (int)val;
        }
        return;
    }

    int mid = (bl + br) >> 1;

    vector<int> left_rem;
    if (rem.size() < tree[node << 1].size()) {
        left_rem = rem;
    } else {
        left_rem = poly_mod(rem, tree[node << 1]);
    }

    vector<int> right_rem;
    if (rem.size() < tree[node << 1 | 1].size()) {
        right_rem = rem;
    } else {
        right_rem = poly_mod(rem, tree[node << 1 | 1]);
    }

    evaluate_point_tree(node << 1, bl, mid, q, base, left_rem, values, tree);
    evaluate_point_tree(node << 1 | 1, mid, br, q, base, right_rem, values, tree);
}

void evaluate_and_multiply(
    const vector<int>& poly,
    int start,
    int count,
    vector<int>& answer
) {
    if (count <= 0) return;

    if (poly.size() == 1) {
        int v = poly[0];
        for (int i = 0; i < count; ++i) {
            answer[start + i] = (long long)answer[start + i] * v % MOD;
        }
        return;
    }

    constexpr long long NAIVE_LIMIT = 30000;

    if (count <= 8 ||
        poly.size() <= 64 ||
        (long long)poly.size() * count <= NAIVE_LIMIT) {

        for (int i = 0; i < count; ++i) {
            int x = (start + i) % MOD;
            long long val = 0;

            for (int k = (int)poly.size() - 1; k >= 0; --k) {
                val = (val * x + poly[k]) % MOD;
            }

            answer[start + i] =
                (long long)answer[start + i] * (int)val % MOD;
        }
        return;
    }

    int blocks = (count + POINT_BLOCK - 1) / POINT_BLOCK;
    vector<vector<int>> tree(4 * blocks + 5);

    build_point_tree(1, 0, blocks, count, start, tree);

    vector<int> rem;
    if (poly.size() < tree[1].size()) {
        rem = poly;
    } else {
        rem = poly_mod(poly, tree[1]);
    }

    vector<int> values(count, 0);
    evaluate_point_tree(1, 0, blocks, count, start, rem, values, tree);

    for (int i = 0; i < count; ++i) {
        answer[start + i] =
            (long long)answer[start + i] * values[i] % MOD;
    }
}

/* ---------------- Segment tree of product polynomials ---------------- */

void build_segment_tree(
    int node,
    int l,
    int r,
    const vector<int>& A,
    vector<vector<int>>& seg
) {
    if (l == r) {
        seg[node] = {A[l] % MOD, 1};
        return;
    }

    int mid = (l + r) >> 1;
    build_segment_tree(node << 1, l, mid, A, seg);
    build_segment_tree(node << 1 | 1, mid + 1, r, A, seg);

    seg[node] = multiply_poly(seg[node << 1], seg[node << 1 | 1]);
}

/*
    For all y in [yl, yr], multiply answer[y] by
        product_{j = l .. min(r, k[y])} (y + A[j])
    assuming that the remaining needed prefix lies in [l, r].
*/
void solve_prefix_queries(
    int node,
    int l,
    int r,
    int yl,
    int yr,
    const vector<int>& k_of_y,
    const vector<int>& A,
    const vector<vector<int>>& seg,
    vector<int>& answer
) {
    if (yl > yr || l > r) return;

    // k_of_y is non-increasing. If even the largest is < l, nothing to do.
    if (k_of_y[yl] < l) return;

    if (l == r) {
        for (int y = yl; y <= yr && k_of_y[y] >= l; ++y) {
            int factor = (y + A[l]) % MOD;
            answer[y] = (long long)answer[y] * factor % MOD;
        }
        return;
    }

    int mid = (l + r) >> 1;

    // Last y in [yl, yr] with k_of_y[y] > mid.
    int boundary;

    if (k_of_y[yl] <= mid) {
        boundary = yl - 1;
    } else if (k_of_y[yr] > mid) {
        boundary = yr;
    } else {
        int lo = yl, hi = yr;
        while (lo < hi) {
            int m = (lo + hi + 1) >> 1;
            if (k_of_y[m] > mid) lo = m;
            else hi = m - 1;
        }
        boundary = lo;
    }

    if (boundary >= yl) {
        // These queries take the whole left half [l, mid].
        int count = boundary - yl + 1;
        evaluate_and_multiply(seg[node << 1], yl, count, answer);

        // Then continue inside the right half.
        solve_prefix_queries(
            node << 1 | 1,
            mid + 1,
            r,
            yl,
            boundary,
            k_of_y,
            A,
            seg,
            answer
        );
    }

    if (boundary < yr) {
        solve_prefix_queries(
            node << 1,
            l,
            mid,
            boundary + 1,
            yr,
            k_of_y,
            A,
            seg,
            answer
        );
    }
}

/* ---------------- Main solution ---------------- */

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    init_factorials();

    int T;
    cin >> T;

    while (T--) {
        int n, m;
        cin >> n >> m;

        vector<int> a(m + 1);
        for (int i = 1; i <= m; ++i) cin >> a[i];

        // f[i] = maximum path gain from quest position i to the end.
        vector<long long> f(m + 2, 0);
        vector<int> last(2 * n + 1, 0);

        for (int i = m; i >= 1; --i) {
            f[i] = f[i + 1];

            int c = a[i];
            int q = last[c];

            if (q != 0) {
                long long weight = (long long)n + 1 - (q - i);
                f[i] = max(f[i], f[q] + weight);
            }

            last[c] = i;
        }

        long long deterministic_delay = f[1];

        // First occurrences and their H-values.
        vector<int> seen(2 * n + 1, 0);
        vector<int> H;

        for (int i = 1; i <= m; ++i) {
            int c = a[i];
            if (seen[c]) continue;
            seen[c] = 1;

            long long h = deterministic_delay - f[i] + i;

            if (h <= n) {
                H.push_back((int)h);
            } else {
                // H-values are strictly increasing with first occurrence.
                break;
            }
        }

        int K = (int)H.size();

        // k_of_y[y] = number of collected H_j <= n + 1 - y.
        vector<int> k_of_y(n + 1, 0);
        int ptr = K;

        for (int y = 1; y <= n; ++y) {
            int threshold = n + 1 - y;
            while (ptr > 0 && H[ptr - 1] > threshold) --ptr;
            k_of_y[y] = ptr;
        }

        // A_j = n + H_j - j - 1, 1-indexed.
        vector<int> A(K + 1, 0);
        for (int j = 1; j <= K; ++j) {
            A[j] = n + H[j - 1] - j - 1;
        }

        // answer[y] will become product_{j=1..k_of_y[y]} (y + A_j).
        vector<int> answer(n + 1, 1);

        if (K > 0) {
            bool constant_A = true;
            bool consecutive_A = true;

            for (int j = 2; j <= K; ++j) {
                if (A[j] != A[1]) constant_A = false;
                if (A[j] != A[j - 1] + 1) consecutive_A = false;
            }

            if (constant_A) {
                for (int y = 1; y <= n; ++y) {
                    int k = k_of_y[y];
                    if (k == 0) continue;
                    int base = y + A[1];
                    answer[y] = mod_pow(base, k);
                }
            } else if (consecutive_A) {
                // Product is consecutive factorial ratio.
                for (int y = 1; y <= n; ++y) {
                    int k = k_of_y[y];
                    if (k == 0) continue;

                    int low = y + A[1] - 1;
                    int high = y + A[1] + k - 1;

                    answer[y] = (long long)factv[high] * invfactv[low] % MOD;
                }
            } else {
                vector<vector<int>> seg(4 * K + 5);
                build_segment_tree(1, 1, K, A, seg);

                solve_prefix_queries(
                    1,
                    1,
                    K,
                    1,
                    n,
                    k_of_y,
                    A,
                    seg,
                    answer
                );
            }
        }

        // P_y = P(Y < y) = numerator / product_{j=1..k} (2n - j + 1).
        // product denominator = (2n)! / (2n-k)!.
        long long sum_prob = 0;
        int inv_fact_2n = invfactv[2 * n];

        for (int y = 1; y <= n; ++y) {
            int k = k_of_y[y];

            long long prob = answer[y];
            prob = prob * inv_fact_2n % MOD;
            prob = prob * factv[2 * n - k] % MOD;

            sum_prob += prob;
            if (sum_prob >= MOD) sum_prob -= MOD;
        }

        // E[Y] = sum_{y=1}^n (1 - P(Y < y)).
        int expected_Y = (n - (int)sum_prob) % MOD;
        if (expected_Y < 0) expected_Y += MOD;

        long long result = (m % MOD + deterministic_delay % MOD) % MOD;
        result += expected_Y;
        result %= MOD;

        cout << result << '\n';
    }

    return 0;
}

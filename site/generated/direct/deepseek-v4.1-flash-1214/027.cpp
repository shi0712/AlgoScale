#include <bits/stdc++.h>
using namespace std;

static const int MOD = 998244353;
static const int PRIMITIVE_ROOT = 3;

using ll = long long;

int mod_pow(long long a, long long e) {
    long long r = 1;
    while (e > 0) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return (int)r;
}

vector<int> roots_ntt;
vector<vector<int>> rev_cache;
vector<int> inv_num;

void init_ntt(int max_n) {
    roots_ntt.assign(max_n, 0);
    if (max_n > 1) roots_ntt[1] = 1;

    for (int k = 2; k < max_n; k <<= 1) {
        int w = mod_pow(PRIMITIVE_ROOT, (MOD - 1) / (2 * k));
        roots_ntt[k] = 1;
        for (int j = 1; j < k; ++j) {
            roots_ntt[k + j] = (ll)roots_ntt[k + j - 1] * w % MOD;
        }
    }

    int lg_max = __builtin_ctz(max_n);
    rev_cache.assign(lg_max + 1, {});
}

const vector<int>& get_rev(int n) {
    int lg = __builtin_ctz(n);
    auto& rev = rev_cache[lg];
    if ((int)rev.size() == n) return rev;

    rev.assign(n, 0);
    for (int i = 1; i < n; ++i) {
        rev[i] = (rev[i >> 1] >> 1) | ((i & 1) << (lg - 1));
    }
    return rev;
}

void ntt_forward(vector<int>& a) {
    int n = (int)a.size();
    if (n == 1) return;

    const auto& rev = get_rev(n);
    for (int i = 0; i < n; ++i) {
        if (i < rev[i]) swap(a[i], a[rev[i]]);
    }

    for (int k = 1; k < n; k <<= 1) {
        for (int i = 0; i < n; i += 2 * k) {
            for (int j = 0; j < k; ++j) {
                int u = a[i + j];
                int v = (ll)a[i + j + k] * roots_ntt[k + j] % MOD;

                int x = u + v;
                if (x >= MOD) x -= MOD;

                int y = u - v;
                if (y < 0) y += MOD;

                a[i + j] = x;
                a[i + j + k] = y;
            }
        }
    }
}

vector<int> multiply_poly(const vector<int>& A, const vector<int>& B, int limit = -1) {
    if (A.empty() || B.empty()) return {};

    int na = (int)A.size();
    int nb = (int)B.size();
    if (limit > 0) {
        na = min(na, limit);
        nb = min(nb, limit);
    }
    if (na == 0 || nb == 0) return {};

    int full_len = na + nb - 1;
    int result_len = (limit > 0 ? min(full_len, limit) : full_len);

    if (na == 1) {
        vector<int> res(min(nb, result_len));
        for (int i = 0; i < (int)res.size(); ++i) {
            res[i] = (ll)A[0] * B[i] % MOD;
        }
        return res;
    }
    if (nb == 1) {
        vector<int> res(min(na, result_len));
        for (int i = 0; i < (int)res.size(); ++i) {
            res[i] = (ll)B[0] * A[i] % MOD;
        }
        return res;
    }

    if ((ll)na * nb <= 4096) {
        vector<int> res(result_len, 0);
        for (int i = 0; i < na; ++i) {
            int max_j = min(nb, result_len - i);
            for (int j = 0; j < max_j; ++j) {
                res[i + j] = (res[i + j] + (ll)A[i] * B[j]) % MOD;
            }
        }
        return res;
    }

    int sz = 1;
    while (sz < full_len) sz <<= 1;

    vector<int> fa(sz, 0), fb(sz, 0);
    for (int i = 0; i < na; ++i) fa[i] = A[i];
    for (int i = 0; i < nb; ++i) fb[i] = B[i];

    ntt_forward(fa);
    ntt_forward(fb);

    for (int i = 0; i < sz; ++i) {
        fa[i] = (ll)fa[i] * fb[i] % MOD;
    }

    ntt_forward(fa);
    reverse(fa.begin() + 1, fa.end());

    int inv_sz = mod_pow(sz, MOD - 2);
    for (int i = 0; i < result_len; ++i) {
        fa[i] = (ll)fa[i] * inv_sz % MOD;
    }
    fa.resize(result_len);
    return fa;
}

void trim_poly(vector<int>& a) {
    while (a.size() > 1 && a.back() == 0) a.pop_back();
    if (a.empty()) a.push_back(0);
}

bool is_zero_poly(const vector<int>& a) {
    for (int x : a) if (x != 0) return false;
    return true;
}

vector<int> poly_add(const vector<int>& a, const vector<int>& b, int sign_b = 1) {
    int n = max(a.size(), b.size());
    vector<int> res(n, 0);

    for (int i = 0; i < n; ++i) {
        int va = (i < (int)a.size() ? a[i] : 0);
        int vb = (i < (int)b.size() ? b[i] : 0);
        if (sign_b == 1) {
            int x = va + vb;
            if (x >= MOD) x -= MOD;
            res[i] = x;
        } else {
            int x = va - vb;
            if (x < 0) x += MOD;
            res[i] = x;
        }
    }
    trim_poly(res);
    return res;
}

vector<int> shift_x(const vector<int>& a) {
    if (is_zero_poly(a)) return {0};
    vector<int> res(a.size() + 1, 0);
    for (int i = 0; i < (int)a.size(); ++i) res[i + 1] = a[i];
    return res;
}

// Inverse formal power series, up to n terms.
vector<int> poly_inv(const vector<int>& a, int n) {
    if (n == 0) return {};
    vector<int> res(1, mod_pow(a[0], MOD - 2));
    int m = 1;

    while (m < n) {
        int len = min(2 * m, n);

        vector<int> acut(a.begin(), a.begin() + min((int)a.size(), len));
        vector<int> t = multiply_poly(acut, res, len);
        t.resize(len, 0);

        for (int i = 0; i < len; ++i) {
            t[i] = (t[i] == 0 ? 0 : MOD - t[i]);
        }
        t[0] += 2;
        if (t[0] >= MOD) t[0] -= MOD;

        res = multiply_poly(res, t, len);
        res.resize(len, 0);
        m = len;
    }
    return res;
}

// log(a), assuming a[0] = 1.
vector<int> poly_log(const vector<int>& a, int n) {
    if (n == 1) return {0};

    int upto = min((int)a.size(), n);
    vector<int> deriv(max(0, upto - 1), 0);
    for (int i = 1; i < upto; ++i) {
        deriv[i - 1] = (ll)a[i] * i % MOD;
    }

    vector<int> inva = poly_inv(a, n);
    vector<int> prod;
    if (!deriv.empty()) prod = multiply_poly(deriv, inva, n - 1);

    vector<int> res(n, 0);
    for (int i = 1; i < n; ++i) {
        int v = (i - 1 < (int)prod.size() ? prod[i - 1] : 0);
        res[i] = (ll)v * inv_num[i] % MOD;
    }
    return res;
}

// exp(a), assuming a[0] = 0.
vector<int> poly_exp(const vector<int>& a, int n) {
    if (n == 0) return {};
    vector<int> res(1, 1);
    int m = 1;

    while (m < n) {
        int len = min(2 * m, n);

        vector<int> aa(len, 0);
        for (int i = 0; i < min((int)a.size(), len); ++i) aa[i] = a[i];

        vector<int> lnres = poly_log(res, len);
        lnres.resize(len, 0);

        vector<int> diff(len, 0);
        for (int i = 0; i < len; ++i) {
            diff[i] = aa[i] - lnres[i];
            if (diff[i] < 0) diff[i] += MOD;
        }
        diff[0]++;
        if (diff[0] >= MOD) diff[0] -= MOD;

        res = multiply_poly(res, diff, len);
        res.resize(len, 0);
        m = len;
    }
    return res;
}

// sqrt(a), assuming a[0] = 1.
vector<int> poly_sqrt_unit(const vector<int>& a, int n) {
    if (n == 0) return {};
    const int INV2 = (MOD + 1) / 2;

    vector<int> res(1, 1);
    int m = 1;

    while (m < n) {
        int len = min(2 * m, n);

        vector<int> acut(a.begin(), a.begin() + min((int)a.size(), len));
        vector<int> invres = poly_inv(res, len);
        vector<int> t = multiply_poly(acut, invres, len);
        t.resize(len, 0);

        res.resize(len, 0);
        for (int i = 0; i < len; ++i) {
            res[i] = (ll)(res[i] + t[i]) % MOD * INV2 % MOD;
        }
        m = len;
    }
    return res;
}

/*
  Universal series P(y) = y / Z(y), where Z is the inverse series of
      tildeQ(z) = sqrt(2 * W(z)),
      W(z) = 1 + (z - 1) * exp(z).

  Returns P up to degree max_deg inclusive.
*/
vector<int> compute_universal_P(int max_deg) {
    int N = max_deg + 2; // Need Z up to coefficient degree max_deg + 1.

    // Z(y) starts as y + O(y^2).
    vector<int> Z = {0, 1};
    int m = 2;

    while (m < N) {
        int L = min(2 * m, N);

        // E = exp(Z), need through degree L.
        vector<int> E = poly_exp(Z, L + 1);

        vector<int> Zpad(L + 1, 0);
        for (int i = 0; i < (int)Z.size(); ++i) Zpad[i] = Z[i];

        // W(Z) = 1 + (Z - 1) * exp(Z).
        vector<int> ZE = multiply_poly(Zpad, E, L + 1);
        ZE.resize(L + 1, 0);

        vector<int> WZ(L + 1, 0);
        for (int i = 0; i < L + 1; ++i) {
            WZ[i] = ZE[i] - E[i];
            if (WZ[i] < 0) WZ[i] += MOD;
        }
        WZ[0]++;
        if (WZ[0] >= MOD) WZ[0] -= MOD;

        // U = 2 * W(Z) / y^2, then S = sqrt(U) = tildeQ(Z) / y.
        vector<int> U(L - 1, 0);
        for (int i = 0; i < L - 1; ++i) {
            U[i] = 2LL * WZ[i + 2] % MOD;
        }
        vector<int> S = poly_sqrt_unit(U, L - 1);

        // Residual R = tildeQ(Z) - y = y * (S - 1).
        vector<int> R(L, 0);
        for (int d = 1; d < L; ++d) {
            R[d] = S[d - 1];
        }
        R[1]--;
        if (R[1] < 0) R[1] += MOD;

        // Z / y.
        vector<int> Zhat(L - 1, 0);
        for (int i = 0; i < L - 1; ++i) Zhat[i] = Zpad[i + 1];

        // Derivative tildeQ'(Z) = (Z * exp(Z)) / tildeQ(Z)
        //                          = (Z/y) * E / S.
        // Inverse derivative = S / ((Z/y) * E).
        vector<int> V = multiply_poly(Zhat, E, L - 1);
        V.resize(L - 1, 0);
        vector<int> invV = poly_inv(V, L - 1);
        vector<int> inv_der = multiply_poly(S, invV, L - 1);
        inv_der.resize(L - 1, 0);

        vector<int> delta = multiply_poly(R, inv_der, L);
        delta.resize(L, 0);

        vector<int> Znew(L, 0);
        for (int i = 0; i < L; ++i) {
            Znew[i] = Zpad[i] - delta[i];
            if (Znew[i] < 0) Znew[i] += MOD;
        }

        Z = move(Znew);
        m = L;
    }

    // P = y / Z = inverse of (Z / y).
    vector<int> Zhat(N - 1, 0);
    for (int i = 0; i < N - 1; ++i) Zhat[i] = Z[i + 1];

    return poly_inv(Zhat, max_deg + 1);
}

vector<int> gLogP;
vector<int> gP2;
map<int, pair<vector<int>, vector<int>>> ab_cache;

/*
  A_r(x): tilings of an internal monochromatic run of length r by blocks >= 2.
  B_r(x): [z^r] exp(z) * A(z, x), where A(z, x) = 1 / (1 - x W(z)).
*/
pair<vector<int>, vector<int>> compute_AB(int r) {
    if (r == 0) {
        return {{1}, {1}};
    }
    if (r == 1) {
        return {{0}, {1}};
    }

    int len = r + 1;

    // P(y)^r = exp(r * log P(y)).
    vector<int> scaled(len, 0);
    for (int i = 0; i < len; ++i) {
        scaled[i] = (ll)gLogP[i] * r % MOD;
    }
    vector<int> F = poly_exp(scaled, len);
    F.resize(len, 0);

    // P(y)^(r+2).
    vector<int> G = multiply_poly(F, gP2, len);
    G.resize(len, 0);

    int max_k = r / 2;
    vector<int> A(max_k + 1, 0), B(max_k + 1, 0);

    const int INV2 = (MOD + 1) / 2;
    int inv2_pow = 1;
    int inv_r = inv_num[r];

    for (int k = 0; k <= max_k; ++k) {
        if (k > 0) inv2_pow = (ll)inv2_pow * INV2 % MOD;

        int idx = r - 2 * k;

        if (k > 0) {
            int factor = (ll)(2LL * k % MOD) * inv_r % MOD;
            factor = (ll)factor * inv2_pow % MOD;
            A[k] = (ll)factor * F[idx] % MOD;
        }
        B[k] = (ll)inv2_pow * G[idx] % MOD;
    }

    trim_poly(A);
    trim_poly(B);
    return {A, B};
}

const pair<vector<int>, vector<int>>& get_AB(int r) {
    auto it = ab_cache.find(r);
    if (it != ab_cache.end()) return it->second;

    auto val = compute_AB(r);
    auto [iter, inserted] = ab_cache.emplace(r, move(val));
    return iter->second;
}

struct PolyCmp {
    bool operator()(const vector<int>& a, const vector<int>& b) const {
        return a.size() > b.size();
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    string s;
    cin >> n >> s;

    int max_ntt = 1;
    while (max_ntt < 2 * (n + 20)) max_ntt <<= 1;
    init_ntt(max_ntt);

    inv_num.assign(n + 20, 0);
    inv_num[1] = 1;
    for (int i = 2; i < (int)inv_num.size(); ++i) {
        inv_num[i] = MOD - (ll)(MOD / i) * inv_num[MOD % i] % MOD;
    }

    // Universal P(y), then log(P) and P^2.
    vector<int> P = compute_universal_P(n + 1);
    vector<int> P2 = multiply_poly(P, P, n + 1);
    P2.resize(n + 1, 0);
    gP2 = move(P2);

    // log(P) using 1/P = Z/y, which is already available as inverse relation.
    // We recompute Z/y indirectly as inverse of P. To keep the code simple,
    // use poly_log(P), which is fast enough and always correct.
    gLogP = poly_log(P, n + 1);

    // Split at every "LR" transition. A block cannot cross such a transition.
    struct Segment {
        int l, r;
        int a, b; // R^a L^b
    };
    vector<Segment> segs;

    int start = 0;
    for (int i = 0; i + 1 < n; ++i) {
        if (s[i] == 'L' && s[i + 1] == 'R') {
            int l = start, r = i;
            int p = l;
            while (p <= r && s[p] == 'R') ++p;
            int a = p - l;
            int b = (r - l + 1) - a;
            segs.push_back({l, r, a, b});
            start = i + 1;
        }
    }
    {
        int l = start, r = n - 1;
        int p = l;
        while (p <= r && s[p] == 'R') ++p;
        int a = p - l;
        int b = (r - l + 1) - a;
        segs.push_back({l, r, a, b});
    }

    vector<vector<int>> segment_polys;
    segment_polys.reserve(segs.size());

    for (const auto& seg : segs) {
        int l = seg.l, r = seg.r;
        int a = seg.a, b = seg.b;

        vector<int> poly;

        if (l == 0 && a == 0) {
            // Left boundary segment consisting only of L's.
            // Boundary run polynomial is x * B_{b-1}(x).
            const auto& Bprev = get_AB(b - 1).second;
            poly = shift_x(Bprev);
        } else if (r == n - 1 && b == 0) {
            // Right boundary segment consisting only of R's.
            // Symmetric: x * B_{a-1}(x).
            const auto& Bprev = get_AB(a - 1).second;
            poly = shift_x(Bprev);
        } else if (a == 0) {
            poly = get_AB(b).first;
        } else if (b == 0) {
            poly = get_AB(a).first;
        } else {
            const auto& ABa = get_AB(a);
            const auto& ABb = get_AB(b);
            const auto& BprevA = get_AB(a - 1).second;
            const auto& BprevB = get_AB(b - 1).second;

            const vector<int>& Aa = ABa.first;
            const vector<int>& Ba = ABa.second;
            const vector<int>& Ab = ABb.first;
            const vector<int>& Bb = ABb.second;

            vector<int> Ca = poly_add(Ba, Aa, -1); // B_a - A_a
            vector<int> Cb = poly_add(Bb, Ab, -1); // B_b - A_b

            vector<int> base = multiply_poly(Aa, Ab);
            trim_poly(base);

            vector<int> t1 = multiply_poly(BprevA, Cb);
            vector<int> t2 = multiply_poly(Ca, BprevB);
            vector<int> t3 = multiply_poly(Ca, Cb);
            trim_poly(t1);
            trim_poly(t2);
            trim_poly(t3);

            vector<int> cross = poly_add(t1, t2, 1);
            cross = poly_add(cross, t3, -1);

            vector<int> shifted_cross = shift_x(cross);
            poly = poly_add(base, shifted_cross, 1);
            trim_poly(poly);
        }

        trim_poly(poly);
        segment_polys.push_back(move(poly));
    }

    // Multiply all segment polynomials, smallest first.
    priority_queue<vector<int>, vector<vector<int>>, PolyCmp> pq;
    for (auto& p : segment_polys) pq.push(move(p));

    while (pq.size() > 1) {
        vector<int> a = pq.top();
        pq.pop();
        vector<int> b = pq.top();
        pq.pop();

        vector<int> c = multiply_poly(a, b);
        trim_poly(c);
        pq.push(move(c));
    }

    vector<int> total = pq.top();

    ll fact_n = 1;
    for (int i = 1; i <= n; ++i) fact_n = fact_n * i % MOD;

    for (int k = 1; k <= n; ++k) {
        int coeff = (k < (int)total.size() ? total[k] : 0);
        int ans = (ll)coeff * fact_n % MOD;
        if (k > 1) cout << ' ';
        cout << ans;
    }
    cout << '\n';

    return 0;
}

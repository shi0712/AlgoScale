#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>

using namespace std;

static constexpr uint32_t MOD = 998244353;

uint32_t power(uint32_t base, uint64_t exp) {
    uint32_t res = 1;
    while (exp > 0) {
        if (exp & 1) res = (uint64_t)res * base % MOD;
        base = (uint64_t)base * base % MOD;
        exp >>= 1;
    }
    return res;
}

void ntt(vector<uint32_t>& a, bool invert) {
    int n = (int)a.size();
    for (int i = 1, j = 0; i < n; ++i) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) swap(a[i], a[j]);
    }

    static vector<uint32_t> roots{0, 1};
    if ((int)roots.size() < n) {
        int k = __builtin_ctz((unsigned)roots.size());
        roots.resize(n);
        while ((1 << k) < n) {
            uint32_t e = power(3, (MOD - 1) >> (k + 1));
            for (int i = 1 << (k - 1); i < (1 << k); ++i) {
                roots[2 * i] = roots[i];
                roots[2 * i + 1] = (uint64_t)roots[i] * e % MOD;
            }
            ++k;
        }
    }

    for (int len = 1; len < n; len <<= 1) {
        for (int i = 0; i < n; i += (len << 1)) {
            for (int j = 0; j < len; ++j) {
                uint32_t u = a[i + j];
                uint32_t v = (uint64_t)a[i + j + len] * roots[len + j] % MOD;
                a[i + j] = u + v < MOD ? u + v : u + v - MOD;
                a[i + j + len] = u >= v ? u - v : u + MOD - v;
            }
        }
    }

    if (invert) {
        reverse(a.begin() + 1, a.end());
        uint32_t inv_n = power(n, MOD - 2);
        for (uint32_t& x : a) x = (uint64_t)x * inv_n % MOD;
    }
}

vector<uint32_t> poly_mul(vector<uint32_t> a, vector<uint32_t> b) {
    if (a.empty() || b.empty()) return {};
    if (a.size() == 1 && a[0] == 1) return b;
    if (b.size() == 1 && b[0] == 1) return a;
    if (min(a.size(), b.size()) <= 64) {
        vector<uint32_t> res(a.size() + b.size() - 1, 0);
        for (size_t i = 0; i < a.size(); ++i) {
            if (!a[i]) continue;
            uint64_t ai = a[i];
            for (size_t j = 0; j < b.size(); ++j) {
                res[i + j] = (res[i + j] + ai * b[j]) % MOD;
            }
        }
        return res;
    }
    int need = (int)(a.size() + b.size() - 1);
    int sz = 1;
    while (sz < need) sz <<= 1;
    a.resize(sz, 0);
    b.resize(sz, 0);
    ntt(a, false);
    ntt(b, false);
    for (int i = 0; i < sz; ++i) {
        a[i] = (uint64_t)a[i] * b[i] % MOD;
    }
    ntt(a, true);
    a.resize(need);
    return a;
}

struct Solver {
    int n;
    uint64_t k;
    vector<uint64_t> a, b;
    vector<uint32_t> fact, inv_fact;

    Solver(int n_, uint64_t k_, vector<uint64_t> a_, vector<uint64_t> b_)
        : n(n_), k(k_), a(move(a_)), b(move(b_)), fact(n + 1), inv_fact(n + 1) {
        fact[0] = 1;
        for (int i = 1; i <= n; ++i) {
            fact[i] = (uint64_t)fact[i - 1] * i % MOD;
        }
        inv_fact[n] = power(fact[n], MOD - 2);
        for (int i = n; i >= 1; --i) {
            inv_fact[i - 1] = (uint64_t)inv_fact[i] * i % MOD;
        }
    }

    vector<uint32_t> complete_bipartite_poly(int sa, int sb) const {
        int m = min(sa, sb);
        vector<uint32_t> res(m + 1);
        uint64_t base = (uint64_t)fact[sa] * fact[sb] % MOD;
        for (int x = 0; x <= m; ++x) {
            res[x] = base * inv_fact[sa - x] % MOD * inv_fact[sb - x] % MOD * inv_fact[x] % MOD;
        }
        return res;
    }

    vector<uint32_t> toggle_complement(const vector<uint32_t>& p, int sa, int sb) const {
        int m = min(sa, sb);
        int plen = min((int)p.size(), m + 1);
        vector<uint32_t> A(plen), B(m + 1);
        for (int i = 0; i < plen; ++i) {
            uint64_t val = (uint64_t)fact[sa - i] * fact[sb - i] % MOD * p[i] % MOD;
            A[i] = (i & 1) ? (val ? MOD - val : 0) : (uint32_t)val;
        }
        for (int i = 0; i <= m; ++i) {
            B[i] = inv_fact[i];
        }
        vector<uint32_t> conv = poly_mul(move(A), move(B));
        int out_len = min(m + 1, (int)conv.size());
        vector<uint32_t> res(m + 1, 0);
        for (int x = 0; x < out_len; ++x) {
            res[x] = (uint64_t)conv[x] * inv_fact[sa - x] % MOD * inv_fact[sb - x] % MOD;
        }
        return res;
    }

    vector<uint32_t> add_universal(const vector<uint32_t>& p, int fixed_sz, int var_sz, int U) const {
        if (U == 0) return p;
        int new_m = min(fixed_sz, var_sz + U);
        int plen = min((int)p.size(), fixed_sz + 1);
        vector<uint32_t> A(plen);
        for (int i = 0; i < plen; ++i) {
            A[i] = (uint64_t)fact[fixed_sz - i] * p[i] % MOD;
        }
        int max_j = min(U, new_m);
        vector<uint32_t> B(max_j + 1);
        for (int j = 0; j <= max_j; ++j) {
            B[j] = (uint64_t)fact[U] * inv_fact[j] % MOD * inv_fact[U - j] % MOD;
        }
        vector<uint32_t> conv = poly_mul(move(A), move(B));
        int out_len = min(new_m + 1, (int)conv.size());
        vector<uint32_t> res(new_m + 1, 0);
        for (int x = 0; x < out_len; ++x) {
            res[x] = (uint64_t)conv[x] * inv_fact[fixed_sz - x] % MOD;
        }
        return res;
    }

    vector<uint32_t> solve(int la, int ra, int lb, int rb, int d, bool want_comp) {
        int u_left = 0, u_right = 0;
        vector<uint32_t> res;

        while (d >= 0 && la < ra && lb < rb) {
            int ma = (int)(partition(a.begin() + la, a.begin() + ra,
                                     [d](uint64_t v) { return !((v >> d) & 1); }) - a.begin());
            int mb = (int)(partition(b.begin() + lb, b.begin() + rb,
                                     [d](uint64_t v) { return !((v >> d) & 1); }) - b.begin());
            int kd = (int)((k >> d) & 1);
            bool a_split = (ma > la && ma < ra);
            bool b_split = (mb > lb && mb < rb);
            bool is_univ = (kd == 0) ^ want_comp;

            if (!a_split && u_left == 0) {
                int a_bit = (ma == la) ? 1 : 0;
                int b_rec = a_bit ^ kd;
                if (b_rec == 0) {
                    if (is_univ) u_right += rb - mb;
                    rb = mb;
                } else {
                    if (is_univ) u_right += mb - lb;
                    lb = mb;
                }
                --d;
                continue;
            }

            if (!b_split && u_right == 0) {
                int b_bit = (mb == lb) ? 1 : 0;
                int a_rec = b_bit ^ kd;
                if (a_rec == 0) {
                    if (is_univ) u_left += ra - ma;
                    ra = ma;
                } else {
                    if (is_univ) u_left += ma - la;
                    la = ma;
                }
                --d;
                continue;
            }

            bool next_comp = (kd == 0);
            vector<uint32_t> p0, p1;
            if (kd == 1) {
                p0 = solve(la, ma, mb, rb, d - 1, next_comp);
                p1 = solve(ma, ra, lb, mb, d - 1, next_comp);
            } else {
                p0 = solve(la, ma, lb, mb, d - 1, next_comp);
                p1 = solve(ma, ra, mb, rb, d - 1, next_comp);
            }
            res = poly_mul(move(p0), move(p1));
            if (next_comp != want_comp) {
                res = toggle_complement(res, ra - la, rb - lb);
            }
            goto apply_univ;
        }

        if (la == ra || lb == rb || want_comp) {
            res = {1};
        } else {
            res = complete_bipartite_poly(ra - la, rb - lb);
        }

    apply_univ:
        if (u_right > 0) {
            res = add_universal(res, ra - la, rb - lb, u_right);
        } else if (u_left > 0) {
            res = add_universal(res, rb - lb, ra - la, u_left);
        }
        return res;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    uint64_t k;
    if (!(cin >> n >> k)) return 0;

    vector<uint64_t> a(n), b(n);
    for (int i = 0; i < n; ++i) cin >> a[i];
    for (int i = 0; i < n; ++i) cin >> b[i];

    Solver solver(n, k, move(a), move(b));
    vector<uint32_t> ans = solver.solve(0, n, 0, n, 59, false);
    ans.resize(n + 1, 0);

    for (int i = 1; i <= n; ++i) {
        if (i > 1) cout << ' ';
        cout << ans[i];
    }
    cout << '\n';
    return 0;
}
